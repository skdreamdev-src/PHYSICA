#include "PhysicaVisualization.h"
#include <cmath>

namespace Physica::Visualization
{
	namespace
	{
		double PowerOfTen(int32 Exponent)
		{
			return std::pow(10.0, static_cast<double>(Exponent));
		}

		/** Smallest of 1, 2, 5, 10 x 10^n that is >= Magnitude (with a tiny tolerance so exact values stay exact). */
		double NiceCeiling(double Magnitude, double& OutStep)
		{
			int32 Exponent = static_cast<int32>(std::floor(std::log10(Magnitude)));
			// Guard against log10 rounding next to exact powers of ten.
			if (PowerOfTen(Exponent) > Magnitude)
			{
				--Exponent;
			}
			const double Decade = PowerOfTen(Exponent);
			const double Mantissa = Magnitude / Decade;
			const double Tolerance = 1e-12;
			double Nice;
			if (Mantissa <= 1.0 + Tolerance)      { Nice = 1.0;  OutStep = 0.2; }
			else if (Mantissa <= 2.0 + Tolerance) { Nice = 2.0;  OutStep = 0.5; }
			else if (Mantissa <= 5.0 + Tolerance) { Nice = 5.0;  OutStep = 1.0; }
			else                                  { Nice = 10.0; OutStep = 2.0; }
			OutStep *= Decade;
			return Nice * Decade;
		}
	}

	FProportionalScale MakeProportionalScale(double Value, double ComparisonValue)
	{
		FProportionalScale Scale;
		const double Magnitude = FMath::IsFinite(Value) ? FMath::Abs(Value) : 0.0;
		const double ComparisonMagnitude = FMath::IsFinite(ComparisonValue) ? FMath::Abs(ComparisonValue) : 0.0;
		const double Largest = FMath::Max(Magnitude, ComparisonMagnitude);
		if (Largest <= 0.0)
		{
			return Scale;
		}

		double Step = 0.0;
		Scale.bHasValue = Magnitude > 0.0;
		Scale.bNegative = FMath::IsFinite(Value) && Value < 0.0;
		Scale.FullScale = NiceCeiling(Largest, Step);
		Scale.Fraction = FMath::Clamp(Magnitude / Scale.FullScale, 0.0, 1.0);
		Scale.ComparisonFraction = FMath::Clamp(ComparisonMagnitude / Scale.FullScale, 0.0, 1.0);

		const int32 NumSteps = FMath::RoundToInt32(Scale.FullScale / Step);
		for (int32 Index = 0; Index <= NumSteps; ++Index)
		{
			Scale.Ticks.Add(Index == NumSteps ? Scale.FullScale : Step * Index);
		}
		return Scale;
	}

	int32 MakeLitSegmentCount(const FProportionalScale& Scale, int32 NumSegments)
	{
		if (!Scale.bHasValue || NumSegments <= 0 || !FMath::IsFinite(Scale.Fraction))
		{
			return 0;
		}
		// Nearest whole segment, but never none for a non-zero value: an empty arc would read as "no energy".
		return FMath::Clamp(FMath::RoundToInt32(Scale.Fraction * NumSegments), 1, NumSegments);
	}

	FMassAccounting MakeMassAccounting(double InitialKg, double FinalKg, double ResolutionKg)
	{
		FMassAccounting Result;
		if (!FMath::IsFinite(InitialKg) || !FMath::IsFinite(FinalKg) || InitialKg <= 0.0 || FinalKg < 0.0)
		{
			return Result;
		}

		Result.bValid = true;
		Result.InitialFraction = 1.0;
		Result.FinalFraction = FinalKg / InitialKg;
		const double Difference = InitialKg - FinalKg;
		Result.DifferenceFraction = Difference / InitialKg;
		Result.bBelowResolution = FMath::Abs(Difference) <= FMath::Max(ResolutionKg, 0.0);

		const double AbsoluteFraction = FMath::Abs(Result.DifferenceFraction);
		if (!Result.bBelowResolution && AbsoluteFraction > 0.0 && AbsoluteFraction < 0.01)
		{
			// Magnify by the power of ten that brings the inset bar to between 10% and 100%.
			const int32 Exponent = static_cast<int32>(std::ceil(std::log10(0.1 / AbsoluteFraction)));
			Result.InsetMagnification = PowerOfTen(Exponent);
		}
		Result.InsetDifferenceFraction = Result.bBelowResolution ? 0.0 : Result.DifferenceFraction * Result.InsetMagnification;
		return Result;
	}

	double MakeBeamTiltDegrees(const FMassAccounting& Accounting, double MaxTiltDegrees)
	{
		if (!Accounting.bValid || Accounting.bBelowResolution || !FMath::IsFinite(MaxTiltDegrees) || MaxTiltDegrees <= 0.0)
		{
			return 0.0;
		}
		return FMath::Clamp(Accounting.DifferenceFraction, -1.0, 1.0) * MaxTiltDegrees;
	}

	TArray<FGraphPoint> MakeLinearGraph(double Slope, double XMax, int32 NumPoints)
	{
		TArray<FGraphPoint> Points;
		if (!FMath::IsFinite(Slope) || !FMath::IsFinite(XMax) || XMax <= 0.0)
		{
			return Points;
		}
		NumPoints = FMath::Clamp(NumPoints, 2, 256);
		for (int32 Index = 0; Index < NumPoints; ++Index)
		{
			const double X = Index == NumPoints - 1 ? XMax : XMax * Index / (NumPoints - 1);
			Points.Add({ X, Slope * X });
		}
		return Points;
	}
}
