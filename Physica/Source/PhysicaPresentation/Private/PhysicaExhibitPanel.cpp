#include "PhysicaExhibitPanel.h"
#include "PhysicaExperimentSession.h"

#define LOCTEXT_NAMESPACE "PhysicaExhibitPanel"

namespace Physica::Presentation
{
	namespace
	{
		TOptional<double> BoundInDisplayUnit(bool bHasBound, double Bound, EPhysicaUnit From, EPhysicaUnit To)
		{
			return bHasBound ? Physica::Units::Convert(Bound, From, To) : TOptional<double>();
		}

		void MarkProblem(TArray<FPanelInputRow>& Rows, const FPhysicaSessionProblem& Problem)
		{
			for (FPanelInputRow& Row : Rows)
			{
				if (Row.Id == Problem.InputId)
				{
					Row.bHasProblem = true;
					Row.ProblemMessage = Problem.Message;
				}
			}
		}
	}

	FExhibitPanelModel MakeExhibitPanelModel(const FPhysicaExperimentSession& Session)
	{
		const FPhysicaExperimentDefinition& Definition = Session.GetDefinition();
		const FPhysicaExperimentMode& Mode = Session.GetMode();

		FExhibitPanelModel Model;
		Model.Title = FText::FromString(Definition.Title);
		Model.FidelityLabel = Session.GetFidelityLabel();
		Model.SignificantFigures = Session.GetSignificantFigures();
		Model.MinSignificantFigures = Definition.DisplaySignificantFigures.Min;
		Model.MaxSignificantFigures = Definition.DisplaySignificantFigures.Max;

		for (const FPhysicaExperimentMode& Option : Definition.Modes)
		{
			FPanelModeOption& Entry = Model.Modes.AddDefaulted_GetRef();
			Entry.Id = Option.Id;
			Entry.Title = FText::FromString(Option.Title.IsEmpty() ? Option.Id.ToString() : Option.Title);
			Entry.FidelityLabel = FText::FromString(Physica::Experiments::GetFidelityLabel(Option.Fidelity));
			Entry.bSelected = Option.Id == Mode.Id;
		}

		for (const FPhysicaExperimentInput& Spec : Mode.Inputs)
		{
			const FPhysicaSessionInput* State = Session.FindInput(Spec.Id);
			if (!State)
			{
				continue;
			}
			FPanelInputRow& Row = Model.Inputs.AddDefaulted_GetRef();
			Row.Id = Spec.Id;
			Row.Label = Session.GetInputLabel(Spec.Id);
			Row.ValueText = Session.FormatInput(Spec.Id);
			Row.DisplayValue = Session.GetInputInDisplayUnit(Spec.Id).Get(0.0);
			Row.DisplayMin = BoundInDisplayUnit(Spec.bHasMin, Spec.Min, Spec.Unit, State->DisplayUnit);
			Row.DisplayMax = BoundInDisplayUnit(Spec.bHasMax, Spec.Max, Spec.Unit, State->DisplayUnit);
			for (const EPhysicaUnit Unit : Spec.DisplayUnits)
			{
				FPanelUnitOption& UnitOption = Row.Units.AddDefaulted_GetRef();
				UnitOption.Unit = Unit;
				UnitOption.Symbol = FText::FromString(Physica::Units::GetSymbol(Unit));
				UnitOption.bSelected = Unit == State->DisplayUnit;
			}
		}

		Model.bCanReset = true;
		switch (Session.GetState())
		{
		case EPhysicaSessionState::Succeeded:
			Model.Status = EPanelStatus::Succeeded;
			Model.StatusMessage = LOCTEXT("Succeeded", "Calculated from the values above. Change a value or press Run again.");
			Model.bCanRun = true;
			for (const FPhysicaExperimentOutput& Output : Mode.Outputs)
			{
				FPanelOutputRow& Row = Model.Outputs.AddDefaulted_GetRef();
				Row.Id = Output.Id;
				Row.Label = Session.GetOutputLabel(Output.Id);
				Row.ValueText = Session.FormatOutput(Output.Id);
			}
			Model.SubstitutedEquation = Session.FormatSubstitutedEquation();
			break;

		case EPhysicaSessionState::Failed:
		{
			const FPhysicaSessionProblem Problem = Session.GetLastProblem();
			Model.Status = EPanelStatus::Failed;
			Model.StatusMessage = Problem.HasProblem() ? Problem.Message
				: LOCTEXT("FailedNoDetail", "The calculation could not be completed. Check the values and press Run again.");
			MarkProblem(Model.Inputs, Problem);
			Model.bCanRun = !Session.CheckInputs().HasProblem();
			break;
		}

		case EPhysicaSessionState::NotRun:
		default:
		{
			const FPhysicaSessionProblem Problem = Session.CheckInputs();
			if (Problem.HasProblem())
			{
				Model.Status = EPanelStatus::InputProblem;
				Model.StatusMessage = Problem.Message;
				MarkProblem(Model.Inputs, Problem);
			}
			else
			{
				Model.Status = EPanelStatus::Ready;
				Model.StatusMessage = LOCTEXT("Ready", "Press Run to calculate.");
				Model.bCanRun = true;
			}
			break;
		}
		}
		return Model;
	}

	TArray<FTextRun> SplitExponents(const FString& Text)
	{
		TArray<FTextRun> Runs;
		FString Plain;
		auto IsSign = [](TCHAR C) { return C == TEXT('-') || C == TEXT('+') || C == TCHAR(0x2212); };
		int32 Index = 0;
		while (Index < Text.Len())
		{
			if (Text[Index] == TEXT('^'))
			{
				int32 End = Index + 1;
				if (End < Text.Len() && IsSign(Text[End]))
				{
					++End;
				}
				const int32 DigitsStart = End;
				while (End < Text.Len() && FChar::IsDigit(Text[End]))
				{
					++End;
				}
				if (End > DigitsStart)
				{
					if (!Plain.IsEmpty())
					{
						Runs.Add({ MoveTemp(Plain), false });
						Plain.Reset();
					}
					Runs.Add({ Text.Mid(Index + 1, End - Index - 1), true });
					Index = End;
					continue;
				}
			}
			Plain.AppendChar(Text[Index]);
			++Index;
		}
		if (!Plain.IsEmpty())
		{
			Runs.Add({ MoveTemp(Plain), false });
		}
		return Runs;
	}

	FExhibitPanelModel MakeUnavailablePanelModel(const FString& ExperimentId)
	{
		FExhibitPanelModel Model;
		Model.Title = FText::FromString(ExperimentId);
		Model.Status = EPanelStatus::Unavailable;
		Model.StatusMessage = LOCTEXT("Unavailable", "This experiment is not available yet.");
		return Model;
	}
}

#undef LOCTEXT_NAMESPACE
