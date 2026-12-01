using UnrealBuildTool;

// Audio bus model (Master, Music, Ambience, Voice, UI, SFX, Accessibility cues), the gain
// rules applied to user settings, and routing of those gains to Sound Classes.
public class PhysicaAudio : ModuleRules
{
	public PhysicaAudio(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "PhysicaCore" });
	}
}
