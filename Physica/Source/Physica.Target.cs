using UnrealBuildTool;

public class PhysicaTarget : TargetRules
{
	public PhysicaTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		// Pinned to the UE 5.8 template values (Documentation/DECISIONS.md D-001).
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Physica");
	}
}
