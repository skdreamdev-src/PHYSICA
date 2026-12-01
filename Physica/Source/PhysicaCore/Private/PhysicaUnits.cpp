#include "PhysicaUnits.h"
#include "Math/UnrealMathUtility.h"

namespace Physica::Units
{
	namespace
	{
		// Order must match EPhysicaUnit; checked at compile time below.
		constexpr FPhysicaUnitInfo GPhysicaUnitTable[] =
		{
			{ EPhysicaUnit::Dimensionless,      EPhysicaQuantity::Dimensionless, TEXT("1"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Kilogram,           EPhysicaQuantity::Mass,          TEXT("kg"),      1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Gram,               EPhysicaQuantity::Mass,          TEXT("g"),       1.0,   1e3,   0.0 },
			{ EPhysicaUnit::Milligram,          EPhysicaQuantity::Mass,          TEXT("mg"),      1.0,   1e6,   0.0 },
			{ EPhysicaUnit::Tonne,              EPhysicaQuantity::Mass,          TEXT("t"),       1e3,   1.0,   0.0 },
			{ EPhysicaUnit::Joule,              EPhysicaQuantity::Energy,        TEXT("J"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Kilojoule,          EPhysicaQuantity::Energy,        TEXT("kJ"),      1e3,   1.0,   0.0 },
			{ EPhysicaUnit::Megajoule,          EPhysicaQuantity::Energy,        TEXT("MJ"),      1e6,   1.0,   0.0 },
			{ EPhysicaUnit::Gigajoule,          EPhysicaQuantity::Energy,        TEXT("GJ"),      1e9,   1.0,   0.0 },
			{ EPhysicaUnit::Terajoule,          EPhysicaQuantity::Energy,        TEXT("TJ"),      1e12,  1.0,   0.0 },
			{ EPhysicaUnit::Petajoule,          EPhysicaQuantity::Energy,        TEXT("PJ"),      1e15,  1.0,   0.0 },
			{ EPhysicaUnit::Exajoule,           EPhysicaQuantity::Energy,        TEXT("EJ"),      1e18,  1.0,   0.0 },
			{ EPhysicaUnit::MetrePerSecond,     EPhysicaQuantity::Velocity,      TEXT("m/s"),     1.0,   1.0,   0.0 },
			{ EPhysicaUnit::KilometrePerSecond, EPhysicaQuantity::Velocity,      TEXT("km/s"),    1e3,   1.0,   0.0 },
			{ EPhysicaUnit::KilometrePerHour,   EPhysicaQuantity::Velocity,      TEXT("km/h"),    1e3,   3.6e3, 0.0 },
			{ EPhysicaUnit::Second,             EPhysicaQuantity::Time,          TEXT("s"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Millisecond,        EPhysicaQuantity::Time,          TEXT("ms"),      1.0,   1e3,   0.0 },
			{ EPhysicaUnit::Minute,             EPhysicaQuantity::Time,          TEXT("min"),     60.0,  1.0,   0.0 },
			{ EPhysicaUnit::Hour,               EPhysicaQuantity::Time,          TEXT("h"),       3.6e3, 1.0,   0.0 },
			{ EPhysicaUnit::Kelvin,             EPhysicaQuantity::Temperature,   TEXT("K"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::DegreeCelsius,      EPhysicaQuantity::Temperature,   TEXT("\u00B0C"), 1.0,   1.0,   273.15 },
			// Symbols below are ASCII on purpose: look-alike Unicode (micro, ohm, middle dot) parses unreliably.
			{ EPhysicaUnit::Metre,              EPhysicaQuantity::Length,        TEXT("m"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Millimetre,         EPhysicaQuantity::Length,        TEXT("mm"),      1.0,   1e3,   0.0 },
			{ EPhysicaUnit::Nanometre,          EPhysicaQuantity::Length,        TEXT("nm"),      1.0,   1e9,   0.0 },
			{ EPhysicaUnit::Kilometre,          EPhysicaQuantity::Length,        TEXT("km"),      1e3,   1.0,   0.0 },
			// IAU 2012 Resolution B2: 1 au = 149 597 870 700 m exactly.
			{ EPhysicaUnit::AstronomicalUnit,   EPhysicaQuantity::Length,        TEXT("au"),      149597870700.0, 1.0, 0.0 },
			// IAU: light-year = c x one Julian year = 9 460 730 472 580 800 m exactly (representable as a double).
			{ EPhysicaUnit::LightYear,          EPhysicaQuantity::Length,        TEXT("ly"),      9460730472580800.0, 1.0, 0.0 },
			{ EPhysicaUnit::Day,                EPhysicaQuantity::Time,          TEXT("d"),       86400.0, 1.0, 0.0 },
			// Julian year: 365.25 d = 31 557 600 s exactly (the year used to define the light-year).
			{ EPhysicaUnit::JulianYear,         EPhysicaQuantity::Time,          TEXT("yr"),      31557600.0, 1.0, 0.0 },
			{ EPhysicaUnit::Radian,             EPhysicaQuantity::Angle,         TEXT("rad"),     1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Degree,             EPhysicaQuantity::Angle,         TEXT("deg"),     UE_DOUBLE_PI, 180.0, 0.0 },
			{ EPhysicaUnit::Volt,               EPhysicaQuantity::Voltage,       TEXT("V"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Ampere,             EPhysicaQuantity::Current,       TEXT("A"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Milliampere,        EPhysicaQuantity::Current,       TEXT("mA"),      1.0,   1e3,   0.0 },
			{ EPhysicaUnit::Ohm,                EPhysicaQuantity::Resistance,    TEXT("ohm"),     1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Kiloohm,            EPhysicaQuantity::Resistance,    TEXT("kohm"),    1e3,   1.0,   0.0 },
			{ EPhysicaUnit::Watt,               EPhysicaQuantity::Power,         TEXT("W"),       1.0,   1.0,   0.0 },
			{ EPhysicaUnit::JoulePerKilogramKelvin, EPhysicaQuantity::SpecificHeatCapacity, TEXT("J/(kg K)"), 1.0, 1.0, 0.0 },
			{ EPhysicaUnit::JoulePerKelvin,     EPhysicaQuantity::Entropy,       TEXT("J/K"),     1.0,   1.0,   0.0 },
			{ EPhysicaUnit::KilogramMetrePerSecond, EPhysicaQuantity::Momentum,  TEXT("kg m/s"),  1.0,   1.0,   0.0 },
			{ EPhysicaUnit::Becquerel,          EPhysicaQuantity::Activity,      TEXT("Bq"),      1.0,   1.0,   0.0 },
			{ EPhysicaUnit::WattPerKelvin,      EPhysicaQuantity::ThermalConductance, TEXT("W/K"), 1.0, 1.0,   0.0 },
		};

		constexpr bool IsUnitTableInEnumOrder()
		{
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(GPhysicaUnitTable); ++Index)
			{
				if (static_cast<int32>(GPhysicaUnitTable[Index].Unit) != Index)
				{
					return false;
				}
			}
			return UE_ARRAY_COUNT(GPhysicaUnitTable) == static_cast<int32>(EPhysicaUnit::Count);
		}
		static_assert(IsUnitTableInEnumOrder(), "GPhysicaUnitTable must list every EPhysicaUnit in enum order.");

		TOptional<double> FiniteOrUnset(double Value)
		{
			return FMath::IsFinite(Value) ? TOptional<double>(Value) : TOptional<double>();
		}
	}

	const FPhysicaUnitInfo& GetInfo(EPhysicaUnit Unit)
	{
		const int32 Index = static_cast<int32>(Unit);
		if (!ensureMsgf(Index >= 0 && Index < UE_ARRAY_COUNT(GPhysicaUnitTable), TEXT("Invalid EPhysicaUnit %d"), Index))
		{
			return GPhysicaUnitTable[0];
		}
		return GPhysicaUnitTable[Index];
	}

	EPhysicaQuantity GetQuantity(EPhysicaUnit Unit)
	{
		return GetInfo(Unit).Quantity;
	}

	const TCHAR* GetSymbol(EPhysicaUnit Unit)
	{
		return GetInfo(Unit).Symbol;
	}

	EPhysicaUnit GetSIUnit(EPhysicaQuantity Quantity)
	{
		switch (Quantity)
		{
		case EPhysicaQuantity::Mass:        return EPhysicaUnit::Kilogram;
		case EPhysicaQuantity::Energy:      return EPhysicaUnit::Joule;
		case EPhysicaQuantity::Velocity:    return EPhysicaUnit::MetrePerSecond;
		case EPhysicaQuantity::Time:        return EPhysicaUnit::Second;
		case EPhysicaQuantity::Temperature: return EPhysicaUnit::Kelvin;
		case EPhysicaQuantity::Length:      return EPhysicaUnit::Metre;
		case EPhysicaQuantity::Angle:       return EPhysicaUnit::Radian;
		case EPhysicaQuantity::Voltage:     return EPhysicaUnit::Volt;
		case EPhysicaQuantity::Current:     return EPhysicaUnit::Ampere;
		case EPhysicaQuantity::Resistance:  return EPhysicaUnit::Ohm;
		case EPhysicaQuantity::Power:       return EPhysicaUnit::Watt;
		case EPhysicaQuantity::SpecificHeatCapacity: return EPhysicaUnit::JoulePerKilogramKelvin;
		case EPhysicaQuantity::Entropy:     return EPhysicaUnit::JoulePerKelvin;
		case EPhysicaQuantity::Momentum:    return EPhysicaUnit::KilogramMetrePerSecond;
		case EPhysicaQuantity::Activity:    return EPhysicaUnit::Becquerel;
		case EPhysicaQuantity::ThermalConductance: return EPhysicaUnit::WattPerKelvin;
		case EPhysicaQuantity::Dimensionless:
		default:                            return EPhysicaUnit::Dimensionless;
		}
	}

	bool IsSIUnit(EPhysicaUnit Unit)
	{
		return Unit == GetSIUnit(GetQuantity(Unit));
	}

	bool TryParseSymbol(FStringView Symbol, EPhysicaUnit& OutUnit)
	{
		for (const FPhysicaUnitInfo& Info : GPhysicaUnitTable)
		{
			if (Symbol.Equals(Info.Symbol, ESearchCase::CaseSensitive))
			{
				OutUnit = Info.Unit;
				return true;
			}
		}
		return false;
	}

	TOptional<double> ToSI(double Value, EPhysicaUnit From)
	{
		if (!FMath::IsFinite(Value))
		{
			return {};
		}
		const FPhysicaUnitInfo& Info = GetInfo(From);
		return FiniteOrUnset(Value * Info.Multiplier / Info.Divisor + Info.Offset);
	}

	TOptional<double> FromSI(double ValueSI, EPhysicaUnit To)
	{
		if (!FMath::IsFinite(ValueSI))
		{
			return {};
		}
		const FPhysicaUnitInfo& Info = GetInfo(To);
		return FiniteOrUnset((ValueSI - Info.Offset) * Info.Divisor / Info.Multiplier);
	}

	TOptional<double> Convert(double Value, EPhysicaUnit From, EPhysicaUnit To)
	{
		if (GetQuantity(From) != GetQuantity(To) || !FMath::IsFinite(Value))
		{
			return {};
		}
		if (From == To)
		{
			return Value;
		}
		const TOptional<double> ValueSI = ToSI(Value, From);
		return ValueSI.IsSet() ? FromSI(ValueSI.GetValue(), To) : TOptional<double>();
	}
}
