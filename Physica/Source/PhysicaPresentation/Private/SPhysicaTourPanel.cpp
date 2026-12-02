#include "SPhysicaTourPanel.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaSlateStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PhysicaTourPanel"

using namespace Physica::Presentation;

void SPhysicaTourPanel::Construct(const FArguments& InArgs)
{
	Exhibit = InArgs._Exhibit;
	if (InArgs._Lesson)
	{
		Lesson = *InArgs._Lesson;
	}
	if (InArgs._Glossary)
	{
		Glossary = *InArgs._Glossary;
	}
	TextScale = FMath::Clamp(InArgs._TextScale, Physica::Tokens::MinTextScale, Physica::Tokens::MaxTextScale);
	Runner = MakeUnique<FPhysicaLessonRunner>(Lesson);
	const FLinearColor Focus = Color(EPhysicaColorRole::Focus).GetSpecifiedColor();
	NormalButtonStyle = Physica::SlateStyle::MakeButtonStyle(Color(EPhysicaColorRole::SurfaceRaised).GetSpecifiedColor(), Color(EPhysicaColorRole::TextSecondary).GetSpecifiedColor(), Focus);
	PrimaryButtonStyle = Physica::SlateStyle::MakeButtonStyle(Focus, Focus, Color(EPhysicaColorRole::TextPrimary).GetSpecifiedColor());

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(&Physica::SlateStyle::WhiteBrush())
		.BorderBackgroundColor(Color(EPhysicaColorRole::Surface))
		.Padding(Spacing(4))
		[
			SAssignNew(Root, SVerticalBox)
		]
	];

	if (APhysicaMassEnergyExhibit* Target = Exhibit.Get())
	{
		const TWeakPtr<SPhysicaTourPanel> WeakSelf = StaticCastSharedRef<SPhysicaTourPanel>(AsShared());
		StateChangedHandle = Target->OnStateChanged().AddLambda([WeakSelf]()
		{
			if (const TSharedPtr<SPhysicaTourPanel> Self = WeakSelf.Pin())
			{
				Self->OnExhibitChanged();
			}
		});
	}
	SeenRunCount = CurrentRunCount();
	Refresh();
}

SPhysicaTourPanel::~SPhysicaTourPanel()
{
	if (APhysicaMassEnergyExhibit* Target = Exhibit.Get())
	{
		Target->OnStateChanged().Remove(StateChangedHandle);
	}
}

int32 SPhysicaTourPanel::CurrentRunCount() const
{
	const APhysicaMassEnergyExhibit* Target = Exhibit.Get();
	return Target && Target->GetSession() ? Target->GetSession()->GetRunCount() : 0;
}

void SPhysicaTourPanel::OnExhibitChanged()
{
	// A run made anywhere (dials, buttons, panel, "Do it for me") counts for an action step.
	const APhysicaMassEnergyExhibit* Target = Exhibit.Get();
	const int32 Runs = CurrentRunCount();
	if (Target && Target->GetSession() && Runs > SeenRunCount && bStarted && !Runner->IsComplete())
	{
		Runner->NotifyModeRun(Target->GetSession()->GetMode().Id, Target->GetSession()->GetState() == EPhysicaSessionState::Succeeded);
	}
	SeenRunCount = Runs;
	Refresh();
}

void SPhysicaTourPanel::StartTour()
{
	if (Lesson.Steps.Num() == 0)
	{
		return;
	}
	Runner = MakeUnique<FPhysicaLessonRunner>(Lesson);
	bStarted = true;
	bCollapsed = false;
	LastAnswer.Reset();
	LastOption = NAME_None;
	SeenRunCount = CurrentRunCount();
	Refresh();
}

void SPhysicaTourPanel::ExploreAlone()
{
	SetCollapsed(true);
}

void SPhysicaTourPanel::Next()
{
	if (!bStarted || Runner->IsComplete())
	{
		StartTour();
		return;
	}
	if (Runner->Advance())
	{
		LastAnswer.Reset();
		LastOption = NAME_None;
	}
	Refresh();
}

void SPhysicaTourPanel::Back()
{
	if (bStarted && Runner->GoBack())
	{
		LastAnswer.Reset();
		LastOption = NAME_None;
	}
	Refresh();
}

void SPhysicaTourPanel::Answer(FName OptionId)
{
	if (!bStarted)
	{
		return;
	}
	LastAnswer = Runner->SubmitAnswer(OptionId);
	LastOption = OptionId;
	Refresh();
}

bool SPhysicaTourPanel::DoForMe()
{
	APhysicaMassEnergyExhibit* Target = Exhibit.Get();
	if (!Target || !bStarted || Runner->IsComplete())
	{
		return false;
	}
	const FPhysicaLessonStep& Step = Runner->GetCurrentStep();
	return Step.Kind == EPhysicaLessonStepKind::Action && Target->DoLessonAction(Step.ActionModeId, Step.ActionInputs);
}

