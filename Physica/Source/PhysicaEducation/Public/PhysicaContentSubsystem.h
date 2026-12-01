#pragma once

#include "CoreMinimal.h"
#include "PhysicaContentCatalog.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PhysicaContentSubsystem.generated.h"

/**
 * Owns the content catalog for the running game. It loads once when the game instance
 * starts, so every exhibit, menu and lesson sees the same validated content and, in
 * Shipping, only content that passed science review (see FPhysicaContentCatalog).
 */
UCLASS()
class PHYSICAEDUCATION_API UPhysicaContentSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const FPhysicaContentCatalog& GetCatalog() const { return Catalog; }

	/** Worlds in registry order. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Content")
	TArray<FPhysicaWorldInfo> GetWorlds() const;

	/** Experiments a learner can open in a world. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Content")
	TArray<FPhysicaExperimentDefinition> GetExperimentsInWorld(const FString& WorldId) const;

	/** False when the experiment does not exist or was withheld. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Content")
	bool FindExperiment(const FString& ExperimentId, FPhysicaExperimentDefinition& OutExperiment) const;

	/** Lesson IDs that teach an experiment. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Content")
	TArray<FString> GetLessonIdsForExperiment(const FString& ExperimentId) const;

private:
	FPhysicaContentCatalog Catalog;
};
