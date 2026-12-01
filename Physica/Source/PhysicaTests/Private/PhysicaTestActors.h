#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "PhysicaInteractable.h"
#include "PhysicaTestActors.generated.h"

/** Records interaction calls; shared by the test actor and test component. */
struct FPhysicaCallLog
{
	TArray<FString> Calls;
	FString Joined() const { return FString::Join(Calls, TEXT(",")); }
};

/** A blocking box that is interactable as a whole actor. */
UCLASS(NotBlueprintable, Transient)
class APhysicaTestInteractableActor : public AActor, public IPhysicaInteractable
{
	GENERATED_BODY()

public:
	APhysicaTestInteractableActor()
	{
		Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
		Box->SetBoxExtent(FVector(50.0f));
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		RootComponent = Box;
	}

	UPROPERTY()
	TObjectPtr<UBoxComponent> Box;

	FPhysicaCallLog Log;

	virtual void BeginFocus_Implementation(const FPhysicaInteractionContext& Context) override { Log.Calls.Add(TEXT("BeginFocus")); }
	virtual void EndFocus_Implementation(const FPhysicaInteractionContext& Context) override { Log.Calls.Add(TEXT("EndFocus")); }
	virtual void BeginInteraction_Implementation(const FPhysicaInteractionContext& Context) override { Log.Calls.Add(TEXT("BeginInteraction")); }
	virtual void UpdateInteraction_Implementation(const FPhysicaInteractionContext& Context) override
	{
		Log.Calls.Add(FString::Printf(TEXT("Update(%.1f)"), Context.AxisValue));
	}
	virtual void EndInteraction_Implementation(const FPhysicaInteractionContext& Context, bool bCancelled) override
	{
		Log.Calls.Add(bCancelled ? TEXT("End:cancelled") : TEXT("End:released"));
	}
};

/** A box control that is interactable on its own, attached to a non-interactable actor. */
UCLASS(NotBlueprintable, Transient)
class UPhysicaTestInteractableBoxComponent : public UBoxComponent, public IPhysicaInteractable
{
	GENERATED_BODY()

public:
	FPhysicaCallLog Log;

	virtual void BeginFocus_Implementation(const FPhysicaInteractionContext& Context) override { Log.Calls.Add(TEXT("BeginFocus")); }
	virtual void EndFocus_Implementation(const FPhysicaInteractionContext& Context) override { Log.Calls.Add(TEXT("EndFocus")); }
};

/** A blocking box that is not interactable, carrying one interactable control component. */
UCLASS(NotBlueprintable, Transient)
class APhysicaTestPanelActor : public AActor
{
	GENERATED_BODY()

public:
	APhysicaTestPanelActor()
	{
		Frame = CreateDefaultSubobject<UBoxComponent>(TEXT("Frame"));
		Frame->SetBoxExtent(FVector(50.0f));
		Frame->SetCollisionProfileName(TEXT("BlockAll"));
		RootComponent = Frame;

		Button = CreateDefaultSubobject<UPhysicaTestInteractableBoxComponent>(TEXT("Button"));
		Button->SetupAttachment(Frame);
		Button->SetBoxExtent(FVector(10.0f));
		Button->SetCollisionProfileName(TEXT("BlockAll"));
	}

	UPROPERTY()
	TObjectPtr<UBoxComponent> Frame;

	UPROPERTY()
	TObjectPtr<UPhysicaTestInteractableBoxComponent> Button;
};
