#pragma once

#include "CoreMinimal.h"

/**
 * Plain-language wording for results, so a visitor with no physics can picture a number
 * (owner request 2026-12-01: "everybody can understand"). Only exact unit conversions are used:
 * 1 kWh = 3.6 x 10^6 J, a 10 W bulb uses 10 J each second, 1 year = 365.25 days. Nothing here
 * depends on a "typical" value that would need a source. Claims are logged as REL-001-C15..C17
 * in Documentation/SCIENTIFIC_REVIEW_LOG.md.
 */
namespace Physica::Plain
{
	inline constexpr double JoulesPerKilowattHour = 3.6e6;
	inline constexpr double LedBulbWatts = 10.0;
	inline constexpr double SecondsPerYear = 365.25 * 86400.0;

	/**
	 * A number rounded to two significant figures, in words from a million up:
	 * 89,875,517,873,681 -> "90 trillion"; 24,965,421 -> "25 million"; 284,800 -> "280,000";
	 * 4.49 -> "4.5". Short scale (a billion is 10^9). Above 10^21, a power of ten ("9.0 x 10^21").
	 */
	PHYSICAPRESENTATION_API FText NumberInWords(double Value);

	/** A duration in the largest sensible unit: "about 280,000 years", "about 3 hours", "about 45 seconds". */
	PHYSICAPRESENTATION_API FText DescribeDuration(double Seconds);

	/**
	 * Everyday ways to picture an energy, one sentence each: the number in words, the same energy
	 * as electricity in kilowatt-hours, and how long it would keep a 10-watt LED bulb lit.
	 * Empty for zero, negative or non-finite energies.
	 */
	PHYSICAPRESENTATION_API TArray<FText> DescribeEnergy(double EnergyJ);
}
