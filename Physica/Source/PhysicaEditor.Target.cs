using UnrealBuildTool;

public class PhysicaEditorTarget : TargetRules
{
	public PhysicaEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		// Pinned to the UE 5.8 template values (Documentation/DECISIONS.md D-001).
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Physica");
	}
}
