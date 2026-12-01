#include "SPhysicaExhibitPanel.h"
#include "PhysicaFormat.h"
#include "PhysicaMassEnergyExhibit.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PhysicaExhibitPanelWidget"

using namespace Physica::Presentation;

namespace
{
	const FSlateColorBrush& WhiteBrush()
	{
		static const FSlateColorBrush Brush(FLinearColor::White);
		return Brush;
	}

	FLinearColor Scaled(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}

	/**
	 * A button drawn in exact token colours with an outline. The engine's default button image
	 * darkened the focus colour until selected labels were hard to read, and a plain fill left
	 * unselected buttons at about 1.2:1 against the panel (visual review, D-017). The outline
	 * gives the 3:1 non-text contrast; hover and press add a focus-coloured outline.
	 */
	FButtonStyle MakeButtonStyle(const FLinearColor& Fill, const FLinearColor& Outline, const FLinearColor& Focus)
	{
		constexpr float Radius = 4.f;
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(Fill, Radius, Outline, 1.f));
		Style.SetHovered(FSlateRoundedBoxBrush(Fill, Radius, Focus, 2.f));
		Style.SetPressed(FSlateRoundedBoxBrush(Scaled(Fill, 0.75f), Radius, Focus, 2.f));
		Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(Fill.R, Fill.G, Fill.B, 0.4f), Radius, FLinearColor(Outline.R, Outline.G, Outline.B, 0.4f), 1.f));
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	/** Slate font sizes are points at 96 DPI; the tokens are pixels. */
	int32 PointsFromPixels(float Pixels)
	{
		return FMath::Max(1, FMath::RoundToInt(Pixels * 0.75f));
	}

	/** Accepts "1.5", " 1.5 ", "1,5" (decimal comma) and exponents such as "2e-3". */
	bool ParseNumber(const FString& Raw, double& Out)
	{
		FString Text = Raw.TrimStartAndEnd();
		if (!Text.Contains(TEXT(".")))
		{
			Text.ReplaceInline(TEXT(","), TEXT("."));
		}
		return !Text.IsEmpty() && LexTryParseString(Out, *Text) && FMath::IsFinite(Out);
	}

	/** Raised exponents are drawn at this fraction of the text size. */
	constexpr float SuperscriptScale = 0.7f;

	using FWrapGroup = TArray<FTextRun>;

	/** The group's last piece that is not only spaces, or null. */
	const FTextRun* LastVisiblePiece(const FWrapGroup& Group)
	{
		for (int32 Index = Group.Num() - 1; Index >= 0; --Index)
		{
			if (!Group[Index].Text.TrimStartAndEnd().IsEmpty())
			{
				return &Group[Index];
			}
		}
		return nullptr;
	}

	/** A unit written after a number, e.g. "J", "kg", "m/s": short and starting with a letter. */
	bool IsUnitWord(const FString& Word)
	{
		const FString Trimmed = Word.TrimStartAndEnd();
		return !Trimmed.IsEmpty() && Trimmed.Len() <= 4 && FChar::IsAlpha(Trimmed[0]);
	}

	/**
	 * Groups of pieces that must stay on one line when text with exponents wraps: a quantity such
	 * as "4.494 x 10^13 J" never breaks (not around the multiplication sign, not between 10 and
	 * its exponent, not before the unit); other words break at spaces. A first render wrapped the
	 * unit of a result onto a line of its own (visual review 2026-12-01).
	 */
	TArray<FWrapGroup> MakeWrapGroups(const TArray<FTextRun>& Runs)
	{
		constexpr TCHAR Times = TCHAR(0x00D7);
		TArray<FWrapGroup> Groups;
		auto Glue = [&Groups, Times](const FString& Word)
		{
			if (Groups.Num() == 0)
			{
				return false;
			}
			const FString Trimmed = Word.TrimStartAndEnd();
			const FTextRun* Previous = LastVisiblePiece(Groups.Last());
			return Trimmed.IsEmpty()
				|| (Previous && Previous->Text.TrimEnd().EndsWith(FString(1, &Times)))
				|| Trimmed.StartsWith(FString(1, &Times))
				|| (Previous && Previous->bSuperscript && IsUnitWord(Word));
		};
		for (const FTextRun& Run : Runs)
		{
			if (Run.bSuperscript)
			{
				// An exponent belongs to the number before it unless a space separates them.
				if (Groups.Num() > 0 && Groups.Last().Num() > 0 && !Groups.Last().Last().Text.EndsWith(TEXT(" ")))
				{
					Groups.Last().Add(Run);
				}
				else
				{
					Groups.Add({ Run });
				}
				continue;
			}
			FString Word;
			auto Flush = [&]()
			{
				if (Word.IsEmpty())
				{
					return;
				}
				if (Glue(Word))
				{
					Groups.Last().Add({ Word, false });
				}
				else
				{
					Groups.Add({ FTextRun{ Word, false } });
				}
				Word.Reset();
			};
			for (const TCHAR Character : Run.Text)
			{
				Word.AppendChar(Character);
				if (Character == TEXT(' '))
				{
					Flush();
				}
			}
			Flush();
		}
		return Groups;
	}
}