void SPhysicaTourPanel::SetCollapsed(bool bInCollapsed)
{
	bCollapsed = bInCollapsed;
	Refresh();
}

FSlateColor SPhysicaTourPanel::Color(EPhysicaColorRole Role) const
{
	return FSlateColor(FLinearColor(Physica::Tokens::GetColor(Role, false)));
}

float SPhysicaTourPanel::Spacing(int32 Step) const
{
	return Physica::Tokens::GetSpacingPx(Step) * TextScale;
}

TSharedRef<SWidget> SPhysicaTourPanel::MakeText(const FText& Text, EPhysicaTextStyle Style, EPhysicaColorRole Role, bool bBold) const
{
	return SNew(STextBlock)
		.Text(Text)
		.Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Physica::SlateStyle::PointsFromPixels(Physica::Tokens::GetFontSizePx(Style, TextScale))))
		.ColorAndOpacity(Color(Role))
		.AutoWrapText(true);
}

TSharedRef<SWidget> SPhysicaTourPanel::MakeButton(const FText& Label, bool bPrimary, bool bEnabled, TFunction<void()> OnClick) const
{
	return SNew(SButton)
		.ButtonStyle(bPrimary ? &PrimaryButtonStyle : &NormalButtonStyle)
		.IsEnabled(bEnabled)
		.ContentPadding(FMargin(Spacing(3), Spacing(1)))
		.OnClicked_Lambda([OnClick = MoveTemp(OnClick)]()
		{
			OnClick();
			return FReply::Handled();
		})
		[
			MakeText(Label, EPhysicaTextStyle::Body, bPrimary ? EPhysicaColorRole::Background : EPhysicaColorRole::TextPrimary, true)
		];
}

