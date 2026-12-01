#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaContentSubsystem.h"
#include "PhysicaFormat.h"
#include "PhysicaLog.h"
#include "PhysicaMaterialState.h"
#include "PhysicaPlainLanguage.h"
#include "PhysicaUnits.h"
#include "PhysicaUITokens.h"
#include "SPhysicaExhibitPanel.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

#define LOCTEXT_NAMESPACE "PhysicaMassEnergyExhibit"

const FName APhysicaMassEnergyExhibit::RestEnergyModeId(TEXT("rest_energy"));
const FName APhysicaMassEnergyExhibit::ReactionModeId(TEXT("reaction_mass_defect"));
const FName APhysicaMassEnergyExhibit::RestMassInputId(TEXT("m_kg"));
const FName APhysicaMassEnergyExhibit::InitialMassInputId(TEXT("m_initial_kg"));
const FName APhysicaMassEnergyExhibit::FinalMassInputId(TEXT("m_final_kg"));
const FName APhysicaMassEnergyExhibit::RestEnergyOutputId(TEXT("E0_J"));
const FName APhysicaMassEnergyExhibit::ReleasedEnergyOutputId(TEXT("E_release_J"));
const FName APhysicaMassEnergyExhibit::MassResolutionOutputId(TEXT("mass_resolution_kg"));

namespace
{
	const FName CarouselSocket(TEXT("Carousel"));
	const FName BeamSocket(TEXT("BalancePivot"));
	const FName InitialHookSocket(TEXT("PanHook_L"));
	const FName FinalHookSocket(TEXT("PanHook_R"));
	const FName ConsoleScreenSocket(TEXT("ConsoleScreen"));
	/** EPhysicaConsoleControl order. */
	const TCHAR* const ControlSocketNames[] = {
		TEXT("ConsoleDial_01"), TEXT("ConsoleDial_02"), TEXT("ConsoleDial_03"), TEXT("ConsoleDial_04"),
		TEXT("ConsoleButton_Run"), TEXT("ConsoleButton_Reset") };
	constexpr int32 NumControls = UE_ARRAY_COUNT(ControlSocketNames);
	static_assert(NumControls == Physica::Console::NumDials + Physica::Console::NumButtons, "one socket per console control");

	// The console panel tilts towards the visitor by this angle (model.py panel_tilt).
	constexpr double ConsolePanelTiltDegrees = 20.0;
	// The screen face is 60 x 35 cm (model.py SCREEN_SIZE, enlarged for VR legibility, VIS-005); the widget renders at 20 px per cm.
	const FVector2D ConsoleScreenSizeCm(60.0, 35.0);
	constexpr double ConsolePixelsPerCm = 20.0;
	// model.py: a dial's centre is 1.11 cm above the panel's top face, a button's 0.8 cm.
	constexpr double DialCentreAbovePanelCm = 1.11;
	constexpr double ButtonCentreAbovePanelCm = 0.8;
	// Labels are printed on the panel this far down the slope from the control's centre
	// (dial radius 4 cm, button half-depth 3.5 cm). Printed below the buttons rather than on them:
	// dark text on the white buttons rendered grey and low in contrast (visual review, VIS-015).
	constexpr double DialLabelOffsetCm = 6.0;
	constexpr double ButtonLabelOffsetCm = 5.0;
	// Label text height: 1.5 cm is about 1.2 degrees from the seated eye 72 cm away (VIS-005).
	constexpr double LabelSizeCm = 1.5;

	/** The console panel's frame in the exhibit's space (Blender's -Y is Unreal's +Y). */
	FVector PanelNormal()
	{
		const double Tilt = FMath::DegreesToRadians(ConsolePanelTiltDegrees);
		return FVector(0.0, FMath::Sin(Tilt), FMath::Cos(Tilt));
	}

	/** Up the slope, away from the visitor: the screen's and labels' "up". */
	FVector PanelUpSlope()
	{
		const double Tilt = FMath::DegreesToRadians(ConsolePanelTiltDegrees);
		return FVector(0.0, -FMath::Cos(Tilt), FMath::Sin(Tilt));
	}

