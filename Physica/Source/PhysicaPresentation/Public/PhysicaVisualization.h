#pragma once

#include "CoreMinimal.h"

/**
 * Data mappings behind exhibit visuals (backlog P2-006). Effects and widgets draw exactly
 * these numbers, so "visual logic matches computed data" can be tested without a GPU.
 * Rules from EXP-REL-001: the arc is proportional on a labelled scale; mass accounting
 * always shows the final mass (nothing "vanishes"); magnified views are labelled.
 */
namespace Physica::Visualization
{
	/** A proportional gauge on a "nice" full scale (1, 2 or 5 x 10^n) so the scale label is readable. */
	struct FProportionalScale
	{
		/** False for zero or non-finite values: draw an empty gauge with no scale label. */
		bool bHasValue = false;
		/** True when the value is negative (e.g. energy absorbed); the gauge shows |value| with a direction label. */
		bool bNegative = false;
		double FullScale = 0.0;
		/** |Value| / FullScale, in [0, 1]. */
		double Fraction = 0.0;
		/** Optional comparison value on the same scale, e.g. reaction energy against rest energy. */
		double ComparisonFraction = 0.0;
		/** Evenly spaced tick values from 0 to FullScale inclusive. */
		TArray<double> Ticks;
	};

	/** Builds a shared scale for Value and an optional ComparisonValue (the larger magnitude sets the scale). */
	PHYSICAPRESENTATION_API FProportionalScale MakeProportionalScale(double Value, double ComparisonValue = 0.0);

	/** Bars for the reaction balance: initial, final and the difference, all relative to the initial mass. */
	struct FMassAccounting
	{
		bool bValid = false;
		double InitialFraction = 0.0;
		double FinalFraction = 0.0;
		/** (initial - final) / initial; negative when final exceeds initial. */
		double DifferenceFraction = 0.0;
		/**
		 * When the difference is under 1% of the initial mass it is unreadable at full scale, so an
		 * inset shows it magnified by this power of ten. Always labelled (e.g. "x1000") in the UI.
		 */
		double InsetMagnification = 1.0;
		double InsetDifferenceFraction = 0.0;
		/** The difference is within floating-point resolution; show "below numerical resolution", not a bar. */
		bool bBelowResolution = false;
	};

	PHYSICAPRESENTATION_API FMassAccounting MakeMassAccounting(double InitialKg, double FinalKg, double ResolutionKg);

	struct FGraphPoint
	{
		double X = 0.0;
		double Y = 0.0;
	};

	/** Points of y = Slope * x for x in [0, XMax], for the "energy is linear in mass" graph. NumPoints is clamped to [2, 256]. */
	PHYSICAPRESENTATION_API TArray<FGraphPoint> MakeLinearGraph(double Slope, double XMax, int32 NumPoints);
}