void SPhysicaTourPanel::Refresh()
{
	FTourContext Context;
	Context.Runner = Runner.Get();
	Context.bStarted = bStarted;
	Context.Glossary = &Glossary;
	if (const APhysicaMassEnergyExhibit* Target = Exhibit.Get(); Target && Target->GetSession())
	{
		Context.Experiment = &Target->GetSession()->GetDefinition();
		Context.CurrentModeId = Target->GetSession()->GetMode().Id;
	}
	Context.LastAnswerOption = LastOption;
	Context.LastAnswer = LastAnswer.IsSet() ? &LastAnswer.GetValue() : nullptr;
	View = MakeTourView(Context);

	Root->ClearChildren();
	const TWeakPtr<SPhysicaTourPanel> WeakSelf = StaticCastSharedRef<SPhysicaTourPanel>(AsShared());
	auto Do = [WeakSelf](void (SPhysicaTourPanel::*Action)())
	{
		return [WeakSelf, Action]() { if (const TSharedPtr<SPhysicaTourPanel> Self = WeakSelf.Pin()) { (Self.Get()->*Action)(); } };
	};

	if (bCollapsed)
	{
		const bool bResume = bStarted && !Runner->IsComplete();
		Root->AddSlot().AutoHeight()
		[
			MakeButton(bResume ? LOCTEXT("Resume", "Open the guided tour") : LOCTEXT("OpenTour", "Start the guided tour"), true, true,
				[WeakSelf, bResume]() { if (const TSharedPtr<SPhysicaTourPanel> Self = WeakSelf.Pin()) { bResume ? Self->SetCollapsed(false) : Self->StartTour(); } })
		];
		return;
	}

	if (!View.StepLabel.IsEmpty())
	{
		Root->AddSlot().AutoHeight()[ MakeText(View.StepLabel, EPhysicaTextStyle::Body, EPhysicaColorRole::Focus, true) ];
	}
	Root->AddSlot().AutoHeight().Padding(0, Spacing(0), 0, 0)[ MakeText(View.Heading, EPhysicaTextStyle::Title, EPhysicaColorRole::TextPrimary, true) ];
	Root->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)[ MakeText(View.Body, EPhysicaTextStyle::Subtitle, EPhysicaColorRole::TextPrimary) ];

	if (View.Terms.Num() > 0)
	{
		// Words to know: each symbol as a tile, big enough to read at a glance.
		TSharedRef<SWrapBox> Tiles = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(Spacing(1), Spacing(1)));
		for (const FTourTerm& Term : View.Terms)
		{
			Tiles->AddSlot()
			[
				SNew(SBox).WidthOverride(150.f * TextScale)
				[
					SNew(SBorder)
					.BorderImage(&Physica::SlateStyle::WhiteBrush())
					.BorderBackgroundColor(Color(EPhysicaColorRole::SurfaceRaised))
					.Padding(Spacing(2))
					[
						// A term without a symbol shows its name large instead, at a size that fits the tile.
						Term.Symbol.IsEmpty()
						? StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ MakeText(Term.Name, EPhysicaTextStyle::Subtitle, EPhysicaColorRole::Focus, true) ]
							+ SVerticalBox::Slot().AutoHeight()[ MakeText(Term.Unit, EPhysicaTextStyle::Body, EPhysicaColorRole::TextSecondary) ])
						: StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ MakeText(Term.Symbol, EPhysicaTextStyle::Display, EPhysicaColorRole::Focus, true) ]
							+ SVerticalBox::Slot().AutoHeight()[ MakeText(Term.Name, EPhysicaTextStyle::Body, EPhysicaColorRole::TextPrimary, true) ]
							+ SVerticalBox::Slot().AutoHeight()[ MakeText(Term.Unit, EPhysicaTextStyle::Body, EPhysicaColorRole::TextSecondary) ])
					]
				]
			];
		}
		Root->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)[ Tiles ];
	}

	if (!View.ToDo.IsEmpty())
	{
		TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ MakeText(View.bActionDone ? LOCTEXT("DoneLabel", "Done") : LOCTEXT("ToDoLabel", "Now you"), EPhysicaTextStyle::Body,
				View.bActionDone ? EPhysicaColorRole::Success : EPhysicaColorRole::Focus, true) ]
			+ SVerticalBox::Slot().AutoHeight()[ MakeText(View.ToDo, EPhysicaTextStyle::Body, EPhysicaColorRole::TextPrimary) ];
		if (View.bCanDoForMe && !View.bActionDone)
		{
			Box->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, Spacing(1), 0, 0)
			[
				MakeButton(LOCTEXT("DoForMe", "Do it for me"), false, true, [WeakSelf]() { if (const TSharedPtr<SPhysicaTourPanel> Self = WeakSelf.Pin()) { Self->DoForMe(); } })
			];
		}
		Root->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)
		[
			SNew(SBorder).BorderImage(&Physica::SlateStyle::WhiteBrush()).BorderBackgroundColor(Color(EPhysicaColorRole::SurfaceRaised)).Padding(Spacing(2))[ Box ]
		];
	}

	if (View.Options.Num() > 0)
	{
		TSharedRef<SVerticalBox> Options = SNew(SVerticalBox);
		for (const FTourOption& Option : View.Options)
		{
			const FName Id = Option.Id;
			// The chosen answer: a bullet and bold text as well as the colour (never colour alone).
			const FText Label = Option.bChosen ? FText::Format(LOCTEXT("Chosen", "\u2022 {0}"), Option.Text) : Option.Text;
			Options->AddSlot().AutoHeight().HAlign(HAlign_Fill).Padding(0, 0, 0, Spacing(1))
			[
				MakeButton(Label, Option.bChosen, true, [WeakSelf, Id]() { if (const TSharedPtr<SPhysicaTourPanel> Self = WeakSelf.Pin()) { Self->Answer(Id); } })
			];
		}
		Root->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)[ Options ];
	}
	if (!View.Feedback.IsEmpty())
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(1), 0, 0)
		[
			MakeText(View.Feedback, EPhysicaTextStyle::Body, View.bAnsweredCorrectly ? EPhysicaColorRole::Success : EPhysicaColorRole::TextPrimary, View.bAnsweredCorrectly)
		];
	}
	if (!View.Note.IsEmpty())
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)[ MakeText(View.Note, EPhysicaTextStyle::Body, EPhysicaColorRole::TextSecondary) ];
	}

	TSharedRef<SHorizontalBox> Nav = SNew(SHorizontalBox);
	if (View.Stage == ETourStage::Welcome)
	{
		Nav->AddSlot().AutoWidth()[ MakeButton(View.NextLabel, true, true, Do(&SPhysicaTourPanel::StartTour)) ];
		Nav->AddSlot().AutoWidth().Padding(Spacing(1), 0, 0, 0)[ MakeButton(LOCTEXT("Explore", "Explore on my own"), false, true, Do(&SPhysicaTourPanel::ExploreAlone)) ];
	}
	else if (View.Stage == ETourStage::Finished)
	{
		Nav->AddSlot().AutoWidth()[ MakeButton(View.NextLabel, false, true, Do(&SPhysicaTourPanel::StartTour)) ];
		Nav->AddSlot().AutoWidth().Padding(Spacing(1), 0, 0, 0)[ MakeButton(LOCTEXT("Close", "Close"), true, true, Do(&SPhysicaTourPanel::ExploreAlone)) ];
	}
	else
	{
		Nav->AddSlot().AutoWidth()[ MakeButton(LOCTEXT("Back", "Back"), false, View.bCanBack, Do(&SPhysicaTourPanel::Back)) ];
		Nav->AddSlot().AutoWidth().Padding(Spacing(1), 0, 0, 0)[ MakeButton(View.NextLabel, true, View.bCanNext, Do(&SPhysicaTourPanel::Next)) ];
		Nav->AddSlot().FillWidth(1.f)[ SNew(SSpacer) ];
		Nav->AddSlot().AutoWidth()[ MakeButton(LOCTEXT("Hide", "Hide"), false, true, Do(&SPhysicaTourPanel::ExploreAlone)) ];
	}
	Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ Nav ];
}

#undef LOCTEXT_NAMESPACE