void SPhysicaExhibitPanel::Construct(const FArguments& InArgs)
{
	Exhibit = InArgs._Exhibit;
	TextScale = FMath::Clamp(InArgs._TextScale, Physica::Tokens::MinTextScale, Physica::Tokens::MaxTextScale);
	bHighContrast = InArgs._bHighContrast;
	Layout = InArgs._Layout;
	const FLinearColor Focus = Color(EPhysicaColorRole::Focus).GetSpecifiedColor();
	NormalButtonStyle = MakeButtonStyle(Color(EPhysicaColorRole::SurfaceRaised).GetSpecifiedColor(), Color(EPhysicaColorRole::TextSecondary).GetSpecifiedColor(), Focus);
	SelectedButtonStyle = MakeButtonStyle(Focus, Focus, Color(EPhysicaColorRole::TextPrimary).GetSpecifiedColor());

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(&WhiteBrush())
		.BorderBackgroundColor(Color(EPhysicaColorRole::Surface))
		.Padding(Spacing(4))
		[
			SAssignNew(Root, SVerticalBox)
		]
	];

	if (APhysicaMassEnergyExhibit* Target = Exhibit.Get())
	{
		const TWeakPtr<SPhysicaExhibitPanel> WeakSelf = StaticCastSharedRef<SPhysicaExhibitPanel>(AsShared());
		StateChangedHandle = Target->OnStateChanged().AddLambda([WeakSelf]()
		{
			if (const TSharedPtr<SPhysicaExhibitPanel> Self = WeakSelf.Pin())
			{
				Self->Refresh();
			}
		});
	}
	Refresh();
}

SPhysicaExhibitPanel::~SPhysicaExhibitPanel()
{
	if (APhysicaMassEnergyExhibit* Target = Exhibit.Get())
	{
		Target->OnStateChanged().Remove(StateChangedHandle);
	}
}

void SPhysicaExhibitPanel::Refresh()
{
	const APhysicaMassEnergyExhibit* Target = Exhibit.Get();
	Model = Target ? Target->GetPanelModel() : MakeUnavailablePanelModel(TEXT(""));
	Root->ClearChildren();

	if (Layout == EPhysicaPanelLayout::Console)
	{
		BuildConsoleLayout();
		return;
	}

	Root->AddSlot().AutoHeight()[ MakeText(Model.Title, EPhysicaTextStyle::Title, EPhysicaColorRole::TextPrimary, true) ];
	if (!Model.FidelityLabel.IsEmpty())
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(0), 0, 0)
		[
			MakeText(FText::Format(LOCTEXT("Fidelity", "Model: {0}"), Model.FidelityLabel), EPhysicaTextStyle::Caption, EPhysicaColorRole::TextSecondary)
		];
	}
	if (Model.Status == EPanelStatus::Unavailable)
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeStatusSection() ];
		return;
	}
	Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeModeSection() ];
	Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeInputSection() ];
	Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeActionSection() ];
	Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeStatusSection() ];
	Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeResultSection() ];
}

