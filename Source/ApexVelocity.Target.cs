using UnrealBuildTool;
using System.Collections.Generic;

public class ApexVelocityTarget : TargetRules
{
	public ApexVelocityTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ApexVelocity");
	}
}
