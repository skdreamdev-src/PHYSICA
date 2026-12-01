#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PhysicaVisitorCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UPhysicaRayInteractorComponent;
struct FInputActionValue;

/**
 * The desktop visitor (backlog P1-007): walks at museum pace with eyes at 167 cm, and points
 * at exhibit controls through UPhysicaRayInteractorComponent, the same interaction contract
 * the VR hands will use (P1-008).
 *
 * Desktop bindings (Enhanced Input, created in code so they need no assets):
 *   W A S D / arrow keys: walk        Right mouse held + move mouse: look
 *   Left click / E: press the control under the cursor (hold and drag sideways to turn a dial)
 *   Mouse wheel, Page Up / Page Down: turn the dial under the cursor
 * Gamepad: left stick walk, right stick look, A press, d-pad up/down turn; it points from the
 * centre of the view. The cursor stays visible so the desktop panel can be clicked as well.
 */
UCLASS()
class PHYSICA_API APhysicaVisitorCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APhysicaVisitorCharacter();

	/** Eye height above the floor, cm (adult standing median about 160-170). */
	static constexpr float EyeHeightCm = 167.f;
	static constexpr float CapsuleHalfHeightCm = 90.f;
	/** Museum walking pace, cm/s. */
	static constexpr float WalkSpeedCmPerSecond = 150.f;
	/**
	 * Dial axis per unit of mouse movement while a dial is held. Mouse2D arrives as pixels x 0.07
	 * (DefaultInput.ini), so this is about 20 pixels of sideways drag per detent
	 * (UPhysicaConsoleControlComponent's AxisPerDetent 0.05).
	 */
	static constexpr float DragAxisPerCount = 0.035f;

	UPhysicaRayInteractorComponent* GetInteractor() const { return Interactor; }
	UCameraComponent* GetCamera() const { return Camera; }
	const UInputMappingContext* GetDesktopMappings() const { return DesktopMappings; }

	/** Turns the dial under the pointer (if it is one) by whole detents. Returns whether a dial took it. */
	bool TurnFocusedDial(int32 Detents);

	/** Creates the desktop input actions and their key mappings (once; also called on possession). */
	void CreateInputBindings();

	/**
	 * Points through this viewport position (pixels) instead of the mouse cursor, until reset.
	 * Used by scripted demonstrations (the video guide); the ray, focus and press are unchanged.
	 */
	void SetPointerOverride(TOptional<FVector2D> ViewportPosition) { PointerOverride = ViewportPosition; }

	/** Traces the pointer ray now (it also runs every tick). */
	void RefreshPointer() { UpdatePointer(); }

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;

private:
	void UpdatePointer();
	void OnMove(const FInputActionValue& Value);
	void OnMouseMove(const FInputActionValue& Value);
	void OnStickLook(const FInputActionValue& Value);
	void OnLookHeld(const FInputActionValue& Value);
	void OnLookReleased(const FInputActionValue& Value);
	void OnInteractPressed(const FInputActionValue& Value);
	void OnInteractReleased(const FInputActionValue& Value);
	void OnTurn(const FInputActionValue& Value);
	void OnStickInteract(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, Category = "Physica|Visitor")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Visitor")
	TObjectPtr<UPhysicaRayInteractorComponent> Interactor;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DesktopMappings;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MouseMoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StickLookAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookHoldAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> StickInteractAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TurnAction;

	bool bLooking = false;
	TOptional<FVector2D> PointerOverride;
	/** The last press came from the gamepad, so the pointer follows the view centre until the mouse moves. */
	bool bPointFromViewCentre = false;
	float DragAxis = 0.f;
};
