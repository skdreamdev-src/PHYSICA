using UnrealBuildTool;

// VR comfort rules (snap turn, teleport validation, smooth locomotion, optional vignette).
// OpenXR-specific pawn and controller code joins this module when a headset and runtime
// are available (DECISIONS D-005, D-006, D-007); until then it has no XR plugin dependency.
public class PhysicaXR : ModuleRules
{
	public PhysicaXR(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "PhysicaCore" });
	}
}