void SPhysicaExhibitPanel::BuildConsoleLayout()
{
	// Large type only (VIS-005): labels and messages at the Title size, values the dial changes at
	// the Display size. The dials and buttons below the screen are the controls, so the screen
	// marks which value the mass dial changes instead of drawing buttons.
	constexpr EPhysicaTextStyle Text = EPhysicaTextStyle::Title;
	const FPanelModeOption* Mode = Model.Modes.FindByPredicate([](const FPanelModeOption& M) { return M.bSelected; });

	TSharedRef<SWrapBox> Header = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(Spacing(3), 0.f));
	Header->AddSlot()[ MakeText(Mode ? Mode->Title : Model.Title, Text, EPhysicaColorRole::TextPrimary, true) ];
	if (!Model.FidelityLabel.IsEmpty())
	{
		Header->AddSlot()[ MakeText(Model.FidelityLabel, Text, EPhysicaColorRole::TextSecondary) ];
	}
	Root->AddSlot().AutoHeight()[ Header ];

	if (Model.Status == EPanelStatus::Unavailable)
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(3), 0, 0)[ MakeStatusSection() ];
		return;
	}

	TSharedRef<SVerticalBox> Inputs = SNew(SVerticalBox);
	for (const FPanelInputRow& Row : Model.Inputs)
	{
		TSharedRef<SHorizontalBox> Heading = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ MakeText(Row.Label, Text, EPhysicaColorRole::TextSecondary) ];
		if (Row.Id == Model.DialInputId)
		{
			// Text and a filled tag, not colour alone (docs/03).
			Heading->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Spacing(1), 0, 0, 0)
			[
				SNew(SBorder)
				.BorderImage(&WhiteBrush())
				.BorderBackgroundColor(Color(EPhysicaColorRole::Focus))
				.Padding(FMargin(Spacing(1), 0.f))
				[
					MakeText(LOCTEXT("DialTag", "Mass dial"), Text, EPhysicaColorRole::Background, true)
				]
			];
		}
		Inputs->AddSlot().AutoHeight()[ Heading ];
		Inputs->AddSlot().AutoHeight()[ MakeText(Row.ValueText, EPhysicaTextStyle::Display, EPhysicaColorRole::TextPrimary, true) ];
		if (Row.bHasProblem)
		{
			Inputs->AddSlot().AutoHeight()[ MakeText(FText::Format(LOCTEXT("Problem", "! {0}"), Row.ProblemMessage), Text, EPhysicaColorRole::Error) ];
		}
		Inputs->AddSlot().AutoHeight()[ SNew(SBox).HeightOverride(Spacing(1)) ];
	}
	Inputs->AddSlot().AutoHeight()
	[
		MakeText(FText::Format(LOCTEXT("SigFigs", "Significant figures: {0}"), FText::AsNumber(Model.SignificantFigures)), Text, EPhysicaColorRole::TextSecondary)
	];

	TSharedRef<SVerticalBox> Results = SNew(SVerticalBox);
	for (const FPanelOutputRow& Row : Model.Outputs)
	{
		Results->AddSlot().AutoHeight()[ MakeText(Row.Label, Text, EPhysicaColorRole::TextSecondary) ];
		Results->AddSlot().AutoHeight().Padding(0, 0, 0, Spacing(1))[ MakeText(Row.ValueText, Text, EPhysicaColorRole::TextPrimary, true) ];
	}

	Root->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, Spacing(4), 0)[ Inputs ]
		+ SHorizontalBox::Slot().FillWidth(1.f)[ Results ]
	];
	if (!Model.SubstitutedEquation.IsEmpty())
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(1), 0, 0)[ MakeText(Model.SubstitutedEquation, Text, EPhysicaColorRole::TextPrimary) ];
	}
	if (!Model.ArcScaleText.IsEmpty())
	{
		Root->AddSlot().AutoHeight().Padding(0, Spacing(1), 0, 0)[ MakeText(Model.ArcScaleText, Text, EPhysicaColorRole::TextSecondary) ];
	}
	Root->AddSlot().AutoHeight().Padding(0, Spacing(1), 0, 0)[ MakeStatusSection() ];
}

