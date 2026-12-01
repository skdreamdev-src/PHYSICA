#include "PhysicaRayInteractorComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UPhysicaRayInteractorComponent::UPhysicaRayInteractorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

FPhysicaInteractionDriver& UPhysicaRayInteractorComponent::GetDriver()
{
	if (!Driver)
	{
		Driver = MakeUnique<FPhysicaInteractionDriver>(Source);
	}
	return *Driver;
}

FPhysicaInteractionContext UPhysicaRayInteractorComponent::MakeContext() const
{
	FPhysicaInteractionContext Context;
	Context.Instigator = GetOwner();
	Context.Source = Source;
	Context.WorldLocation = LastHitLocation;
	Context.WorldDirection = LastDirection;
	Context.AxisValue = AxisValue;
	return Context;
}

UObject* UPhysicaRayInteractorComponent::FindInteractable(const FHitResult& Hit)
{
	if (UPrimitiveComponent* Component = Hit.GetComponent(); FPhysicaInteractionDriver::IsInteractable(Component))
	{
		return Component;
	}
	if (AActor* Actor = Hit.GetActor(); FPhysicaInteractionDriver::IsInteractable(Actor))
	{
		return Actor;
	}
	return nullptr;
}

void UPhysicaRayInteractorComponent::TraceFromRay(FVector Start, FVector Direction)
{
	UWorld* World = GetWorld();
	const FVector Forward = Direction.GetSafeNormal();
	if (!World || Forward.IsNearlyZero())
	{
		UpdateFocusFromHit(FHitResult(), false);
		return;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PhysicaRayInteractor), /*bTraceComplex*/ false, GetOwner());
	FHitResult Hit;
	LastDirection = Forward;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, Start + Forward * MaxDistanceCm, TraceChannel, Params);
	UpdateFocusFromHit(Hit, bHit);
}

void UPhysicaRayInteractorComponent::UpdateFocusFromHit(const FHitResult& Hit, bool bBlockingHit)
{
	UObject* Target = bBlockingHit ? FindInteractable(Hit) : nullptr;
	if (bBlockingHit)
	{
		LastHitLocation = Hit.ImpactPoint;
	}
	GetDriver().SetFocusTarget(Target, MakeContext());
}

bool UPhysicaRayInteractorComponent::PressInteract()
{
	return GetDriver().BeginInteraction(MakeContext());
}

void UPhysicaRayInteractorComponent::ReleaseInteract()
{
	GetDriver().EndInteraction(MakeContext());
}

void UPhysicaRayInteractorComponent::CancelInteract()
{
	GetDriver().CancelInteraction(MakeContext());
}

void UPhysicaRayInteractorComponent::SetAxisValue(float Value)
{
	AxisValue = FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.0f, 1.0f) : 0.0f;
	if (GetDriver().IsInteracting())
	{
		GetDriver().UpdateInteraction(MakeContext());
	}
}

UObject* UPhysicaRayInteractorComponent::GetFocusTarget() const
{
	return Driver ? Driver->GetFocusTarget() : nullptr;
}

bool UPhysicaRayInteractorComponent::IsInteracting() const
{
	return Driver && Driver->IsInteracting();
}

void UPhysicaRayInteractorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (RayOrigin)
	{
		TraceFromRay(RayOrigin->GetComponentLocation(), RayOrigin->GetForwardVector());
	}
}

void UPhysicaRayInteractorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Driver)
	{
		Driver->Reset(MakeContext());
	}
	Super::EndPlay(EndPlayReason);
}
