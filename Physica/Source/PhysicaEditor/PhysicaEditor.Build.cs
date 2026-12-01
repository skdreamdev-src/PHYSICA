using UnrealBuildTool;

// Editor-only tools: commandlets that build assets from data in the repository (materials,
// maps), so every .uasset they write is regenerated from definitions that can be reviewed as
// text. Never part of a Game or Shipping build (module type Editor in Physica.uproject).
public class PhysicaEditor : ModuleRules
{
	public PhysicaEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "RHI", "UnrealEd", "MaterialEditor", "AssetRegistry", "Json",
			"PhysicaCore", "PhysicaPresentation" });
	}
}
