#include "PhysicaTestUtils.h"
#include "PhysicaContentCatalog.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaVisualization.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaBeamTiltMappingTest, "Physica.Presentation.Exhibit.BeamTiltMapping", PHYSICA_TEST_FLAGS)
bool FPhysicaBeamTiltMappingTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Visualization;

	// Proportional to the relative difference, full tilt at 100%.
	TestTrue(TEXT("10% difference tilts 1.2 degrees"), FMath::IsNearlyEqual(MakeBeamTiltDegrees(MakeMassAccounting(1.0, 0.9, 0.0), 12.0), 1.2, 1e-12));
	TestTrue(TEXT("final mass zero is full tilt"), FMath::IsNearlyEqual(MakeBeamTiltDegrees(MakeMassAccounting(1.0, 0.0, 0.0), 12.0), 12.0, 1e-12));

	// Final heavier than initial (energy input): tilts the other way, clamped at full tilt.
	TestTrue(TEXT("final heavier tilts negative"), MakeBeamTiltDegrees(MakeMassAccounting(1.0, 1.5, 0.0), 12.0) < 0.0);
	TestTrue(TEXT("tilt never exceeds the maximum"), FMath::IsNearlyEqual(MakeBeamTiltDegrees(MakeMassAccounting(1.0, 5.0, 0.0), 12.0), -12.0, 1e-12));

	// Linear: doubling the difference doubles the tilt (the lesson's key relationship).
	const double Small = MakeBeamTiltDegrees(MakeMassAccounting(1.0, 0.98, 0.0), 12.0);
	const double Double = MakeBeamTiltDegrees(MakeMassAccounting(1.0, 0.96, 0.0), 12.0);
	TestTrue(TEXT("doubling the difference doubles the tilt"), FMath::IsNearlyEqual(Double, 2.0 * Small, 1e-12));

	// Level when nothing honest can be shown.
	TestEqual(TEXT("equal masses are level"), MakeBeamTiltDegrees(MakeMassAccounting(1.0, 1.0, 0.0), 12.0), 0.0);
	TestEqual(TEXT("below resolution is level"), MakeBeamTiltDegrees(MakeMassAccounting(1.0, 1.0 - 1e-18, 1e-16), 12.0), 0.0);
	TestEqual(TEXT("invalid accounting is level"), MakeBeamTiltDegrees(MakeMassAccounting(0.0, 0.0, 0.0), 12.0), 0.0);
	TestEqual(TEXT("NaN maximum is level"), MakeBeamTiltDegrees(MakeMassAccounting(1.0, 0.5, 0.0), PhysicaTest::NaN), 0.0);
	TestEqual(TEXT("zero maximum is level"), MakeBeamTiltDegrees(MakeMassAccounting(1.0, 0.5, 0.0), 0.0), 0.0);
	return true;
}

