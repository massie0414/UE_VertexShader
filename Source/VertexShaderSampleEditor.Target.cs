using UnrealBuildTool;
using System.Collections.Generic;

public class VertexShaderSampleEditorTarget : TargetRules
{
	public VertexShaderSampleEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(new string[] { "VertexShaderSample", "VertexShaderSampleShaders" });
	}
}
