#pragma once

#include "CoreMinimal.h"

namespace Physica
{
	/** Shared input/domain errors for the world calculation services. Codes are stable: data files use them. */
	enum class EPhysicsError : uint8
	{
		None,
		NonFiniteInput,
		NonPositiveMass,
		NonPositiveValue,
		NegativeValue,
		BelowAbsoluteZero,
		OutOfRange,
		NoCollision,
		SpeedNotBelowLight,
		OrderNotPossible,
		ResultOverflow,
	};

	PHYSICAPHYSICS_API const TCHAR* LexToString(EPhysicsError Error);
}
