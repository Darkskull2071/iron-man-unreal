using UnrealBuildTool;
using System.Collections.Generic;

public class IronManTrailerEditorTarget : TargetRules
{
	public IronManTrailerEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("IronManTrailer");
	}
}
