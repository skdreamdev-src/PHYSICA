#pragma once

#include "CoreMinimal.h"
#include "PhysicaLessonTypes.h"

struct FPhysicaProgress;

struct FPhysicaAnswerResult
{
	bool bAccepted = false;
	bool bCorrect = false;
	FText Feedback;
	FText Explanation;
	int32 Attempts = 0;
};

/**
 * Steps a learner through one guided lesson (backlog P2-007). Presentation-independent:
 * the exhibit UI shows the current step and calls back into the runner.
 * Rules (docs/02): non-punitive (any answer may continue after feedback), no time
 * pressure, action steps continue only after the learner has actually run the experiment.
 */
class PHYSICAEDUCATION_API FPhysicaLessonRunner
{
public:
	explicit FPhysicaLessonRunner(FPhysicaLessonDefinition InLesson);

	const FPhysicaLessonDefinition& GetLesson() const { return Lesson; }
	int32 GetStepIndex() const { return StepIndex; }
	const FPhysicaLessonStep& GetCurrentStep() const { return Lesson.Steps[StepIndex]; }
	const FPhysicaNarrationLine* GetCurrentNarration() const;
	const FPhysicaQuestion* GetCurrentQuestion() const;
	bool IsComplete() const { return bComplete; }

	bool CanAdvance() const;
	/** Moves to the next step, or completes the lesson on the last step. */
	bool Advance();
	/** Returns to the previous step so it can be replayed. Completed actions and answers are kept. */
	bool GoBack();

	/** Call whenever the exhibit session runs. Satisfies the current action step when the mode matches and the run succeeded. */
	void NotifyModeRun(FName ModeId, bool bSucceeded);

	/** Answers the current prediction or challenge step. */
	FPhysicaAnswerResult SubmitAnswer(FName OptionId);

	/** The first option the learner chose for a question (their prediction). */
	FName GetFirstAnswer(FName QuestionId) const { return FirstAnswers.FindRef(QuestionId); }
	int32 GetAttempts(FName QuestionId) const { return Attempts.FindRef(QuestionId); }
	bool WasAnsweredCorrectly(FName QuestionId) const { return CorrectlyAnswered.Contains(QuestionId); }

	/** Records a completed lesson and its challenge results in the save data. Does nothing before completion. */
	void ApplyToProgress(FPhysicaProgress& Progress) const;

private:
	FPhysicaLessonDefinition Lesson;
	int32 StepIndex = 0;
	bool bComplete = false;
	TSet<FName> SatisfiedSteps;
	TMap<FName, int32> Attempts;
	TMap<FName, FName> FirstAnswers;
	TSet<FName> CorrectlyAnswered;
};
