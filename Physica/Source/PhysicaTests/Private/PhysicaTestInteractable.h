#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PhysicaInteractable.h"
#include "PhysicaTestInteractable.generated.h"

/** Test double that records every interaction call, in order. Never placed in a level. */
UCLASS(NotBlueprintable, Transient)
class UPhysicaTestInteractable : public UObject, public IPhysicaInteractable
{
	GENERATED_BODY()

public:
	/** Call log, e.g. "BeginFocus", "EndInteraction:cancelled". */
	mutable TArray<FString> Calls;
	mutable EPhysicaInputSource LastSource = EPhysicaInputSource::Desktop;
	bool bAllowInteraction = true;

	int32 CountCalls(const FString& Name) const
	{
		return Calls.FilterByPredicate([&Name](const FString& Call) { return Call == Name; }).Num();
	}

	virtual bool CanInteract_Implementation(const FPhysicaInteractionContext& Context) const override
	{
		Record(TEXT("CanInteract"), Context);
		return bAllowInteraction;
	}

	virtual void BeginFocus_Implementation(const FPhysicaInteractionContext& Context) override { Record(TEXT("BeginFocus"), Context); }
	virtual void EndFocus_Implementation(const FPhysicaInteractionContext& Context) override { Record(TEXT("EndFocus"), Context); }
	virtual void BeginInteraction_Implementation(const FPhysicaInteractionContext& Context) override { Record(TEXT("BeginInteraction"), Context); }
	virtual void UpdateInteraction_Implementation(const FPhysicaInteractionContext& Context) override { Record(TEXT("UpdateInteraction"), Context); }

	virtual void EndInteraction_Implementation(const FPhysicaInteractionContext& Context, bool bCancelled) override
	{
		Record(bCancelled ? TEXT("EndInteraction:cancelled") : TEXT("EndInteraction:released"), Context);
	}

private:
	void Record(const TCHAR* Name, const FPhysicaInteractionContext& Context) const
	{
		Calls.Add(Name);
		LastSource = Context.Source;
	}
};