	FText ControlLabelText(EPhysicaConsoleControl Control)
	{
		switch (Control)
		{
		case EPhysicaConsoleControl::MassDial: return LOCTEXT("MassDial", "Mass");
		case EPhysicaConsoleControl::UnitDial: return LOCTEXT("UnitDial", "Unit");
		case EPhysicaConsoleControl::ModeDial: return LOCTEXT("ModeDial", "Mode");
		case EPhysicaConsoleControl::PrecisionDial: return LOCTEXT("PrecisionDial", "Precision");
		case EPhysicaConsoleControl::RunButton: return LOCTEXT("RunButton", "Run");
		case EPhysicaConsoleControl::ResetButton: return LOCTEXT("ResetButton", "Reset");
		default: return FText::GetEmpty();
		}
	}

	FString ControlComponentName(int32 Index)
	{
		return FString::Printf(TEXT("Control_%s"), ControlSocketNames[Index]);
	}

	int32 WrapIndex(int32 Index, int32 Count)
	{
		return Count > 0 ? ((Index % Count) + Count) % Count : 0;
	}
}

APhysicaMassEnergyExhibit::APhysicaMassEnergyExhibit()
{
	// Ticks only while the arc or carousel animates.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Soft references, loaded when an exhibit is constructed (OnConstruction), not when the class
	// loads: the art can then be re-imported without the editor failing to start. /Game/Art is
	// always cooked (DefaultGame.ini), so packaged builds include it.
	auto Art = [](const TCHAR* Name) { return TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/Art/Exhibits/REL001/%s.%s"), Name, Name))); };
	BaseMeshAsset = Art(TEXT("SM_REL001_MassEnergyObservatory"));
	CarouselMeshAsset = Art(TEXT("SM_REL001_SampleCarousel"));
	BeamMeshAsset = Art(TEXT("SM_REL001_BalanceBeam"));
	PanMeshAsset = Art(TEXT("SM_REL001_BalancePan"));
	ArcSegmentMeshAsset = Art(TEXT("SM_REL001_EnergyArcSegment"));
	DialMeshAsset = Art(TEXT("SM_REL001_ConsoleDial"));
	ButtonMeshAsset = Art(TEXT("SM_REL001_ConsoleButton"));

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;

	CarouselMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarouselMesh"));
	CarouselMesh->SetupAttachment(BaseMesh);
	CarouselMesh->SetMobility(EComponentMobility::Movable);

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

	for (int32 Index = 0; Index < NumArcSegments; ++Index)
	{
		UStaticMeshComponent* Segment = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("ArcSegment_%02d"), Index + 1));
		Segment->SetupAttachment(BaseMesh);
		Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Segment->SetCanEverAffectNavigation(false);
		ArcSegments.Add(Segment);
	}

	const FColor LabelColor = Physica::Tokens::GetColor(EPhysicaColorRole::TextPrimary, false);
	for (int32 Index = 0; Index < NumControls; ++Index)
	{
		const EPhysicaConsoleControl Kind = static_cast<EPhysicaConsoleControl>(Index);
		UPhysicaConsoleControlComponent* Control = CreateDefaultSubobject<UPhysicaConsoleControlComponent>(*ControlComponentName(Index));
		Control->Control = Kind;
		Control->SetupAttachment(BaseMesh);
		ConsoleControls.Add(Control);

		// Printed on the dark console panel below each control.
		UTextRenderComponent* Label = CreateDefaultSubobject<UTextRenderComponent>(*FString::Printf(TEXT("Label_%s"), ControlSocketNames[Index]));
		Label->SetupAttachment(BaseMesh);
		Label->SetText(ControlLabelText(Kind));
		Label->SetWorldSize(LabelSizeCm);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetTextRenderColor(LabelColor);
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetCanEverAffectNavigation(false);
		ControlLabels.Add(Label);
	}
	ControlSockets.SetNum(NumControls);

	ConsoleScreen = CreateDefaultSubobject<UWidgetComponent>(TEXT("ConsoleScreen"));
	ConsoleScreen->SetupAttachment(BaseMesh);
	ConsoleScreen->SetWidgetSpace(EWidgetSpace::World);
	ConsoleScreen->SetDrawSize(ConsoleScreenSizeCm * ConsolePixelsPerCm);
	ConsoleScreen->SetRelativeScale3D(FVector(1.0 / ConsolePixelsPerCm));
	ConsoleScreen->SetBlendMode(EWidgetBlendMode::Opaque);
	ConsoleScreen->SetTwoSided(false);
	// The screen is read, not pointed at: the dials and buttons operate the console.
	ConsoleScreen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Redraw whether or not the screen was on view in the last half second, so it never shows a
	// stale result: by default a world widget stops redrawing when not "recently rendered", and an
	// off-screen capture showed the console still reading "Press Run" after a run (VIS-022). The
	// panel has no animation, so 10 redraws a second are enough.
	ConsoleScreen->SetTickWhenOffscreen(true);
	ConsoleScreen->SetRedrawTime(0.1f);
}

