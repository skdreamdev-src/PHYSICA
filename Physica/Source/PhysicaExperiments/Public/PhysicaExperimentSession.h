#pragma once

#include "CoreMinimal.h"
#include "PhysicaExperimentData.h"

/** One input's editable state. Value is stored in the input's declared unit; the UI shows DisplayUnit. */
struct FPhysicaSessionInput
{
	FName Id;
	double Value = 0.0;
	EPhysicaUnit DisplayUnit = EPhysicaUnit::Dimensionless;
};

/** A problem with the current inputs or result, with a learner-facing message that says how to recover (docs/11). */
struct FPhysicaSessionProblem
{
	/** Machine code such as "below_minimum"; NAME_None when there is no problem. */
	FName Code;
	/** The input concerned, when there is one. */
	FName InputId;
	FText Message;

	bool HasProblem() const { return !Code.IsNone(); }
};

enum class EPhysicaSessionState : uint8
{
	NotRun,
	Succeeded,
	Failed,
};

/**
 * Runtime state of one exhibit: the selected mode, the values the learner has entered,
 * and the last result. Platform- and presentation-independent: desktop panels, VR
 * consoles and the guided lesson all drive the same session (backlog P2-005).
 * Every calculation goes through Physica::Experiments::EvaluateMode, so the session
 * adds no physics of its own.
 */
class PHYSICAEXPERIMENTS_API FPhysicaExperimentSession
{
public:
	explicit FPhysicaExperimentSession(FPhysicaExperimentDefinition InDefinition);

	const FPhysicaExperimentDefinition& GetDefinition() const { return Definition; }
	const FPhysicaExperimentMode& GetMode() const;

	/** Switches mode, restores that mode's defaults and clears the result. */
	bool SelectMode(FName ModeId);

	TConstArrayView<FPhysicaSessionInput> GetInputs() const { return Inputs; }
	const FPhysicaSessionInput* FindInput(FName InputId) const;

	/** Accepts only units listed in the input's display_units. The stored value is unchanged. */
	bool SetDisplayUnit(FName InputId, EPhysicaUnit Unit);

	/** Stores a value typed or dragged in the input's current display unit. Rejects non-finite values. Clears the result. */
	bool SetInputFromDisplay(FName InputId, double ValueInDisplayUnit);

	TOptional<double> GetInputInDisplayUnit(FName InputId) const;

	int32 GetSignificantFigures() const { return SignificantFigures; }
	/** Clamped to the definition's display_significant_figures range; returns the value applied. */
	int32 SetSignificantFigures(int32 Requested);

	/** Checks types and bounds without running the model, so the UI can disable Run and explain why. */
	FPhysicaSessionProblem CheckInputs() const;

	/** Evaluates the current inputs. Returns true on success. */
	bool Run();

	/** Restores the current mode's defaults and clears the result. */
	void Reset();

	EPhysicaSessionState GetState() const { return SessionState; }
	const Physica::Experiments::FModeEvaluation& GetLastEvaluation() const { return LastEvaluation; }
	int32 GetRunCount() const { return RunCount; }

	/** The learner-facing problem behind a failed Run(); no problem otherwise. */
	FPhysicaSessionProblem GetLastProblem() const;

	/** Culture used for number formatting; nullptr means the current culture. */
	void SetCulture(const FCulturePtr& InCulture) { Culture = InCulture; }

	FText FormatInput(FName InputId) const;

	/** Empty when there is no successful result. DisplayUnit defaults to the output's declared unit. */
	FText FormatOutput(FName OutputId, TOptional<EPhysicaUnit> DisplayUnit = {}) const;

	/** The mode's equation_template with values filled in. Empty without a template or a successful result. */
	FText FormatSubstitutedEquation() const;

	FText GetFidelityLabel() const;
	FText GetInputLabel(FName InputId) const;
	FText GetOutputLabel(FName OutputId) const;

private:
	void ResetInputsToDefaults();
	FPhysicaSessionInput* FindInputMutable(FName InputId);
	FPhysicaSessionProblem DescribeProblem(FName Code, FName InputId) const;
	FText FormatValue(double Value, EPhysicaUnit Unit) const;

	FPhysicaExperimentDefinition Definition;
	int32 ModeIndex = 0;
	TArray<FPhysicaSessionInput> Inputs;
	int32 SignificantFigures = 4;
	EPhysicaSessionState SessionState = EPhysicaSessionState::NotRun;
	Physica::Experiments::FModeEvaluation LastEvaluation;
	int32 RunCount = 0;
	FCulturePtr Culture;
};
