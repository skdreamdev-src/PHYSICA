#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaContentSubsystem.h"
#include "PhysicaLog.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "UObject/ConstructorHelpers.h"

const FName APhysicaMassEnergyExhibit::ReactionModeId(TEXT("reaction_mass_defect"));
const FName APhysicaMassEnergyExhibit::InitialMassInputId(TEXT("m_initial_kg"));
const FName APhysicaMassEnergyExhibit::FinalMassInputId(TEXT("m_final_kg"));
const FName APhysicaMassEnergyExhibit::MassResolutionOutputId(TEXT("mass_resolution_kg"));

namespace
{
	const FName CarouselSocket(TEXT("Carousel"));
	const FName BeamSocket(TEXT("BalancePivot"));
}

APhysicaMassEnergyExhibit::APhysicaMassEnergyExhibit()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Base(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_MassEnergyObservatory"));
	static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Carousel(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_SampleCarousel"));
	static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Beam(TEXT("/Game/Art/Exhibits/REL001/SM_REL001_BalanceBeam"));

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetStaticMesh(Base.Get());
	RootComponent = BaseMesh;

	CarouselMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarouselMesh"));
	CarouselMesh->SetStaticMesh(Carousel.Get());
	CarouselMesh->SetupAttachment(BaseMesh);

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
	BeamMesh->SetStaticMesh(Beam.Get());
	BeamMesh->SetupAttachment(BaseMesh);
	// The beam moves at runtime.
	BeamMesh->SetMobility(EComponentMobility::Movable);

	PlaceMovingParts();
}

void APhysicaMassEnergyExhibit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PlaceMovingParts();
	UpdateVisualState();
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
}

void APhysicaMassEnergyExhibit::BeginPlay()
{
	Super::BeginPlay();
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
	}
	StateChanged.Broadcast();
}
