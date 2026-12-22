using UnrealBuildTool;
using System.Collections.Generic;

public class ApexVelocityServerTarget : TargetRules
{
	public ApexVelocityServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ApexVelocity");
	}
}
