#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaContentSubsystem.h"
#include "PhysicaLog.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "SPhysicaExhibitPanel.h"
#include "Components/WidgetComponent.h"
#include "Framework/Application/SlateApplication.h"

const FName APhysicaMassEnergyExhibit::ReactionModeId(TEXT("reaction_mass_defect"));
const FName APhysicaMassEnergyExhibit::InitialMassInputId(TEXT("m_initial_kg"));
const FName APhysicaMassEnergyExhibit::FinalMassInputId(TEXT("m_final_kg"));
const FName APhysicaMassEnergyExhibit::MassResolutionOutputId(TEXT("mass_resolution_kg"));

namespace
{
	const FName CarouselSocket(TEXT("Carousel"));
	const FName BeamSocket(TEXT("BalancePivot"));
	const FName InitialHookSocket(TEXT("PanHook_L"));
	const FName FinalHookSocket(TEXT("PanHook_R"));
	const FName ConsoleScreenSocket(TEXT("ConsoleScreen"));

	// The console panel tilts towards the visitor by this angle (model.py panel_tilt).
	constexpr double ConsolePanelTiltDegrees = 20.0;
	// The screen face is 56 x 26 cm (model.py GEO_ConsoleScreen); the widget renders at 20 px per cm.
	const FVector2D ConsoleScreenSizeCm(56.0, 26.0);
	constexpr double ConsolePixelsPerCm = 20.0;
}

APhysicaMassEnergyExhibit::APhysicaMassEnergyExhibit()
{
	PrimaryActorTick.bCanEverTick = false;

	// Soft references, loaded when an exhibit is constructed (OnConstruction), not when the class
	// loads: the art can then be re-imported without the editor failing to start. /Game/Art is
	// always cooked (DefaultGame.ini), so packaged builds include it.
	BaseMeshAsset = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_MassEnergyObservatory.SM_REL001_MassEnergyObservatory")));
	CarouselMeshAsset = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_SampleCarousel.SM_REL001_SampleCarousel")));
	BeamMeshAsset = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_BalanceBeam.SM_REL001_BalanceBeam")));
	PanMeshAsset = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_BalancePan.SM_REL001_BalancePan")));

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;

	CarouselMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarouselMesh"));
	CarouselMesh->SetupAttachment(BaseMesh);

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
	BeamMesh->SetupAttachment(BaseMesh);
	// The beam moves at runtime.
	BeamMesh->SetMobility(EComponentMobility::Movable);

	// The pans attach to the base, not the beam, so the beam's rotation never reaches them.
	InitialPanMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InitialPanMesh"));
	InitialPanMesh->SetupAttachment(BaseMesh);
	InitialPanMesh->SetMobility(EComponentMobility::Movable);
	FinalPanMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FinalPanMesh"));
	FinalPanMesh->SetupAttachment(BaseMesh);
	FinalPanMesh->SetMobility(EComponentMobility::Movable);

	ConsoleScreen = CreateDefaultSubobject<UWidgetComponent>(TEXT("ConsoleScreen"));
	ConsoleScreen->SetupAttachment(BaseMesh);
	ConsoleScreen->SetWidgetSpace(EWidgetSpace::World);
	ConsoleScreen->SetDrawSize(ConsoleScreenSizeCm * ConsolePixelsPerCm);
	ConsoleScreen->SetRelativeScale3D(FVector(1.0 / ConsolePixelsPerCm));
	ConsoleScreen->SetBlendMode(EWidgetBlendMode::Opaque);
	ConsoleScreen->SetTwoSided(false);
}

void APhysicaMassEnergyExhibit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LoadMeshes();
	PlaceMovingParts();
	UpdateVisualState();
}

