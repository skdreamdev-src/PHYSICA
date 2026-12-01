#include "PhysicaContentCatalog.h"
#include "PhysicaExperimentData.h"
#include "PhysicaLessonData.h"
#include "PhysicaLog.h"

void FPhysicaContentCatalog::Reset()
{
	bLoaded = false;
	bReleaseGateApplied = false;
	Worlds.Reset();
	Experiments.Reset();
	Lessons.Reset();
	Glossary = FPhysicaGlossary();
	Report = FPhysicaValidationReport();
	SelfTestFailures.Reset();
	ReleaseGateResult = Physica::Lessons::FReleaseGateResult();
}

bool FPhysicaContentCatalog::Load(const FLoadOptions& Options)
{
	Reset();

	// Lessons are validated against the full experiment list, before anything is withheld,
	// so a lesson that names a real experiment is never reported as broken just because
	// that experiment is not releasable yet.
	Physica::Experiments::LoadProjectData(Worlds, Experiments, Report);
	Physica::Lessons::LoadProjectLessons(Experiments, Glossary, Lessons, Report);

	if (Options.bRunSelfTests)
	{
		WithholdFailingExperiments();
	}

	if (Options.bApplyReleaseGate)
	{
		ReleaseGateResult = Physica::Lessons::ApplyReleaseGate(Experiments, Lessons);
		bReleaseGateApplied = true;
	}

	bLoaded = true;
	const bool bClean = !Report.HasErrors();
	UE_LOG(LogPhysica, Log,
		TEXT("Content catalog: %d world(s), %d experiment(s), %d lesson(s) available; %d validation error(s); %d experiment(s) failed self-tests; release gate %s (%d experiment(s), %d lesson(s) withheld)."),
		Worlds.Num(), Experiments.Num(), Lessons.Num(), Report.NumErrors(), SelfTestFailures.Num(),
		bReleaseGateApplied ? TEXT("on") : TEXT("off"),
		ReleaseGateResult.RemovedExperimentIds.Num(), ReleaseGateResult.RemovedLessonIds.Num());
	if (!bClean)
	{
		Report.Log();
	}
	return bClean;
}

void FPhysicaContentCatalog::WithholdFailingExperiments()
{
	TSet<FString> Failed;
	for (const FPhysicaExperimentDefinition& Experiment : Experiments)
	{
		for (const Physica::Experiments::FDataTestResult& Result : Physica::Experiments::RunDataTests(Experiment))
		{
			if (!Result.bPassed)
			{
				SelfTestFailures.Add({ Experiment.Id, Result.TestName, Result.Detail });
				Failed.Add(Experiment.Id);
				UE_LOG(LogPhysica, Error, TEXT("Content catalog: experiment %s withheld, reference test \"%s\" failed: %s"),
					*Experiment.Id, *Result.TestName, *Result.Detail);
				break;
			}
		}
	}
	if (Failed.Num() == 0)
	{
		return;
	}
	Experiments.RemoveAll([&Failed](const FPhysicaExperimentDefinition& Experiment) { return Failed.Contains(Experiment.Id); });
	Lessons.RemoveAll([&Failed](const FPhysicaLessonDefinition& Lesson)
	{
		if (Failed.Contains(Lesson.ExperimentId))
		{
			UE_LOG(LogPhysica, Error, TEXT("Content catalog: lesson %s withheld because experiment %s failed its reference tests."),
				*Lesson.Id, *Lesson.ExperimentId);
			return true;
		}
		return false;
	});
}

const FPhysicaWorldInfo* FPhysicaContentCatalog::FindWorld(FStringView WorldId) const
{
	return Worlds.FindByPredicate([WorldId](const FPhysicaWorldInfo& World) { return World.Id == WorldId; });
}

const FPhysicaExperimentDefinition* FPhysicaContentCatalog::FindExperiment(FStringView ExperimentId) const
{
	return Experiments.FindByPredicate([ExperimentId](const FPhysicaExperimentDefinition& Experiment) { return Experiment.Id == ExperimentId; });
}

const FPhysicaLessonDefinition* FPhysicaContentCatalog::FindLesson(FStringView LessonId) const
{
	return Lessons.FindByPredicate([LessonId](const FPhysicaLessonDefinition& Lesson) { return Lesson.Id == LessonId; });
}

TArray<const FPhysicaExperimentDefinition*> FPhysicaContentCatalog::GetExperimentsInWorld(FStringView WorldId) const
{
	TArray<const FPhysicaExperimentDefinition*> Result;
	for (const FPhysicaExperimentDefinition& Experiment : Experiments)
	{
		if (Experiment.WorldId == WorldId)
		{
			Result.Add(&Experiment);
		}
	}
	return Result;
}

TArray<const FPhysicaLessonDefinition*> FPhysicaContentCatalog::GetLessonsForExperiment(FStringView ExperimentId) const
{
	TArray<const FPhysicaLessonDefinition*> Result;
	for (const FPhysicaLessonDefinition& Lesson : Lessons)
	{
		if (Lesson.ExperimentId == ExperimentId)
		{
			Result.Add(&Lesson);
		}
	}
	return Result;
}
