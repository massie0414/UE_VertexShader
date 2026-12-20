#include "VertexShaderSampleViewExtension.h"

#include "CubeMesh.h"
#include "CubeShaders.h"

#include "Engine/Texture.h"
#include "GlobalRenderResources.h"
#include "PipelineStateCache.h"
#include "PostProcess/PostProcessMaterialInputs.h"
#include "RenderGraphBuilder.h"
#include "RenderingThread.h"
#include "RHIStaticStates.h"
#include "SceneView.h"
#include "ScreenPass.h"
#include "TextureResource.h"

/** 1 回の描画（RDG のパス 1 つ）で使うパラメータ: 頂点/ピクセルシェーダーのパラメータ + 描き込み先 */
BEGIN_SHADER_PARAMETER_STRUCT(FVertexShaderSamplePassParameters, )
	SHADER_PARAMETER_STRUCT_INCLUDE(FVertexShaderSampleVS::FParameters, VS)
	SHADER_PARAMETER_STRUCT_INCLUDE(FVertexShaderSamplePS::FParameters, PS)
	RENDER_TARGET_BINDING_SLOTS()
END_SHADER_PARAMETER_STRUCT()

FVertexShaderSampleViewExtension::FVertexShaderSampleViewExtension(const FAutoRegister& AutoRegister, UWorld* InWorld)
	: FWorldSceneViewExtension(AutoRegister, InWorld)
{
}

FVertexShaderSampleViewExtension::~FVertexShaderSampleViewExtension() = default;

void FVertexShaderSampleViewExtension::SetDrawParams_GameThread(const FVertexShaderSampleDrawParams& InParams)
{
	check(IsInGameThread());

	// UObject (UTexture) はレンダースレッドから触れないので、描画用リソース (FTextureResource) を取り出して渡す。
	// レンダーコマンドは発行した順に実行されるので、このコマンドの実行時点でもこのリソースは有効。
	FTextureResource* TextureResource = InParams.Texture ? InParams.Texture->GetResource() : nullptr;

	ENQUEUE_RENDER_COMMAND(VertexShaderSampleSetDrawParams)(
		[Extension = SharedThis(this),
		 LocalToWorld = InParams.LocalToWorld,
		 TwistAngle = InParams.TwistAngle,
		 ViewMode = InParams.ViewMode,
		 bVisible = InParams.bVisible,
		 TextureResource](FRHICommandListImmediate& RHICmdList)
		{
			Extension->LocalToWorld_RenderThread = LocalToWorld;
			Extension->TwistAngle_RenderThread   = TwistAngle;
			Extension->ViewMode_RenderThread     = ViewMode;
			Extension->bVisible_RenderThread     = bVisible;

			// テクスチャ未設定（または読み込み中）のときは白テクスチャをバインドしておき、
			// ピクセルシェーダー側で UV からチェッカー模様を作る
			FRHITexture* TextureRHI = TextureResource ? TextureResource->TextureRHI.GetReference() : nullptr;
			Extension->bUseTexture_RenderThread = (TextureRHI != nullptr);
			Extension->TextureRHI_RenderThread  = TextureRHI ? TextureRHI : GWhiteTexture->TextureRHI.GetReference();
			Extension->SamplerRHI_RenderThread  = (TextureRHI && TextureResource->SamplerStateRHI)
				? TextureResource->SamplerStateRHI.GetReference()
				: TStaticSamplerState<SF_Bilinear, AM_Wrap, AM_Wrap, AM_Wrap>::GetRHI();
		});
}

void FVertexShaderSampleViewExtension::SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& InView, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled)
{
	// ポストプロセスの最初（被写界深度 = DOF の前）に割り込んで描く。
	// ここはまだ TSR/TAA のアップスケールやトーンマッピングの前なので、
	// シーンカラーと深度バッファが同じ解像度で、シーンの深度でそのまま深度テストできる。
	if (Pass == EPostProcessingPass::BeforeDOF)
	{
		InOutPassCallbacks.Add(FPostProcessingPassDelegate::CreateRaw(this, &FVertexShaderSampleViewExtension::DrawCube_RenderThread));
	}
}