void APhysicaMassEnergyExhibit::LoadMeshes()
{
	const TPair<UStaticMeshComponent*, const TSoftObjectPtr<UStaticMesh>*> Parts[] = {
		{ BaseMesh, &BaseMeshAsset }, { CarouselMesh, &CarouselMeshAsset }, { BeamMesh, &BeamMeshAsset },
		{ InitialPanMesh, &PanMeshAsset }, { FinalPanMesh, &PanMeshAsset },
	};
	for (const TPair<UStaticMeshComponent*, const TSoftObjectPtr<UStaticMesh>*>& Part : Parts)
	{
		if (!Part.Key || Part.Key->GetStaticMesh())
		{
			continue;
		}
		if (UStaticMesh* Mesh = Part.Value->LoadSynchronous())
		{
			Part.Key->SetStaticMesh(Mesh);
		}
		else
		{
			UE_LOG(LogPhysica, Warning, TEXT("%s: art asset %s is missing; run scripts/Import-ArtAsset.ps1."), *GetName(), *Part.Value->ToString());
		}
	}
}

void APhysicaMassEnergyExhibit::PlaceMovingParts()
{
	const UStaticMesh* Base = BaseMesh ? BaseMesh->GetStaticMesh() : nullptr;
	if (!Base)
	{
		return;
	}
	// Only the socket positions are used. The pivots in Blender are unrotated, but the legacy
	// FBX importer gives every socket a 180-degree flip (Art/Source/PH-REL-001.../validation.md),
	// so attaching with the socket's rotation would turn the parts upside down.
	if (const UStaticMeshSocket* Socket = Base->FindSocket(CarouselSocket))
	{
		CarouselMesh->SetRelativeLocation(Socket->RelativeLocation);
	}
	if (const UStaticMeshSocket* Socket = Base->FindSocket(BeamSocket))
	{
		BeamMesh->SetRelativeLocation(Socket->RelativeLocation);
	}
	const FVector Pivot = BeamMesh->GetRelativeLocation();
	if (const UStaticMeshSocket* Socket = Base->FindSocket(InitialHookSocket))
	{
		InitialHookOffset = Socket->RelativeLocation - Pivot;
	}
	if (const UStaticMeshSocket* Socket = Base->FindSocket(FinalHookSocket))
	{
		FinalHookOffset = Socket->RelativeLocation - Pivot;
	}
	if (const UStaticMeshSocket* Socket = Base->FindSocket(ConsoleScreenSocket))
	{
		// The widget faces its +X axis: point it along the screen normal, with its top edge up the slope.
		const double Tilt = FMath::DegreesToRadians(ConsolePanelTiltDegrees);
		const FVector Normal(0.0, FMath::Sin(Tilt), FMath::Cos(Tilt));
		const FVector UpSlope(0.0, -FMath::Cos(Tilt), FMath::Sin(Tilt));
		ConsoleScreen->SetRelativeLocationAndRotation(Socket->RelativeLocation, FRotationMatrix::MakeFromXZ(Normal, UpSlope).Rotator());
	}
	PlacePans();
}

void APhysicaMassEnergyExhibit::PlacePans()
{
	// Each pan hangs from its hook, which turns with the beam; the pan itself stays upright.
	const FVector Pivot = BeamMesh->GetRelativeLocation();
	const FRotator Tilt = BeamMesh->GetRelativeRotation();
	InitialPanMesh->SetRelativeLocationAndRotation(Pivot + Tilt.RotateVector(InitialHookOffset), FRotator::ZeroRotator);
	FinalPanMesh->SetRelativeLocationAndRotation(Pivot + Tilt.RotateVector(FinalHookOffset), FRotator::ZeroRotator);
}

void APhysicaMassEnergyExhibit::BeginPlay()
{
	Super::BeginPlay();
	if (FSlateApplication::IsInitialized() && ConsoleScreen)
	{
		ConsolePanel = SNew(SPhysicaExhibitPanel).Exhibit(this).bWide(true);
		ConsoleScreen->SetSlateWidget(ConsolePanel);
	}
	if (Session.IsValid())
	{
		return;
	}
	const UGameInstance* GameInstance = GetGameInstance();
	const UPhysicaContentSubsystem* Content = GameInstance ? GameInstance->GetSubsystem<UPhysicaContentSubsystem>() : nullptr;
	const FPhysicaExperimentDefinition* Definition = Content ? Content->GetCatalog().FindExperiment(ExperimentId) : nullptr;
	if (!Definition)
	{
		// In Shipping this is expected until REL-001 passes science review (release gate).
		UE_LOG(LogPhysica, Warning, TEXT("%s: experiment %s is not available; the exhibit stays inactive."), *GetName(), *ExperimentId);
		return;
	}
	StartExperiment(*Definition);
}

