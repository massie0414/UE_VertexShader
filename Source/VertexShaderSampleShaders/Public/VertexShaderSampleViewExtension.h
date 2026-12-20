#pragma once

#include "CoreMinimal.h"
#include "RHIFwd.h"
#include "SceneViewExtension.h"

class UTexture;

/** ゲームスレッドから描画側へ渡す、立方体 1 つ分の描画パラメータ */
struct FVertexShaderSampleDrawParams
{
	/** モデル行列（ローカル → ワールド）。広いワールドに対応するため double 精度の FMatrix */
	FMatrix LocalToWorld = FMatrix::Identity;

	/** ねじれ角 [rad]（頂点シェーダーで使う） */
	float TwistAngle = 0.0f;

	/** 表示モード（0: 通常, 1: 頂点色, 2: UV, 3: ワールド法線） */
	uint32 ViewMode = 0;

	/** 貼り付けるテクスチャ（nullptr ならピクセルシェーダーで UV からチェッカー模様を作る） */
	UTexture* Texture = nullptr;

	bool bVisible = true;
};

/**
 * エンジンのシーン描画にフックして、自前の頂点シェーダー/ピクセルシェーダーで立方体を描く。
 *
 * - FWorldSceneViewExtension なので、作成時に渡した UWorld を表示しているビューでだけ動く。
 * - ポストプロセスの最初（被写界深度より前）に、トーンマッピング前の HDR シーンカラーへ描く。
 *   シーンの深度バッファで深度テストするので、ほかの物体との前後関係も正しくなる。
 *
 * 作成は FSceneViewExtensions::NewExtension<FVertexShaderSampleViewExtension>(World)。
 * 返された共有参照を手放すと、自動で登録が解除される。
 */
class VERTEXSHADERSAMPLESHADERS_API FVertexShaderSampleViewExtension : public FWorldSceneViewExtension
{
public:
	FVertexShaderSampleViewExtension(const FAutoRegister& AutoRegister, UWorld* InWorld);
	virtual ~FVertexShaderSampleViewExtension();

	/** [ゲームスレッド] 描画パラメータを更新する（コピーをレンダースレッドへ送る） */
	void SetDrawParams_GameThread(const FVertexShaderSampleDrawParams& InParams);

	//~ ISceneViewExtension
	virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& InView, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled) override;

private:
	/** [レンダースレッド] シーンカラーに立方体を描いて、そのまま次のパスへ返す */
	FScreenPassTexture DrawCube_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs);

	// ---- ここから下はレンダースレッドだけが読み書きする ----
	FMatrix             LocalToWorld_RenderThread = FMatrix::Identity;
	float               TwistAngle_RenderThread   = 0.0f;
	uint32              ViewMode_RenderThread     = 0;
	FTextureRHIRef      TextureRHI_RenderThread;
	FSamplerStateRHIRef SamplerRHI_RenderThread;
	bool                bUseTexture_RenderThread  = false;
	bool                bVisible_RenderThread     = false;
};
