#pragma once

#include "CoreMinimal.h"
#include "PhysicaInteractionTypes.h"
#include "UObject/WeakObjectPtr.h"

/**
 * Platform-independent focus/interact lifecycle for one input source (the mouse, or one VR hand).
 * Adapters own one driver per source and call it from their input handlers:
 *   - SetFocusTarget whenever the trace or ray hits a different object (or nothing);
 *   - BeginInteraction / UpdateInteraction / EndInteraction for press, hold and release;
 *   - CancelInteraction or Reset when a menu opens or the pawn changes.
 * The driver enforces IPhysicaInteractable's lifecycle guarantees and tolerates targets
 * that are destroyed mid-interaction.
 */
class PHYSICAINTERACTION_API FPhysicaInteractionDriver
{
public:
	explicit FPhysicaInteractionDriver(EPhysicaInputSource InSource);

	EPhysicaInputSource GetSource() const { return Source; }

	/** Objects that do not implement IPhysicaInteractable are treated as no target. */
	void SetFocusTarget(UObject* NewTarget, const FPhysicaInteractionContext& Context);

	/** Starts an interaction with the focused target. Returns false if none is focused, one is already active, or CanInteract refuses. */
	bool BeginInteraction(const FPhysicaInteractionContext& Context);

	void UpdateInteraction(const FPhysicaInteractionContext& Context);

	/** Normal release: EndInteraction(bCancelled = false). */
	void EndInteraction(const FPhysicaInteractionContext& Context);

	/** Abort: EndInteraction(bCancelled = true). */
	void CancelInteraction(const FPhysicaInteractionContext& Context);

	/** Cancels any interaction and clears focus. */
	void Reset(const FPhysicaInteractionContext& Context);

	UObject* GetFocusTarget() const { return FocusTarget.Get(); }
	UObject* GetActiveTarget() const { return ActiveTarget.Get(); }
	bool IsInteracting() const { return ActiveTarget.IsValid(); }

	static bool IsInteractable(const UObject* Object);

private:
	FPhysicaInteractionContext WithSource(const FPhysicaInteractionContext& Context) const;
	void FinishInteraction(const FPhysicaInteractionContext& Context, bool bCancelled);

	EPhysicaInputSource Source;
	TWeakObjectPtr<UObject> FocusTarget;
	TWeakObjectPtr<UObject> ActiveTarget;
};
