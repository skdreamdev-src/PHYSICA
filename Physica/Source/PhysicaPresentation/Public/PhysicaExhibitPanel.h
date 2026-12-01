#pragma once

#include "CoreMinimal.h"
#include "PhysicaUnits.h"

class FPhysicaExperimentSession;

/**
 * What an exhibit control panel shows (backlog P2-005: mode selector, value entry, unit
 * selector, run/reset and result summary), built from the experiment session.
 *
 * The desktop panel and the VR console both draw this one model, so they offer the same
 * controls, values and messages (PC/VR parity by construction). The model is a snapshot:
 * rebuild it whenever the session changes. It adds no numbers of its own; every value text
 * is the session's own formatting, and every message is the session's own wording.
 */
namespace Physica::Presentation
{
	struct FPanelModeOption
	{
		FName Id;
		FText Title;
		/** The mode's fidelity label, shown next to the title so it is never hidden behind a menu. */
		FText FidelityLabel;
		bool bSelected = false;
	};

	struct FPanelUnitOption
	{
		EPhysicaUnit Unit = EPhysicaUnit::Dimensionless;
		FText Symbol;
		bool bSelected = false;
	};

	struct FPanelInputRow
	{
		FName Id;
		FText Label;
		/** The current value with its unit, at the session's significant figures. */
		FText ValueText;
		/** The current value in the display unit, for a text field or slider. */
		double DisplayValue = 0.0;
		/** The definition's bounds converted to the display unit; unset when there is no bound. */
		TOptional<double> DisplayMin;
		TOptional<double> DisplayMax;
		/** The units the learner may choose, in data-file order. A single entry means no selector. */
		TArray<FPanelUnitOption> Units;
		/** Set on the input that blocks Run (or made the last run fail), with the session's message. */
		bool bHasProblem = false;
		FText ProblemMessage;
	};

	struct FPanelOutputRow
	{
		FName Id;
		FText Label;
		FText ValueText;
	};

	enum class EPanelStatus : uint8
	{
		/** No session: for example a Shipping build before science review (release gate). */
		Unavailable,
		/** Inputs are valid and there is no result yet. */
		Ready,
		/** An input is invalid; Run is disabled and the message says how to fix it. */
		InputProblem,
		Succeeded,
		Failed,
	};

	struct FExhibitPanelModel
	{
		FText Title;
		TArray<FPanelModeOption> Modes;
		/** The selected mode's fidelity label. */
		FText FidelityLabel;
		TArray<FPanelInputRow> Inputs;

		bool bCanRun = false;
		bool bCanReset = false;

		EPanelStatus Status = EPanelStatus::Unavailable;
		/** One sentence for the status line, also suitable for a screen reader or caption. */
		FText StatusMessage;

		/** Every output of the selected mode, in data-file order. Empty unless Status is Succeeded. */
		TArray<FPanelOutputRow> Outputs;
		/** The equation with values filled in. Empty unless Status is Succeeded. */
		FText SubstitutedEquation;

		int32 SignificantFigures = 0;
		int32 MinSignificantFigures = 0;
		int32 MaxSignificantFigures = 0;

		/** The input the console's mass dial changes, marked on the console screen. Set by the exhibit. */
		FName DialInputId;
		/** The energy arc's reading and full scale, e.g. "Energy arc: 22 of 24 segments lit, full scale 1 x 10^14 J". Empty without a result. Set by the exhibit. */
		FText ArcScaleText;
		/**
		 * "What this means": the result in everyday terms (Physica::Plain::DescribeEnergy) and one
		 * sentence on what the number is and is not. Empty without a result. Set by the exhibit.
		 */
		TArray<FText> Meaning;
	};

	/** A piece of display text: plain, or a raised exponent. */
	struct FTextRun
	{
		FString Text;
		bool bSuperscript = false;
	};

	/**
	 * Splits text at "^" exponents, as FormatQuantity and equation templates write them
	 * ("8.988 x 10^13 J" -> "8.988 x 10", raised "13", " J"), so the panel can draw raised
	 * exponents (VIS-007). An exponent is an optional sign (+, -, or U+2212) and digits; a "^"
	 * not followed by one stays as plain text. Pure; tested in Physica.Presentation.Panel.
	 */
	PHYSICAPRESENTATION_API TArray<FTextRun> SplitExponents(const FString& Text);

	PHYSICAPRESENTATION_API FExhibitPanelModel MakeExhibitPanelModel(const FPhysicaExperimentSession& Session);

	/** The model shown when an exhibit has no session; Title names the experiment. */
	PHYSICAPRESENTATION_API FExhibitPanelModel MakeUnavailablePanelModel(const FString& ExperimentId);
}
