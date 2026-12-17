using UnrealBuildTool;
using System.Collections.Generic;

public class ApexVelocityEditorTarget : TargetRules
{
	public ApexVelocityEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ApexVelocity");
	}
}
