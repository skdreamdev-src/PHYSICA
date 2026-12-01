#include "PhysicaReleaseGate.h"
#include "PhysicaLog.h"

namespace Physica::Lessons
{
	FReleaseGateResult ApplyReleaseGate(TArray<FPhysicaExperimentDefinition>& Experiments, TArray<FPhysicaLessonDefinition>& Lessons)
	{
		FReleaseGateResult Result;

		TSet<FString> KeptExperiments;
		Experiments.RemoveAll([&Result, &KeptExperiments](const FPhysicaExperimentDefinition& Experiment)
		{
			if (IsReleasable(Experiment.ReviewStatus))
			{
				KeptExperiments.Add(Experiment.Id);
				return false;
			}
			Result.RemovedExperimentIds.Add(Experiment.Id);
			return true;
		});

		Lessons.RemoveAll([&Result, &KeptExperiments](const FPhysicaLessonDefinition& Lesson)
		{
			if (IsReleasable(Lesson.ReviewStatus) && KeptExperiments.Contains(Lesson.ExperimentId))
			{
				return false;
			}
			Result.RemovedLessonIds.Add(Lesson.Id);
			return true;
		});

		for (const FString& Id : Result.RemovedExperimentIds)
		{
			UE_LOG(LogPhysica, Log, TEXT("Release gate: experiment %s withheld (science review not approved)."), *Id);
		}
		for (const FString& Id : Result.RemovedLessonIds)
		{
			UE_LOG(LogPhysica, Log, TEXT("Release gate: lesson %s withheld (lesson or its experiment not approved)."), *Id);
		}
		return Result;
	}
}
