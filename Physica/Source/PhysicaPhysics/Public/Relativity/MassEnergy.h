#pragma once

#include "CoreMinimal.h"

/**
 * Mass-energy relations for EXP-REL-001 (docs/experiments/EXP-REL-001_MASS_ENERGY_OBSERVATORY.md,
 * docs/08_SCIENTIFIC_VALIDATION.md).
 *
 * Two distinct quantities, never to be conflated in code or in the lesson:
 *  - Rest energy  E0 = m c^2 : the energy equivalent of an object's rest mass. It is not the
 *    energy any ordinary process could release.
 *  - Reaction energy  E_release = (m_initial - m_final) c^2 : the energy associated with a
 *    change in total rest mass, valid only when the masses account for every reactant and product.
 *
 * All values are SI (kg, J) and double precision. Constants come from PhysicaConstants.h.
 */
namespace Physica::Relativity
{
	enum class EMassEnergyError : uint8
	{
		None,
		NonFiniteMass,
		NegativeMass,
		/** The final mass is larger than the initial mass while only energy release is allowed. */
		FinalMassExceedsInitial,
		/** The result does not fit in a double. */
		ResultOverflow,
	};

	/** Stable lower_snake_case code used in data files and logs, e.g. "negative_mass". */
	PHYSICAPHYSICS_API const TCHAR* LexToString(EMassEnergyError Error);

	enum class EReactionSignConvention : uint8
	{
		/** Reject final > initial (EXP-REL-001 default "positive-release mode"). */
		PositiveReleaseOnly,
		/** Accept final > initial and report it as energy absorbed (negative E_release). */
		AllowEnergyInput,
	};

	enum class EReactionEnergyDirection : uint8
	{
		Released,
		NoChange,
		Absorbed,
	};

	struct FRestEnergyResult
	{
		EMassEnergyError Error = EMassEnergyError::None;
		double RestEnergyJ = 0.0;

		bool IsValid() const { return Error == EMassEnergyError::None; }
	};

	struct FReactionEnergyResult
	{
		EMassEnergyError Error = EMassEnergyError::None;
		/** m_initial - m_final. Positive when mass decreases. */
		double MassDefectKg = 0.0;
		/** MassDefectKg * c^2. Negative only under AllowEnergyInput (energy absorbed). */
		double EnergyReleasedJ = 0.0;
		EReactionEnergyDirection Direction = EReactionEnergyDirection::NoChange;
		/**
		 * Approximate bound on floating-point error in MassDefectKg (machine epsilon times the
		 * larger mass). Differences at or below this are not numerically meaningful.
		 */
		double MassResolutionKg = 0.0;

		bool IsValid() const { return Error == EMassEnergyError::None; }

		/** True when |MassDefectKg| is within MassResolutionKg, so the UI should say the difference is below numerical resolution. */
		bool IsBelowNumericalResolution() const { return FMath::Abs(MassDefectKg) <= MassResolutionKg; }
	};

	/** E0 = m c^2. Requires finite m >= 0. Negative zero is treated as zero. */
	PHYSICAPHYSICS_API FRestEnergyResult ComputeRestEnergy(double RestMassKg);

	/** E_release = (m_initial - m_final) c^2. Both masses must be finite and >= 0. */
	PHYSICAPHYSICS_API FReactionEnergyResult ComputeReactionEnergy(
		double InitialMassKg,
		double FinalMassKg,
		EReactionSignConvention Convention = EReactionSignConvention::PositiveReleaseOnly);
}
