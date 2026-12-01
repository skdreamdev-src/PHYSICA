#include "PhysicaComfort.h"

namespace Physica::Comfort
{
	float ApplySnapTurn(float YawDegrees, int32 Direction, float SnapDegrees)
	{
		if (!FMath::IsFinite(YawDegrees) || !FMath::IsFinite(SnapDegrees))
		{
			return 0.0f;
		}
		const float Step = Direction > 0 ? SnapDegrees : (Direction < 0 ? -SnapDegrees : 0.0f);
		float Yaw = FMath::Fmod(YawDegrees + Step, 360.0f);
		if (Yaw <= -180.0f)
		{
			Yaw += 360.0f;
		}
		else if (Yaw > 180.0f)
		{
			Yaw -= 360.0f;
		}
		return Yaw;
	}

	const TCHAR* LexToString(ETeleportResult Result)
	{
		switch (Result)
		{
		case ETeleportResult::Valid:     return TEXT("valid");
		case ETeleportResult::NotFinite: return TEXT("not_finite");
		case ETeleportResult::TooSteep:  return TEXT("too_steep");
		case ETeleportResult::TooHigh:   return TEXT("too_high");
		case ETeleportResult::TooLow:    return TEXT("too_low");
		case ETeleportResult::TooFar:    return TEXT("too_far");
		default:                         return TEXT("unknown");
		}
	}

	ETeleportResult ValidateTeleport(const FVector& OriginFloor, const FVector& Target, const FVector& SurfaceNormal, const FTeleportLimits& Limits)
	{
		if (OriginFloor.ContainsNaN() || Target.ContainsNaN() || SurfaceNormal.ContainsNaN() || SurfaceNormal.IsNearlyZero())
		{
			return ETeleportResult::NotFinite;
		}
		const float CosSlope = FVector::DotProduct(SurfaceNormal.GetSafeNormal(), FVector::UpVector);
		if (CosSlope < FMath::Cos(FMath::DegreesToRadians(Limits.MaxSlopeDegrees)) - UE_KINDA_SMALL_NUMBER)
		{
			return ETeleportResult::TooSteep;
		}
		const float Rise = Target.Z - OriginFloor.Z;
		if (Rise > Limits.MaxStepUpCm)
		{
			return ETeleportResult::TooHigh;
		}
		if (-Rise > Limits.MaxDropCm)
		{
			return ETeleportResult::TooLow;
		}
		if (FVector::Dist2D(OriginFloor, Target) > Limits.MaxDistanceCm)
		{
			return ETeleportResult::TooFar;
		}
		return ETeleportResult::Valid;
	}

	FVector2D ComputeSmoothMoveVelocityCmPerSec(FVector2D Stick, float SpeedMps, float DeadZone)
	{
		if (Stick.ContainsNaN() || !FMath::IsFinite(SpeedMps) || SpeedMps <= 0.0f)
		{
			return FVector2D::ZeroVector;
		}
		const double Magnitude = Stick.Size();
		if (Magnitude <= FMath::Clamp(DeadZone, 0.0f, 0.95f))
		{
			return FVector2D::ZeroVector;
		}
		const FVector2D Direction = Stick / Magnitude;
		const double Scale = FMath::Min(Magnitude, 1.0);
		return Direction * Scale * SpeedMps * 100.0; // m/s to cm/s
	}

	float ComputeVignetteStrength(bool bEnabled, float AngularSpeedDegPerSec, float LinearSpeedMps, float FullAtAngularDegPerSec, float FullAtLinearMps)
	{
		if (!bEnabled || FullAtAngularDegPerSec <= 0.0f || FullAtLinearMps <= 0.0f)
		{
			return 0.0f;
		}
		const float Angular = FMath::IsFinite(AngularSpeedDegPerSec) ? FMath::Abs(AngularSpeedDegPerSec) / FullAtAngularDegPerSec : 0.0f;
		const float Linear = FMath::IsFinite(LinearSpeedMps) ? FMath::Abs(LinearSpeedMps) / FullAtLinearMps : 0.0f;
		return FMath::Clamp(FMath::Max(Angular, Linear), 0.0f, 1.0f);
	}
}
