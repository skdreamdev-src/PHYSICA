using UnrealBuildTool;

// Primary game module: framework assembly (game mode, pawns, maps) that wires the
// Physica* system modules together. Science and data logic do not live here.
public class Physica : ModuleRules
{
	public Physica(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
		// Slate, SlateCore and UMG: the desktop panel and hint overlays (APhysicaPlayerController).
		// Json: the video guide recorder's manifest (dev builds only).
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "Slate", "SlateCore", "UMG", "PhysicaCore", "PhysicaPhysics", "PhysicaExperiments", "PhysicaInteraction", "PhysicaPresentation", "PhysicaEducation", "PhysicaAudio", "PhysicaXR" });
	}
}
