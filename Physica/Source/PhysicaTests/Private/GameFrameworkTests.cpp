#include "PhysicaTestUtils.h"
#include "PhysicaConsoleControl.h"
#include "PhysicaContentCatalog.h"
#include "PhysicaGameMode.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaPlayerController.h"
#include "PhysicaRayInteractorComponent.h"
#include "PhysicaVisitorCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameMapsSettings.h"
#include "InputMappingContext.h"
#include "Misc/ScopeExit.h"

// The desktop slice (backlog P1-007): game mode, visitor, key bindings, and the visitor's own
// interaction ray operating the console. How it looks and plays is checked in the "play" renders
// (scripts/Capture-Showcase.ps1 -Set play); comfort needs people (D-017).

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaGameSetupTest, "Physica.Game.DesktopSetup", PHYSICA_TEST_FLAGS)
bool FPhysicaGameSetupTest::RunTest(const FString& Parameters)
{
	const APhysicaGameMode* Mode = GetDefault<APhysicaGameMode>();
	TestTrue(TEXT("the visitor is the default pawn"), Mode->DefaultPawnClass == APhysicaVisitorCharacter::StaticClass());
	TestTrue(TEXT("the desktop controller"), Mode->PlayerControllerClass == APhysicaPlayerController::StaticClass());

	// The project starts on the slice map with this game mode (DefaultEngine.ini).
	TestEqual(TEXT("default map"), UGameMapsSettings::GetGameDefaultMap(), FString(TEXT("/Game/Maps/L_REL001_Observatory")));
	TestEqual(TEXT("default game mode"), UGameMapsSettings::GetGlobalDefaultGameMode(), FString(TEXT("/Script/Physica.PhysicaGameMode")));

	const APhysicaVisitorCharacter* Visitor = GetDefault<APhysicaVisitorCharacter>();
	const float EyeAboveFloor = Visitor->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() + Visitor->BaseEyeHeight;
	TestEqual(TEXT("eyes 167 cm above the floor"), EyeAboveFloor, APhysicaVisitorCharacter::EyeHeightCm);
	TestEqual(TEXT("camera at eye height"), static_cast<float>(Visitor->GetCamera()->GetRelativeLocation().Z), Visitor->BaseEyeHeight);
	TestEqual(TEXT("museum walking pace"), Visitor->GetCharacterMovement()->MaxWalkSpeed, APhysicaVisitorCharacter::WalkSpeedCmPerSecond);
	TestTrue(TEXT("the interaction ray reaches the console from the visitor position"), Visitor->GetInteractor()->MaxDistanceCm >= 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaVisitorInputTest, "Physica.Game.DesktopBindings", PHYSICA_TEST_FLAGS)
bool FPhysicaVisitorInputTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("world"), World))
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
	World->InitializeActorsForPlay(FURL());
	APhysicaVisitorCharacter* Visitor = World->SpawnActor<APhysicaVisitorCharacter>();
	if (!TestNotNull(TEXT("visitor"), Visitor))
	{
		return false;
	}
	Visitor->CreateInputBindings();
	const UInputMappingContext* Mappings = Visitor->GetDesktopMappings();
	if (!TestNotNull(TEXT("desktop mappings"), Mappings))
	{
		return false;
	}
	TMap<FKey, FName> Bound;
	for (const FEnhancedActionKeyMapping& Mapping : Mappings->GetMappings())
	{
		Bound.Add(Mapping.Key, Mapping.Action ? Mapping.Action->GetFName() : NAME_None);
	}
	const TPair<FKey, const TCHAR*> Expected[] = {
		{ EKeys::W, TEXT("IA_Move") }, { EKeys::A, TEXT("IA_Move") }, { EKeys::S, TEXT("IA_Move") }, { EKeys::D, TEXT("IA_Move") },
		{ EKeys::Up, TEXT("IA_Move") }, { EKeys::Gamepad_Left2D, TEXT("IA_Move") },
		{ EKeys::Mouse2D, TEXT("IA_MouseMove") }, { EKeys::RightMouseButton, TEXT("IA_LookHold") }, { EKeys::Gamepad_Right2D, TEXT("IA_StickLook") },
		{ EKeys::LeftMouseButton, TEXT("IA_Interact") }, { EKeys::E, TEXT("IA_Interact") }, { EKeys::Gamepad_FaceButton_Bottom, TEXT("IA_StickInteract") },
		{ EKeys::MouseWheelAxis, TEXT("IA_TurnDial") }, { EKeys::PageUp, TEXT("IA_TurnDial") }, { EKeys::Gamepad_DPad_Down, TEXT("IA_TurnDial") },
	};
	for (const TPair<FKey, const TCHAR*>& Entry : Expected)
	{
		const FName* Action = Bound.Find(Entry.Key);
		TestTrue(FString::Printf(TEXT("%s -> %s"), *Entry.Key.ToString(), Entry.Value), Action && *Action == FName(Entry.Value));
	}
	return true;
}

