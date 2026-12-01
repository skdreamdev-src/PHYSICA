#pragma once

#include "CoreMinimal.h"
#include "PhysicaExperimentTypes.h"
#include "PhysicaLessonTypes.h"
#include "PhysicaReleaseGate.h"
#include "PhysicaValidation.h"

/**
 * Everything a learner can open: worlds, experiments, glossary and lessons, loaded once
 * from the project data configured in UPhysicaProjectSettings.
 *
 * Load() does three things in order:
 *  1. Validates every file. Files with errors are left out and reported.
 *  2. Runs each experiment's own reference tests (its "tests" block). An experiment that
 *     fails them is withheld in every build, together with its lessons: a model that
 *     disagrees with its reviewed reference values must not reach anyone.
 *  3. In Shipping only, applies the release gate (Physica::Lessons::ApplyReleaseGate), so
 *     only science that passed review ships.
 */
class PHYSICAEDUCATION_API FPhysicaContentCatalog
{
public:
	struct FLoadOptions
	{
		/** Defaults to on in Shipping builds only. Tests turn it on to see what would ship. */
		bool bApplyReleaseGate = Physica::Lessons::ShouldEnforceReleaseGate();

		/** Run each experiment's reference tests and withhold experiments that fail. */
		bool bRunSelfTests = true;
	};

	/** Experiments withheld because their own reference tests failed, with the first failing test. */
	struct FSelfTestFailure
	{
		FString ExperimentId;
		FString TestName;
		FString Detail;
	};

	/** Clears any previous content and loads the project data. Returns true when no file had errors. */
	bool Load(const FLoadOptions& Options);
	bool Load() { return Load(FLoadOptions()); }

	bool IsLoaded() const { return bLoaded; }

	const TArray<FPhysicaWorldInfo>& GetWorlds() const { return Worlds; }
	const TArray<FPhysicaExperimentDefinition>& GetExperiments() const { return Experiments; }
	const TArray<FPhysicaLessonDefinition>& GetLessons() const { return Lessons; }
	const FPhysicaGlossary& GetGlossary() const { return Glossary; }

	/** Every validation problem found while loading (files with errors are not in the catalog). */
	const FPhysicaValidationReport& GetReport() const { return Report; }

	const TArray<FSelfTestFailure>& GetSelfTestFailures() const { return SelfTestFailures; }

	/** Whether the release gate ran, and what it withheld. */
	bool WasReleaseGateApplied() const { return bReleaseGateApplied; }
	const Physica::Lessons::FReleaseGateResult& GetReleaseGateResult() const { return ReleaseGateResult; }

	const FPhysicaWorldInfo* FindWorld(FStringView WorldId) const;
	const FPhysicaExperimentDefinition* FindExperiment(FStringView ExperimentId) const;
	const FPhysicaLessonDefinition* FindLesson(FStringView LessonId) const;

	/** Experiments in a world, in file-name order. */
	TArray<const FPhysicaExperimentDefinition*> GetExperimentsInWorld(FStringView WorldId) const;

	/** Lessons that teach an experiment, in file-name order. */
	TArray<const FPhysicaLessonDefinition*> GetLessonsForExperiment(FStringView ExperimentId) const;

private:
	void Reset();
	void WithholdFailingExperiments();

	bool bLoaded = false;
	bool bReleaseGateApplied = false;
	TArray<FPhysicaWorldInfo> Worlds;
	TArray<FPhysicaExperimentDefinition> Experiments;
	TArray<FPhysicaLessonDefinition> Lessons;
	FPhysicaGlossary Glossary;
	FPhysicaValidationReport Report;
	TArray<FSelfTestFailure> SelfTestFailures;
	Physica::Lessons::FReleaseGateResult ReleaseGateResult;
};
