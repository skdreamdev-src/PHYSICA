using UnrealBuildTool;

// Constants, units, display formatting, IDs, logging, project settings and the
// versioned save system. Deliberately has no dependency on Engine.
public class PhysicaCore : ModuleRules
{
	public PhysicaCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Science code must use IEEE-754 semantics in every target. Editor targets default to
		// /fp:precise but Game targets default to /fp:fast, which could make packaged results
		// differ from tested ones (Documentation/TECHNICAL_DECISIONS.md).
		FPSemantics = FPSemanticsMode.Precise;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "DeveloperSettings" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "JsonUtilities" });
	}
}
