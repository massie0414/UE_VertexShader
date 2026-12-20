using UnrealBuildTool;

// ゲーム側のモジュール（レベルに置くアクターとゲームモード）。
// 描画処理は VertexShaderSampleShaders モジュールにある。
public class VertexShaderSample : ModuleRules
{
	public VertexShaderSample(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"VertexShaderSampleShaders",
		});
	}
}
