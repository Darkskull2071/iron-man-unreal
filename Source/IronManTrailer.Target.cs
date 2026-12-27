using UnrealBuildTool;
using System.Collections.Generic;

public class IronManTrailerTarget : TargetRules
{
	public IronManTrailerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("IronManTrailer");
	}
}
