#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PhysicaProjectSettings.generated.h"

/** Project-wide Physica settings (Project Settings > Game > Physica; stored in DefaultGame.ini). */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Physica"))
class PHYSICACORE_API UPhysicaProjectSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Folder of experiment definition JSON files, relative to the project Content directory. */
	UPROPERTY(config, EditAnywhere, Category = "Data")
	FString ExperimentDataDirectory = TEXT("PhysicaData/Experiments");

	/** World registry JSON file, relative to the project Content directory. */
	UPROPERTY(config, EditAnywhere, Category = "Data")
	FString WorldRegistryFile = TEXT("PhysicaData/Worlds.json");

	/** Folder of lesson JSON files, relative to the project Content directory. */
	UPROPERTY(config, EditAnywhere, Category = "Data")
	FString LessonDataDirectory = TEXT("PhysicaData/Lessons");

	/** Glossary JSON file, relative to the project Content directory. */
	UPROPERTY(config, EditAnywhere, Category = "Data")
	FString GlossaryFile = TEXT("PhysicaData/Glossary.json");

	/** Local save file name, stored under Saved/SaveGames. */
	UPROPERTY(config, EditAnywhere, Category = "Save")
	FString SaveFileName = TEXT("PhysicaSave.json");

	FString GetExperimentDataDirectoryPath() const;
	FString GetWorldRegistryFilePath() const;
	FString GetLessonDataDirectoryPath() const;
	FString GetGlossaryFilePath() const;
	FString GetSaveFilePath() const;
};
