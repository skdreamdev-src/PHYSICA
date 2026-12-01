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
	};

	PHYSICAPRESENTATION_API FExhibitPanelModel MakeExhibitPanelModel(const FPhysicaExperimentSession& Session);

	/** The model shown when an exhibit has no session; Title names the experiment. */
	PHYSICAPRESENTATION_API FExhibitPanelModel MakeUnavailablePanelModel(const FString& ExperimentId);
}
