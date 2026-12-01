#pragma once

#include "CoreMinimal.h"
#include "PhysicaExperimentTypes.h"
#include "PhysicaLessonTypes.h"

/**
 * Release gate for scientific content (Documentation/SCIENTIFIC_REVIEW_LOG.md, "Release gate").
 * Learners in a Shipping build see only experiments and lessons whose science review is approved.
 * Development builds show everything so reviewers can work with it.
 *
 * Loading always validates every file first, so broken data is reported in every build; the gate only filters.
 * Whatever assembles the game's content (the content subsystem, not written yet) must call ApplyReleaseGate
 * when ShouldEnforceReleaseGate() is true.
 */
namespace Physica::Lessons
{
	/** True in Shipping builds. */
	constexpr bool ShouldEnforceReleaseGate()
	{
		return UE_BUILD_SHIPPING != 0;
	}

	/** Only approved content may ship; draft and pending_review may not. */
	constexpr bool IsReleasable(EPhysicaReviewStatus Status)
	{
		return Status == EPhysicaReviewStatus::Approved;
	}

	struct FReleaseGateResult
	{
		TArray<FString> RemovedExperimentIds;
		TArray<FString> RemovedLessonIds;
	};

	/**
	 * Removes every experiment and lesson that is not approved, and every lesson whose experiment was removed,
	 * so an approved lesson can never point at withheld science. Logs one line per removed item.
	 */
	PHYSICAEDUCATION_API FReleaseGateResult ApplyReleaseGate(TArray<FPhysicaExperimentDefinition>& Experiments, TArray<FPhysicaLessonDefinition>& Lessons);
}