// Editor-only for now: the exhibit meshes are cooked (DirectoriesToAlwaysCook) but no packaged
// build has been run on this machine to prove it (D-006).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaMassEnergyExhibitTest, "Physica.Presentation.Exhibit.MassEnergyObservatory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaMassEnergyExhibitTest::RunTest(const FString& Parameters)
{
	FPhysicaContentCatalog Catalog;
	FPhysicaContentCatalog::FLoadOptions Options;
	Options.bApplyReleaseGate = false;
	Catalog.Load(Options);
	const FPhysicaExperimentDefinition* Rel001 = Catalog.FindExperiment(TEXT("REL-001"));
	const FPhysicaExperimentDefinition* Rel002 = Catalog.FindExperiment(TEXT("REL-002"));
	if (!TestNotNull(TEXT("REL-001 definition"), Rel001) || !TestNotNull(TEXT("REL-002 definition"), Rel002))
	{
		return false;
	}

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
	World->InitializeActorsForPlay(FURL());

	APhysicaMassEnergyExhibit* Exhibit = World->SpawnActor<APhysicaMassEnergyExhibit>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("exhibit spawned"), Exhibit))
	{
		return false;
	}

	// The hero model is assembled from the imported meshes, moving parts at their pivots.
	TestNotNull(TEXT("base mesh assigned"), Exhibit->GetBaseMesh()->GetStaticMesh().Get());
	TestNotNull(TEXT("carousel mesh assigned"), Exhibit->GetCarouselMesh()->GetStaticMesh().Get());
	TestNotNull(TEXT("beam mesh assigned"), Exhibit->GetBeamMesh()->GetStaticMesh().Get());
	TestTrue(TEXT("carousel at its pivot (62 cm)"), Exhibit->GetCarouselMesh()->GetRelativeLocation().Equals(FVector(0, 0, 62), 0.05));
	TestTrue(TEXT("beam at its pivot (122 cm)"), Exhibit->GetBeamMesh()->GetRelativeLocation().Equals(FVector(0, 0, 122), 0.05));
	TestTrue(TEXT("moving parts upright"), Exhibit->GetCarouselMesh()->GetRelativeRotation().IsNearlyZero(1e-3)
		&& Exhibit->GetBeamMesh()->GetRelativeRotation().IsNearlyZero(1e-3));
	TestTrue(TEXT("beam can move"), Exhibit->GetBeamMesh()->Mobility == EComponentMobility::Movable);
	TestTrue(TEXT("both pans use the pan mesh"), Exhibit->GetInitialPanMesh()->GetStaticMesh().Get() != nullptr
		&& Exhibit->GetInitialPanMesh()->GetStaticMesh() == Exhibit->GetFinalPanMesh()->GetStaticMesh());
	TestTrue(TEXT("initial pan at its hook (-60, 0, 121)"), Exhibit->GetInitialPanMesh()->GetRelativeLocation().Equals(FVector(-60, 0, 121), 0.05));
	TestTrue(TEXT("final pan at its hook (60, 0, 121)"), Exhibit->GetFinalPanMesh()->GetRelativeLocation().Equals(FVector(60, 0, 121), 0.05));
	// The console screen shows the panel on the screen face, facing the visitor (+Y) up the 20-degree slope.
	if (const UWidgetComponent* Screen = Exhibit->GetConsoleScreen())
	{
		const double Tilt = FMath::DegreesToRadians(20.0);
		TestTrue(TEXT("console screen on the screen face"), Screen->GetRelativeLocation().Equals(FVector(-30.0, 264.76, 95.15), 0.05));
		TestTrue(TEXT("console screen faces the visitor"), Screen->GetForwardVector().Equals(FVector(0.0, FMath::Sin(Tilt), FMath::Cos(Tilt)), 1e-4));
		TestTrue(TEXT("console screen is 60 x 35 cm (VIS-005)"), (Screen->GetDrawSize() * Screen->GetRelativeScale3D().Y).Equals(FVector2D(60.0, 35.0), 1e-3));
		TestTrue(TEXT("console screen keeps redrawing off view, so it never shows a stale result (VIS-022)"), Screen->GetTickWhenOffscreen() && Screen->GetRedrawTime() <= 0.1f);
	}
	else
	{
		AddError(TEXT("no console screen"));
	}
	TestTrue(TEXT("pans are not children of the beam"), Exhibit->GetInitialPanMesh()->GetAttachParent() == Exhibit->GetBaseMesh()
		&& Exhibit->GetFinalPanMesh()->GetAttachParent() == Exhibit->GetBaseMesh());

	// No session in a world without a game instance; nothing moves.
	TestFalse(TEXT("no session before start"), Exhibit->HasSession());
	TestFalse(TEXT("run without a session fails"), Exhibit->Run());
	TestEqual(TEXT("beam level without a session"), Exhibit->GetBeamTiltDegrees(), 0.0);

	// Without a session the panel has nothing to press and says so.
	using Physica::Presentation::EPanelStatus;
	TestTrue(TEXT("panel unavailable without a session"), Exhibit->GetPanelModel().Status == EPanelStatus::Unavailable
		&& !Exhibit->GetPanelModel().bCanRun);
	TestFalse(TEXT("no unit change without a session"), Exhibit->SetDisplayUnit(APhysicaMassEnergyExhibit::InitialMassInputId, EPhysicaUnit::Kilogram));
	TestEqual(TEXT("no significant figures without a session"), Exhibit->SetSignificantFigures(5), 0);

	// An experiment without the reaction mode is refused.
	AddExpectedError(TEXT("has no reaction_mass_defect mode"), EAutomationExpectedErrorFlags::Contains, 1);
	TestFalse(TEXT("REL-002 refused"), Exhibit->StartExperiment(*Rel002));
	TestFalse(TEXT("still no session"), Exhibit->HasSession());

	int32 StateChanges = 0;
	const FDelegateHandle Listener = Exhibit->OnStateChanged().AddLambda([&StateChanges]() { ++StateChanges; });
	ON_SCOPE_EXIT { Exhibit->OnStateChanged().Remove(Listener); };

	TestTrue(TEXT("REL-001 accepted"), Exhibit->StartExperiment(*Rel001));
	TestEqual(TEXT("start notifies the panel"), StateChanges, 1);
	TestTrue(TEXT("panel ready after start"), Exhibit->GetPanelModel().Status == EPanelStatus::Ready && Exhibit->GetPanelModel().bCanRun);
	TestEqual(TEXT("panel title"), Exhibit->GetPanelModel().Title.ToString(), Rel001->Title);

	// Rest energy: a single mass, nothing to compare; the beam stays level after a run.
	TestTrue(TEXT("rest energy mode"), Exhibit->SelectMode(TEXT("rest_energy")));
	TestTrue(TEXT("rest energy runs"), Exhibit->Run());
	TestEqual(TEXT("rest energy leaves the beam level"), Exhibit->GetBeamTiltDegrees(), 0.0);

	// Reaction: 1 g in, 0.5 g out (display unit g) -> 50% difference -> half of full tilt.
	TestTrue(TEXT("reaction mode"), Exhibit->SelectMode(APhysicaMassEnergyExhibit::ReactionModeId));
	TestEqual(TEXT("level before running"), Exhibit->GetBeamTiltDegrees(), 0.0);
	TestTrue(TEXT("initial 1 g"), Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::InitialMassInputId, 1.0));
	TestTrue(TEXT("final 0.5 g"), Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::FinalMassInputId, 0.5));
	const int32 ChangesBeforeRun = StateChanges;
	TestTrue(TEXT("reaction runs"), Exhibit->Run());
	TestEqual(TEXT("run notifies the panel"), StateChanges, ChangesBeforeRun + 1);
	TestTrue(TEXT("panel shows the result"), Exhibit->GetPanelModel().Status == EPanelStatus::Succeeded
		&& Exhibit->GetPanelModel().Outputs.Num() == 3);
	TestTrue(TEXT("tilt is half of maximum"), FMath::IsNearlyEqual(Exhibit->GetBeamTiltDegrees(), 0.5 * Exhibit->MaxBeamTiltDegrees, 1e-9));

	// Display settings change the text only: the result and the beam stay.
	TestTrue(TEXT("show initial mass in mg"), Exhibit->SetDisplayUnit(APhysicaMassEnergyExhibit::InitialMassInputId, EPhysicaUnit::Milligram));
	TestFalse(TEXT("energy unit refused for a mass"), Exhibit->SetDisplayUnit(APhysicaMassEnergyExhibit::InitialMassInputId, EPhysicaUnit::Joule));
	TestEqual(TEXT("significant figures clamped"), Exhibit->SetSignificantFigures(1), Rel001->DisplaySignificantFigures.Min);
	TestTrue(TEXT("result kept after display changes"), Exhibit->GetPanelModel().Status == EPanelStatus::Succeeded);
	TestTrue(TEXT("tilt unchanged by display changes"), FMath::IsNearlyEqual(Exhibit->GetBeamTiltDegrees(), 0.5 * Exhibit->MaxBeamTiltDegrees, 1e-9));
	TestTrue(TEXT("initial mass shown as 1000 mg"), Exhibit->GetPanelModel().Inputs.Num() == 2
		&& FMath::IsNearlyEqual(Exhibit->GetPanelModel().Inputs[0].DisplayValue, 1000.0, 1e-9));
	TestTrue(TEXT("mass accounting shown"), Exhibit->GetMassAccounting().bValid);
	TestTrue(TEXT("beam component rotated to the tilt"), FMath::IsNearlyEqual(
		Exhibit->GetBeamMesh()->GetRelativeRotation().Pitch, Exhibit->GetBeamTiltDegrees(), 1e-3));

	// Geometry: the initial-mass pan (-X end, the visitor's left) is the one that goes down.
	const FTransform BeamToWorld = Exhibit->GetBeamMesh()->GetComponentTransform();
	const double PivotZ = BeamToWorld.GetLocation().Z;
	TestTrue(TEXT("initial-mass end lower than the pivot"), BeamToWorld.TransformPosition(FVector(-60, 0, 0)).Z < PivotZ - 1.0);
	TestTrue(TEXT("final-mass end higher than the pivot"), BeamToWorld.TransformPosition(FVector(60, 0, 0)).Z > PivotZ + 1.0);

	// The pans hang from the beam ends but stay upright, as on a real balance (visual review, D-017).
	const UStaticMeshComponent* InitialPan = Exhibit->GetInitialPanMesh();
	const UStaticMeshComponent* FinalPan = Exhibit->GetFinalPanMesh();
	TestTrue(TEXT("pans stay upright while the beam tilts"), InitialPan->GetComponentRotation().IsNearlyZero(1e-3)
		&& FinalPan->GetComponentRotation().IsNearlyZero(1e-3));
	TestTrue(TEXT("initial pan follows its hook"), InitialPan->GetComponentLocation().Equals(BeamToWorld.TransformPosition(FVector(-60, 0, -1)), 0.05));
	TestTrue(TEXT("final pan follows its hook"), FinalPan->GetComponentLocation().Equals(BeamToWorld.TransformPosition(FVector(60, 0, -1)), 0.05));
	TestTrue(TEXT("initial pan lower than final pan"), InitialPan->GetComponentLocation().Z < FinalPan->GetComponentLocation().Z - 1.0);

	// Changing an input clears the result, so the beam returns to level until the next run.
	TestTrue(TEXT("edit final mass"), Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::FinalMassInputId, 0.75));
	TestEqual(TEXT("level after an edit, before running"), Exhibit->GetBeamTiltDegrees(), 0.0);

	// Invalid input: the run fails and the beam stays level.
	Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::InitialMassInputId, -1.0);
	TestFalse(TEXT("negative mass is rejected"), Exhibit->Run());
	TestEqual(TEXT("level after a rejected run"), Exhibit->GetBeamTiltDegrees(), 0.0);

	// Reset restores the defaults (1 g -> 0.9 g) and levels the beam until run again.
	Exhibit->ResetExperiment();
	TestEqual(TEXT("level after reset"), Exhibit->GetBeamTiltDegrees(), 0.0);
	TestTrue(TEXT("defaults run"), Exhibit->Run());
	TestTrue(TEXT("default 10% difference tilts 1.2 degrees"), FMath::IsNearlyEqual(Exhibit->GetBeamTiltDegrees(), 0.1 * Exhibit->MaxBeamTiltDegrees, 1e-9));
	return true;
}
