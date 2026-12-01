using UnrealBuildTool;

// Platform-independent interaction contract (IPhysicaInteractable) and the
// focus/interact lifecycle driver. Desktop and OpenXR adapters will feed it.
public class PhysicaInteraction : ModuleRules
{
	public PhysicaInteraction(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "PhysicaCore" });
	}
}
