using UnrealBuildTool;

// Automation tests for all Physica modules. DeveloperTool: never part of a
// Shipping build. Run with scripts/Test-Physica.ps1.
public class PhysicaTests : ModuleRules
{
	public PhysicaTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Science code must use IEEE-754 semantics in every target. Editor targets default to
		// /fp:precise but Game targets default to /fp:fast, which could make packaged results
		// differ from tested ones (Documentation/TECHNICAL_DECISIONS.md).
		FPSemantics = FPSemanticsMode.Precise;
		PrivateDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "EngineSettings", "InputCore", "Json", "Slate", "SlateCore", "UMG", "EnhancedInput", "Physica",
			"PhysicaCore", "PhysicaPhysics", "PhysicaExperiments", "PhysicaInteraction", "PhysicaPresentation", "PhysicaEducation", "PhysicaAudio", "PhysicaXR" });
	}
}