FScreenPassTexture FVertexShaderSampleViewExtension::DrawCube_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs)
{
	// このパスに入ってきたシーンカラー。ここへ描き足して、そのまま次のパスへ返す。
	FScreenPassTexture SceneColor = Inputs.ReturnUntouchedSceneColorForPostProcessing(GraphBuilder);

	if (!bVisible_RenderThread
		|| !SceneColor.IsValid()
		|| View.bIsReflectionCapture
		|| View.GetFeatureLevel() < ERHIFeatureLevel::SM5
		|| !Inputs.SceneTextures.SceneTextures)
	{
		return SceneColor;
	}

	FGlobalShaderMap* GlobalShaderMap = GetGlobalShaderMap(View.GetFeatureLevel());
	TShaderMapRef<FVertexShaderSampleVS> VertexShader(GlobalShaderMap);
	TShaderMapRef<FVertexShaderSamplePS> PixelShader(GlobalShaderMap);
	if (!VertexShader.IsValid() || !PixelShader.IsValid())
	{
		return SceneColor;
	}

	// シーンの深度バッファ（シーンカラーと同じサイズのときだけ使う）
	FRDGTextureRef SceneDepth = Inputs.SceneTextures.SceneTextures->GetContents()->SceneDepthTexture;
	const bool bUseSceneDepth = SceneDepth
		&& SceneDepth->Desc.Extent == SceneColor.Texture->Desc.Extent
		&& SceneDepth->Desc.NumSamples == SceneColor.Texture->Desc.NumSamples;

	// ------------------------------------------------------------------
	// 頂点シェーダーに渡す行列
	// ------------------------------------------------------------------
	const FViewMatrices& ViewMatrices = View.ViewMatrices;

	// UE5 のワールド座標は double。GPU では float を使うので、精度が落ちないように
	// 「カメラ付近を原点に平行移動したワールド空間 (Translated World)」の行列にしてから float にする。
	const FMatrix LocalToTranslatedWorld = LocalToWorld_RenderThread * FTranslationMatrix(ViewMatrices.GetPreViewTranslation());

	FVertexShaderSamplePassParameters* PassParameters = GraphBuilder.AllocParameters<FVertexShaderSamplePassParameters>();
	PassParameters->VS.LocalToWorld       = FMatrix44f(LocalToTranslatedWorld);
	PassParameters->VS.WorldToClip        = FMatrix44f(ViewMatrices.GetTranslatedWorldToClip());   // ビュー行列 × 射影行列
	PassParameters->VS.NormalLocalToWorld = FMatrix44f(LocalToWorld_RenderThread.RemoveTranslation().Inverse().GetTransposed());
	PassParameters->VS.TwistAngle         = TwistAngle_RenderThread;

	PassParameters->PS.BaseTexture        = TextureRHI_RenderThread;
	PassParameters->PS.BaseTextureSampler = SamplerRHI_RenderThread;
	PassParameters->PS.bUseTexture        = bUseTexture_RenderThread ? 1u : 0u;
	PassParameters->PS.ViewMode           = ViewMode_RenderThread;

	// 描き込み先: シーンカラー（ELoad = いまの絵を残したまま上に描く）と、シーンの深度バッファ
	PassParameters->RenderTargets[0] = FRenderTargetBinding(SceneColor.Texture, ERenderTargetLoadAction::ELoad);
	if (bUseSceneDepth)
	{
		PassParameters->RenderTargets.DepthStencil = FDepthStencilBinding(SceneDepth, ERenderTargetLoadAction::ELoad, FExclusiveDepthStencil::DepthWrite_StencilNop);
	}

	// 拡大率がマイナス（鏡像）だと三角形の並びが裏返るので、カリングの向きも反転する
	const bool bReverseCulling = (LocalToWorld_RenderThread.Determinant() < 0.0) != View.bReverseCulling;
	const FIntRect ViewRect = SceneColor.ViewRect;

	GraphBuilder.AddPass(
		RDG_EVENT_NAME("VertexShaderSample.DrawCube"),
		PassParameters,
		ERDGPassFlags::Raster,
		[PassParameters, VertexShader, PixelShader, ViewRect, bUseSceneDepth, bReverseCulling](FRDGAsyncTask, FRHICommandList& RHICmdList)
		{
			RHICmdList.SetViewport(ViewRect.Min.X, ViewRect.Min.Y, 0.0f, ViewRect.Max.X, ViewRect.Max.Y, 1.0f);

			// ---- パイプラインステート: どのシェーダーで、どんな設定で描くか ----
			FGraphicsPipelineStateInitializer GraphicsPSOInit;
			RHICmdList.ApplyCachedRenderTargets(GraphicsPSOInit);

			// 不透明でそのまま上書き（シーンカラーのアルファは変えない）
			GraphicsPSOInit.BlendState = TStaticBlendState<CW_RGB>::GetRHI();

			// 裏面（カメラから見て時計回りの三角形）は描かない
			GraphicsPSOInit.RasterizerState = bReverseCulling
				? TStaticRasterizerState<FM_Solid, CM_CCW>::GetRHI()
				: TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI();

			// 深度テスト + 深度書き込み。UE は Reversed-Z（手前ほど深度値が大きい）なので NearOrEqual
			GraphicsPSOInit.DepthStencilState = bUseSceneDepth
				? TStaticDepthStencilState<true, CF_DepthNearOrEqual>::GetRHI()
				: TStaticDepthStencilState<false, CF_Always>::GetRHI();

			GraphicsPSOInit.BoundShaderState.VertexDeclarationRHI = GVertexShaderSampleCubeMesh.VertexDeclarationRHI;  // 頂点の形式
			GraphicsPSOInit.BoundShaderState.VertexShaderRHI      = VertexShader.GetVertexShader();
			GraphicsPSOInit.BoundShaderState.PixelShaderRHI       = PixelShader.GetPixelShader();
			GraphicsPSOInit.PrimitiveType = PT_TriangleList;

			SetGraphicsPipelineState(RHICmdList, GraphicsPSOInit, 0);

			// ---- シェーダーパラメータ（定数バッファ・テクスチャ）をセット ----
			SetShaderParameters(RHICmdList, VertexShader, VertexShader.GetVertexShader(), PassParameters->VS);
			SetShaderParameters(RHICmdList, PixelShader, PixelShader.GetPixelShader(), PassParameters->PS);

			// ---- 頂点バッファをセットして、インデックスバッファで描画 ----
			RHICmdList.SetStreamSource(0, GVertexShaderSampleCubeMesh.VertexBufferRHI, 0);
			RHICmdList.DrawIndexedPrimitive(
				GVertexShaderSampleCubeMesh.IndexBufferRHI,
				/*BaseVertexIndex=*/0,
				/*FirstInstance=*/0,
				GVertexShaderSampleCubeMesh.NumVertices,
				/*StartIndex=*/0,
				GVertexShaderSampleCubeMesh.NumPrimitives,
				/*NumInstances=*/1);
		});

	return SceneColor;
}