void APhysicaMassEnergyExhibit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LoadMeshes();
	ApplyMaterials();
	PlaceMovingParts();
	UpdateVisualState();
}

void APhysicaMassEnergyExhibit::LoadMeshes()
{
	TArray<TPair<UStaticMeshComponent*, const TSoftObjectPtr<UStaticMesh>*>> Parts = {
		{ BaseMesh, &BaseMeshAsset }, { CarouselMesh, &CarouselMeshAsset }, { BeamMesh, &BeamMeshAsset },
		{ InitialPanMesh, &PanMeshAsset }, { FinalPanMesh, &PanMeshAsset },
	};
	for (UStaticMeshComponent* Segment : ArcSegments)
	{
		Parts.Add({ Segment, &ArcSegmentMeshAsset });
	}
	for (UPhysicaConsoleControlComponent* Control : ConsoleControls)
	{
		Parts.Add({ Control, Physica::Console::IsDial(Control->Control) ? &DialMeshAsset : &ButtonMeshAsset });
	}
	TSet<FString> Reported;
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
		else if (!Reported.Contains(Part.Value->ToString()))
		{
			Reported.Add(Part.Value->ToString());
			UE_LOG(LogPhysica, Warning, TEXT("%s: art asset %s is missing; run scripts/Import-ArtAsset.ps1."), *GetName(), *Part.Value->ToString());
		}
	}
}

void APhysicaMassEnergyExhibit::ApplyMaterials()
{
	// Each imported slot (e.g. M_REL001_ProtectiveGlass) gets its built instance (MI_REL001_ProtectiveGlass).
	TMap<FName, UMaterialInterface*> Resolved;
	TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (!Mesh || !Mesh->GetStaticMesh())
		{
			continue;
		}
		const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			UMaterialInterface** Found = Resolved.Find(Slots[Index]);
			if (!Found)
			{
				const FString Instance = Physica::Materials::InstanceNameForSlot(Slots[Index].ToString());
				const FString Package = MaterialFolder / Instance;
				UMaterialInterface* Material = nullptr;
				if (!Instance.IsEmpty() && FPackageName::DoesPackageExist(Package))
				{
					Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, *Instance));
				}
				if (!Material)
				{
					UE_LOG(LogPhysica, Log, TEXT("%s: no material instance for slot %s in %s; keeping the imported material (run scripts/Build-ArtMaterials.ps1)."),
						*GetName(), *Slots[Index].ToString(), *MaterialFolder);
				}
				Found = &Resolved.Add(Slots[Index], Material);
			}
			if (*Found && Mesh->GetMaterial(Index) != *Found)
			{
				Mesh->SetMaterial(Index, *Found);
			}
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
		ConsoleScreen->SetRelativeLocationAndRotation(Socket->RelativeLocation, FRotationMatrix::MakeFromXZ(PanelNormal(), PanelUpSlope()).Rotator());
	}
	for (int32 Index = 0; Index < NumControls; ++Index)
	{
		const UStaticMeshSocket* Socket = Base->FindSocket(ControlSocketNames[Index]);
		ControlSockets[Index] = Socket ? TOptional<FVector>(Socket->RelativeLocation) : TOptional<FVector>();
	}
	PlacePans();
	PlaceArcSegments();
	PlaceConsoleControls();
}

void APhysicaMassEnergyExhibit::PlacePans()
{
	// Each pan hangs from its hook, which turns with the beam; the pan itself stays upright.
	const FVector Pivot = BeamMesh->GetRelativeLocation();
	const FRotator Tilt = BeamMesh->GetRelativeRotation();
	InitialPanMesh->SetRelativeLocationAndRotation(Pivot + Tilt.RotateVector(InitialHookOffset), FRotator::ZeroRotator);
	FinalPanMesh->SetRelativeLocationAndRotation(Pivot + Tilt.RotateVector(FinalHookOffset), FRotator::ZeroRotator);
}