void APhysicaMassEnergyExhibit::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ConsoleScreen)
	{
		ConsoleScreen->SetSlateWidget(nullptr);
	}
	ConsolePanel.Reset();
	Super::EndPlay(EndPlayReason);
}

bool APhysicaMassEnergyExhibit::StartExperiment(const FPhysicaExperimentDefinition& Definition)
{
	const bool bHasReactionMode = Definition.Modes.ContainsByPredicate(
		[](const FPhysicaExperimentMode& Mode) { return Mode.Id == ReactionModeId; });
	if (!bHasReactionMode)
	{
		UE_LOG(LogPhysica, Error, TEXT("%s: experiment %s has no %s mode; this exhibit cannot show it."),
			*GetName(), *Definition.Id, *ReactionModeId.ToString());
		return false;
	}
	Session = MakeUnique<FPhysicaExperimentSession>(Definition);
	UpdateVisualState();
	return true;
}

bool APhysicaMassEnergyExhibit::SelectMode(FName ModeId)
{
	const bool bOk = Session.IsValid() && Session->SelectMode(ModeId);
	UpdateVisualState();
	return bOk;
}

bool APhysicaMassEnergyExhibit::SetInputFromDisplay(FName InputId, double Value)
{
	const bool bOk = Session.IsValid() && Session->SetInputFromDisplay(InputId, Value);
	UpdateVisualState();
	return bOk;
}

bool APhysicaMassEnergyExhibit::Run()
{
	const bool bOk = Session.IsValid() && Session->Run();
	UpdateVisualState();
	return bOk;
}

void APhysicaMassEnergyExhibit::ResetExperiment()
{
	if (Session.IsValid())
	{
		Session->Reset();
	}
	UpdateVisualState();
}

bool APhysicaMassEnergyExhibit::SetDisplayUnit(FName InputId, EPhysicaUnit Unit)
{
	const bool bOk = Session.IsValid() && Session->SetDisplayUnit(InputId, Unit);
	UpdateVisualState();
	return bOk;
}

int32 APhysicaMassEnergyExhibit::SetSignificantFigures(int32 Requested)
{
	const int32 Applied = Session.IsValid() ? Session->SetSignificantFigures(Requested) : 0;
	UpdateVisualState();
	return Applied;
}

Physica::Presentation::FExhibitPanelModel APhysicaMassEnergyExhibit::GetPanelModel() const
{
	return Session.IsValid() ? Physica::Presentation::MakeExhibitPanelModel(*Session)
		: Physica::Presentation::MakeUnavailablePanelModel(ExperimentId);
}

void APhysicaMassEnergyExhibit::UpdateVisualState()
{
	MassAccounting = Physica::Visualization::FMassAccounting();
	BeamTiltDegrees = 0.0;

	if (Session.IsValid() && Session->GetMode().Id == ReactionModeId)
	{
		// A cleared result has no outputs; only a successful run moves the beam.
		const Physica::Experiments::FModeEvaluation& Result = Session->GetLastEvaluation();
		const FPhysicaSessionInput* Initial = Session->FindInput(InitialMassInputId);
		const FPhysicaSessionInput* Final = Session->FindInput(FinalMassInputId);
		const double* Resolution = Result.Outputs.Find(MassResolutionOutputId);
		if (Result.IsValid() && Resolution && Initial && Final)
		{
			MassAccounting = Physica::Visualization::MakeMassAccounting(Initial->Value, Final->Value, *Resolution);
			BeamTiltDegrees = Physica::Visualization::MakeBeamTiltDegrees(MassAccounting, MaxBeamTiltDegrees);
		}
	}

	if (BeamMesh)
	{
		// Pitch about the pivot: positive lowers the -X (initial-mass) pan.
		BeamMesh->SetRelativeRotation(FRotator(BeamTiltDegrees, 0.0, 0.0));
		PlacePans();
	}
	StateChanged.Broadcast();
}
