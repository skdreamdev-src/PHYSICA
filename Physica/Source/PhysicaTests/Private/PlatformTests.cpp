#include "PhysicaTestUtils.h"
#include "PhysicaAudioBus.h"
#include "PhysicaComfort.h"
#include "PhysicaRayInteractorComponent.h"
#include "PhysicaTestActors.h"
#include "Save/PhysicaSaveTypes.h"
#include "Engine/World.h"
#include "Engine/EngineBaseTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace Physica;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaAudioGainTest, "Physica.Audio.BusGains", PHYSICA_TEST_FLAGS)
bool FPhysicaAudioGainTest::RunTest(const FString& Parameters)
{
	FPhysicaAudioSettings Settings;
	FPhysicaBusGains Gains = AudioBuses::ComputeEffectiveGains(Settings, false);
	for (int32 Index = 0; Index < static_cast<int32>(EPhysicaAudioBus::Count); ++Index)
	{
		TestEqual(FString::Printf(TEXT("default bus %d at unity"), Index), Gains.Linear[Index], 1.0f);
	}

	Settings.MasterVolume = 0.5f;
	Settings.MusicVolume = 0.5f;
	Gains = AudioBuses::ComputeEffectiveGains(Settings, false);
	TestEqual(TEXT("master entry"), Gains.Get(EPhysicaAudioBus::Master), 0.5f);
	TestEqual(TEXT("music = music x master"), Gains.Get(EPhysicaAudioBus::Music), 0.25f);
	TestEqual(TEXT("voice = master"), Gains.Get(EPhysicaAudioBus::Voice), 0.5f);

	// Ducking is optional (docs/04): only with the setting on AND narration playing.
	Settings = FPhysicaAudioSettings();
	TestEqual(TEXT("no ducking unless enabled"), AudioBuses::ComputeEffectiveGains(Settings, true).Get(EPhysicaAudioBus::Music), 1.0f);
	Settings.bVoiceDucking = true;
	TestEqual(TEXT("no ducking without narration"), AudioBuses::ComputeEffectiveGains(Settings, false).Get(EPhysicaAudioBus::Music), 1.0f);
	Gains = AudioBuses::ComputeEffectiveGains(Settings, true);
	TestEqual(TEXT("music ducked"), Gains.Get(EPhysicaAudioBus::Music), AudioBuses::DefaultDuckingGain);
	TestEqual(TEXT("ambience ducked"), Gains.Get(EPhysicaAudioBus::Ambience), AudioBuses::DefaultDuckingGain);
	for (const EPhysicaAudioBus Bus : { EPhysicaAudioBus::Voice, EPhysicaAudioBus::UI, EPhysicaAudioBus::SFX, EPhysicaAudioBus::AccessibilityCues })
	{
		TestEqual(FString::Printf(TEXT("bus %d never ducked"), static_cast<int32>(Bus)), Gains.Get(Bus), 1.0f);
	}

	Settings = FPhysicaAudioSettings();
	Settings.bMasterMuted = true;
	Gains = AudioBuses::ComputeEffectiveGains(Settings, false);
	for (int32 Index = 0; Index < static_cast<int32>(EPhysicaAudioBus::Count); ++Index)
	{
		TestEqual(FString::Printf(TEXT("muted bus %d silent"), Index), Gains.Linear[Index], 0.0f);
	}

	Settings = FPhysicaAudioSettings();
	Settings.SFXVolume = PhysicaTest::NaNf;
	Settings.UIVolume = 2.0f;
	Gains = AudioBuses::ComputeEffectiveGains(Settings, false);
	TestEqual(TEXT("NaN volume silent"), Gains.Get(EPhysicaAudioBus::SFX), 0.0f);
	TestEqual(TEXT("over-range volume clamped"), Gains.Get(EPhysicaAudioBus::UI), 1.0f);

	TestEqual(TEXT("unity is 0 dB"), AudioBuses::LinearToDecibels(1.0f), 0.0f);
	TestEqual(TEXT("half is about -6 dB"), AudioBuses::LinearToDecibels(0.5f), -6.0206f, 1e-3f);
	TestEqual(TEXT("silence floor"), AudioBuses::LinearToDecibels(0.0f), -144.0f);
	TestEqual(TEXT("-6.02 dB is about half"), AudioBuses::DecibelsToLinear(-6.0206f), 0.5f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaComfortTest, "Physica.XR.Comfort", PHYSICA_TEST_FLAGS)
bool FPhysicaComfortTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("snap right wraps"), Comfort::ApplySnapTurn(170.0f, 1, 30.0f), -160.0f, 1e-4f);
	TestEqual(TEXT("snap left wraps"), Comfort::ApplySnapTurn(-170.0f, -1, 30.0f), 160.0f, 1e-4f);
	TestEqual(TEXT("no direction, no turn"), Comfort::ApplySnapTurn(45.0f, 0, 30.0f), 45.0f, 1e-4f);
	TestEqual(TEXT("-180 normalises to 180"), Comfort::ApplySnapTurn(-150.0f, -1, 30.0f), 180.0f, 1e-4f);

	const FVector Origin(0.0f, 0.0f, 0.0f);
	auto Check = [&](const FVector& Target, const FVector& Normal, Comfort::ETeleportResult Expected, const TCHAR* What)
	{
		TestEqual(What, FString(Comfort::LexToString(Comfort::ValidateTeleport(Origin, Target, Normal))), FString(Comfort::LexToString(Expected)));
	};
	const FVector Up = FVector::UpVector;
	Check(FVector(300, 0, 0), Up, Comfort::ETeleportResult::Valid, TEXT("flat floor nearby"));
	Check(FVector(300, 0, 0), FVector(0, FMath::Sin(FMath::DegreesToRadians(30.0f)), FMath::Cos(FMath::DegreesToRadians(30.0f))), Comfort::ETeleportResult::Valid, TEXT("30 degree slope is the limit"));
	Check(FVector(300, 0, 0), FVector(0, 1, 1), Comfort::ETeleportResult::TooSteep, TEXT("45 degree slope"));
	Check(FVector(300, 0, 50), Up, Comfort::ETeleportResult::TooHigh, TEXT("50 cm step up"));
	Check(FVector(300, 0, -200), Up, Comfort::ETeleportResult::TooLow, TEXT("2 m drop"));
	Check(FVector(2000, 0, 0), Up, Comfort::ETeleportResult::TooFar, TEXT("20 m away"));
	Check(FVector(PhysicaTest::NaN, 0, 0), Up, Comfort::ETeleportResult::NotFinite, TEXT("NaN target"));

	TestTrue(TEXT("inside dead zone"), Comfort::ComputeSmoothMoveVelocityCmPerSec(FVector2D(0.1, 0.0), 1.5f).IsZero());
	TestEqual(TEXT("full stick"), Comfort::ComputeSmoothMoveVelocityCmPerSec(FVector2D(1.0, 0.0), 1.5f).X, 150.0, 1e-6);
	TestEqual(TEXT("half stick"), Comfort::ComputeSmoothMoveVelocityCmPerSec(FVector2D(0.5, 0.0), 1.5f).X, 75.0, 1e-6);
	TestEqual(TEXT("diagonal capped at full speed"), Comfort::ComputeSmoothMoveVelocityCmPerSec(FVector2D(1.0, 1.0), 1.5f).Size(), 150.0, 1e-6);

	TestEqual(TEXT("vignette never forced"), Comfort::ComputeVignetteStrength(false, 500.0f, 10.0f), 0.0f);
	TestEqual(TEXT("vignette half at 45 deg/s"), Comfort::ComputeVignetteStrength(true, 45.0f, 0.0f), 0.5f, 1e-5f);
	TestEqual(TEXT("vignette full at 180 deg/s"), Comfort::ComputeVignetteStrength(true, 180.0f, 0.0f), 1.0f);
	TestEqual(TEXT("vignette half at 1.5 m/s"), Comfort::ComputeVignetteStrength(true, 0.0f, 1.5f), 0.5f, 1e-5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRayInteractorTest, "Physica.Interaction.RayInteractor", PHYSICA_TEST_FLAGS)
bool FPhysicaRayInteractorTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	ON_SCOPE_EXIT
	{
		World->DestroyWorld(false);
		if (World->IsRooted())
		{
			World->RemoveFromRoot();
		}
	};

	// AActor::ProcessEvent ignores interface/Blueprint events until the world's actors are
	// initialized, exactly as a real level is before play; do the same here.
	World->InitializeActorsForPlay(FURL());

	FActorSpawnParameters Spawn;
	APhysicaTestInteractableActor* Exhibit = World->SpawnActor<APhysicaTestInteractableActor>(FVector(300, 0, 0), FRotator::ZeroRotator, Spawn);
	APhysicaTestPanelActor* Panel = World->SpawnActor<APhysicaTestPanelActor>(FVector(300, 400, 0), FRotator::ZeroRotator, Spawn);
	AActor* Player = World->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, Spawn);
	if (!TestNotNull(TEXT("exhibit"), Exhibit) || !TestNotNull(TEXT("panel"), Panel) || !TestNotNull(TEXT("player"), Player))
	{
		return false;
	}
	UPhysicaRayInteractorComponent* Interactor = NewObject<UPhysicaRayInteractorComponent>(Player);

	// Picking rules, from explicit hits.
	Interactor->UpdateFocusFromHit(FHitResult(Exhibit, Exhibit->Box, FVector(250, 0, 0), FVector(-1, 0, 0)), true);
	TestTrue(TEXT("actor-level interactable focused"), Interactor->GetFocusTarget() == Exhibit);
	TestTrue(TEXT("press starts interaction"), Interactor->PressInteract());
	Interactor->SetAxisValue(0.7f);
	Interactor->ReleaseInteract();
	TestEqual(TEXT("exhibit call order"), Exhibit->Log.Joined(), FString(TEXT("BeginFocus,BeginInteraction,Update(0.7),End:released")));

	Interactor->UpdateFocusFromHit(FHitResult(Panel, Panel->Frame, FVector(250, 400, 0), FVector(-1, 0, 0)), true);
	TestNull(TEXT("non-interactable frame gives no focus"), Interactor->GetFocusTarget());
	TestTrue(TEXT("exhibit lost focus"), Exhibit->Log.Joined().EndsWith(TEXT("EndFocus")));

	Interactor->UpdateFocusFromHit(FHitResult(Panel, Panel->Button, FVector(290, 400, 0), FVector(-1, 0, 0)), true);
	TestTrue(TEXT("interactable component focused, not its actor"), Interactor->GetFocusTarget() == Panel->Button);
	Interactor->UpdateFocusFromHit(FHitResult(), false);
	TestNull(TEXT("no hit, no focus"), Interactor->GetFocusTarget());
	TestEqual(TEXT("button focus events"), Panel->Button->Log.Joined(), FString(TEXT("BeginFocus,EndFocus")));

	// A real line trace in the world (headless physics scene).
	Interactor->TraceFromRay(FVector::ZeroVector, FVector(1, 0, 0));
	TestTrue(TEXT("trace along +X finds the exhibit"), Interactor->GetFocusTarget() == Exhibit);
	Interactor->MaxDistanceCm = 100.0f;
	Interactor->TraceFromRay(FVector::ZeroVector, FVector(1, 0, 0));
	TestNull(TEXT("exhibit beyond reach is ignored"), Interactor->GetFocusTarget());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
