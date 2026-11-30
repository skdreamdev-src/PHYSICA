#pragma once

#include "CoreMinimal.h"
#include "PhysicaLessonTypes.h"
#include "PhysicaValidation.h"

namespace Physica::Lessons
{
	inline constexpr const TCHAR* LessonSchemaName = TEXT("physica.lesson");
	inline constexpr int32 LessonSchemaVersion = 1;
	inline constexpr const TCHAR* GlossarySchemaName = TEXT("physica.glossary");
	inline constexpr int32 GlossarySchemaVersion = 1;

	/** Lesson IDs are "LES-" followed by an experiment-style ID, e.g. "LES-REL-001". */
	PHYSICAEDUCATION_API bool IsValidLessonId(FStringView Id);

	PHYSICAEDUCATION_API bool ParseGlossary(const FString& Json, const FString& SourceName, FPhysicaGlossary& OutGlossary, FPhysicaValidationReport& Report);

	/**
	 * Parses and validates a lesson. Experiments (by ID) are used to check that the
	 * experiment and every action mode exist; Glossary checks the glossary terms.
	 * Pass empty/null to skip those cross-checks.
	 */
	PHYSICAEDUCATION_API bool ParseLesson(
		const FString& Json,
		const FString& SourceName,
		const TMap<FString, const FPhysicaExperimentDefinition*>& Experiments,
		const FPhysicaGlossary* Glossary,
		FPhysicaLessonDefinition& OutLesson,
		FPhysicaValidationReport& Report);

	/** Loads the glossary and every lesson configured in UPhysicaProjectSettings. */
	PHYSICAEDUCATION_API bool LoadProjectLessons(
		const TArray<FPhysicaExperimentDefinition>& Experiments,
		FPhysicaGlossary& OutGlossary,
		TArray<FPhysicaLessonDefinition>& OutLessons,
		FPhysicaValidationReport& Report);
}
