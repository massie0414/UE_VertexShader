using UnrealBuildTool;

// シェーダーと描画処理のモジュール。
// グローバルシェーダー (IMPLEMENT_GLOBAL_SHADER) はエンジンがシェーダーを初期化する前に
// 登録されている必要があるため、.uproject で LoadingPhase を "PostConfigInit" にしている。
public class VertexShaderSampleShaders : ModuleRules
{
	public VertexShaderSampleShaders(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",     // FSceneViewExtension, UTexture
			"RenderCore", // FGlobalShader, RDG (Render Dependency Graph)
			"RHI",        // 頂点バッファ, パイプラインステート
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Renderer",   // ポストプロセスのパス入力 (FPostProcessMaterialInputs, FScreenPassTexture)
		});
	}
}
