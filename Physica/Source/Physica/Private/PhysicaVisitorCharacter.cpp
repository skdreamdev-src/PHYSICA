#include "PhysicaVisitorCharacter.h"
#include "PhysicaConsoleControl.h"
#include "PhysicaRayInteractorComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"

namespace
{
	UInputAction* NewAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}

	/** Maps a key onto a 2D action as +X, -X, +Y or -Y (W/S feed Y, A/D feed X). */
	void MapDirection(UInputMappingContext* Context, UInputAction* Action, const FKey& Key, bool bYAxis, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bYAxis)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		}
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}

	/** Fires once per press, for keys that step a dial. */
	void MapStep(UInputMappingContext* Context, UInputAction* Action, const FKey& Key, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		Mapping.Triggers.Add(NewObject<UInputTriggerPressed>(Context));
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}
}

APhysicaVisitorCharacter::APhysicaVisitorCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34.f, CapsuleHalfHeightCm);
	// The capsule's centre is CapsuleHalfHeightCm above the floor.
	BaseEyeHeight = EyeHeightCm - CapsuleHalfHeightCm;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, BaseEyeHeight));
	Camera->bUsePawnControlRotation = true;

	Interactor = CreateDefaultSubobject<UPhysicaRayInteractorComponent>(TEXT("Interactor"));
	Interactor->MaxDistanceCm = 400.f;

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = WalkSpeedCmPerSecond;
	Movement->bOrientRotationToMovement = false;
	// Gentle starts and stops: no sudden acceleration (comfort, docs/06).
	Movement->MaxAcceleration = 600.f;
	Movement->BrakingDecelerationWalking = 600.f;
}

void APhysicaVisitorCharacter::CreateInputBindings()
{
	if (DesktopMappings)
	{
		return;
	}
	DesktopMappings = NewObject<UInputMappingContext>(this, TEXT("IMC_PhysicaDesktop"));
	MoveAction = NewAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	MouseMoveAction = NewAction(this, TEXT("IA_MouseMove"), EInputActionValueType::Axis2D);
	StickLookAction = NewAction(this, TEXT("IA_StickLook"), EInputActionValueType::Axis2D);
	LookHoldAction = NewAction(this, TEXT("IA_LookHold"), EInputActionValueType::Boolean);
	InteractAction = NewAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	StickInteractAction = NewAction(this, TEXT("IA_StickInteract"), EInputActionValueType::Boolean);
	TurnAction = NewAction(this, TEXT("IA_TurnDial"), EInputActionValueType::Axis1D);

	MapDirection(DesktopMappings, MoveAction, EKeys::W, true, false);
	MapDirection(DesktopMappings, MoveAction, EKeys::S, true, true);
	MapDirection(DesktopMappings, MoveAction, EKeys::D, false, false);
	MapDirection(DesktopMappings, MoveAction, EKeys::A, false, true);
	MapDirection(DesktopMappings, MoveAction, EKeys::Up, true, false);
	MapDirection(DesktopMappings, MoveAction, EKeys::Down, true, true);
	MapDirection(DesktopMappings, MoveAction, EKeys::Right, false, false);
	MapDirection(DesktopMappings, MoveAction, EKeys::Left, false, true);
	DesktopMappings->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	DesktopMappings->MapKey(MouseMoveAction, EKeys::Mouse2D);
	DesktopMappings->MapKey(StickLookAction, EKeys::Gamepad_Right2D);
	DesktopMappings->MapKey(LookHoldAction, EKeys::RightMouseButton);

	DesktopMappings->MapKey(InteractAction, EKeys::LeftMouseButton);
	DesktopMappings->MapKey(InteractAction, EKeys::E);
	DesktopMappings->MapKey(StickInteractAction, EKeys::Gamepad_FaceButton_Bottom);

	DesktopMappings->MapKey(TurnAction, EKeys::MouseWheelAxis);
	MapStep(DesktopMappings, TurnAction, EKeys::PageUp, false);
	MapStep(DesktopMappings, TurnAction, EKeys::PageDown, true);
	MapStep(DesktopMappings, TurnAction, EKeys::Gamepad_DPad_Up, false);
	MapStep(DesktopMappings, TurnAction, EKeys::Gamepad_DPad_Down, true);
}

void APhysicaVisitorCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	CreateInputBindings();
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Input = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr)
	{
		Input->AddMappingContext(DesktopMappings, 0);
	}
}

void APhysicaVisitorCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	CreateInputBindings();
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		return;
	}
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APhysicaVisitorCharacter::OnMove);
	Input->BindAction(MouseMoveAction, ETriggerEvent::Triggered, this, &APhysicaVisitorCharacter::OnMouseMove);
	Input->BindAction(StickLookAction, ETriggerEvent::Triggered, this, &APhysicaVisitorCharacter::OnStickLook);
	Input->BindAction(LookHoldAction, ETriggerEvent::Started, this, &APhysicaVisitorCharacter::OnLookHeld);
	Input->BindAction(LookHoldAction, ETriggerEvent::Completed, this, &APhysicaVisitorCharacter::OnLookReleased);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &APhysicaVisitorCharacter::OnInteractPressed);
	Input->BindAction(InteractAction, ETriggerEvent::Completed, this, &APhysicaVisitorCharacter::OnInteractReleased);
	Input->BindAction(StickInteractAction, ETriggerEvent::Started, this, &APhysicaVisitorCharacter::OnStickInteract);
	Input->BindAction(StickInteractAction, ETriggerEvent::Completed, this, &APhysicaVisitorCharacter::OnInteractReleased);
	Input->BindAction(TurnAction, ETriggerEvent::Triggered, this, &APhysicaVisitorCharacter::OnTurn);
}

void APhysicaVisitorCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdatePointer();
}

void APhysicaVisitorCharacter::UpdatePointer()
{
	if (Interactor->IsInteracting())
	{
		return; // keep the held control while dragging
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	FVector Origin = Camera->GetComponentLocation();
	FVector Direction = Camera->GetForwardVector();
	if (PlayerController && PointerOverride.IsSet())
	{
		// A scripted pointer (the video guide): the same ray, through a given screen position.
		FVector ScriptedOrigin;
		FVector ScriptedDirection;
		if (PlayerController->DeprojectScreenPositionToWorld(PointerOverride->X, PointerOverride->Y, ScriptedOrigin, ScriptedDirection))
		{
			Origin = ScriptedOrigin;
			Direction = ScriptedDirection;
		}
	}
	else if (PlayerController && !bPointFromViewCentre && !bLooking)
	{
		// Desktop: the ray goes through the mouse cursor.
		FVector CursorOrigin;
		FVector CursorDirection;
		if (PlayerController->DeprojectMousePositionToWorld(CursorOrigin, CursorDirection))
		{
			Origin = CursorOrigin;
			Direction = CursorDirection;
		}
	}
	Interactor->TraceFromRay(Origin, Direction);
}

bool APhysicaVisitorCharacter::TurnFocusedDial(int32 Detents)
{
	UPhysicaConsoleControlComponent* Dial = Cast<UPhysicaConsoleControlComponent>(Interactor->GetFocusTarget());
	if (!Dial || !Physica::Console::IsDial(Dial->Control) || Detents == 0)
	{
		return false;
	}
	Dial->Turn(Detents);
	return true;
}

void APhysicaVisitorCharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator Yaw(0.0, GetControlRotation().Yaw, 0.0);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
}

void APhysicaVisitorCharacter::OnMouseMove(const FInputActionValue& Value)
{
	const FVector2D Delta = Value.Get<FVector2D>();
	bPointFromViewCentre = false;
	if (bLooking)
	{
		AddControllerYawInput(Delta.X);
		AddControllerPitchInput(-Delta.Y);
	}
	else if (Interactor->IsInteracting())
	{
		// Dragging a held dial sideways turns it (UPhysicaConsoleControlComponent::AxisPerDetent).
		DragAxis += Delta.X * DragAxisPerCount;
		Interactor->SetAxisValue(DragAxis);
	}
}

void APhysicaVisitorCharacter::OnStickLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	bPointFromViewCentre = true;
	// Moderate turn rate, degrees per frame at full deflection (comfort, docs/06).
	AddControllerYawInput(Axis.X * 1.5f);
	AddControllerPitchInput(-Axis.Y * 1.5f);
}

void APhysicaVisitorCharacter::OnLookHeld(const FInputActionValue& Value)
{
	bLooking = true;
}

void APhysicaVisitorCharacter::OnLookReleased(const FInputActionValue& Value)
{
	bLooking = false;
}

void APhysicaVisitorCharacter::OnInteractPressed(const FInputActionValue& Value)
{
	bPointFromViewCentre = false;
	UpdatePointer();
	DragAxis = 0.f;
	Interactor->SetAxisValue(DragAxis);
	Interactor->PressInteract();
}

void APhysicaVisitorCharacter::OnStickInteract(const FInputActionValue& Value)
{
	bPointFromViewCentre = true;
	UpdatePointer();
	Interactor->PressInteract();
}

void APhysicaVisitorCharacter::OnInteractReleased(const FInputActionValue& Value)
{
	Interactor->ReleaseInteract();
}

void APhysicaVisitorCharacter::OnTurn(const FInputActionValue& Value)
{
	const float Amount = Value.Get<float>();
	if (Amount != 0.f)
	{
		TurnFocusedDial(Amount > 0.f ? 1 : -1);
	}
}
