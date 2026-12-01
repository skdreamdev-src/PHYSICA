#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicaInteractable.h"
#include "PhysicaConsoleControl.generated.h"

class APhysicaMassEnergyExhibit;

/** The REL-001 console's physical controls (VIS-006): four dials and two buttons. */
UENUM(BlueprintType)
enum class EPhysicaConsoleControl : uint8
{
	/** Turn: changes the input marked on the screen. Press: marks the next input. */
	MassDial,
	/** Turn or press: the next unit of the marked input. */
	UnitDial,
	/** Turn or press: the next mode. */
	ModeDial,
	/** Turn: more or fewer significant figures. Press: one more, wrapping to the fewest. */
	PrecisionDial,
	RunButton,
	ResetButton,
};

namespace Physica::Console
{
	inline constexpr int32 NumDials = 4;
	inline constexpr int32 NumButtons = 2;

	inline bool IsDial(EPhysicaConsoleControl Control) { return Control <= EPhysicaConsoleControl::PrecisionDial; }

	/**
	 * The value after turning a dial by Detents (negative turns down). Each detent moves the
	 * value by one unit in its second significant digit (1.0 -> 1.1, 0.90 -> 0.91, 250 -> 260)
	 * so every detent changes what the screen shows; going down past a power of ten the step
	 * shrinks (1.0 -> 0.99). From zero the first step up is 0.1. The value snaps to that
	 * two-digit grid and stays within [Min, Max] where set. Pure; tested in Physica.Presentation.Console.
	 */
	PHYSICAPRESENTATION_API double StepDialValue(double Value, int32 Detents, TOptional<double> Min, TOptional<double> Max);

	/** A dial mesh turns this far per detent, so a turn is visible. */
	inline constexpr double DegreesPerDetent = 15.0;
	/** How far a pressed button sinks, in cm. */
	inline constexpr double ButtonTravelCm = 0.6;
	/** Normalised drag (FPhysicaInteractionContext::AxisValue) per detent when a dial is dragged. */
	inline constexpr float AxisPerDetent = 0.05f;
}

/**
 * One console dial or button. It implements the shared interaction contract, so the desktop
 * pointer and VR controller rays use it the same way:
 *  - focus: a restrained focus-colour accent (EXP-REL-001 "Focused"), via the material state;
 *  - press and release without turning: PressControl on the exhibit (Run, Reset, next input...);
 *  - press and drag (desktop mouse, VR trigger axis): a dial turns one detent per AxisPerDetent;
 *  - Turn(): whole detents from the mouse wheel or a thumbstick.
 * The exhibit owns the behaviour (APhysicaMassEnergyExhibit::PressControl / TurnControl) and
 * places the mesh, including its turn angle and pressed travel.
 */
UCLASS(ClassGroup = (Physica))
class PHYSICAPRESENTATION_API UPhysicaConsoleControlComponent : public UStaticMeshComponent, public IPhysicaInteractable
{
	GENERATED_BODY()

public:
	UPhysicaConsoleControlComponent();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physica|Console")
	EPhysicaConsoleControl Control = EPhysicaConsoleControl::MassDial;

	/** Turns a dial by whole detents. Ignored for buttons and when the control is unavailable. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Console")
	void Turn(int32 Detents);

	bool IsFocused() const { return bFocused; }
	bool IsPressed() const { return bPressed; }
	/** The dial's visible turn, in detents since the exhibit was built. */
	int32 GetTurnDetents() const { return TurnDetents; }

	virtual bool CanInteract_Implementation(const FPhysicaInteractionContext& Context) const override;
	virtual void BeginFocus_Implementation(const FPhysicaInteractionContext& Context) override;
	virtual void EndFocus_Implementation(const FPhysicaInteractionContext& Context) override;
	virtual void BeginInteraction_Implementation(const FPhysicaInteractionContext& Context) override;
	virtual void UpdateInteraction_Implementation(const FPhysicaInteractionContext& Context) override;
	virtual void EndInteraction_Implementation(const FPhysicaInteractionContext& Context, bool bCancelled) override;
	virtual FText GetContextText_Implementation() const override;
	virtual EPhysicaInteractionFeedback GetFeedbackState_Implementation() const override;

	/** Re-applies the accent after the exhibit's state changed (e.g. Run became unavailable). */
	void RefreshLook();

private:
	APhysicaMassEnergyExhibit* GetExhibit() const;
	bool IsAvailable() const;

	bool bFocused = false;
	bool bPressed = false;
	float DragStartAxis = 0.f;
	int32 DragDetents = 0;
	int32 TurnDetents = 0;
};
