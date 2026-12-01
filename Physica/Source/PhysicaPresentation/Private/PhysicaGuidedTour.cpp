#include "PhysicaGuidedTour.h"
#include "PhysicaExperimentTypes.h"
#include "PhysicaLessonRunner.h"
#include "PhysicaLessonTypes.h"
#include "PhysicaUnits.h"

#define LOCTEXT_NAMESPACE "PhysicaGuidedTour"

namespace Physica::Presentation
{
	namespace
	{
		FText HeadingFor(EPhysicaLessonStepKind Kind, bool bFirst)
		{
			switch (Kind)
			{
			case EPhysicaLessonStepKind::Narration: return bFirst ? LOCTEXT("Welcome", "Welcome") : LOCTEXT("Listen", "Listen");
			case EPhysicaLessonStepKind::Explain: return LOCTEXT("Understand", "Understand");
			case EPhysicaLessonStepKind::Action: return LOCTEXT("TryIt", "Try it");
			case EPhysicaLessonStepKind::Prediction: return LOCTEXT("Predict", "What do you think?");
			case EPhysicaLessonStepKind::Challenge: return LOCTEXT("Check", "Check yourself");
			case EPhysicaLessonStepKind::Recap: return LOCTEXT("Recap", "To sum up");
			default: return FText::GetEmpty();
			}
		}

		/** "Rest mass to 2 g" for each value the step asks for, in the input's usual unit. */
		FText DescribeInputs(const FPhysicaLessonStep& Step, const FPhysicaExperimentMode* Mode)
		{
			TArray<FText> Parts;
			for (const TPair<FName, double>& Input : Step.ActionInputs)
			{
				const FPhysicaExperimentInput* Spec = Mode ? Mode->Inputs.FindByPredicate([&Input](const FPhysicaExperimentInput& In) { return In.Id == Input.Key; }) : nullptr;
				if (!Spec)
				{
					continue;
				}
				FNumberFormattingOptions Options;
				Options.MaximumFractionalDigits = 6;
				const TOptional<double> Converted = Physica::Units::Convert(Input.Value, Spec->Unit, Spec->DefaultDisplayUnit);
				if (!Converted.IsSet())
				{
					continue;
				}
				const double Shown = Converted.GetValue();
				Parts.Add(FText::Format(LOCTEXT("InputTo", "{0} to {1} {2}"), FText::FromString(Spec->Label),
					FText::AsNumber(Shown, &Options), FText::FromString(Physica::Units::GetSymbol(Spec->DefaultDisplayUnit))));
			}
			return FText::Join(LOCTEXT("And", " and "), Parts);
		}
	}

	FTourView MakeTourView(const FTourContext& Context)
	{
		FTourView View;
		const FPhysicaLessonRunner* Runner = Context.Runner;
		if (!Runner)
		{
			return View;
		}
		const FPhysicaLessonDefinition& Lesson = Runner->GetLesson();
		View.Title = FText::FromString(Lesson.Title);

		if (!Context.bStarted)
		{
			View.Stage = ETourStage::Welcome;
			View.Heading = LOCTEXT("NewHere", "New here?");
			View.Body = FText::FromString(Lesson.Hook);
			View.NextLabel = LOCTEXT("Start", "Start the guided tour");
			View.bCanNext = true;
			return View;
		}
		if (Runner->IsComplete())
		{
			View.Stage = ETourStage::Finished;
			View.Heading = LOCTEXT("WellDone", "Well done!");
			View.Body = FText::FromString(Lesson.Recap);
			View.Note = FText::FromString(Lesson.LimitationNote);
			View.NextLabel = LOCTEXT("Again", "Start again");
			View.bCanNext = true;
			return View;
		}

		View.Stage = ETourStage::Step;
		const FPhysicaLessonStep& Step = Runner->GetCurrentStep();
		const int32 Index = Runner->GetStepIndex();
		View.StepLabel = FText::Format(LOCTEXT("StepOf", "Step {0} of {1}"), FText::AsNumber(Index + 1), FText::AsNumber(Lesson.Steps.Num()));
		View.Heading = HeadingFor(Step.Kind, Index == 0);
		if (const FPhysicaNarrationLine* Line = Runner->GetCurrentNarration())
		{
			View.Body = FText::FromString(Line->Text);
		}
		if (Step.Kind == EPhysicaLessonStepKind::Recap && View.Body.IsEmpty())
		{
			View.Body = FText::FromString(Lesson.Recap);
		}

		if (Context.Glossary)
		{
			for (const FString& TermId : Step.TermIds)
			{
				if (const FPhysicaGlossaryTerm* Term = Context.Glossary->Find(TermId))
				{
					View.Terms.Add({ FText::FromString(Term->Symbol), FText::FromString(Term->Term),
						Term->UnitSymbol.IsEmpty() ? FText::GetEmpty() : FText::Format(LOCTEXT("Unit", "in {0}"), FText::FromString(Term->UnitSymbol)) });
				}
			}
		}

		if (Step.Kind == EPhysicaLessonStepKind::Action)
		{
			const FPhysicaExperimentMode* Mode = Context.Experiment ? Context.Experiment->FindMode(Step.ActionModeId) : nullptr;
			const FText ModeTitle = Mode && !Mode->Title.IsEmpty() ? FText::FromString(Mode->Title) : FText::FromName(Step.ActionModeId);
			const FText Values = DescribeInputs(Step, Mode);
			View.bActionDone = Runner->CanAdvance();
			View.bCanDoForMe = Step.ActionInputs.Num() > 0;
			if (View.bActionDone)
			{
				View.ToDo = LOCTEXT("Done", "Done. Press Next to continue.");
			}
			else if (Context.CurrentModeId != Step.ActionModeId)
			{
				View.ToDo = Values.IsEmpty()
					? FText::Format(LOCTEXT("SwitchRun", "Switch to {0} with the Mode dial or the panel, then press Run."), ModeTitle)
					: FText::Format(LOCTEXT("SwitchSetRun", "Switch to {0} with the Mode dial or the panel, set {1}, then press Run."), ModeTitle, Values);
			}
			else
			{
				View.ToDo = Values.IsEmpty()
					? LOCTEXT("Run", "Press Run, on the console or on the panel.")
					: FText::Format(LOCTEXT("SetRun", "Set {0} (Mass dial or the panel), then press Run."), Values);
			}
		}

		if (const FPhysicaQuestion* Question = Runner->GetCurrentQuestion())
		{
			View.Body = FText::FromString(Question->Prompt);
			for (const FPhysicaQuestionOption& Option : Question->Options)
			{
				View.Options.Add({ Option.Id, FText::FromString(Option.Text), Option.Id == Context.LastAnswerOption });
			}
			if (Context.LastAnswer && Context.LastAnswer->bAccepted)
			{
				View.bAnsweredCorrectly = Context.LastAnswer->bCorrect;
				View.Feedback = Context.LastAnswer->bCorrect && !Context.LastAnswer->Explanation.IsEmpty()
					? FText::Format(LOCTEXT("FeedbackExplained", "{0} {1}"), Context.LastAnswer->Feedback, Context.LastAnswer->Explanation)
					: Context.LastAnswer->Feedback;
			}
		}

		View.bCanBack = Index > 0;
		View.bCanNext = Runner->CanAdvance();
		View.NextLabel = Index + 1 >= Lesson.Steps.Num() ? LOCTEXT("Finish", "Finish") : LOCTEXT("Next", "Next");
		return View;
	}
}

#undef LOCTEXT_NAMESPACE
