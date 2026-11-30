#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include <limits>

/**
 * Physica tests are product-level and run in the editor and in non-shipping game builds.
 * Run them all with scripts/Test-Physica.ps1 (filter "Physica.").
 */
#define PHYSICA_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

namespace PhysicaTest
{
	inline constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
	inline constexpr double Infinity = std::numeric_limits<double>::infinity();
	inline constexpr float NaNf = std::numeric_limits<float>::quiet_NaN();

	/** Exact equality for doubles, with a message that shows full precision. */
	inline bool TestExact(FAutomationTestBase& Test, const FString& What, double Actual, double Expected)
	{
		if (Actual == Expected)
		{
			return true;
		}
		Test.AddError(FString::Printf(TEXT("%s: expected exactly %.17g, got %.17g"), *What, Expected, Actual));
		return false;
	}

	/** |Actual - Expected| <= RelativeTolerance * |Expected| (exact match required when Expected is 0). */
	inline bool TestRelative(FAutomationTestBase& Test, const FString& What, double Actual, double Expected, double RelativeTolerance)
	{
		const double Difference = FMath::Abs(Actual - Expected);
		if (Difference <= RelativeTolerance * FMath::Abs(Expected))
		{
			return true;
		}
		Test.AddError(FString::Printf(TEXT("%s: expected %.17g, got %.17g (relative difference %.3g > %.3g)"),
			*What, Expected, Actual, Expected != 0.0 ? Difference / FMath::Abs(Expected) : Difference, RelativeTolerance));
		return false;
	}
}
