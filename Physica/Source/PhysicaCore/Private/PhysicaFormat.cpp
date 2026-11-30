#include "PhysicaFormat.h"
#include "Internationalization/Text.h"
#include "Math/UnrealMathUtility.h"
#include <cmath>

#define LOCTEXT_NAMESPACE "PhysicaFormat"

namespace Physica::Format
{
	namespace
	{
		// Every power of ten from 1e0 to 1e22 is exactly representable as a double.
		constexpr double GExactPowersOfTen[] =
		{
			1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
			1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22,
		};
		constexpr int32 MaxExactPowerOfTen = 22;
		static_assert(MaxSignificantFigures < MaxExactPowerOfTen, "Digit bounds must use exact powers of ten.");

		/**
		 * Returns Value * 10^Exponent. Negative exponents divide by an exact power of ten
		 * rather than multiplying by an inexact one; very large exponents are applied in
		 * exact steps so intermediate values stay finite.
		 */
		double ScaleByPowerOfTen(double Value, int32 Exponent)
		{
			while (Exponent > MaxExactPowerOfTen)
			{
				Value *= GExactPowersOfTen[MaxExactPowerOfTen];
				Exponent -= MaxExactPowerOfTen;
			}
			while (Exponent < -MaxExactPowerOfTen)
			{
				Value /= GExactPowersOfTen[MaxExactPowerOfTen];
				Exponent += MaxExactPowerOfTen;
			}
			return Exponent >= 0 ? Value * GExactPowersOfTen[Exponent] : Value / GExactPowersOfTen[-Exponent];
		}

		double RoundedDigits(double Magnitude, int32 SigFigs, int32 Exponent)
		{
			return std::round(ScaleByPowerOfTen(Magnitude, (SigFigs - 1) - Exponent));
		}
	}

	double FScientificParts::ToDouble() const
	{
		if (Digits == 0 || SignificantFigures <= 0)
		{
			return 0.0;
		}
		const double Magnitude = ScaleByPowerOfTen(static_cast<double>(Digits), Exponent - (SignificantFigures - 1));
		return bNegative ? -Magnitude : Magnitude;
	}

	double FScientificParts::Mantissa() const
	{
		if (Digits == 0 || SignificantFigures <= 0)
		{
			return 0.0;
		}
		const double Magnitude = static_cast<double>(Digits) / GExactPowersOfTen[SignificantFigures - 1];
		return bNegative ? -Magnitude : Magnitude;
	}

	bool ToScientificParts(double Value, int32 SigFigs, FScientificParts& Out)
	{
		Out = FScientificParts();
		if (!FMath::IsFinite(Value))
		{
			return false;
		}

		SigFigs = FMath::Clamp(SigFigs, MinSignificantFigures, MaxSignificantFigures);
		Out.SignificantFigures = SigFigs;

		// +0 and -0 both format as unsigned zero.
		if (Value == 0.0)
		{
			return true;
		}

		Out.bNegative = Value < 0.0;
		const double Magnitude = FMath::Abs(Value);
		const double Lower = GExactPowersOfTen[SigFigs - 1];
		const double Upper = GExactPowersOfTen[SigFigs];

		int32 Exponent = static_cast<int32>(std::floor(std::log10(Magnitude)));
		double Digits = RoundedDigits(Magnitude, SigFigs, Exponent);

		// log10 can be off by one next to exact powers of ten; correct and re-round.
		if (Digits >= Upper)
		{
			++Exponent;
			Digits = RoundedDigits(Magnitude, SigFigs, Exponent);
		}
		else if (Digits < Lower)
		{
			--Exponent;
			Digits = RoundedDigits(Magnitude, SigFigs, Exponent);
		}

		// Rounding up can carry into an extra digit, e.g. 9.9996 -> 10.00 at 4 figures.
		if (Digits >= Upper)
		{
			Digits = Lower;
			++Exponent;
		}

		Out.Digits = static_cast<int64>(Digits);
		Out.Exponent = Exponent;
		return true;
	}

	double RoundToSignificantFigures(double Value, int32 SigFigs)
	{
		FScientificParts Parts;
		return ToScientificParts(Value, SigFigs, Parts) ? Parts.ToDouble() : Value;
	}

	FString ToInvariantScientificString(double Value, int32 SigFigs)
	{
		if (FMath::IsNaN(Value))
		{
			return TEXT("NaN");
		}
		if (!FMath::IsFinite(Value))
		{
			return Value > 0.0 ? TEXT("Infinity") : TEXT("-Infinity");
		}

		FScientificParts Parts;
		ToScientificParts(Value, SigFigs, Parts);
		if (Parts.Digits == 0)
		{
			return TEXT("0");
		}

		const FString DigitText = FString::Printf(TEXT("%lld"), Parts.Digits);
		FString Result = Parts.bNegative ? TEXT("-") : TEXT("");
		Result += DigitText.Left(1);
		if (DigitText.Len() > 1)
		{
			Result += TEXT(".");
			Result += DigitText.Mid(1);
		}
		Result += FString::Printf(TEXT("e%d"), Parts.Exponent);
		return Result;
	}

	FText FormatQuantity(double Value, EPhysicaUnit Unit, int32 SigFigs, const FCulturePtr& Culture)
	{
		FText NumberText;
		FScientificParts Parts;
		if (!ToScientificParts(Value, SigFigs, Parts))
		{
			NumberText = LOCTEXT("NotFinite", "(not a finite number)");
		}
		else if (Parts.Digits == 0)
		{
			NumberText = FText::AsNumber(0, nullptr, Culture);
		}
		else
		{
			const double Rounded = Parts.ToDouble();
			const double RoundedMagnitude = FMath::Abs(Rounded);
			if (RoundedMagnitude >= PlainNotationMin && RoundedMagnitude < PlainNotationMax)
			{
				const int32 FractionalDigits = FMath::Max(0, (Parts.SignificantFigures - 1) - Parts.Exponent);
				FNumberFormattingOptions Options;
				Options.SetUseGrouping(true).SetMinimumFractionalDigits(FractionalDigits).SetMaximumFractionalDigits(FractionalDigits);
				NumberText = FText::AsNumber(Rounded, &Options, Culture);
			}
			else
			{
				const int32 FractionalDigits = Parts.SignificantFigures - 1;
				FNumberFormattingOptions Options;
				Options.SetUseGrouping(false).SetMinimumFractionalDigits(FractionalDigits).SetMaximumFractionalDigits(FractionalDigits);

				FFormatNamedArguments Args;
				Args.Add(TEXT("Mantissa"), FText::AsNumber(Parts.Mantissa(), &Options, Culture));
				Args.Add(TEXT("Exponent"), FText::AsCultureInvariant(FString::FromInt(Parts.Exponent)));
				NumberText = FText::Format(LOCTEXT("ScientificNumber", "{Mantissa} \u00D7 10^{Exponent}"), Args);
			}
		}

		if (Unit == EPhysicaUnit::Dimensionless)
		{
			return NumberText;
		}

		FFormatNamedArguments Args;
		Args.Add(TEXT("Number"), NumberText);
		Args.Add(TEXT("Unit"), FText::AsCultureInvariant(Units::GetSymbol(Unit)));
		return FText::Format(LOCTEXT("QuantityWithUnit", "{Number} {Unit}"), Args);
	}
}

#undef LOCTEXT_NAMESPACE
