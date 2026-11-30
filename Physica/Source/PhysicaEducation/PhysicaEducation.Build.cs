using UnrealBuildTool;

// Learning content and accessibility text: captions/subtitles (WebVTT), narration cues,
// guided lessons, questions and the glossary. Pure logic and data; widgets and audio
// playback consume it.
public class PhysicaEducation : ModuleRules
{
	public PhysicaEducation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "PhysicaCore", "PhysicaExperiments" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });
	}
}
