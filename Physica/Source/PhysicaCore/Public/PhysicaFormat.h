#pragma once

#include "CoreMinimal.h"
#include "PhysicaUnits.h"

/**
 * Display formatting for scientific values. Formatting never changes a stored
 * calculation value; it only produces text (docs/07 "Scientific calculation policy").
 */
namespace Physica::Format
{
	inline constexpr int32 MinSignificantFigures = 1;
	inline constexpr int32 MaxSignificantFigures = 15;

	/** Values whose rounded magnitude is in [PlainNotationMin, PlainNotationMax) are shown without an exponent. */
	inline constexpr double PlainNotationMin = 1e-3;
	inline constexpr double PlainNotationMax = 1e6;

	/**
	 * Value = Sign * Digits * 10^(Exponent - (SignificantFigures - 1)).
	 * Digits holds exactly SignificantFigures decimal digits (e.g. 8988 for 8.988e13 at 4
	 * significant figures), so text can be built without re-rounding. Zero has Digits 0.
	 */
	struct FScientificParts
	{
		bool bNegative = false;
		int64 Digits = 0;
		int32 Exponent = 0;
		int32 SignificantFigures = 0;

		/** The rounded value as a double, e.g. 8.988e13. */
		PHYSICACORE_API double ToDouble() const;
		/** The mantissa as a double in [1, 10), e.g. 8.988. Zero for zero. */
		PHYSICACORE_API double Mantissa() const;
	};

	/** Rounds half away from zero. SigFigs is clamped to [Min, Max]. Returns false for NaN/infinity. */
	PHYSICACORE_API bool ToScientificParts(double Value, int32 SigFigs, FScientificParts& Out);

	/** Returns Value unchanged when it is not finite. */
	PHYSICACORE_API double RoundToSignificantFigures(double Value, int32 SigFigs);

	/** Culture-invariant text for logs, reports and tests, e.g. "8.988e13", "-1.50e-3", "0". */
	PHYSICACORE_API FString ToInvariantScientificString(double Value, int32 SigFigs);

	/**
	 * Learner-facing text such as "8.988 \u00D7 10^13 J" or "0.5000 kg", using Culture (or the
	 * current culture) for the decimal separator and digit grouping. UI that can draw a raised
	 * exponent should use ToScientificParts instead of the "^" form.
	 */
	PHYSICACORE_API FText FormatQuantity(double Value, EPhysicaUnit Unit, int32 SigFigs, const FCulturePtr& Culture = nullptr);
}
