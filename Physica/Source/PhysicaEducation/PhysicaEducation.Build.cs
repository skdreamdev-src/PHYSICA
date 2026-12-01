using UnrealBuildTool;

// Learning content and accessibility text: captions/subtitles (WebVTT), narration cues,
// guided lessons, questions, the glossary and the content catalog (loaded by a game
// instance subsystem). Logic and data; widgets and audio playback consume it.
public class PhysicaEducation : ModuleRules
{
	public PhysicaEducation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "PhysicaCore", "PhysicaExperiments" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });
	}
}
