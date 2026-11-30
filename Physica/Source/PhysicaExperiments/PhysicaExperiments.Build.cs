using UnrealBuildTool;

// Experiment definitions loaded from JSON, schema validation, the model registry
// that maps a definition's model_id to a PhysicaPhysics calculation, and evaluation.
public class PhysicaExperiments : ModuleRules
{
	public PhysicaExperiments(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Science code must use IEEE-754 semantics in every target. Editor targets default to
		// /fp:precise but Game targets default to /fp:fast, which could make packaged results
		// differ from tested ones (Documentation/TECHNICAL_DECISIONS.md).
		FPSemantics = FPSemanticsMode.Precise;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "PhysicaCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "PhysicaPhysics" });
	}
}
