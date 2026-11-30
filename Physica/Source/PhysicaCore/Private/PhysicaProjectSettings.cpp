#include "PhysicaProjectSettings.h"
#include "Misc/Paths.h"

FString UPhysicaProjectSettings::GetExperimentDataDirectoryPath() const
{
	return FPaths::Combine(FPaths::ProjectContentDir(), ExperimentDataDirectory);
}

FString UPhysicaProjectSettings::GetWorldRegistryFilePath() const
{
	return FPaths::Combine(FPaths::ProjectContentDir(), WorldRegistryFile);
}

FString UPhysicaProjectSettings::GetSaveFilePath() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), SaveFileName);
}

FString UPhysicaProjectSettings::GetLessonDataDirectoryPath() const
{
	return FPaths::Combine(FPaths::ProjectContentDir(), LessonDataDirectory);
}

FString UPhysicaProjectSettings::GetGlossaryFilePath() const
{
	return FPaths::Combine(FPaths::ProjectContentDir(), GlossaryFile);
}
