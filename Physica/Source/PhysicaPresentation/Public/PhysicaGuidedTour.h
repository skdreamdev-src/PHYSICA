#pragma once

#include "CoreMinimal.h"

class FPhysicaLessonRunner;
struct FPhysicaAnswerResult;
struct FPhysicaExperimentDefinition;
struct FPhysicaGlossary;

/**
 * The guided tour: the exhibit's lesson (LES-REL-001) shown step by step in the game, in the
 * lesson's own plain words, for visitors who know no physics (backlog P2-007; owner request
 * 2026-12-01). This is the view model: everything the tour panel shows, built from the lesson
 * runner. It adds only interface wording (headings, "what to do now"); every explanation is the
 * lesson's or the glossary's, so the science review of LES-REL-001 covers it.
 */
namespace Physica::Presentation
{
	enum class ETourStage : uint8
	{
		/** Before starting: the lesson's question and a choice between the tour and exploring alone. */
		Welcome,
		Step,
		Finished,
	};

	/** A "word to know": symbol, name and unit, from the glossary. */
	struct FTourTerm
	{
		FText Symbol;
		FText Name;
		FText Unit;
	};

	struct FTourOption
	{
		FName Id;
		FText Text;
		bool bChosen = false;
	};

	struct FTourView
	{
		ETourStage Stage = ETourStage::Welcome;
		FText Title;
		/** e.g. "Try it", "Predict"; a short heading from the step's kind. */
		FText Heading;
		/** e.g. "Step 3 of 10". */
		FText StepLabel;
		/** The narration, question or recap text. */
		FText Body;
		TArray<FTourTerm> Terms;
		/** Action steps: what to do now, naming the control and the values. */
		FText ToDo;
		bool bActionDone = false;
		/** Action steps that list their values: the tour can do the step for the visitor. */
		bool bCanDoForMe = false;
		TArray<FTourOption> Options;
		/** After an answer: its feedback, and the explanation once it is right. */
		FText Feedback;
		bool bAnsweredCorrectly = false;
		/** Finished: the lesson's limitation note. */
		FText Note;
		bool bCanBack = false;
		bool bCanNext = false;
		FText NextLabel;
	};

	struct FTourContext
	{
		/** Null, or not started yet: the Welcome stage. */
		const FPhysicaLessonRunner* Runner = nullptr;
		bool bStarted = false;
		const FPhysicaGlossary* Glossary = nullptr;
		/** For mode titles and units in "what to do now"; optional. */
		const FPhysicaExperimentDefinition* Experiment = nullptr;
		FName CurrentModeId;
		/** The answer chosen last on the current question, and its result. */
		FName LastAnswerOption;
		const FPhysicaAnswerResult* LastAnswer = nullptr;
	};

	PHYSICAPRESENTATION_API FTourView MakeTourView(const FTourContext& Context);
}
