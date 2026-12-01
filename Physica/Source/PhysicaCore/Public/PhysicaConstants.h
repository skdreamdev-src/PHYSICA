#pragma once

#include "CoreMinimal.h"

/**
 * A physical constant with provenance. Values are SI.
 * This header is the single source of constants for calculations (docs/07, docs/08):
 * do not re-declare a constant elsewhere, and never substitute a rounded value
 * (e.g. 3e8 for c) in a calculation.
 */
struct FPhysicaConstant
{
	/** Stable ID used by data files, e.g. "speed_of_light_vacuum". */
	const TCHAR* Id;
	const TCHAR* Symbol;
	double Value;
	const TCHAR* UnitSymbol;
	/** True when the value is exact by SI definition (no measurement uncertainty). */
	bool bExact;
	const TCHAR* SourceUrl;
};

namespace Physica::Constants
{
	/** Speed of light in vacuum, m/s. Exact: it defines the metre in the SI. */
	inline constexpr double SpeedOfLightMps = 299792458.0;

	/**
	 * c^2 in m^2/s^2. The exact value 89875517873681764 is not representable as a
	 * double; this is the nearest double (relative error about 4.5e-17).
	 */
	inline constexpr double SpeedOfLightSquaredM2PerS2 = SpeedOfLightMps * SpeedOfLightMps;

	/**
	 * Newtonian constant of gravitation, m^3 kg^-1 s^-2. MEASURED, not exact:
	 * CODATA recommended value 6.67430(15) x 10^-11 (relative standard uncertainty 2.2e-5).
	 * Pending source verification in SCIENTIFIC_REVIEW_LOG.
	 */
	inline constexpr double GravitationalConstant = 6.67430e-11;

	/** Every registered constant, for data validation and the science library. */
	PHYSICACORE_API TConstArrayView<FPhysicaConstant> GetAll();

	/** Returns nullptr when no constant has this ID. */
	PHYSICACORE_API const FPhysicaConstant* FindById(FStringView Id);
}
