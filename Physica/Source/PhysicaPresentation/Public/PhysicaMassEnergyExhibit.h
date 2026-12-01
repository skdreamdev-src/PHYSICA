#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PhysicaConsoleControl.h"
#include "PhysicaExperimentSession.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaVisualization.h"
#include "PhysicaMassEnergyExhibit.generated.h"

class SPhysicaExhibitPanel;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class UWidgetComponent;

/**
 * The E=mc2 Mass-Energy Observatory (REL-001) as a placeable exhibit: the PH-REL-001 hero
 * model plus one experiment session. Desktop panel, VR console and the guided lesson all
 * drive the session through this actor. The actor adds no physics; it turns the session's
 * results into motion and light:
 *  - balance beam: in reaction mode with a valid result it tilts towards the initial-mass pan
 *    in proportion to the relative mass difference (MakeBeamTiltDegrees); otherwise level;
 *  - energy arc: the mode's energy result on a proportional "nice" scale (MakeProportionalScale),
 *    one lit segment per 1/24 of full scale, with the full scale written on the console screen
 *    (EXP-REL-001 "Result: energy-scale arc expands proportionally"); idle glow without a result;
 *  - sample carousel: turns one holder when the sample mass changes (the input mass indicator,
 *    EXP-REL-001 lesson step 4). It never shows the sample being used up.
 * The UI always shows the numbers as text; motion never replaces them. With reduced motion,
 * changes are applied at once instead of animated.
 *
 * The console's dials and buttons (UPhysicaConsoleControlComponent) offer the same actions as
 * the panel's buttons, so the console works in VR without a pointer on the small screen.
 */
UCLASS()
class PHYSICAPRESENTATION_API APhysicaMassEnergyExhibit : public AActor
{
	GENERATED_BODY()

public:
	APhysicaMassEnergyExhibit();

	/** Mode, input and output IDs this exhibit visualizes (from REL-001.json). */
	static const FName RestEnergyModeId;
	static const FName ReactionModeId;
	static const FName RestMassInputId;
	static const FName InitialMassInputId;
	static const FName FinalMassInputId;
	static const FName RestEnergyOutputId;
	static const FName ReleasedEnergyOutputId;
	static const FName MassResolutionOutputId;

	/** Segments in the energy arc (model.py SEGMENTS). */
	static constexpr int32 NumArcSegments = 24;
	/** Holders on the sample carousel (model.py); one holder step per sample change. */
	static constexpr int32 NumCarouselHolders = 6;

	/** Experiment loaded from the content catalog at BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Physica|Exhibit")
	FString ExperimentId = TEXT("REL-001");

	/** The PH-REL-001 meshes (Content/Art/Exhibits/REL001), loaded on construction. */
	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> BaseMeshAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> CarouselMeshAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> BeamMeshAsset;

	/** One mesh for both pans. */
	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> PanMeshAsset;

	/** One mesh for all 24 arc segments, turned to each segment's socket. */
	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> ArcSegmentMeshAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> DialMeshAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	TSoftObjectPtr<UStaticMesh> ButtonMeshAsset;

	/**
	 * Folder of the material instances (MI_<slot>) that replace the importer's flat materials,
	 * matched by material slot name (scripts/Build-ArtMaterials.ps1). A slot without an instance
	 * keeps its imported material.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Physica|Exhibit|Art")
	FString MaterialFolder = TEXT("/Game/Art/Exhibits/REL001/Materials");

	/** Beam tilt at a 100% relative mass difference. */
	UPROPERTY(EditAnywhere, Category = "Physica|Exhibit", meta = (ClampMin = "0", ClampMax = "30"))
	double MaxBeamTiltDegrees = 12.0;

	/** Apply changes at once instead of animating them (the learner's reduced-motion setting). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physica|Exhibit")
	bool bReducedMotion = false;

	/** Starts (or restarts) the session. False when the definition lacks the reaction mode this exhibit shows. */
	bool StartExperiment(const FPhysicaExperimentDefinition& Definition);