void APhysicaMassEnergyExhibit::PlaceArcSegments()
{
	const UStaticMesh* Base = BaseMesh->GetStaticMesh();
	for (int32 Index = 0; Index < ArcSegments.Num(); ++Index)
	{
		UStaticMeshComponent* Segment = ArcSegments[Index];
		const UStaticMeshSocket* Socket = Base ? Base->FindSocket(*FString::Printf(TEXT("ArcSegment_%02d"), Index + 1)) : nullptr;
		Segment->SetVisibility(Socket != nullptr);
		if (Socket)
		{
			// The segment mesh is centred on +X; turn it about the column axis to its socket.
			const FVector At = Socket->RelativeLocation;
			Segment->SetRelativeLocationAndRotation(At, FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(At.Y, At.X)), 0.0));
		}
	}
}

void APhysicaMassEnergyExhibit::PlaceConsoleControls()
{
	const FVector Normal = PanelNormal();
	const FVector UpSlope = PanelUpSlope();
	const FRotator OnPanel = FRotationMatrix::MakeFromXZ(Normal, UpSlope).Rotator();
	for (int32 Index = 0; Index < NumControls; ++Index)
	{
		PlaceConsoleControl(ConsoleControls[Index]);
		UTextRenderComponent* Label = ControlLabels[Index];
		const bool bPlaced = ControlSockets[Index].IsSet();
		Label->SetVisibility(bPlaced);
		if (!bPlaced)
		{
			continue;
		}
		// On the panel surface (1 mm above it), below the control; text faces the visitor, top up the slope.
		const bool bDial = Physica::Console::IsDial(static_cast<EPhysicaConsoleControl>(Index));
		const double Below = bDial ? DialLabelOffsetCm : ButtonLabelOffsetCm;
		const double Above = bDial ? DialCentreAbovePanelCm : ButtonCentreAbovePanelCm;
		Label->SetRelativeLocationAndRotation(ControlSockets[Index].GetValue() - UpSlope * Below - Normal * (Above - 0.1), OnPanel);
	}
}

void APhysicaMassEnergyExhibit::PlaceConsoleControl(UPhysicaConsoleControlComponent* Control)
{
	const int32 Index = Control ? static_cast<int32>(Control->Control) : INDEX_NONE;
	if (!ControlSockets.IsValidIndex(Index))
	{
		return;
	}
	Control->SetVisibility(ControlSockets[Index].IsSet());
	if (!ControlSockets[Index].IsSet())
	{
		return;
	}
	// The meshes are exported with their axis on +Z; Blender's +Y (the dial pointer) arrives as
	// Unreal's -Y, so -Y goes up the slope (12 o'clock) and +Y down it.
	const FVector Normal = PanelNormal();
	const FQuat OnPanel = FRotationMatrix::MakeFromZY(Normal, -PanelUpSlope()).ToQuat();
	const FQuat Turned = OnPanel * FQuat(FVector::UpVector, FMath::DegreesToRadians(Control->GetTurnDetents() * Physica::Console::DegreesPerDetent));
	const bool bSunk = Control->IsPressed() && !Physica::Console::IsDial(Control->Control);
	Control->SetRelativeLocationAndRotation(ControlSockets[Index].GetValue() - (bSunk ? Normal * Physica::Console::ButtonTravelCm : FVector::ZeroVector), Turned);
}

