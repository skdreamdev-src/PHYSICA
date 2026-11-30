#include "PhysicaExperimentTypes.h"

const FPhysicaExperimentInput* FPhysicaExperimentMode::FindInput(FName InputId) const
{
	return Inputs.FindByPredicate([InputId](const FPhysicaExperimentInput& Input) { return Input.Id == InputId; });
}

const FPhysicaExperimentOutput* FPhysicaExperimentMode::FindOutput(FName OutputId) const
{
	return Outputs.FindByPredicate([OutputId](const FPhysicaExperimentOutput& Output) { return Output.Id == OutputId; });
}

const FPhysicaExperimentMode* FPhysicaExperimentDefinition::FindMode(FName ModeId) const
{
	return Modes.FindByPredicate([ModeId](const FPhysicaExperimentMode& Mode) { return Mode.Id == ModeId; });
}

namespace Physica::Experiments
{
	const TCHAR* GetFidelityLabel(EPhysicaFidelity Fidelity)
	{
		switch (Fidelity)
		{
		case EPhysicaFidelity::ScientificallyAccurateModel: return TEXT("Scientifically Accurate Model");
		case EPhysicaFidelity::SimplifiedEducationalModel:  return TEXT("Simplified Educational Model");
		case EPhysicaFidelity::IllustrativeVisualization:   return TEXT("Illustrative Visualization");
		default:                                            return TEXT("Unknown");
		}
	}

	bool TryParseFidelityLabel(FStringView Label, EPhysicaFidelity& OutFidelity)
	{
		for (const EPhysicaFidelity Candidate : { EPhysicaFidelity::ScientificallyAccurateModel, EPhysicaFidelity::SimplifiedEducationalModel, EPhysicaFidelity::IllustrativeVisualization })
		{
			if (Label.Equals(GetFidelityLabel(Candidate), ESearchCase::CaseSensitive))
			{
				OutFidelity = Candidate;
				return true;
			}
		}
		return false;
	}
}
