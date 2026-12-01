#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PhysicaExperimentSession.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaVisualization.h"
#include "PhysicaMassEnergyExhibit.generated.h"

class UStaticMeshComponent;

/**
 * The E=mc2 Mass-Energy Observatory (REL-001) as a placeable exhibit: the PH-REL-001 hero
 * model plus one experiment session. Desktop panel, VR console and the guided lesson all
 * drive the session through this actor. The actor adds no physics; it turns the session's
 * results into motion:
 *  - reaction mode with a valid result: the balance beam tilts towards the initial-mass pan
 *    in proportion to the relative mass difference (MakeBeamTiltDegrees);
 *  - rest-energy mode, invalid input, or no result yet: the beam is level.
 * The UI always shows the numbers as text; motion never replaces them.
 */
UCLASS()
class PHYSICAPRESENTATION_API APhysicaMassEnergyExhibit : public AActor
{
	GENERATED_BODY()

public:
	APhysicaMassEnergyExhibit();

	/** Mode and input IDs this exhibit visualizes (from REL-001.json). */
	static const FName ReactionModeId;
	static const FName InitialMassInputId;
	static const FName FinalMassInputId;
	static const FName MassResolutionOutputId;

	/** Experiment loaded from the content catalog at BeginPlay. */
	UPROPERTY(EditAnywhere, Category = "Physica|Exhibit")
	FString ExperimentId = TEXT("REL-001");

	/** Beam tilt at a 100% relative mass difference. */
	UPROPERTY(EditAnywhere, Category = "Physica|Exhibit", meta = (ClampMin = "0", ClampMax = "30"))
	double MaxBeamTiltDegrees = 12.0;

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

	/** Broadcast after every change to the session or the model; panels rebuild from GetPanelModel(). */
	FSimpleMulticastDelegate& OnStateChanged() { return StateChanged; }

	UFUNCTION(BlueprintPure, Category = "Physica|Exhibit")
	double GetBeamTiltDegrees() const { return BeamTiltDegrees; }

	const Physica::Visualization::FMassAccounting& GetMassAccounting() const { return MassAccounting; }

	UStaticMeshComponent* GetBaseMesh() const { return BaseMesh; }
	UStaticMeshComponent* GetCarouselMesh() const { return CarouselMesh; }
	UStaticMeshComponent* GetBeamMesh() const { return BeamMesh; }

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void PlaceMovingParts();
	void UpdateVisualState();

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> CarouselMesh;

	UPROPERTY(VisibleAnywhere, Category = "Physica|Exhibit")
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	TUniquePtr<FPhysicaExperimentSession> Session;
	Physica::Visualization::FMassAccounting MassAccounting;
	double BeamTiltDegrees = 0.0;
	FSimpleMulticastDelegate StateChanged;
};
