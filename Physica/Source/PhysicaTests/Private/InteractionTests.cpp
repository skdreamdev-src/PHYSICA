#include "PhysicaTestUtils.h"
#include "PhysicaInteractionDriver.h"
#include "PhysicaTestInteractable.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UPhysicaTestInteractable* MakeInteractable()
	{
		return NewObject<UPhysicaTestInteractable>(GetTransientPackage());
	}

	FString Joined(const UPhysicaTestInteractable* Object)
	{
		return FString::Join(Object->Calls, TEXT(","));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaFocusLifecycleTest, "Physica.Interaction.Driver.FocusLifecycle", PHYSICA_TEST_FLAGS)
bool FPhysicaFocusLifecycleTest::RunTest(const FString& Parameters)
{
	UPhysicaTestInteractable* A = MakeInteractable();
	UPhysicaTestInteractable* B = MakeInteractable();
	FPhysicaInteractionDriver Driver(EPhysicaInputSource::Desktop);
	const FPhysicaInteractionContext Context;

	Driver.SetFocusTarget(A, Context);
	Driver.SetFocusTarget(A, Context); // same target again: no duplicate events
	TestEqual(TEXT("A focused once"), Joined(A), FString(TEXT("BeginFocus")));

	Driver.SetFocusTarget(B, Context);
	TestEqual(TEXT("A lost focus"), Joined(A), FString(TEXT("BeginFocus,EndFocus")));
	TestEqual(TEXT("B gained focus"), Joined(B), FString(TEXT("BeginFocus")));

	Driver.SetFocusTarget(GetTransientPackage(), Context); // not interactable: treated as nothing
	TestEqual(TEXT("B lost focus to a non-interactable"), Joined(B), FString(TEXT("BeginFocus,EndFocus")));
	TestNull(TEXT("no focus"), Driver.GetFocusTarget());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaInteractionLifecycleTest, "Physica.Interaction.Driver.InteractionLifecycle", PHYSICA_TEST_FLAGS)
bool FPhysicaInteractionLifecycleTest::RunTest(const FString& Parameters)
{
	UPhysicaTestInteractable* A = MakeInteractable();
	FPhysicaInteractionDriver Driver(EPhysicaInputSource::Desktop);
	const FPhysicaInteractionContext Context;

	TestFalse(TEXT("cannot interact with nothing focused"), Driver.BeginInteraction(Context));

	Driver.SetFocusTarget(A, Context);
	TestTrue(TEXT("begins"), Driver.BeginInteraction(Context));
	TestFalse(TEXT("cannot begin twice"), Driver.BeginInteraction(Context));
	Driver.UpdateInteraction(Context);
	Driver.UpdateInteraction(Context);
	Driver.EndInteraction(Context);
	Driver.EndInteraction(Context); // second release is ignored

	TestEqual(TEXT("call order"), Joined(A),
		FString(TEXT("BeginFocus,CanInteract,BeginInteraction,UpdateInteraction,UpdateInteraction,EndInteraction:released")));
	TestFalse(TEXT("not interacting after release"), Driver.IsInteracting());

	A->Calls.Reset();
	A->bAllowInteraction = false;
	TestFalse(TEXT("CanInteract can refuse"), Driver.BeginInteraction(Context));
	TestEqual(TEXT("refusal calls only CanInteract"), Joined(A), FString(TEXT("CanInteract")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDragAcrossFocusTest, "Physica.Interaction.Driver.FocusChangeDuringInteraction", PHYSICA_TEST_FLAGS)
bool FPhysicaDragAcrossFocusTest::RunTest(const FString& Parameters)
{
	// Dragging a slider must keep working when the pointer slides off its handle.
	UPhysicaTestInteractable* Slider = MakeInteractable();
	UPhysicaTestInteractable* Other = MakeInteractable();
	FPhysicaInteractionDriver Driver(EPhysicaInputSource::Desktop);
	const FPhysicaInteractionContext Context;

	Driver.SetFocusTarget(Slider, Context);
	Driver.BeginInteraction(Context);
	Driver.SetFocusTarget(Other, Context);
	Driver.UpdateInteraction(Context);
	Driver.EndInteraction(Context);

	TestEqual(TEXT("slider keeps the interaction"), Joined(Slider),
		FString(TEXT("BeginFocus,CanInteract,BeginInteraction,EndFocus,UpdateInteraction,EndInteraction:released")));
	TestEqual(TEXT("other only gets focus"), Joined(Other), FString(TEXT("BeginFocus")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCancelResetTest, "Physica.Interaction.Driver.CancelAndReset", PHYSICA_TEST_FLAGS)
bool FPhysicaCancelResetTest::RunTest(const FString& Parameters)
{
	UPhysicaTestInteractable* A = MakeInteractable();
	FPhysicaInteractionDriver Driver(EPhysicaInputSource::Desktop);
	const FPhysicaInteractionContext Context;

	Driver.SetFocusTarget(A, Context);
	Driver.BeginInteraction(Context);
	Driver.Reset(Context);   // e.g. pause menu opened
	Driver.EndInteraction(Context);
	Driver.CancelInteraction(Context);

	TestEqual(TEXT("exactly one cancelled end, then focus lost"), Joined(A),
		FString(TEXT("BeginFocus,CanInteract,BeginInteraction,EndInteraction:cancelled,EndFocus")));
	TestEqual(TEXT("one EndInteraction in total"), A->CountCalls(TEXT("EndInteraction:cancelled")) + A->CountCalls(TEXT("EndInteraction:released")), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSourceStampTest, "Physica.Interaction.Driver.SourceIsStamped", PHYSICA_TEST_FLAGS)
bool FPhysicaSourceStampTest::RunTest(const FString& Parameters)
{
	UPhysicaTestInteractable* A = MakeInteractable();
	FPhysicaInteractionDriver LeftHand(EPhysicaInputSource::XRLeftHand);

	FPhysicaInteractionContext Context;
	Context.Source = EPhysicaInputSource::Desktop; // a caller mistake the driver must correct
	LeftHand.SetFocusTarget(A, Context);
	TestTrue(TEXT("source comes from the driver"), A->LastSource == EPhysicaInputSource::XRLeftHand);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDestroyedTargetTest, "Physica.Interaction.Driver.DestroyedTarget", PHYSICA_TEST_FLAGS)
bool FPhysicaDestroyedTargetTest::RunTest(const FString& Parameters)
{
	UPhysicaTestInteractable* A = MakeInteractable();
	FPhysicaInteractionDriver Driver(EPhysicaInputSource::XRRightHand);
	const FPhysicaInteractionContext Context;

	Driver.SetFocusTarget(A, Context);
	Driver.BeginInteraction(Context);
	A->MarkAsGarbage(); // exhibit removed mid-interaction (level unload, reset)

	Driver.UpdateInteraction(Context);
	Driver.EndInteraction(Context);
	TestFalse(TEXT("no longer interacting"), Driver.IsInteracting());
	TestNull(TEXT("no active target"), Driver.GetActiveTarget());
	TestEqual(TEXT("no calls reach a destroyed object"), A->CountCalls(TEXT("UpdateInteraction")), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
