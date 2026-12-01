#pragma once

#include "CoreMinimal.h"
#include "PhysicaUnits.generated.h"

/** The physical quantity a unit measures. Conversion is only defined within one quantity. */
UENUM(BlueprintType)
enum class EPhysicaQuantity : uint8
{
	Dimensionless,
	Mass,
	Energy,
	Velocity,
	Time,
	Temperature,
	Length,
	Angle,
	Voltage,
	Current,
	Resistance,
	Power,
	SpecificHeatCapacity,
	Entropy,
	Momentum,
	Activity,
	ThermalConductance,
};

/**
 * Units known to Physica. Calculations always run in the SI unit of the quantity
 * (kg, J, m/s, s, K); every other unit exists for input and display only.
 */
UENUM(BlueprintType)
enum class EPhysicaUnit : uint8
{
	Dimensionless,
	Kilogram,
	Gram,
	Milligram,
	Tonne,
	Joule,
	Kilojoule,
	Megajoule,
	Gigajoule,
	Terajoule,
	Petajoule,
	Exajoule,
	MetrePerSecond,
	KilometrePerSecond,
	KilometrePerHour,
	Second,
	Millisecond,
	Minute,
	Hour,
	Kelvin,
	DegreeCelsius,
	Metre,
	Millimetre,
	Nanometre,
	Kilometre,
	AstronomicalUnit,
	LightYear,
	Day,
	JulianYear,
	Radian,
	Degree,
	Volt,
	Ampere,
	Milliampere,
	Ohm,
	Kiloohm,
	Watt,
	JoulePerKilogramKelvin,
	JoulePerKelvin,
	KilogramMetrePerSecond,
	Becquerel,
	WattPerKelvin,

	Count UMETA(Hidden)
};

/**
 * Conversion data for one unit: ValueSI = Value * Multiplier / Divisor + Offset.
 * Multiplier and Divisor are exact powers of ten or small integers so that common
 * conversions (g -> kg, ms -> s) are a single correctly rounded operation.
 */
struct FPhysicaUnitInfo
{
	EPhysicaUnit Unit;
	EPhysicaQuantity Quantity;
	/** Symbol used in data files and on screen, e.g. "kg", "km/h", "\u00B0C". "1" for dimensionless. */
	const TCHAR* Symbol;
	double Multiplier;
	double Divisor;
	double Offset;
};

namespace Physica::Units
{
	PHYSICACORE_API const FPhysicaUnitInfo& GetInfo(EPhysicaUnit Unit);
	PHYSICACORE_API EPhysicaQuantity GetQuantity(EPhysicaUnit Unit);
	PHYSICACORE_API const TCHAR* GetSymbol(EPhysicaUnit Unit);
	PHYSICACORE_API EPhysicaUnit GetSIUnit(EPhysicaQuantity Quantity);
	PHYSICACORE_API bool IsSIUnit(EPhysicaUnit Unit);

	/** Parses a data-file unit symbol ("kg", "MJ", "km/h", "1"). Case-sensitive: "mJ" is not "MJ". */
	PHYSICACORE_API bool TryParseSymbol(FStringView Symbol, EPhysicaUnit& OutUnit);

	/** Converts to the SI unit of the same quantity. Unset for non-finite input or overflow. */
	PHYSICACORE_API TOptional<double> ToSI(double Value, EPhysicaUnit From);

	/** Converts from the SI unit of To's quantity. Unset for non-finite input or overflow. */
	PHYSICACORE_API TOptional<double> FromSI(double ValueSI, EPhysicaUnit To);

	/** Unset when the quantities differ, or for non-finite input or overflow. */
	PHYSICACORE_API TOptional<double> Convert(double Value, EPhysicaUnit From, EPhysicaUnit To);
}
