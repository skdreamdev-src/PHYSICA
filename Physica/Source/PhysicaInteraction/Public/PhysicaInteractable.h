#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PhysicaInteractionTypes.h"
#include "PhysicaInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UPhysicaInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * The shared interaction contract (docs/06 "Shared interaction abstraction").
 * Desktop and OpenXR adapters translate their input into these calls through
 * FPhysicaInteractionDriver, so exhibit logic is written once for both platforms.
 *
 * Lifecycle guaranteed by the driver:
 *   BeginFocus -> [CanInteract -> BeginInteraction -> UpdateInteraction* -> EndInteraction] -> EndFocus
 * An interaction that has begun always receives exactly one EndInteraction, even if focus
 * moves away mid-drag (bCancelled tells the exhibit whether to commit or revert).
 *
 * Implement in C++ by overriding the *_Implementation functions, or in Blueprint.
 * Call through the generated Execute_* functions, never directly.
 */
class PHYSICAINTERACTION_API IPhysicaInteractable
{
	GENERATED_BODY()

public:
	/** Whether an interaction may start now. Keep it cheap and free of side effects. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	bool CanInteract(const FPhysicaInteractionContext& Context) const;
	virtual bool CanInteract_Implementation(const FPhysicaInteractionContext& Context) const { return true; }

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	void BeginFocus(const FPhysicaInteractionContext& Context);
	virtual void BeginFocus_Implementation(const FPhysicaInteractionContext& Context) {}

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	void EndFocus(const FPhysicaInteractionContext& Context);
	virtual void EndFocus_Implementation(const FPhysicaInteractionContext& Context) {}

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	void BeginInteraction(const FPhysicaInteractionContext& Context);
	virtual void BeginInteraction_Implementation(const FPhysicaInteractionContext& Context) {}

	/** Called while the interaction is held, e.g. every drag or trigger change. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	void UpdateInteraction(const FPhysicaInteractionContext& Context);
	virtual void UpdateInteraction_Implementation(const FPhysicaInteractionContext& Context) {}

	/** bCancelled is true when the interaction was aborted (pause menu, reset) rather than released. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	void EndInteraction(const FPhysicaInteractionContext& Context, bool bCancelled);
	virtual void EndInteraction_Implementation(const FPhysicaInteractionContext& Context, bool bCancelled) {}

	/** Short, localised prompt such as "Adjust mass". Shown on desktop tooltips and VR hand hints. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	FText GetContextText() const;
	virtual FText GetContextText_Implementation() const { return FText::GetEmpty(); }

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Physica|Interaction")
	EPhysicaInteractionFeedback GetFeedbackState() const;
	virtual EPhysicaInteractionFeedback GetFeedbackState_Implementation() const { return EPhysicaInteractionFeedback::Idle; }
};
