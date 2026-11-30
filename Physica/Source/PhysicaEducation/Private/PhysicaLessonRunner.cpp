#include "PhysicaLessonRunner.h"
#include "Save/PhysicaSaveTypes.h"

FPhysicaLessonRunner::FPhysicaLessonRunner(FPhysicaLessonDefinition InLesson)
	: Lesson(MoveTemp(InLesson))
{
	check(Lesson.Steps.Num() > 0); // guaranteed by ParseLesson
}

const FPhysicaNarrationLine* FPhysicaLessonRunner::GetCurrentNarration() const
{
	return Lesson.FindNarration(GetCurrentStep().NarrationId);
}

const FPhysicaQuestion* FPhysicaLessonRunner::GetCurrentQuestion() const
{
	return Lesson.FindQuestion(GetCurrentStep().QuestionId);
}

bool FPhysicaLessonRunner::CanAdvance() const
{
	if (bComplete)
	{
		return false;
	}
	const FPhysicaLessonStep& Step = GetCurrentStep();
	switch (Step.Kind)
	{
	case EPhysicaLessonStepKind::Action:
		return SatisfiedSteps.Contains(Step.Id);
	case EPhysicaLessonStepKind::Prediction:
	case EPhysicaLessonStepKind::Challenge:
		// Any answer continues: feedback explains, it does not block (docs/02).
		return Attempts.FindRef(Step.QuestionId) > 0;
	default:
		return true;
	}
}

bool FPhysicaLessonRunner::Advance()
{
	if (!CanAdvance())
	{
		return false;
	}
	if (StepIndex == Lesson.Steps.Num() - 1)
	{
		bComplete = true;
	}
	else
	{
		++StepIndex;
	}
	return true;
}

bool FPhysicaLessonRunner::GoBack()
{
	if (StepIndex == 0)
	{
		return false;
	}
	--StepIndex;
	bComplete = false;
	return true;
}

void FPhysicaLessonRunner::NotifyModeRun(FName ModeId, bool bSucceeded)
{
	const FPhysicaLessonStep& Step = GetCurrentStep();
	if (!bComplete && bSucceeded && Step.Kind == EPhysicaLessonStepKind::Action && Step.ActionModeId == ModeId)
	{
		SatisfiedSteps.Add(Step.Id);
	}
}

FPhysicaAnswerResult FPhysicaLessonRunner::SubmitAnswer(FName OptionId)
{
	FPhysicaAnswerResult Result;
	const FPhysicaLessonStep& Step = GetCurrentStep();
	const FPhysicaQuestion* Question = GetCurrentQuestion();
	const FPhysicaQuestionOption* Option = Question ? Question->FindOption(OptionId) : nullptr;
	if (bComplete || !Option || (Step.Kind != EPhysicaLessonStepKind::Prediction && Step.Kind != EPhysicaLessonStepKind::Challenge))
	{
		return Result;
	}

	int32& Count = Attempts.FindOrAdd(Question->Id);
	++Count;
	if (!FirstAnswers.Contains(Question->Id))
	{
		FirstAnswers.Add(Question->Id, OptionId);
	}
	Result.bAccepted = true;
	Result.bCorrect = OptionId == Question->CorrectOptionId;
	if (Result.bCorrect)
	{
		CorrectlyAnswered.Add(Question->Id);
	}
	Result.Feedback = FText::FromString(Option->Feedback);
	Result.Explanation = FText::FromString(Question->Explanation);
	Result.Attempts = Count;
	return Result;
}

void FPhysicaLessonRunner::ApplyToProgress(FPhysicaProgress& Progress) const
{
	if (!bComplete)
	{
		return;
	}
	Progress.CompletedLessonIds.AddUnique(Lesson.Id);
	for (const FPhysicaLessonStep& Step : Lesson.Steps)
	{
		if (Step.Kind != EPhysicaLessonStepKind::Challenge)
		{
			continue;
		}
		const FString ChallengeId = FString::Printf(TEXT("%s:%s"), *Lesson.Id, *Step.QuestionId.ToString());
		FPhysicaChallengeRecord* Record = Progress.Challenges.FindByPredicate([&ChallengeId](const FPhysicaChallengeRecord& R) { return R.ChallengeId == ChallengeId; });
		if (!Record)
		{
			Record = &Progress.Challenges.AddDefaulted_GetRef();
			Record->ChallengeId = ChallengeId;
		}
		Record->Attempts += Attempts.FindRef(Step.QuestionId);
		Record->bCompleted |= CorrectlyAnswered.Contains(Step.QuestionId);
	}
}
