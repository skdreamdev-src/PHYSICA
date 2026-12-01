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
		// Slate, SlateCore and UMG: the exhibit panel widget and the console screen that shows it.
		// PhysicaInteraction: the console dials and buttons implement the shared interaction contract.
		// PhysicaEducation: the guided tour panel shows the exhibit's lesson.
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "Slate", "SlateCore", "UMG", "PhysicaCore", "PhysicaExperiments", "PhysicaInteraction", "PhysicaEducation" });
		// Json and RHI: the dev-only Physica.Showcase capture command (manifest, adapter name).
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "RHI" });
	}
}
