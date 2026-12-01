#include "PhysicaPlainLanguage.h"
#include "PhysicaFormat.h"

#define LOCTEXT_NAMESPACE "PhysicaPlainLanguage"

namespace Physica::Plain
{
	namespace
	{
		FText PlainNumber(double Rounded)
		{
			FNumberFormattingOptions Options;
			Options.MaximumFractionalDigits = 6;
			return FText::AsNumber(Rounded, &Options);
		}
	}

	FText NumberInWords(double Value)
	{
		if (!FMath::IsFinite(Value))
		{
			return FText::GetEmpty();
		}
		const double Rounded = Physica::Format::RoundToSignificantFigures(Value, 2);
		const double Magnitude = FMath::Abs(Rounded);
		if (Magnitude < 1e6)
		{
			return PlainNumber(Rounded);
		}
		struct FScale { double Size; FText Name; };
		const FScale Scales[] = {
			{ 1e18, LOCTEXT("Quintillion", "quintillion") },
			{ 1e15, LOCTEXT("Quadrillion", "quadrillion") },
			{ 1e12, LOCTEXT("Trillion", "trillion") },
			{ 1e9, LOCTEXT("Billion", "billion") },
			{ 1e6, LOCTEXT("Million", "million") },
		};
		if (Magnitude >= 1e21)
		{
			return Physica::Format::FormatQuantity(Value, EPhysicaUnit::Dimensionless, 2);
		}
		for (const FScale& Scale : Scales)
		{
			if (Magnitude >= Scale.Size)
			{
				// Rounded is already two significant figures, so the mantissa is exact enough to print.
				return FText::Format(LOCTEXT("Scaled", "{0} {1}"), PlainNumber(Physica::Format::RoundToSignificantFigures(Rounded / Scale.Size, 2)), Scale.Name);
			}
		}
		return PlainNumber(Rounded);
	}

	FText DescribeDuration(double Seconds)
	{
		if (!FMath::IsFinite(Seconds) || Seconds < 0.0)
		{
			return FText::GetEmpty();
		}
		const double Years = Seconds / SecondsPerYear;
		const double Days = Seconds / 86400.0;
		const double Hours = Seconds / 3600.0;
		const double Minutes = Seconds / 60.0;
		if (Years >= 1.0)
		{
			return FText::Format(LOCTEXT("Years", "about {0} {1}|plural(one=year,other=years)"), NumberInWords(Years), Physica::Format::RoundToSignificantFigures(Years, 2));
		}
		if (Days >= 1.0)
		{
			return FText::Format(LOCTEXT("Days", "about {0} {1}|plural(one=day,other=days)"), NumberInWords(Days), Physica::Format::RoundToSignificantFigures(Days, 2));
		}
		if (Hours >= 1.0)
		{
			return FText::Format(LOCTEXT("Hours", "about {0} {1}|plural(one=hour,other=hours)"), NumberInWords(Hours), Physica::Format::RoundToSignificantFigures(Hours, 2));
		}
		if (Minutes >= 1.0)
		{
			return FText::Format(LOCTEXT("Minutes", "about {0} {1}|plural(one=minute,other=minutes)"), NumberInWords(Minutes), Physica::Format::RoundToSignificantFigures(Minutes, 2));
		}
		return FText::Format(LOCTEXT("Seconds", "about {0} {1}|plural(one=second,other=seconds)"), NumberInWords(Seconds), Physica::Format::RoundToSignificantFigures(Seconds, 2));
	}

	TArray<FText> DescribeEnergy(double EnergyJ)
	{
		TArray<FText> Lines;
		if (!FMath::IsFinite(EnergyJ) || EnergyJ <= 0.0)
		{
			return Lines;
		}
		Lines.Add(FText::Format(LOCTEXT("Joules", "That is about {0} joules of energy."), NumberInWords(EnergyJ)));
		Lines.Add(FText::Format(LOCTEXT("Electricity", "As electricity, it would be about {0} kilowatt-hours."), NumberInWords(EnergyJ / JoulesPerKilowattHour)));
		Lines.Add(FText::Format(LOCTEXT("Bulb", "It could keep a 10-watt LED bulb lit for {0}."), DescribeDuration(EnergyJ / LedBulbWatts)));
		return Lines;
	}
}

#undef LOCTEXT_NAMESPACE
