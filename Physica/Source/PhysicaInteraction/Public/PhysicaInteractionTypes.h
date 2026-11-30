#pragma once

#include "CoreMinimal.h"
#include "PhysicaInteractionTypes.generated.h"

/** Which physical input produced an interaction. Adapters set this; exhibits may use it for affordances. */
UENUM(BlueprintType)
enum class EPhysicaInputSource : uint8
{
	Desktop,
	Gamepad,
	XRLeftHand,
	XRRightHand,
};

/** What an interactable should look like right now, so desktop and VR show the same state. */
UENUM(BlueprintType)
enum class EPhysicaInteractionFeedback : uint8
{
	Idle,
	Focused,
	Interacting,
	/** Visible but not usable now (e.g. Run disabled until inputs are valid). Never imply an interaction that is not implemented (docs/01 section 5). */
	Unavailable,
};

/** Everything an interactable needs to know about one interaction event, independent of platform. */
USTRUCT(BlueprintType)
struct PHYSICAINTERACTION_API FPhysicaInteractionContext
{
	GENERATED_BODY()

	/** Usually the pawn or controller that is interacting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	TObjectPtr<UObject> Instigator = nullptr;

	/** Set by FPhysicaInteractionDriver; values supplied by callers are overwritten. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	EPhysicaInputSource Source = EPhysicaInputSource::Desktop;

	/** Hit point of the focus trace or controller ray, in world space (cm, Unreal units). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	FVector WorldLocation = FVector::ZeroVector;

	/** Direction of the focus trace or controller ray. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	FVector WorldDirection = FVector::ForwardVector;

	/** Normalised 0..1 value for sliders and dials while interacting (mouse drag, trigger, thumbstick). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	float AxisValue = 0.0f;
};
