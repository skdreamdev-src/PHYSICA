#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "PhysicaGuidedTour.h"
#include "PhysicaLessonRunner.h"
#include "PhysicaLessonTypes.h"
#include "PhysicaUITokens.h"

class APhysicaMassEnergyExhibit;
class SVerticalBox;

/**
 * The guided tour panel: the exhibit's lesson step by step, in plain words, beside the exhibit
 * (owner request 2026-12-01: everybody can understand it). It draws Physica::Presentation::
 * MakeTourView and drives FPhysicaLessonRunner:
 *  - a welcome with the lesson's question and a choice: the tour, or exploring alone;
 *  - each step's text, "words to know" tiles, what to do now, and answer buttons with feedback;
 *  - "Do it for me" on action steps sets the step's values and presses Run, so nobody is stuck;
 *  - runs made with the console's dials or the panel count too (it listens to the exhibit).
 * Non-punitive and untimed (docs/02): any answer may continue after its feedback.
 */
class PHYSICAPRESENTATION_API SPhysicaTourPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPhysicaTourPanel)
		: _Lesson(nullptr)
		, _Glossary(nullptr)
		, _TextScale(1.f)
	{}
		SLATE_ARGUMENT(TWeakObjectPtr<APhysicaMassEnergyExhibit>, Exhibit)
		/** Copied; required. */
		SLATE_ARGUMENT(const FPhysicaLessonDefinition*, Lesson)
		/** Copied; optional ("words to know" need it). */
		SLATE_ARGUMENT(const FPhysicaGlossary*, Glossary)
		SLATE_ARGUMENT(float, TextScale)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SPhysicaTourPanel() override;

	// What the buttons do; public for the video guide recorder and the tests.
	void StartTour();
	void ExploreAlone();
	/** Next step; on the welcome it starts the tour, when finished it starts again. */
	void Next();
	void Back();
	void Answer(FName OptionId);
	/** Action steps: sets the step's values on the exhibit and runs it. */
	bool DoForMe();
	void SetCollapsed(bool bInCollapsed);
	bool IsCollapsed() const { return bCollapsed; }
	const Physica::Presentation::FTourView& GetView() const { return View; }

private:
	void Refresh();
	void OnExhibitChanged();
	int32 CurrentRunCount() const;
	TSharedRef<SWidget> MakeText(const FText& Text, EPhysicaTextStyle Style, EPhysicaColorRole Role, bool bBold = false) const;
	TSharedRef<SWidget> MakeButton(const FText& Label, bool bPrimary, bool bEnabled, TFunction<void()> OnClick) const;
	FSlateColor Color(EPhysicaColorRole Role) const;
	float Spacing(int32 Step) const;

	TWeakObjectPtr<APhysicaMassEnergyExhibit> Exhibit;
	FPhysicaLessonDefinition Lesson;
	FPhysicaGlossary Glossary;
	TUniquePtr<FPhysicaLessonRunner> Runner;
	float TextScale = 1.f;
	bool bStarted = false;
	bool bCollapsed = false;
	FName LastOption;
	TOptional<FPhysicaAnswerResult> LastAnswer;
	int32 SeenRunCount = 0;
	FDelegateHandle StateChangedHandle;
	TSharedPtr<SVerticalBox> Root;
	FButtonStyle NormalButtonStyle;
	FButtonStyle PrimaryButtonStyle;
	Physica::Presentation::FTourView View;
};
