#include "PhysicaInteractionDriver.h"
#include "PhysicaInteractable.h"

FPhysicaInteractionDriver::FPhysicaInteractionDriver(EPhysicaInputSource InSource)
	: Source(InSource)
{
}

bool FPhysicaInteractionDriver::IsInteractable(const UObject* Object)
{
	return IsValid(Object) && Object->GetClass()->ImplementsInterface(UPhysicaInteractable::StaticClass());
}

FPhysicaInteractionContext FPhysicaInteractionDriver::WithSource(const FPhysicaInteractionContext& Context) const
{
	FPhysicaInteractionContext Result = Context;
	Result.Source = Source;
	return Result;
}

void FPhysicaInteractionDriver::SetFocusTarget(UObject* NewTarget, const FPhysicaInteractionContext& Context)
{
	if (!IsInteractable(NewTarget))
	{
		NewTarget = nullptr;
	}

	UObject* OldTarget = FocusTarget.Get();
	if (OldTarget == NewTarget)
	{
		return;
	}

	const FPhysicaInteractionContext SourcedContext = WithSource(Context);
	FocusTarget = NewTarget;
	if (OldTarget)
	{
		IPhysicaInteractable::Execute_EndFocus(OldTarget, SourcedContext);
	}
	if (NewTarget)
	{
		IPhysicaInteractable::Execute_BeginFocus(NewTarget, SourcedContext);
	}
	// An active interaction deliberately survives focus changes: dragging a slider
	// must not stop because the pointer slid off its handle.
}

bool FPhysicaInteractionDriver::BeginInteraction(const FPhysicaInteractionContext& Context)
{
	if (IsInteracting())
	{
		return false;
	}

	UObject* Target = FocusTarget.Get();
	if (!IsInteractable(Target))
	{
		return false;
	}

	const FPhysicaInteractionContext SourcedContext = WithSource(Context);
	if (!IPhysicaInteractable::Execute_CanInteract(Target, SourcedContext))
	{
		return false;
	}

	ActiveTarget = Target;
	IPhysicaInteractable::Execute_BeginInteraction(Target, SourcedContext);
	return true;
}

void FPhysicaInteractionDriver::UpdateInteraction(const FPhysicaInteractionContext& Context)
{
	if (UObject* Target = ActiveTarget.Get())
	{
		IPhysicaInteractable::Execute_UpdateInteraction(Target, WithSource(Context));
	}
	else
	{
		ActiveTarget.Reset();
	}
}

void FPhysicaInteractionDriver::EndInteraction(const FPhysicaInteractionContext& Context)
{
	FinishInteraction(Context, /*bCancelled*/ false);
}

void FPhysicaInteractionDriver::CancelInteraction(const FPhysicaInteractionContext& Context)
{
	FinishInteraction(Context, /*bCancelled*/ true);
}

void FPhysicaInteractionDriver::Reset(const FPhysicaInteractionContext& Context)
{
	CancelInteraction(Context);
	SetFocusTarget(nullptr, Context);
}

void FPhysicaInteractionDriver::FinishInteraction(const FPhysicaInteractionContext& Context, bool bCancelled)
{
	UObject* Target = ActiveTarget.Get();
	// Clear first so a re-entrant call from the exhibit cannot end the same interaction twice.
	ActiveTarget.Reset();
	if (Target)
	{
		IPhysicaInteractable::Execute_EndInteraction(Target, WithSource(Context), bCancelled);
	}
}
