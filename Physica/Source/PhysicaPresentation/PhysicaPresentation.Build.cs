using UnrealBuildTool;

// Presentation logic that is independent of widgets and effects: UI design tokens and
// contrast rules, and the data mappings behind exhibit visualizations (scales, bars,
// graphs). UMG widgets and Niagara systems will consume these, never compute physics.
public class PhysicaPresentation : ModuleRules
{
	public PhysicaPresentation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Visual mappings must reproduce computed data exactly (Documentation/TECHNICAL_DECISIONS.md).
		FPSemantics = FPSemanticsMode.Precise;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "PhysicaCore" });
	}
}
