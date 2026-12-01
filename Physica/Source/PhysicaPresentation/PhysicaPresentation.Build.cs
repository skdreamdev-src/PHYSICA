using UnrealBuildTool;

// Presentation: UI design tokens and contrast rules, the data mappings behind exhibit
// visualizations (scales, bars, graphs, beam tilt) and the exhibit actors that apply them
// to the hero models. UMG widgets and Niagara systems will consume these, never compute physics.
public class PhysicaPresentation : ModuleRules
{
	public PhysicaPresentation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Visual mappings must reproduce computed data exactly (Documentation/TECHNICAL_DECISIONS.md).
		FPSemantics = FPSemanticsMode.Precise;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "PhysicaCore", "PhysicaExperiments" });
		PrivateDependencyModuleNames.AddRange(new string[] { "PhysicaEducation" });
	}
}