	bool HasSession() const { return Session.IsValid(); }
	const FPhysicaExperimentSession* GetSession() const { return Session.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Physica|Exhibit")
	bool SelectMode(FName ModeId);

	/** Value in the input's current display unit. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Exhibit")
	bool SetInputFromDisplay(FName InputId, double Value);

	/** Runs the calculation and updates the model. False when the inputs are invalid. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Exhibit")
	bool Run();

	/** Restores the mode's defaults and levels the beam. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Exhibit")
	void ResetExperiment();

	/** Changes the unit an input is shown and typed in. Only the input's listed display units are accepted. */
	UFUNCTION(BlueprintCallable, Category = "Physica|Exhibit")
	bool SetDisplayUnit(FName InputId, EPhysicaUnit Unit);

	/** Clamped to the experiment's allowed range; returns the value applied (0 without a session). */
	UFUNCTION(BlueprintCallable, Category = "Physica|Exhibit")
	int32 SetSignificantFigures(int32 Requested);

	/** Everything the desktop panel and the VR console show, built from the current session. */
	Physica::Presentation::FExhibitPanelModel GetPanelModel() const;

	/** The last result in everyday words ("What this means"); empty without a result. */
	TArray<FText> DescribeResultPlainly() const;

	/** Sets an input from a value in its SI unit (kg for masses), converted to the unit it is shown in. */
	bool SetInputSI(FName InputId, double ValueSI);

	/** A guided-tour step done for the visitor ("Do it for me"): the mode, these SI inputs, then Run. */
	bool DoLessonAction(FName ModeId, const TArray<TPair<FName, double>>& InputsSI);

	/** Broadcast after every change to the session or the model; panels rebuild from GetPanelModel(). */
	FSimpleMulticastDelegate& OnStateChanged() { return StateChanged; }

	// ---- Console controls (VIS-006): the panel's actions on physical dials and buttons.

	/** False when the control would do nothing now (no session, Run with invalid inputs). */
	bool CanUseControl(EPhysicaConsoleControl Control) const;
	/** A press without turning: Run, Reset, next input (mass dial), next unit, next mode, one more figure. */
	void PressControl(EPhysicaConsoleControl Control);
	/** Whole detents on a dial; negative turns down. Buttons ignore it. */
	void TurnControl(EPhysicaConsoleControl Control, int32 Detents);
	/** Short prompt for desktop tooltips and VR hand hints, e.g. "Turn: Total initial mass. Press: next value". */
	FText GetControlHint(EPhysicaConsoleControl Control) const;
	/** The input the mass and unit dials change; marked on the console screen. None without a session. */
	FName GetDialInputId() const;
	UPhysicaConsoleControlComponent* GetConsoleControl(EPhysicaConsoleControl Control) const;
	/** Places a control at its socket with its turn angle and pressed travel. */
	void PlaceConsoleControl(UPhysicaConsoleControlComponent* Control);

	// ---- State shown by the model, for tests and the capture manifest.

	UFUNCTION(BlueprintPure, Category = "Physica|Exhibit")
	double GetBeamTiltDegrees() const { return BeamTiltDegrees; }

	const Physica::Visualization::FMassAccounting& GetMassAccounting() const { return MassAccounting; }
	/** The scale the energy arc shows; bHasValue is false when there is no energy result. */
	const Physica::Visualization::FProportionalScale& GetArcScale() const { return ArcScale; }
	/** Segments lit once any animation has finished. */
	int32 GetArcTargetLitSegments() const { return ArcTargetLit; }
	/** Segments lit right now. */
	int32 GetArcLitSegments() const { return ArcShownLit; }
	/** The carousel's yaw once any animation has finished, in degrees. */
	double GetCarouselTargetYaw() const { return CarouselTargetYaw; }

	UStaticMeshComponent* GetBaseMesh() const { return BaseMesh; }
	UStaticMeshComponent* GetCarouselMesh() const { return CarouselMesh; }
	UStaticMeshComponent* GetBeamMesh() const { return BeamMesh; }
	/** Left pan: the initial mass (-X, the visitor's left). */
	UStaticMeshComponent* GetInitialPanMesh() const { return InitialPanMesh; }
	/** Right pan: the final mass (+X). */
	UStaticMeshComponent* GetFinalPanMesh() const { return FinalPanMesh; }
	/** Arc segment Index (0 = first to light, at the visitor's left). */
	UStaticMeshComponent* GetArcSegment(int32 Index) const { return ArcSegments.IsValidIndex(Index) ? ArcSegments[Index] : nullptr; }
	UTextRenderComponent* GetControlLabel(EPhysicaConsoleControl Control) const;
	/** The console screen, showing the exhibit panel in the world (the VR console, and desktop up close). */
	UWidgetComponent* GetConsoleScreen() const { return ConsoleScreen; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void LoadMeshes();
	void ApplyMaterials();
	void PlaceMovingParts();
	void PlacePans();
	void PlaceArcSegments();
	void PlaceConsoleControls();
	void UpdateVisualState();
	void UpdateArc();
	void UpdateCarousel();
	void ShowArcSegments(int32 Lit);
	bool ShouldAnimate() const;
	/** Keeps the mass dial's input within the current mode's inputs. */
	void ClampDialInput();

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> CarouselMesh;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	/** The pans hang from hooks at the beam ends: they follow the hooks but stay upright, as on a real balance. */
	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> InitialPanMesh;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> FinalPanMesh;

	/** In lighting order: 0 at the visitor's left, sweeping clockwise over the back. */
	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TArray<TObjectPtr<UStaticMeshComponent>> ArcSegments;

	/** Mass, unit, mode and precision dials, then Run and Reset (EPhysicaConsoleControl order). */
	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TArray<TObjectPtr<UPhysicaConsoleControlComponent>> ConsoleControls;

	/** One label per control, in the same order: under each dial, on top of each button. */
	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TArray<TObjectPtr<UTextRenderComponent>> ControlLabels;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UWidgetComponent> ConsoleScreen;

	/** The Slate panel on the console screen (created at BeginPlay when Slate is running). */
	TSharedPtr<SPhysicaExhibitPanel> ConsolePanel;

	/** Hook positions relative to the beam pivot with the beam level (from the base mesh sockets). */
	FVector InitialHookOffset = FVector(-60.0, 0.0, -1.0);
	FVector FinalHookOffset = FVector(60.0, 0.0, -1.0);
	/** Each control's socket position on the base (cm); unset until the base mesh is loaded. */
	TArray<TOptional<FVector>> ControlSockets;

	TUniquePtr<FPhysicaExperimentSession> Session;
	Physica::Visualization::FMassAccounting MassAccounting;
	Physica::Visualization::FProportionalScale ArcScale;
	double BeamTiltDegrees = 0.0;
	/** Index into the mode's inputs of the one the mass dial changes. */
	int32 DialInputIndex = 0;

	// Animation state (Tick runs only while something animates).
	int32 ArcTargetLit = 0;
	int32 ArcShownLit = 0;
	int32 ArcAnimFrom = 0;
	float ArcAnimElapsed = 0.f;
	float ArcAnimDuration = 0.f;
	double CarouselTargetYaw = 0.0;
	double CarouselAnimFrom = 0.0;
	float CarouselAnimElapsed = 0.f;
	float CarouselAnimDuration = 0.f;
	/** The sample mass (kg) the carousel last showed; unset before the first session. */
	TOptional<double> CarouselSampleKg;
	/** The session run whose result the arc shows: a new run sweeps the arc up from empty. */
	int32 ArcShownRunCount = INDEX_NONE;

	FSimpleMulticastDelegate StateChanged;
};
