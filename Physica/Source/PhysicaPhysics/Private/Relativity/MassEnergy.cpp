#include "Relativity/MassEnergy.h"
#include "PhysicaConstants.h"

namespace Physica::Relativity
{
	namespace
	{
		EMassEnergyError ValidateMass(double MassKg)
		{
			if (!FMath::IsFinite(MassKg))
			{
				return EMassEnergyError::NonFiniteMass;
			}
			if (MassKg < 0.0)
			{
				return EMassEnergyError::NegativeMass;
			}
			return EMassEnergyError::None;
		}
	}

	const TCHAR* LexToString(EMassEnergyError Error)
	{
		switch (Error)
		{
		case EMassEnergyError::None:                    return TEXT("none");
		case EMassEnergyError::NonFiniteMass:           return TEXT("non_finite_mass");
		case EMassEnergyError::NegativeMass:            return TEXT("negative_mass");
		case EMassEnergyError::FinalMassExceedsInitial: return TEXT("final_mass_exceeds_initial");
		case EMassEnergyError::ResultOverflow:          return TEXT("result_overflow");
		default:                                        return TEXT("unknown");
		}
	}

	FRestEnergyResult ComputeRestEnergy(double RestMassKg)
	{
		FRestEnergyResult Result;
		Result.Error = ValidateMass(RestMassKg);
		if (!Result.IsValid())
		{
			return Result;
		}

		// "+ 0.0" turns a -0.0 input into +0.0 so the display never shows "-0 J".
		const double EnergyJ = (RestMassKg + 0.0) * Constants::SpeedOfLightSquaredM2PerS2;
		if (!FMath::IsFinite(EnergyJ))
		{
			Result.Error = EMassEnergyError::ResultOverflow;
			return Result;
		}
		Result.RestEnergyJ = EnergyJ;
		return Result;
	}

	FReactionEnergyResult ComputeReactionEnergy(double InitialMassKg, double FinalMassKg, EReactionSignConvention Convention)
	{
		FReactionEnergyResult Result;

		Result.Error = ValidateMass(InitialMassKg);
		if (Result.IsValid())
		{
			Result.Error = ValidateMass(FinalMassKg);
		}
		if (!Result.IsValid())
		{
			return Result;
		}

		if (FinalMassKg > InitialMassKg && Convention == EReactionSignConvention::PositiveReleaseOnly)
		{
			Result.Error = EMassEnergyError::FinalMassExceedsInitial;
			return Result;
		}

		// Both inputs are finite and non-negative, so the difference cannot overflow.
		const double MassDefectKg = (InitialMassKg - FinalMassKg) + 0.0;
		const double EnergyJ = MassDefectKg * Constants::SpeedOfLightSquaredM2PerS2;
		if (!FMath::IsFinite(EnergyJ))
		{
			Result.Error = EMassEnergyError::ResultOverflow;
			return Result;
		}

		Result.MassDefectKg = MassDefectKg;
		Result.EnergyReleasedJ = EnergyJ;
		Result.MassResolutionKg = DBL_EPSILON * FMath::Max(InitialMassKg, FinalMassKg);
		Result.Direction = MassDefectKg > 0.0 ? EReactionEnergyDirection::Released
			: MassDefectKg < 0.0 ? EReactionEnergyDirection::Absorbed
			: EReactionEnergyDirection::NoChange;
		return Result;
	}
}