// Editor-only like the other exhibit tests (imported meshes).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaVisitorUsesConsoleTest, "Physica.Game.VisitorUsesConsole",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaVisitorUsesConsoleTest::RunTest(const FString& Parameters)
{
	FPhysicaContentCatalog Catalog;
	FPhysicaContentCatalog::FLoadOptions Options;
	Options.bApplyReleaseGate = false;
	Catalog.Load(Options);
	const FPhysicaExperimentDefinition* Rel001 = Catalog.FindExperiment(TEXT("REL-001"));
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("REL-001"), Rel001) || !TestNotNull(TEXT("world"), World))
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
	World->InitializeActorsForPlay(FURL());
	APhysicaMassEnergyExhibit* Exhibit = World->SpawnActor<APhysicaMassEnergyExhibit>(FVector::ZeroVector, FRotator::ZeroRotator);
	// Where the slice map's player start puts the visitor: 1.55 m in front of the console screen, facing it.
	APhysicaVisitorCharacter* Visitor = World->SpawnActor<APhysicaVisitorCharacter>(FVector(0.0, 420.0, 92.0), FRotator(0.0, -90.0, 0.0));
	if (!TestNotNull(TEXT("exhibit"), Exhibit) || !TestNotNull(TEXT("visitor"), Visitor) || !TestTrue(TEXT("REL-001 started"), Exhibit->StartExperiment(*Rel001)))
	{
		return false;
	}
	UPhysicaRayInteractorComponent* Ray = Visitor->GetInteractor();
	const FVector Eye = Visitor->GetCamera()->GetComponentLocation();
	auto PointAt = [&](EPhysicaConsoleControl Control)
	{
		Ray->TraceFromRay(Eye, (Exhibit->GetConsoleControl(Control)->GetComponentLocation() - Eye).GetSafeNormal());
		return Ray->GetFocusTarget() == Exhibit->GetConsoleControl(Control);
	};

	// From the visitor's eye, the ray reaches each control (nothing on the desk blocks it).
	for (int32 Index = 0; Index < Physica::Console::NumDials + Physica::Console::NumButtons; ++Index)
	{
		TestTrue(FString::Printf(TEXT("the visitor can point at control %d"), Index), PointAt(static_cast<EPhysicaConsoleControl>(Index)));
	}

	// Run through the visitor's own ray: press and release, as the left mouse button does.
	TestTrue(TEXT("pointing at Run"), PointAt(EPhysicaConsoleControl::RunButton));
	TestTrue(TEXT("press accepted"), Ray->PressInteract());
	Ray->ReleaseInteract();
	TestTrue(TEXT("the experiment ran"), Exhibit->GetPanelModel().Status == Physica::Presentation::EPanelStatus::Succeeded);

	// The mouse wheel over the mass dial changes the marked input.
	TestTrue(TEXT("pointing at the mass dial"), PointAt(EPhysicaConsoleControl::MassDial));
	const double Before = Exhibit->GetPanelModel().Inputs[0].DisplayValue;
	TestTrue(TEXT("the wheel turns the dial"), Visitor->TurnFocusedDial(1));
	TestTrue(TEXT("the value went up one step"), Exhibit->GetPanelModel().Inputs[0].DisplayValue > Before);
	TestTrue(TEXT("pointing at Run"), PointAt(EPhysicaConsoleControl::RunButton));
	TestFalse(TEXT("the wheel does nothing on a button"), Visitor->TurnFocusedDial(1));
	return true;
}
