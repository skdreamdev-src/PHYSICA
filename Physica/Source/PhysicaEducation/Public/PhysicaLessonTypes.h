#pragma once

#include "CoreMinimal.h"
#include "PhysicaExperimentTypes.h"

/** Lesson structure follows docs/01 section 6 and docs/02 "Exhibit interaction pattern". */
enum class EPhysicaLessonStepKind : uint8
{
	Narration,
	Explain,
	Action,
	Prediction,
	Challenge,
	Recap,
};

PHYSICAEDUCATION_API const TCHAR* LexToString(EPhysicaLessonStepKind Kind);

/**
 * One line of narration. Its text is also the caption and transcript text until timed
 * captions exist. A line is final only with recorded audio, timed captions and no
 * placeholder flag; synthesized or scratch audio is never final (CLAUDE.md 1.4).
 */
struct FPhysicaNarrationLine
{
	FName Id;
	FString Text;
	/** Soft object path of the recorded clip; empty until recorded. */
	FString AudioAsset;
	/** WebVTT file for this clip, relative to Content; empty until timed. */
	FString CaptionFile;
	bool bPlaceholderAudio = false;

	bool IsFinal() const { return !AudioAsset.IsEmpty() && !CaptionFile.IsEmpty() && !bPlaceholderAudio; }
};

struct FPhysicaQuestionOption
{
	FName Id;
	FString Text;
	/** Specific, non-punitive feedback for choosing this option (docs/02 "Feedback"). */
	FString Feedback;
};

struct FPhysicaQuestion
{
	FName Id;
	FString Prompt;
	TArray<FPhysicaQuestionOption> Options;
	FName CorrectOptionId;
	/** Shown after any answer. */
	FString Explanation;

	PHYSICAEDUCATION_API const FPhysicaQuestionOption* FindOption(FName OptionId) const;
};

struct FPhysicaLessonStep
{
	FName Id;
	EPhysicaLessonStepKind Kind = EPhysicaLessonStepKind::Narration;
	FName NarrationId;
	/** Action steps: the learner must run this mode successfully to continue. */
	FName ActionModeId;
	/**
	 * Action steps, optional: the values (SI units, keyed by input ID) the step asks for, in data
	 * order. The guided tour's "Do it for me" sets them and runs, for visitors who cannot or do
	 * not want to use the controls.
	 */
	TArray<TPair<FName, double>> ActionInputs;
	/** Prediction and challenge steps. */
	FName QuestionId;
	/** Optional: glossary terms the step introduces, shown as "words to know" tiles by the guided tour. */
	TArray<FString> TermIds;
};

/** Discover / Explore / Investigate explanation levels (docs/01 section 7). */
struct FPhysicaLessonExplanations
{
	FString Discover;
	FString Explore;
	FString Investigate;
};

/** One guided lesson, loaded from Content/PhysicaData/Lessons/<ID>.json (schema physica.lesson v1). */
struct FPhysicaLessonDefinition
{
	FString Id;
	FString Version;
	FString ExperimentId;
	FString Title;
	EPhysicaReviewStatus ReviewStatus = EPhysicaReviewStatus::Draft;
	FString Audience;
	FString Hook;
	TArray<FString> Objectives;
	TArray<FString> GlossaryTermIds;
	TArray<FPhysicaLessonStep> Steps;
	TArray<FPhysicaNarrationLine> Narration;
	TArray<FPhysicaQuestion> Questions;
	FPhysicaLessonExplanations Explanations;
	FString LimitationNote;
	FString Recap;
	TArray<FString> References;
	FString SourceFile;

	PHYSICAEDUCATION_API const FPhysicaNarrationLine* FindNarration(FName LineId) const;
	PHYSICAEDUCATION_API const FPhysicaQuestion* FindQuestion(FName QuestionId) const;
};

struct FPhysicaGlossaryTerm
{
	FString Id;
	FString Term;
	FString Definition;
	FString Symbol;
	FString UnitSymbol;
	TArray<FString> Related;
};

struct FPhysicaGlossary
{
	TArray<FPhysicaGlossaryTerm> Terms;

	PHYSICAEDUCATION_API const FPhysicaGlossaryTerm* Find(FStringView TermId) const;
};
