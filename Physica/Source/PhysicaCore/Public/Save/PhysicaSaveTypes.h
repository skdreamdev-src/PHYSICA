#pragma once

#include "CoreMinimal.h"
#include "PhysicaSaveTypes.generated.h"

/*
 * Local save data. Stores settings, learning progress and a resume point only; no
 * personal data (docs/07 "Save system", docs/14 "Data and privacy").
 * Any change to these structs that renames, removes or re-interprets a field must
 * bump FPhysicaSaveSerializer::CurrentSchemaVersion and add a migration.
 */

UENUM(BlueprintType)
enum class EPhysicaLocomotionMode : uint8
{
	Teleport,
	Smooth,
};

UENUM(BlueprintType)
enum class EPhysicaTurnMode : uint8
{
	Snap,
	Smooth,
};

UENUM(BlueprintType)
enum class EPhysicaPlayStance : uint8
{
	Standing,
	Seated,
};

UENUM(BlueprintType)
enum class EPhysicaHandedness : uint8
{
	Right,
	Left,
};

/** Per-bus user gain, linear 0..1. One control per bus required by docs/04. */
USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaAudioSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MasterVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MusicVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AmbienceVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VoiceVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float UIVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SFXVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AccessibilityCueVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	bool bMasterMuted = false;

	/** Optional, never forced (docs/04 "Mix and QA"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	bool bVoiceDucking = false;
};

USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaAccessibilitySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility", meta = (ClampMin = "0.75", ClampMax = "2.0"))
	float TextScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bCaptionsEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility", meta = (ClampMin = "0.75", ClampMax = "2.0"))
	float CaptionTextScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bCaptionBackground = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bHighContrast = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bReducedMotion = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bReducedEffects = false;
};

/** VR comfort defaults follow docs/06: teleport and snap turn by default, vignette never forced. */
USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaComfortSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort")
	EPhysicaLocomotionMode Locomotion = EPhysicaLocomotionMode::Teleport;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort")
	EPhysicaTurnMode Turn = EPhysicaTurnMode::Snap;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort", meta = (ClampMin = "15.0", ClampMax = "90.0"))
	float SnapTurnDegrees = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort", meta = (ClampMin = "30.0", ClampMax = "180.0"))
	float SmoothTurnDegreesPerSecond = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort", meta = (ClampMin = "0.5", ClampMax = "3.0"))
	float SmoothMoveSpeedMps = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort")
	EPhysicaPlayStance Stance = EPhysicaPlayStance::Standing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort")
	EPhysicaHandedness DominantHand = EPhysicaHandedness::Right;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Comfort")
	bool bComfortVignette = false;
};

USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaChallengeRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	FString ChallengeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	int32 Attempts = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	bool bCompleted = false;
};

USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaProgress
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	bool bOnboardingCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	TArray<FString> CompletedLessonIds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress")
	TArray<FPhysicaChallengeRecord> Challenges;
};

USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaResumeState
{
	GENERATED_BODY()

	/** Empty means start at the museum welcome area. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resume")
	FString WorldId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resume")
	FString ExhibitId;
};

USTRUCT(BlueprintType)
struct PHYSICACORE_API FPhysicaSaveData
{
	GENERATED_BODY()

	/** Set by the serializer on save and after migration; callers do not edit it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Save")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FPhysicaAudioSettings Audio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FPhysicaAccessibilitySettings Accessibility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FPhysicaComfortSettings Comfort;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FPhysicaProgress Progress;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FPhysicaResumeState Resume;
};
