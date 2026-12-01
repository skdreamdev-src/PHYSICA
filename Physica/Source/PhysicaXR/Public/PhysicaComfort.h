#pragma once

#include "CoreMinimal.h"

/**
 * VR comfort rules (docs/06, docs/16 "VR comfort acceptance"; backlog P1-013 logic).
 * Defaults are starting values to tune on the target headset (DECISIONS D-007); none of
 * this has been tried on a headset yet. Principles enforced here:
 *  - movement starts and stops at constant speed: no artificial acceleration;
 *  - the comfort vignette is opt-in and is never forced;
 *  - teleport targets must be walkable, reachable and within range.
 */
namespace Physica::Comfort
{
	/** Yaw after one snap turn, normalised to (-180, 180]. Direction > 0 turns right, < 0 left, 0 does nothing. */
	PHYSICAXR_API float ApplySnapTurn(float YawDegrees, int32 Direction, float SnapDegrees);

	struct FTeleportLimits
	{
		/** Steepest walkable surface. */
		float MaxSlopeDegrees = 30.0f;
		/** Highest step up onto a target. */
		float MaxStepUpCm = 40.0f;
		/** Deepest drop down to a target. */
		float MaxDropCm = 150.0f;
		float MaxDistanceCm = 1000.0f;
	};

	enum class ETeleportResult : uint8
	{
		Valid,
		NotFinite,
		TooSteep,
		TooHigh,
		TooLow,
		TooFar,
	};

	PHYSICAXR_API const TCHAR* LexToString(ETeleportResult Result);

	/** Checks a teleport target (Unreal units: cm, Z up) from the player's floor position. */
	PHYSICAXR_API ETeleportResult ValidateTeleport(const FVector& OriginFloor, const FVector& Target, const FVector& SurfaceNormal, const FTeleportLimits& Limits = FTeleportLimits());

	/**
	 * Horizontal velocity (cm/s) for smooth locomotion from a thumbstick. Inside DeadZone the
	 * velocity is zero; outside it, magnitude is clamped to 1 and scaled by SpeedMps (m/s).
	 * No ramp: speed changes immediately, which avoids vection from artificial acceleration.
	 */
	PHYSICAXR_API FVector2D ComputeSmoothMoveVelocityCmPerSec(FVector2D Stick, float SpeedMps, float DeadZone = 0.2f);

	/**
	 * Strength of the optional comfort vignette in [0, 1]. Always 0 when the learner has not
	 * enabled it. Grows with turning and moving speed, reaching 1 at the given speeds.
	 */
	PHYSICAXR_API float ComputeVignetteStrength(bool bEnabled, float AngularSpeedDegPerSec, float LinearSpeedMps,
		float FullAtAngularDegPerSec = 90.0f, float FullAtLinearMps = 3.0f);
}