float SPhysicaExhibitPanel::FontPx(EPhysicaTextStyle Style) const
{
	return Physica::Tokens::GetFontSizePx(Style, TextScale) * (Layout == EPhysicaPanelLayout::Console ? ConsoleTextFactor : 1.f);
}

float SPhysicaExhibitPanel::GetSmallestFontPx() const
{
	// Console: everything is Title or Display. Desktop: captions are the smallest.
	return FontPx(Layout == EPhysicaPanelLayout::Console ? EPhysicaTextStyle::Title : EPhysicaTextStyle::Caption);
}

FSlateFontInfo SPhysicaExhibitPanel::Font(EPhysicaTextStyle Style, bool bBold, float Factor) const
{
	return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", PointsFromPixels(FontPx(Style) * Factor));
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeText(const FText& Text, EPhysicaTextStyle Style, EPhysicaColorRole Role, bool bBold) const
{
	const TArray<FTextRun> Runs = SplitExponents(Text.ToString());
	if (!Runs.ContainsByPredicate([](const FTextRun& Run) { return Run.bSuperscript; }))
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(Font(Style, bBold))
			.ColorAndOpacity(Color(Role))
			.AutoWrapText(true);
	}

	// Raised exponents (VIS-007): "10" followed by a smaller exponent aligned to the top of the line.
	TSharedRef<SWrapBox> Box = SNew(SWrapBox).UseAllottedSize(true);
	for (const TArray<FTextRun>& Group : MakeWrapGroups(Runs))
	{
		TSharedRef<SHorizontalBox> Pieces = SNew(SHorizontalBox);
		for (const FTextRun& Piece : Group)
		{
			Pieces->AddSlot().AutoWidth().VAlign(Piece.bSuperscript ? VAlign_Top : VAlign_Bottom)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Piece.Text))
				.Font(Font(Style, bBold, Piece.bSuperscript ? SuperscriptScale : 1.f))
				.ColorAndOpacity(Color(Role))
			];
		}
		Box->AddSlot()[ Pieces ];
	}
	// Screen readers and tooltips get the plain text with "^", which reads unambiguously.
	Box->SetToolTipText(Text);
	return Box;
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeButton(const FText& Label, bool bSelected, bool bEnabled, TFunction<void()> OnClick) const
{
	// Selected: a bullet and bold text as well as the focus colour. Not a check mark: the fallback
	// font drew U+2713 like a square-root sign, which misleads in a physics exhibit (visual review).
	const FText Shown = bSelected ? FText::Format(LOCTEXT("Selected", "\u2022 {0}"), Label) : Label;
	return SNew(SButton)
		.ButtonStyle(bSelected ? &SelectedButtonStyle : &NormalButtonStyle)
		.IsEnabled(bEnabled)
		.ContentPadding(FMargin(Spacing(2), Spacing(1)))
		.OnClicked_Lambda([OnClick = MoveTemp(OnClick)]()
		{
			OnClick();
			return FReply::Handled();
		})
		[
			MakeText(Shown, EPhysicaTextStyle::Body, bSelected ? EPhysicaColorRole::Background : EPhysicaColorRole::TextPrimary, bSelected)
		];
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeModeSection() const
{
	TSharedRef<SWrapBox> Buttons = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(Spacing(1), Spacing(1)));
	for (const FPanelModeOption& Mode : Model.Modes)
	{
		const TWeakObjectPtr<APhysicaMassEnergyExhibit> Target = Exhibit;
		const FName Id = Mode.Id;
		Buttons->AddSlot()[ MakeButton(Mode.Title, Mode.bSelected, true, [Target, Id]()
		{
			if (APhysicaMassEnergyExhibit* E = Target.Get()) { E->SelectMode(Id); }
		}) ];
	}
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, Spacing(1))[ MakeText(LOCTEXT("Mode", "Mode"), EPhysicaTextStyle::Caption, EPhysicaColorRole::TextSecondary) ]
		+ SVerticalBox::Slot().AutoHeight()[ Buttons ];
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeInputSection() const
{
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (const FPanelInputRow& Row : Model.Inputs)
	{
		const FName Id = Row.Id;
		const FPanelUnitOption* Selected = Row.Units.FindByPredicate([](const FPanelUnitOption& U) { return U.bSelected; });
		const EPhysicaUnit Unit = Selected ? Selected->Unit : EPhysicaUnit::Dimensionless;

		TSharedRef<SHorizontalBox> Units = SNew(SHorizontalBox);
		if (Row.Units.Num() > 1)
		{
			for (const FPanelUnitOption& Option : Row.Units)
			{
				const TWeakObjectPtr<APhysicaMassEnergyExhibit> Target = Exhibit;
				const EPhysicaUnit OptionUnit = Option.Unit;
				Units->AddSlot().AutoWidth().Padding(Spacing(0), 0, 0, 0)[ MakeButton(Option.Symbol, Option.bSelected, true, [Target, Id, OptionUnit]()
				{
					if (APhysicaMassEnergyExhibit* E = Target.Get()) { E->SetDisplayUnit(Id, OptionUnit); }
				}) ];
			}
		}
		else if (Selected)
		{
			Units->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Spacing(1), 0, 0, 0)[ MakeText(Selected->Symbol, EPhysicaTextStyle::Body, EPhysicaColorRole::TextPrimary) ];
		}

		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, Spacing(0))[ MakeText(Row.Label, EPhysicaTextStyle::Body, EPhysicaColorRole::TextPrimary, true) ];
		Rows->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(FString::SanitizeFloat(Row.DisplayValue)))
				.Font(Font(EPhysicaTextStyle::Body, false))
				.SelectAllTextWhenFocused(true)
				.ToolTipText(Row.ValueText)
				.OnTextCommitted_Lambda([this, Id](const FText& Text, ETextCommit::Type) { CommitInput(Id, Text); })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Units ]
		];

		// The allowed range, in the unit shown, formatted like every other number.
		if (Row.DisplayMin.IsSet() || Row.DisplayMax.IsSet())
		{
			const int32 Figures = Model.SignificantFigures;
			const FText Min = Row.DisplayMin.IsSet() ? Physica::Format::FormatQuantity(Row.DisplayMin.GetValue(), Unit, Figures) : FText::GetEmpty();
			const FText Max = Row.DisplayMax.IsSet() ? Physica::Format::FormatQuantity(Row.DisplayMax.GetValue(), Unit, Figures) : FText::GetEmpty();
			const FText Range = Row.DisplayMin.IsSet() && Row.DisplayMax.IsSet() ? FText::Format(LOCTEXT("RangeBoth", "Allowed: {0} to {1}"), Min, Max)
				: Row.DisplayMin.IsSet() ? FText::Format(LOCTEXT("RangeMin", "Allowed: at least {0}"), Min)
				: FText::Format(LOCTEXT("RangeMax", "Allowed: at most {0}"), Max);
			Rows->AddSlot().AutoHeight().Padding(0, Spacing(0), 0, 0)[ MakeText(Range, EPhysicaTextStyle::Caption, EPhysicaColorRole::TextSecondary) ];
		}
		if (Row.bHasProblem)
		{
			Rows->AddSlot().AutoHeight().Padding(0, Spacing(0), 0, 0)
			[
				MakeText(FText::Format(LOCTEXT("Problem", "! {0}"), Row.ProblemMessage), EPhysicaTextStyle::Body, EPhysicaColorRole::Error)
			];
		}
		Rows->AddSlot().AutoHeight()[ SNew(SBox).HeightOverride(Spacing(2)) ];
	}
	return Rows;
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeActionSection() const
{
	const TWeakObjectPtr<APhysicaMassEnergyExhibit> Target = Exhibit;
	const int32 Figures = Model.SignificantFigures;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[ MakeButton(LOCTEXT("Run", "Run"), false, Model.bCanRun, [Target]() { if (APhysicaMassEnergyExhibit* E = Target.Get()) { E->Run(); } }) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(Spacing(1), 0, 0, 0)[ MakeButton(LOCTEXT("Reset", "Reset"), false, Model.bCanReset, [Target]() { if (APhysicaMassEnergyExhibit* E = Target.Get()) { E->ResetExperiment(); } }) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, Spacing(2), 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, Spacing(1), 0)
			[
				MakeText(FText::Format(LOCTEXT("SigFigs", "Significant figures: {0}"), FText::AsNumber(Figures)), EPhysicaTextStyle::Caption, EPhysicaColorRole::TextSecondary)
			]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeButton(LOCTEXT("Fewer", "-"), false, Figures > Model.MinSignificantFigures,
				[Target, Figures]() { if (APhysicaMassEnergyExhibit* E = Target.Get()) { E->SetSignificantFigures(Figures - 1); } }) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(Spacing(0), 0, 0, 0)[ MakeButton(LOCTEXT("More", "+"), false, Figures < Model.MaxSignificantFigures,
				[Target, Figures]() { if (APhysicaMassEnergyExhibit* E = Target.Get()) { E->SetSignificantFigures(Figures + 1); } }) ]
		];
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeStatusSection() const
{
	const bool bProblem = Model.Status == EPanelStatus::InputProblem || Model.Status == EPanelStatus::Failed;
	const EPhysicaColorRole Role = bProblem ? EPhysicaColorRole::Error
		: Model.Status == EPanelStatus::Succeeded ? EPhysicaColorRole::Success : EPhysicaColorRole::TextSecondary;
	const FText Message = bProblem ? FText::Format(LOCTEXT("Problem", "! {0}"), Model.StatusMessage) : Model.StatusMessage;
	return MakeText(Message, Layout == EPhysicaPanelLayout::Console ? EPhysicaTextStyle::Title : EPhysicaTextStyle::Body, Role);
}

TSharedRef<SWidget> SPhysicaExhibitPanel::MakeResultSection() const
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	if (Model.Outputs.Num() == 0)
	{
		return Box;
	}
	Box->AddSlot().AutoHeight().Padding(0, 0, 0, Spacing(1))[ MakeText(LOCTEXT("Results", "Results"), EPhysicaTextStyle::Caption, EPhysicaColorRole::TextSecondary) ];
	for (const FPanelOutputRow& Row : Model.Outputs)
	{
		Box->AddSlot().AutoHeight().Padding(0, 0, 0, Spacing(0))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, Spacing(2), 0)[ MakeText(Row.Label, EPhysicaTextStyle::Body, EPhysicaColorRole::TextSecondary) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeText(Row.ValueText, EPhysicaTextStyle::Body, EPhysicaColorRole::TextPrimary, true) ]
		];
	}
	if (!Model.SubstitutedEquation.IsEmpty())
	{
		Box->AddSlot().AutoHeight().Padding(0, Spacing(2), 0, 0)[ MakeText(Model.SubstitutedEquation, EPhysicaTextStyle::Body, EPhysicaColorRole::TextPrimary) ];
	}
	if (!Model.ArcScaleText.IsEmpty())
	{
		Box->AddSlot().AutoHeight().Padding(0, Spacing(1), 0, 0)[ MakeText(Model.ArcScaleText, EPhysicaTextStyle::Caption, EPhysicaColorRole::TextSecondary) ];
	}
	return Box;
}

FSlateColor SPhysicaExhibitPanel::Color(EPhysicaColorRole Role) const
{
	return FSlateColor(FLinearColor(Physica::Tokens::GetColor(Role, bHighContrast)));
}

float SPhysicaExhibitPanel::Spacing(int32 Step) const
{
	return Physica::Tokens::GetSpacingPx(Step) * TextScale * (Layout == EPhysicaPanelLayout::Console ? ConsoleTextFactor : 1.f);
}

void SPhysicaExhibitPanel::CommitInput(FName InputId, const FText& Text) const
{
	APhysicaMassEnergyExhibit* Target = Exhibit.Get();
	double Value = 0.0;
	if (Target && ParseNumber(Text.ToString(), Value))
	{
		Target->SetInputFromDisplay(InputId, Value);
	}
	else if (Target)
	{
		// Not a number: keep the stored value and redraw, so the box shows it again.
		const_cast<SPhysicaExhibitPanel*>(this)->Refresh();
	}
}

#undef LOCTEXT_NAMESPACE
