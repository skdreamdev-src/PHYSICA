#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "PhysicaInteractionDriver.h"
#include "PhysicaRayInteractorComponent.generated.h"

/**
 * Points at interactables with a ray and drives FPhysicaInteractionDriver.
 * One component serves both platforms (backlog P1-007, P1-008):
 *  - desktop: RayOrigin = the player camera, Source = Desktop;
 *  - VR: one component per hand, RayOrigin = the motion controller's aim pose, Source = XRLeftHand/XRRightHand.
 * Input bindings (Enhanced Input) call PressInteract / ReleaseInteract / SetAxisValue.
 * A hit component that implements IPhysicaInteractable wins over its owning actor, so one
 * exhibit actor can expose several controls (buttons, sliders) as separate components.
 */
UCLASS(ClassGroup = (Physica), meta = (BlueprintSpawnableComponent))
class PHYSICAINTERACTION_API UPhysicaRayInteractorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPhysicaRayInteractorComponent();

	/** Ray start and forward direction. When null, call TraceFromRay or UpdateFocusFromHit yourself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	TObjectPtr<USceneComponent> RayOrigin;

	/** Set before first use; the driver is created with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physica|Interaction")
	EPhysicaInputSource Source = EPhysicaInputSource::Desktop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction", meta = (ClampMin = "10.0", Units = "cm"))
	float MaxDistanceCm = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

	/** Traces from Start along Direction and updates focus. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Interaction")
	void TraceFromRay(FVector Start, FVector Direction);

	/** Updates focus from an existing hit (e.g. a trace done elsewhere). */
	UFUNCTION(BlueprintCallable, Category = "Physica|Interaction")
	void UpdateFocusFromHit(const FHitResult& Hit, bool bBlockingHit);

	UFUNCTION(BlueprintCallable, Category = "Physica|Interaction")
	bool PressInteract();

	UFUNCTION(BlueprintCallable, Category = "Physica|Interaction")
	void ReleaseInteract();

	/** Aborts the current interaction (menu opened, pawn changed). */
	UFUNCTION(BlueprintCallable, Category = "Physica|Interaction")
	void CancelInteract();

	/** Normalised 0..1 control value (drag, trigger, thumbstick); forwarded while interacting. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Interaction")
	void SetAxisValue(float Value);

	UFUNCTION(BlueprintPure, Category = "Physica|Interaction")
	UObject* GetFocusTarget() const;

	UFUNCTION(BlueprintPure, Category = "Physica|Interaction")
	bool IsInteracting() const;

	/** The interactable for a hit: the hit component if it implements the interface, else its actor, else null. */
	static UObject* FindInteractable(const FHitResult& Hit);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FPhysicaInteractionDriver& GetDriver();
	FPhysicaInteractionContext MakeContext() const;

	TUniquePtr<FPhysicaInteractionDriver> Driver;
	FVector LastHitLocation = FVector::ZeroVector;
	FVector LastDirection = FVector::ForwardVector;
	float AxisValue = 0.0f;
};