void APhysicaMassEnergyExhibit::BeginPlay()
{
	Super::BeginPlay();
	if (FSlateApplication::IsInitialized() && ConsoleScreen)
	{
		ConsolePanel = SNew(SPhysicaExhibitPanel).Exhibit(this).Layout(EPhysicaPanelLayout::Console);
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
	DialInputIndex = 0;
	CarouselSampleKg.Reset();
	ArcShownRunCount = INDEX_NONE;
	UpdateVisualState();
	return true;
}

bool APhysicaMassEnergyExhibit::SelectMode(FName ModeId)
{
	const FName Before = Session.IsValid() ? Session->GetMode().Id : NAME_None;
	const bool bOk = Session.IsValid() && Session->SelectMode(ModeId);
	if (bOk && ModeId != Before)
	{
		DialInputIndex = 0;
	}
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
	if (!Session.IsValid())
	{
		return Physica::Presentation::MakeUnavailablePanelModel(ExperimentId);
	}
	Physica::Presentation::FExhibitPanelModel Model = Physica::Presentation::MakeExhibitPanelModel(*Session);
	Model.DialInputId = GetDialInputId();
	if (ArcScale.bHasValue)
	{
		// The arc's scale is always written next to it (EXP-REL-001: "proportional on a labelled scale").
		const FText FullScale = Physica::Format::FormatQuantity(ArcScale.FullScale, EPhysicaUnit::Joule, 1);
		Model.ArcScaleText = FText::Format(LOCTEXT("ArcScale", "Energy arc: {0} of {1} segments lit, full scale {2}"),
			FText::AsNumber(ArcTargetLit), FText::AsNumber(NumArcSegments), FullScale);
	}
	Model.Meaning = DescribeResultPlainly();
	return Model;
}

TArray<FText> APhysicaMassEnergyExhibit::DescribeResultPlainly() const
{
	TArray<FText> Lines;
	if (!Session.IsValid() || Session->GetState() != EPhysicaSessionState::Succeeded)
	{
		return Lines;
	}
	const bool bReaction = Session->GetMode().Id == ReactionModeId;
	const double* Energy = Session->GetLastEvaluation().Outputs.Find(bReaction ? ReleasedEnergyOutputId : RestEnergyOutputId);
	if (!Energy)
	{
		return Lines;
	}
	Lines = Physica::Plain::DescribeEnergy(*Energy);
	if (!bReaction)
	{
		// REL-001-C16 (draft): restates the glossary's rest_energy definition in everyday words.
		Lines.Add(*Energy > 0.0
			? LOCTEXT("MeaningRest", "This is the energy the whole mass is equivalent to. Ordinary processes, such as burning, release only a tiny part of it.")
			: LOCTEXT("MeaningRestZero", "With no mass, there is no rest energy."));
		return Lines;
	}
	const FPhysicaSessionInput* Initial = Session->FindInput(InitialMassInputId);
	const FPhysicaSessionInput* Final = Session->FindInput(FinalMassInputId);
	if (!Initial || !Final || *Energy <= 0.0)
	{
		Lines.Add(LOCTEXT("MeaningNoRelease", "The total mass did not go down, so this reaction releases no energy."));
		return Lines;
	}
	// REL-001-C17 (draft): lesson line n07 in everyday words; the mass after the reaction is always named.
	const double LostDisplay = Physica::Units::Convert(Initial->Value - Final->Value, EPhysicaUnit::Kilogram, Initial->DisplayUnit).Get(Initial->Value - Final->Value);
	Lines.Add(FText::Format(LOCTEXT("MeaningReaction", "It comes only from the {0} by which the total mass went down. The other {1} is still there, in what the reaction produced."),
		Physica::Format::FormatQuantity(LostDisplay, Initial->DisplayUnit, Session->GetSignificantFigures()), Session->FormatInput(FinalMassInputId)));
	return Lines;
}

bool APhysicaMassEnergyExhibit::SetInputSI(FName InputId, double ValueSI)
{
	const FPhysicaExperimentInput* Spec = Session.IsValid()
		? Session->GetMode().Inputs.FindByPredicate([InputId](const FPhysicaExperimentInput& In) { return In.Id == InputId; }) : nullptr;
	const FPhysicaSessionInput* State = Session.IsValid() ? Session->FindInput(InputId) : nullptr;
	if (!Spec || !State)
	{
		return false;
	}
	const TOptional<double> Shown = Physica::Units::Convert(ValueSI, Spec->Unit, State->DisplayUnit);
	return Shown.IsSet() && SetInputFromDisplay(InputId, Shown.GetValue());
}

bool APhysicaMassEnergyExhibit::DoLessonAction(FName ModeId, const TArray<TPair<FName, double>>& InputsSI)
{
	if (!Session.IsValid() || (Session->GetMode().Id != ModeId && !SelectMode(ModeId)))
	{
		return false;
	}
	for (const TPair<FName, double>& Input : InputsSI)
	{
		if (!SetInputSI(Input.Key, Input.Value))
		{
			return false;
		}
	}
	return Run();
}

// ---------------------------------------------------------------- console controls

FName APhysicaMassEnergyExhibit::GetDialInputId() const
{
	if (!Session.IsValid())
	{
		return NAME_None;
	}
	const TArray<FPhysicaExperimentInput>& Inputs = Session->GetMode().Inputs;
	return Inputs.IsValidIndex(DialInputIndex) ? Inputs[DialInputIndex].Id : NAME_None;
}

void APhysicaMassEnergyExhibit::ClampDialInput()
{
	const int32 Count = Session.IsValid() ? Session->GetMode().Inputs.Num() : 0;
	DialInputIndex = Count > 0 ? FMath::Clamp(DialInputIndex, 0, Count - 1) : 0;
}

UPhysicaConsoleControlComponent* APhysicaMassEnergyExhibit::GetConsoleControl(EPhysicaConsoleControl Control) const
{
	const int32 Index = static_cast<int32>(Control);
	return ConsoleControls.IsValidIndex(Index) ? ConsoleControls[Index] : nullptr;
}

UTextRenderComponent* APhysicaMassEnergyExhibit::GetControlLabel(EPhysicaConsoleControl Control) const
{
	const int32 Index = static_cast<int32>(Control);
	return ControlLabels.IsValidIndex(Index) ? ControlLabels[Index] : nullptr;
}

bool APhysicaMassEnergyExhibit::CanUseControl(EPhysicaConsoleControl Control) const
{
	if (!Session.IsValid())
	{
		return false;
	}
	const Physica::Presentation::FExhibitPanelModel Model = GetPanelModel();
	const Physica::Presentation::FPanelInputRow* Row = Model.Inputs.FindByPredicate(
		[&Model](const Physica::Presentation::FPanelInputRow& R) { return R.Id == Model.DialInputId; });
	switch (Control)
	{
	case EPhysicaConsoleControl::MassDial: return Row != nullptr;
	case EPhysicaConsoleControl::UnitDial: return Row && Row->Units.Num() > 1;
	case EPhysicaConsoleControl::ModeDial: return Model.Modes.Num() > 1;
	case EPhysicaConsoleControl::PrecisionDial: return Model.MaxSignificantFigures > Model.MinSignificantFigures;
	case EPhysicaConsoleControl::RunButton: return Model.bCanRun;
	case EPhysicaConsoleControl::ResetButton: return Model.bCanReset;
	default: return false;
	}
}

void APhysicaMassEnergyExhibit::PressControl(EPhysicaConsoleControl Control)
{
	if (!CanUseControl(Control))
	{
		return;
	}
	switch (Control)
	{
	case EPhysicaConsoleControl::MassDial:
		DialInputIndex = WrapIndex(DialInputIndex + 1, Session->GetMode().Inputs.Num());
		UpdateVisualState();
		break;
	case EPhysicaConsoleControl::UnitDial:
	case EPhysicaConsoleControl::ModeDial:
		TurnControl(Control, 1);
		break;
	case EPhysicaConsoleControl::PrecisionDial:
	{
		const Physica::Presentation::FExhibitPanelModel Model = GetPanelModel();
		SetSignificantFigures(Model.SignificantFigures >= Model.MaxSignificantFigures ? Model.MinSignificantFigures : Model.SignificantFigures + 1);
		break;
	}
	case EPhysicaConsoleControl::RunButton:
		Run();
		break;
	case EPhysicaConsoleControl::ResetButton:
		ResetExperiment();
		break;
	default:
		break;
	}
}

void APhysicaMassEnergyExhibit::TurnControl(EPhysicaConsoleControl Control, int32 Detents)
{
	if (Detents == 0 || !Physica::Console::IsDial(Control) || !CanUseControl(Control))
	{
		return;
	}
	const Physica::Presentation::FExhibitPanelModel Model = GetPanelModel();
	const Physica::Presentation::FPanelInputRow* Row = Model.Inputs.FindByPredicate(
		[&Model](const Physica::Presentation::FPanelInputRow& R) { return R.Id == Model.DialInputId; });
	switch (Control)
	{
	case EPhysicaConsoleControl::MassDial:
		SetInputFromDisplay(Row->Id, Physica::Console::StepDialValue(Row->DisplayValue, Detents, Row->DisplayMin, Row->DisplayMax));
		break;
	case EPhysicaConsoleControl::UnitDial:
	{
		const int32 Selected = Row->Units.IndexOfByPredicate([](const Physica::Presentation::FPanelUnitOption& U) { return U.bSelected; });
		SetDisplayUnit(Row->Id, Row->Units[WrapIndex(Selected + Detents, Row->Units.Num())].Unit);
		break;
	}
	case EPhysicaConsoleControl::ModeDial:
	{
		const int32 Selected = Model.Modes.IndexOfByPredicate([](const Physica::Presentation::FPanelModeOption& M) { return M.bSelected; });
		SelectMode(Model.Modes[WrapIndex(Selected + Detents, Model.Modes.Num())].Id);
		break;
	}
	case EPhysicaConsoleControl::PrecisionDial:
		SetSignificantFigures(Model.SignificantFigures + Detents);
		break;
	default:
		break;
	}
}

FText APhysicaMassEnergyExhibit::GetControlHint(EPhysicaConsoleControl Control) const
{
	const FText Input = Session.IsValid() && GetDialInputId() != NAME_None ? Session->GetInputLabel(GetDialInputId()) : FText::GetEmpty();
	switch (Control)
	{
	case EPhysicaConsoleControl::MassDial: return FText::Format(LOCTEXT("HintMass", "Turn: change {0}. Press: next value."), Input);
	case EPhysicaConsoleControl::UnitDial: return FText::Format(LOCTEXT("HintUnit", "Turn or press: unit of {0}."), Input);
	case EPhysicaConsoleControl::ModeDial: return LOCTEXT("HintMode", "Turn or press: change mode.");
	case EPhysicaConsoleControl::PrecisionDial: return LOCTEXT("HintPrecision", "Turn: significant figures.");
	case EPhysicaConsoleControl::RunButton: return LOCTEXT("HintRun", "Press: run the calculation.");
	case EPhysicaConsoleControl::ResetButton: return LOCTEXT("HintReset", "Press: restore the default values.");
	default: return FText::GetEmpty();
	}
}

// ---------------------------------------------------------------- visual state

bool APhysicaMassEnergyExhibit::ShouldAnimate() const
{
	const UWorld* World = GetWorld();
	return !bReducedMotion && World && World->IsGameWorld() && HasActorBegunPlay();
}

void APhysicaMassEnergyExhibit::UpdateVisualState()
{
	ClampDialInput();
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
	UpdateArc();
	UpdateCarousel();
	for (UPhysicaConsoleControlComponent* Control : ConsoleControls)
	{
		// Availability may have changed (e.g. Run after an invalid value).
		Control->RefreshLook();
	}
	StateChanged.Broadcast();
}

void APhysicaMassEnergyExhibit::UpdateArc()
{
	double EnergyJ = 0.0;
	bool bHasEnergy = false;
	int32 RunCount = INDEX_NONE;
	if (Session.IsValid())
	{
		const Physica::Experiments::FModeEvaluation& Result = Session->GetLastEvaluation();
		const FName OutputId = Session->GetMode().Id == ReactionModeId ? ReleasedEnergyOutputId : RestEnergyOutputId;
		const double* Energy = Result.IsValid() ? Result.Outputs.Find(OutputId) : nullptr;
		bHasEnergy = Energy != nullptr;
		EnergyJ = Energy ? *Energy : 0.0;
		RunCount = Session->GetRunCount();
	}
	ArcScale = bHasEnergy ? Physica::Visualization::MakeProportionalScale(EnergyJ) : Physica::Visualization::FProportionalScale();
	const int32 Target = Physica::Visualization::MakeLitSegmentCount(ArcScale, NumArcSegments);

	// A new result sweeps up from empty ("numeric radial sweep" on completion); any other change
	// (a unit, figures, a cleared result) shows the new count at once.
	const bool bNewResult = bHasEnergy && RunCount != ArcShownRunCount;
	ArcShownRunCount = bHasEnergy ? RunCount : INDEX_NONE;
	ArcTargetLit = Target;
	if (bNewResult && Target > 0 && ShouldAnimate())
	{
		ArcAnimFrom = 0;
		ArcAnimElapsed = 0.f;
		ArcAnimDuration = 2.f * Physica::Tokens::GetMotionDurationSeconds(EPhysicaMotion::Slow, false);
		ShowArcSegments(0);
		SetActorTickEnabled(true);
	}
	else if (ArcAnimDuration <= 0.f || !bHasEnergy)
	{
		ArcAnimDuration = 0.f;
		ShowArcSegments(Target);
	}
}

void APhysicaMassEnergyExhibit::ShowArcSegments(int32 Lit)
{
	ArcShownLit = FMath::Clamp(Lit, 0, ArcSegments.Num());
	for (int32 Index = 0; Index < ArcSegments.Num(); ++Index)
	{
		const float State = Index < ArcShownLit ? 1.f : 0.f;
		const TArray<float>& Data = ArcSegments[Index]->GetCustomPrimitiveData().Data;
		if (!Data.IsValidIndex(Physica::Materials::StateDataIndex) || Data[Physica::Materials::StateDataIndex] != State)
		{
			ArcSegments[Index]->SetCustomPrimitiveDataFloat(Physica::Materials::StateDataIndex, State);
		}
	}
}

void APhysicaMassEnergyExhibit::UpdateCarousel()
{
	if (!Session.IsValid() || !CarouselMesh)
	{
		return;
	}
	const FPhysicaSessionInput* Sample = Session->FindInput(Session->GetMode().Id == ReactionModeId ? InitialMassInputId : RestMassInputId);
	if (!Sample)
	{
		return;
	}
	if (!CarouselSampleKg.IsSet())
	{
		CarouselSampleKg = Sample->Value;
		return;
	}
	if (Sample->Value == CarouselSampleKg.GetValue())
	{
		return;
	}
	// A different sample: bring the next holder round. The holders carry no mass labels; the
	// screen states the mass. The sample is never shown shrinking or vanishing.
	CarouselSampleKg = Sample->Value;
	CarouselAnimFrom = CarouselMesh->GetRelativeRotation().Yaw;
	CarouselTargetYaw = FMath::UnwindDegrees(CarouselTargetYaw + 360.0 / NumCarouselHolders);
	if (ShouldAnimate())
	{
		CarouselAnimElapsed = 0.f;
		CarouselAnimDuration = 2.f * Physica::Tokens::GetMotionDurationSeconds(EPhysicaMotion::Slow, false);
		SetActorTickEnabled(true);
	}
	else
	{
		CarouselAnimDuration = 0.f;
		CarouselMesh->SetRelativeRotation(FRotator(0.0, CarouselTargetYaw, 0.0));
	}
}

void APhysicaMassEnergyExhibit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bool bBusy = false;
	if (ArcAnimDuration > 0.f)
	{
		ArcAnimElapsed += DeltaSeconds;
		const float Alpha = FMath::Min(1.f, ArcAnimElapsed / ArcAnimDuration);
		ShowArcSegments(FMath::RoundToInt(FMath::Lerp(static_cast<float>(ArcAnimFrom), static_cast<float>(ArcTargetLit), Alpha)));
		if (Alpha >= 1.f)
		{
			ArcAnimDuration = 0.f;
		}
		bBusy |= ArcAnimDuration > 0.f;
	}
	if (CarouselAnimDuration > 0.f)
	{
		CarouselAnimElapsed += DeltaSeconds;
		const float Alpha = FMath::Min(1.f, CarouselAnimElapsed / CarouselAnimDuration);
		const double Delta = FMath::UnwindDegrees(CarouselTargetYaw - CarouselAnimFrom);
		CarouselMesh->SetRelativeRotation(FRotator(0.0, CarouselAnimFrom + Delta * FMath::InterpEaseInOut(0.0, 1.0, static_cast<double>(Alpha), 2.0), 0.0));
		if (Alpha >= 1.f)
		{
			CarouselAnimDuration = 0.f;
		}
		bBusy |= CarouselAnimDuration > 0.f;
	}
	if (!bBusy)
	{
		SetActorTickEnabled(false);
	}
}

#undef LOCTEXT_NAMESPACE
