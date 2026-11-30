using UnrealBuildTool;

// Pure scientific calculation services. No UObjects, no presentation, no engine
// dependency, so every function can be unit-tested headless.
public class PhysicaPhysics : ModuleRules
{
	public PhysicaPhysics(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Science code must use IEEE-754 semantics in every target. Editor targets default to
		// /fp:precise but Game targets default to /fp:fast, which could make packaged results
		// differ from tested ones (Documentation/TECHNICAL_DECISIONS.md).
		FPSemantics = FPSemanticsMode.Precise;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "PhysicaCore" });
	}
}
