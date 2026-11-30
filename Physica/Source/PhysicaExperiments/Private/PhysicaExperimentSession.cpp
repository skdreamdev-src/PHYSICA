#include "PhysicaExperimentSession.h"
#include "PhysicaConstants.h"
#include "PhysicaFormat.h"
#include "Relativity/MassEnergy.h"

#define LOCTEXT_NAMESPACE "PhysicaExperimentSession"

FPhysicaExperimentSession::FPhysicaExperimentSession(FPhysicaExperimentDefinition InDefinition)
	: Definition(MoveTemp(InDefinition))
{
	check(Definition.Modes.Num() > 0); // guaranteed by ParseDefinition
	SignificantFigures = Definition.DisplaySignificantFigures.Default;
	ResetInputsToDefaults();
}

const FPhysicaExperimentMode& FPhysicaExperimentSession::GetMode() const
{
	return Definition.Modes[ModeIndex];
}

bool FPhysicaExperimentSession::SelectMode(FName ModeId)
{
	const int32 Index = Definition.Modes.IndexOfByPredicate([ModeId](const FPhysicaExperimentMode& Mode) { return Mode.Id == ModeId; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	ModeIndex = Index;
	Reset();
	return true;
}

void FPhysicaExperimentSession::ResetInputsToDefaults()
{
	Inputs.Reset();
	for (const FPhysicaExperimentInput& Input : GetMode().Inputs)
	{
		FPhysicaSessionInput& State = Inputs.AddDefaulted_GetRef();
		State.Id = Input.Id;
		State.Value = Input.DefaultValue;
		State.DisplayUnit = Input.DefaultDisplayUnit;
	}
}

const FPhysicaSessionInput* FPhysicaExperimentSession::FindInput(FName InputId) const
{
	return Inputs.FindByPredicate([InputId](const FPhysicaSessionInput& Input) { return Input.Id == InputId; });
}

FPhysicaSessionInput* FPhysicaExperimentSession::FindInputMutable(FName InputId)
{
	return Inputs.FindByPredicate([InputId](const FPhysicaSessionInput& Input) { return Input.Id == InputId; });
}

bool FPhysicaExperimentSession::SetDisplayUnit(FName InputId, EPhysicaUnit Unit)
{
	const FPhysicaExperimentInput* Spec = GetMode().FindInput(InputId);
	FPhysicaSessionInput* State = FindInputMutable(InputId);
	if (!Spec || !State || !Spec->DisplayUnits.Contains(Unit))
	{
		return false;
	}
	State->DisplayUnit = Unit;
	return true;
}

bool FPhysicaExperimentSession::SetInputFromDisplay(FName InputId, double ValueInDisplayUnit)
{
	const FPhysicaExperimentInput* Spec = GetMode().FindInput(InputId);
	FPhysicaSessionInput* State = FindInputMutable(InputId);
	if (!Spec || !State)
	{
		return false;
	}
	const TOptional<double> Stored = Physica::Units::Convert(ValueInDisplayUnit, State->DisplayUnit, Spec->Unit);
	if (!Stored.IsSet())
	{
		return false;
	}
	State->Value = Stored.GetValue();
	// A result that no longer matches the inputs must not stay on screen.
	SessionState = EPhysicaSessionState::NotRun;
	LastEvaluation = Physica::Experiments::FModeEvaluation();
	return true;
}

TOptional<double> FPhysicaExperimentSession::GetInputInDisplayUnit(FName InputId) const
{
	const FPhysicaExperimentInput* Spec = GetMode().FindInput(InputId);
	const FPhysicaSessionInput* State = FindInput(InputId);
	if (!Spec || !State)
	{
		return {};
	}
	return Physica::Units::Convert(State->Value, Spec->Unit, State->DisplayUnit);
}

int32 FPhysicaExperimentSession::SetSignificantFigures(int32 Requested)
{
	const FPhysicaSignificantFigures& Range = Definition.DisplaySignificantFigures;
	SignificantFigures = FMath::Clamp(Requested, Range.Min, Range.Max);
	return SignificantFigures;
}

FPhysicaSessionProblem FPhysicaExperimentSession::CheckInputs() const
{
	for (const FPhysicaSessionInput& State : Inputs)
	{
		const FPhysicaExperimentInput* Spec = GetMode().FindInput(State.Id);
		if (const TCHAR* Code = Spec ? Physica::Experiments::CheckInputValue(*Spec, State.Value) : nullptr)
		{
			return DescribeProblem(Code, State.Id);
		}
	}
	return FPhysicaSessionProblem();
}

bool FPhysicaExperimentSession::Run()
{
	TMap<FName, double> Values;
	for (const FPhysicaSessionInput& Input : Inputs)
	{
		Values.Add(Input.Id, Input.Value);
	}
	LastEvaluation = Physica::Experiments::EvaluateMode(GetMode(), Values);
	SessionState = LastEvaluation.IsValid() ? EPhysicaSessionState::Succeeded : EPhysicaSessionState::Failed;
	++RunCount;
	return SessionState == EPhysicaSessionState::Succeeded;
}

void FPhysicaExperimentSession::Reset()
{
	ResetInputsToDefaults();
	SessionState = EPhysicaSessionState::NotRun;
	LastEvaluation = Physica::Experiments::FModeEvaluation();
}

FPhysicaSessionProblem FPhysicaExperimentSession::GetLastProblem() const
{
	if (SessionState != EPhysicaSessionState::Failed)
	{
		return FPhysicaSessionProblem();
	}
	return DescribeProblem(LastEvaluation.Error, FName(*LastEvaluation.ErrorDetail));
}

FText FPhysicaExperimentSession::FormatValue(double Value, EPhysicaUnit Unit) const
{
	return Physica::Format::FormatQuantity(Value, Unit, SignificantFigures, Culture);
}

FText FPhysicaExperimentSession::FormatInput(FName InputId) const
{
	const FPhysicaSessionInput* State = FindInput(InputId);
	const TOptional<double> Value = GetInputInDisplayUnit(InputId);
	return State && Value.IsSet() ? FormatValue(Value.GetValue(), State->DisplayUnit) : FText::GetEmpty();
}

FText FPhysicaExperimentSession::FormatOutput(FName OutputId, TOptional<EPhysicaUnit> DisplayUnit) const
{
	const FPhysicaExperimentOutput* Spec = GetMode().FindOutput(OutputId);
	const double* Value = LastEvaluation.Outputs.Find(OutputId);
	if (SessionState != EPhysicaSessionState::Succeeded || !Spec || !Value)
	{
		return FText::GetEmpty();
	}
	const EPhysicaUnit Unit = DisplayUnit.Get(Spec->Unit);
	const TOptional<double> Converted = Physica::Units::Convert(*Value, Spec->Unit, Unit);
	return Converted.IsSet() ? FormatValue(Converted.GetValue(), Unit) : FText::GetEmpty();
}

FText FPhysicaExperimentSession::FormatSubstitutedEquation() const
{
	const FString& Template = GetMode().EquationTemplate;
	TArray<FString> Placeholders;
	if (Template.IsEmpty() || SessionState != EPhysicaSessionState::Succeeded || !Physica::Experiments::ExtractTemplatePlaceholders(Template, Placeholders))
	{
		return FText::GetEmpty();
	}

	FString Result = Template;
	for (const FString& Placeholder : Placeholders)
	{
		const FName Name(*Placeholder);
		FText Value;
		if (GetMode().FindInput(Name))
		{
			Value = FormatInput(Name);
		}
		else if (GetMode().FindOutput(Name))
		{
			Value = FormatOutput(Name);
		}
		else if (const FPhysicaConstant* Constant = Physica::Constants::FindById(Placeholder))
		{
			// Constants are shown at their full stated value, never rounded to the display precision.
			FNumberFormattingOptions Options;
			Options.SetUseGrouping(true).SetMaximumFractionalDigits(12);
			Value = FText::Format(LOCTEXT("ConstantValue", "{0} {1}"),
				FText::AsNumber(Constant->Value, &Options, Culture), FText::AsCultureInvariant(Constant->UnitSymbol));
		}
		Result.ReplaceInline(*FString::Printf(TEXT("{%s}"), *Placeholder), *Value.ToString(), ESearchCase::CaseSensitive);
	}
	return FText::FromString(Result);
}

FText FPhysicaExperimentSession::GetFidelityLabel() const
{
	return FText::FromString(Physica::Experiments::GetFidelityLabel(GetMode().Fidelity));
}

FText FPhysicaExperimentSession::GetInputLabel(FName InputId) const
{
	const FPhysicaExperimentInput* Spec = GetMode().FindInput(InputId);
	if (!Spec)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(Spec->Label.IsEmpty() ? Spec->Id.ToString() : Spec->Label);
}

FText FPhysicaExperimentSession::GetOutputLabel(FName OutputId) const
{
	const FPhysicaExperimentOutput* Spec = GetMode().FindOutput(OutputId);
	if (!Spec)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(Spec->Label.IsEmpty() ? Spec->Id.ToString() : Spec->Label);
}

FPhysicaSessionProblem FPhysicaExperimentSession::DescribeProblem(FName Code, FName InputId) const
{
	FPhysicaSessionProblem Problem;
	Problem.Code = Code;
	Problem.InputId = InputId;

	namespace EvalErrors = Physica::Experiments::EvalErrors;
	const FPhysicaExperimentInput* Spec = GetMode().FindInput(InputId);
	const FPhysicaSessionInput* State = FindInput(InputId);
	const FText Label = GetInputLabel(InputId);

	auto Bound = [this, Spec, State](double ValueInDeclaredUnit)
	{
		const TOptional<double> Shown = Physica::Units::Convert(ValueInDeclaredUnit, Spec->Unit, State->DisplayUnit);
		return FormatValue(Shown.Get(ValueInDeclaredUnit), State->DisplayUnit);
	};

	if (Code == EvalErrors::BelowMinimum && Spec && State)
	{
		Problem.Message = FText::Format(LOCTEXT("BelowMinimum", "{0} must be at least {1}. Enter a larger value."), Label, Bound(Spec->Min));
	}
	else if (Code == EvalErrors::AboveMaximum && Spec && State)
	{
		Problem.Message = FText::Format(LOCTEXT("AboveMaximum", "{0} can be at most {1} in this exhibit. Enter a smaller value."), Label, Bound(Spec->Max));
	}
	else if (Code == EvalErrors::NonFiniteInput)
	{
		Problem.Message = FText::Format(LOCTEXT("NonFinite", "Enter a number for {0}."), Label);
	}
	else if (Code == EvalErrors::NotAnInteger)
	{
		Problem.Message = FText::Format(LOCTEXT("NotInteger", "{0} must be a whole number."), Label);
	}
	else if (Code == Physica::Relativity::LexToString(Physica::Relativity::EMassEnergyError::FinalMassExceedsInitial))
	{
		Problem.Message = LOCTEXT("FinalExceedsInitial",
			"The final mass is larger than the initial mass. This mode shows energy released, so the final mass must not be larger than the initial mass.");
	}
	else if (Code == Physica::Relativity::LexToString(Physica::Relativity::EMassEnergyError::NegativeMass))
	{
		Problem.Message = LOCTEXT("NegativeMass", "Mass cannot be negative. Enter zero or a positive mass.");
	}
	else if (Code == Physica::Relativity::LexToString(Physica::Relativity::EMassEnergyError::ResultOverflow))
	{
		Problem.Message = LOCTEXT("Overflow", "The result is too large to calculate. Enter a smaller value.");
	}
	else if (!Code.IsNone())
	{
		Problem.Message = FText::Format(LOCTEXT("Generic", "The calculation could not be completed ({0})."), FText::FromName(Code));
	}
	return Problem;
}

#undef LOCTEXT_NAMESPACE
