#include "PhysicaContentSubsystem.h"

void UPhysicaContentSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Catalog.Load();
}

void UPhysicaContentSubsystem::Deinitialize()
{
	Catalog = FPhysicaContentCatalog();
	Super::Deinitialize();
}

TArray<FPhysicaWorldInfo> UPhysicaContentSubsystem::GetWorlds() const
{
	return Catalog.GetWorlds();
}

TArray<FPhysicaExperimentDefinition> UPhysicaContentSubsystem::GetExperimentsInWorld(const FString& WorldId) const
{
	TArray<FPhysicaExperimentDefinition> Result;
	for (const FPhysicaExperimentDefinition* Experiment : Catalog.GetExperimentsInWorld(WorldId))
	{
		Result.Add(*Experiment);
	}
	return Result;
}

bool UPhysicaContentSubsystem::FindExperiment(const FString& ExperimentId, FPhysicaExperimentDefinition& OutExperiment) const
{
	if (const FPhysicaExperimentDefinition* Experiment = Catalog.FindExperiment(ExperimentId))
	{
		OutExperiment = *Experiment;
		return true;
	}
	return false;
}

TArray<FString> UPhysicaContentSubsystem::GetLessonIdsForExperiment(const FString& ExperimentId) const
{
	TArray<FString> Result;
	for (const FPhysicaLessonDefinition* Lesson : Catalog.GetLessonsForExperiment(ExperimentId))
	{
		Result.Add(Lesson->Id);
	}
	return Result;
}
