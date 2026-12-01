#include "PhysicaTestUtils.h"
#include "PhysicaConsoleControl.h"
#include "PhysicaContentCatalog.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaMaterialState.h"
#include "PhysicaVisualization.h"
#include "SPhysicaExhibitPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ScopeExit.h"

// The REL-001 console controls (VIS-006), the driven energy arc and carousel (P2-006), the
// built materials (VIS-012) and raised exponents (VIS-007). Visual results are checked in
// renders (Documentation/VISUAL_REVIEW.md); these tests check the logic behind them.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDialStepTest, "Physica.Presentation.Console.DialSteps", PHYSICA_TEST_FLAGS)
bool FPhysicaDialStepTest::RunTest(const FString& Parameters)
{
	using Physica::Console::StepDialValue;
	const TOptional<double> None;
	// One unit in the second significant digit; exact two-digit results.
	PhysicaTest::TestExact(*this, TEXT("1.0 up"), StepDialValue(1.0, 1, None, None), 1.1);
	PhysicaTest::TestExact(*this, TEXT("1.0 down is 0.99, not 0.9"), StepDialValue(1.0, -1, None, None), 0.99);
	PhysicaTest::TestExact(*this, TEXT("0.9 up"), StepDialValue(0.9, 1, None, None), 0.91);
	PhysicaTest::TestExact(*this, TEXT("0.5 down 3"), StepDialValue(0.5, -3, None, None), 0.47);
	PhysicaTest::TestExact(*this, TEXT("9.9 up crosses the decade"), StepDialValue(9.9, 1, None, None), 10.0);
	PhysicaTest::TestExact(*this, TEXT("10 up"), StepDialValue(10.0, 1, None, None), 11.0);
	PhysicaTest::TestExact(*this, TEXT("250 up"), StepDialValue(250.0, 1, None, None), 260.0);
	PhysicaTest::TestExact(*this, TEXT("1.0 down 10 reaches 0.9 exactly"), StepDialValue(1.0, -10, None, None), 0.9);
	PhysicaTest::TestExact(*this, TEXT("snaps to the two-digit grid"), StepDialValue(0.937, 1, None, None), 0.95);
	PhysicaTest::TestExact(*this, TEXT("zero up starts at 0.1"), StepDialValue(0.0, 1, None, None), 0.1);
	PhysicaTest::TestExact(*this, TEXT("negative values step symmetrically"), StepDialValue(-1.0, 1, None, None), -0.99);
	PhysicaTest::TestExact(*this, TEXT("no detents, no change"), StepDialValue(0.75, 0, None, None), 0.75);
	// Bounds.
	PhysicaTest::TestExact(*this, TEXT("clamped at the minimum"), StepDialValue(0.0, -1, 0.0, None), 0.0);
	PhysicaTest::TestExact(*this, TEXT("clamped at the maximum"), StepDialValue(995.0, 1, None, 1000.0), 1000.0);
	PhysicaTest::TestExact(*this, TEXT("stays at the maximum"), StepDialValue(1000.0, 5, 0.0, 1000.0), 1000.0);
	TestTrue(TEXT("NaN stays NaN"), FMath::IsNaN(StepDialValue(PhysicaTest::NaN, 1, None, None)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaExponentRunsTest, "Physica.Presentation.Panel.Exponents", PHYSICA_TEST_FLAGS)
bool FPhysicaExponentRunsTest::RunTest(const FString& Parameters)
{
	using Physica::Presentation::FTextRun;
	using Physica::Presentation::SplitExponents;
	auto Describe = [](const TArray<FTextRun>& Runs)
	{
		FString Out;
		for (const FTextRun& Run : Runs)
		{
			Out += Run.bSuperscript ? TEXT("[") + Run.Text + TEXT("]") : Run.Text;
		}
		return Out;
	};
	TestEqual(TEXT("quantity"), Describe(SplitExponents(TEXT("8.988 \u00D7 10^13 J"))), FString(TEXT("8.988 \u00D7 10[13] J")));
	TestEqual(TEXT("negative exponent"), Describe(SplitExponents(TEXT("1 \u00D7 10^-4 kg"))), FString(TEXT("1 \u00D7 10[-4] kg")));
	TestEqual(TEXT("unicode minus"), Describe(SplitExponents(TEXT("10^\u22124"))), FString(TEXT("10[\u22124]")));
	TestEqual(TEXT("several in an equation"), Describe(SplitExponents(TEXT("1 \u00D7 10^-4 kg = 8.988 \u00D7 10^12 J"))),
		FString(TEXT("1 \u00D7 10[-4] kg = 8.988 \u00D7 10[12] J")));
	const TArray<FTextRun> Plain = SplitExponents(TEXT("a^b and x^"));
	TestTrue(TEXT("a caret without digits stays plain"), Plain.Num() == 1 && !Plain[0].bSuperscript && Plain[0].Text == TEXT("a^b and x^"));
	TestEqual(TEXT("empty text"), SplitExponents(FString()).Num(), 0);
	const TArray<FTextRun> Runs = SplitExponents(TEXT("10^13"));
	TestTrue(TEXT("runs split at the exponent"), Runs.Num() == 2 && Runs[0].Text == TEXT("10") && !Runs[0].bSuperscript
		&& Runs[1].Text == TEXT("13") && Runs[1].bSuperscript);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaArcSegmentsTest, "Physica.Presentation.Visualization.ArcSegments", PHYSICA_TEST_FLAGS)
bool FPhysicaArcSegmentsTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Visualization;
	TestEqual(TEXT("no value, no segments"), MakeLitSegmentCount(FProportionalScale(), 24), 0);
	TestEqual(TEXT("1 g rest energy (0.899 of 1e14 J) lights 22 of 24"), MakeLitSegmentCount(MakeProportionalScale(8.9875517873681764e13), 24), 22);
	TestEqual(TEXT("exactly full scale lights all"), MakeLitSegmentCount(MakeProportionalScale(1e14), 24), 24);
	TestEqual(TEXT("a tiny share still lights one"), MakeLitSegmentCount(MakeProportionalScale(1.0, 1000.0), 24), 1);
	TestEqual(TEXT("no segments"), MakeLitSegmentCount(MakeProportionalScale(5.0), 0), 0);
	// Proportional: twice the energy on the same scale lights about twice the segments.
	TestEqual(TEXT("half of full scale"), MakeLitSegmentCount(MakeProportionalScale(5.0, 10.0), 24), 12);
	// For its own value the nice scale keeps the fraction in [0.4, 1], so at least 10 of 24 light.
	for (const double Value : { 1.0, 1.01, 2.0, 2.01, 5.0, 5.01, 9.99 })
	{
		TestTrue(FString::Printf(TEXT("%g lights 10 to 24"), Value), MakeLitSegmentCount(MakeProportionalScale(Value), 24) >= 10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaConsoleTextSizeTest, "Physica.Presentation.Panel.ConsoleTextSize", PHYSICA_TEST_FLAGS)
bool FPhysicaConsoleTextSizeTest::RunTest(const FString& Parameters)
{
	if (!FSlateApplication::IsInitialized())
	{
		AddInfo(TEXT("Slate is not running; skipped."));
		return true;
	}
	// The console screen renders at 20 px per cm. Its smallest text must stay at least 1.9 cm high
	// (em), which the renders measure at about 1.1 degrees seated and 0.95 standing (VIS-005).
	const TSharedRef<SPhysicaExhibitPanel> Console = SNew(SPhysicaExhibitPanel).Layout(EPhysicaPanelLayout::Console);
	const TSharedRef<SPhysicaExhibitPanel> Desktop = SNew(SPhysicaExhibitPanel).Layout(EPhysicaPanelLayout::Desktop);
	TestTrue(FString::Printf(TEXT("console text at least 38 px (%.1f)"), Console->GetSmallestFontPx()), Console->GetSmallestFontPx() >= 38.f);
	TestTrue(TEXT("desktop captions at the token size"), FMath::IsNearlyEqual(Desktop->GetSmallestFontPx(), Physica::Tokens::GetFontSizePx(EPhysicaTextStyle::Caption, 1.f)));
	TestTrue(TEXT("an unavailable panel without an exhibit"), Console->GetDrawnModel().Status == Physica::Presentation::EPanelStatus::Unavailable);
	return true;
}

namespace
{
	/** A game world with one exhibit running REL-001 (release gate off, as in development). */
	struct FExhibitFixture
	{
		UWorld* World = nullptr;
		APhysicaMassEnergyExhibit* Exhibit = nullptr;
		FPhysicaContentCatalog Catalog;

		bool Init(FAutomationTestBase& Test)
		{
			FPhysicaContentCatalog::FLoadOptions Options;
			Options.bApplyReleaseGate = false;
			Catalog.Load(Options);
			const FPhysicaExperimentDefinition* Rel001 = Catalog.FindExperiment(TEXT("REL-001"));
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!Test.TestNotNull(TEXT("REL-001 definition"), Rel001) || !Test.TestNotNull(TEXT("test world"), World))
			{
				return false;
			}
			World->InitializeActorsForPlay(FURL());
			Exhibit = World->SpawnActor<APhysicaMassEnergyExhibit>(FVector::ZeroVector, FRotator::ZeroRotator);
			return Test.TestNotNull(TEXT("exhibit"), Exhibit) && Test.TestTrue(TEXT("REL-001 started"), Exhibit->StartExperiment(*Rel001));
		}

		~FExhibitFixture()
		{
			if (World)
			{
				World->DestroyWorld(false);
				if (World->IsRooted())
				{
					World->RemoveFromRoot();
				}
			}
		}

		const Physica::Presentation::FPanelInputRow* Row(FName Id) const
		{
			static Physica::Presentation::FExhibitPanelModel Model;
			Model = Exhibit->GetPanelModel();
			return Model.Inputs.FindByPredicate([Id](const Physica::Presentation::FPanelInputRow& R) { return R.Id == Id; });
		}

		double Display(FName Id) const
		{
			const Physica::Presentation::FPanelInputRow* Found = Row(Id);
			return Found ? Found->DisplayValue : PhysicaTest::NaN;
		}
	};

	float StateOf(const UPrimitiveComponent* Component)
	{
		const TArray<float>& Data = Component->GetCustomPrimitiveData().Data;
		return Data.IsValidIndex(Physica::Materials::StateDataIndex) ? Data[Physica::Materials::StateDataIndex] : 0.f;
	}

	FVector PanelNormal()
	{
		const double Tilt = FMath::DegreesToRadians(20.0);
		return FVector(0.0, FMath::Sin(Tilt), FMath::Cos(Tilt));
	}

	FVector PanelUpSlope()
	{
		const double Tilt = FMath::DegreesToRadians(20.0);
		return FVector(0.0, -FMath::Cos(Tilt), FMath::Sin(Tilt));
	}
}

// Editor-only, like the other exhibit tests: they need the imported meshes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaExhibitArcTest, "Physica.Presentation.Exhibit.EnergyArcAndCarousel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaExhibitArcTest::RunTest(const FString& Parameters)
{
	FExhibitFixture F;
	if (!F.Init(*this))
	{
		return false;
	}
	APhysicaMassEnergyExhibit* Exhibit = F.Exhibit;

	// 24 segments from one mesh, each at its socket and turned to face out from the column.
	const UStaticMesh* SegmentMesh = Exhibit->GetArcSegment(0) ? Exhibit->GetArcSegment(0)->GetStaticMesh().Get() : nullptr;
	TestNotNull(TEXT("arc segment mesh"), SegmentMesh);
	for (int32 Index = 0; Index < APhysicaMassEnergyExhibit::NumArcSegments; ++Index)
	{
		const UStaticMeshComponent* Segment = Exhibit->GetArcSegment(Index);
		if (!TestNotNull(FString::Printf(TEXT("segment %d"), Index + 1), Segment))
		{
			return false;
		}
		const FVector At = Segment->GetRelativeLocation();
		TestTrue(FString::Printf(TEXT("segment %d shares the mesh and is shown"), Index + 1), Segment->GetStaticMesh() == SegmentMesh && Segment->IsVisible());
		TestTrue(FString::Printf(TEXT("segment %d on the 153 cm arc at 109 cm"), Index + 1), FMath::IsNearlyEqual(At.Size2D(), 153.0, 0.1) && FMath::IsNearlyEqual(At.Z, 109.0, 0.1));
		TestTrue(FString::Printf(TEXT("segment %d faces out from the column"), Index + 1),
			FVector::DotProduct(Segment->GetForwardVector(), At.GetSafeNormal2D()) > 0.9999);
	}
	// Lighting order: from the visitor's left (-X, visitors stand at +Y) over the back (-Y) to the right.
	const FVector First = Exhibit->GetArcSegment(0)->GetRelativeLocation();
	const FVector Middle = Exhibit->GetArcSegment(11)->GetRelativeLocation();
	const FVector Last = Exhibit->GetArcSegment(23)->GetRelativeLocation();
	TestTrue(TEXT("first segment at the visitor's left, near side"), First.X < -100.0 && First.Y > 50.0);
	TestTrue(TEXT("middle segment at the back"), Middle.Y < -140.0);
	TestTrue(TEXT("last segment at the visitor's right, near side"), Last.X > 100.0 && Last.Y > 50.0);

	// No result: every segment idle, no scale text.
	TestEqual(TEXT("idle before a run"), Exhibit->GetArcLitSegments(), 0);
	TestTrue(TEXT("no arc text before a run"), Exhibit->GetPanelModel().ArcScaleText.IsEmpty());

	// Rest energy of 1 g: 8.99e13 J on a 1e14 J scale lights 22 of 24, shown at once (no animation outside play).
	TestTrue(TEXT("rest energy mode"), Exhibit->SelectMode(APhysicaMassEnergyExhibit::RestEnergyModeId));
	TestTrue(TEXT("rest energy runs"), Exhibit->Run());
	TestEqual(TEXT("22 lit"), Exhibit->GetArcLitSegments(), 22);
	TestEqual(TEXT("target 22"), Exhibit->GetArcTargetLitSegments(), 22);
	PhysicaTest::TestExact(*this, TEXT("full scale 1e14 J"), Exhibit->GetArcScale().FullScale, 1e14);
	for (int32 Index = 0; Index < APhysicaMassEnergyExhibit::NumArcSegments; ++Index)
	{
		TestEqual(FString::Printf(TEXT("segment %d material state"), Index + 1), StateOf(Exhibit->GetArcSegment(Index)), Index < 22 ? 1.f : 0.f);
	}
	const FString ArcText = Exhibit->GetPanelModel().ArcScaleText.ToString();
	TestTrue(FString::Printf(TEXT("arc text states count and full scale: %s"), *ArcText), ArcText.Contains(TEXT("22 of 24")) && ArcText.Contains(TEXT("10^14 J")));

	// Doubling the mass doubles the energy: 1.8e14 J on a 2e14 J scale, still about 0.9 of full scale.
	TestTrue(TEXT("2 g"), Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::RestMassInputId, 2.0));
	TestEqual(TEXT("an edit clears the result and the arc"), Exhibit->GetArcLitSegments(), 0);
	TestTrue(TEXT("2 g runs"), Exhibit->Run());
	PhysicaTest::TestExact(*this, TEXT("full scale doubles"), Exhibit->GetArcScale().FullScale, 2e14);

	// Carousel: one holder (60 degrees) per sample change; the first sample sets no motion.
	TestTrue(TEXT("carousel turned one holder for the 2 g sample"), FMath::IsNearlyEqual(Exhibit->GetCarouselTargetYaw(), 60.0, 1e-9));
	TestTrue(TEXT("carousel component at the target"), FMath::IsNearlyEqual(Exhibit->GetCarouselMesh()->GetRelativeRotation().Yaw, 60.0, 1e-3));
	TestTrue(TEXT("same value"), Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::RestMassInputId, 2.0));
	TestTrue(TEXT("no turn when the sample is unchanged"), FMath::IsNearlyEqual(Exhibit->GetCarouselTargetYaw(), 60.0, 1e-9));
	TestTrue(TEXT("carousel can move"), Exhibit->GetCarouselMesh()->Mobility == EComponentMobility::Movable);

	// Reaction 1 g -> 0.5 g: the released energy on its own scale.
	TestTrue(TEXT("reaction"), Exhibit->SelectMode(APhysicaMassEnergyExhibit::ReactionModeId));
	Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::InitialMassInputId, 1.0);
	Exhibit->SetInputFromDisplay(APhysicaMassEnergyExhibit::FinalMassInputId, 0.5);
	TestTrue(TEXT("reaction runs"), Exhibit->Run());
	PhysicaTest::TestExact(*this, TEXT("reaction full scale 5e13 J"), Exhibit->GetArcScale().FullScale, 5e13);
	TestEqual(TEXT("reaction lights 22"), Exhibit->GetArcLitSegments(), 22);
	Exhibit->ResetExperiment();
	TestEqual(TEXT("reset clears the arc"), Exhibit->GetArcLitSegments(), 0);

	// Materials: every slot that has a built instance uses it (scripts/Build-ArtMaterials.ps1).
	TInlineComponentArray<UStaticMeshComponent*> Meshes(Exhibit);
	int32 Slots = 0;
	for (const UStaticMeshComponent* Mesh : Meshes)
	{
		const TArray<FName> Names = Mesh->GetMaterialSlotNames();
		for (int32 Slot = 0; Slot < Names.Num(); ++Slot, ++Slots)
		{
			const UMaterialInterface* Material = Mesh->GetMaterial(Slot);
			const FString Expected = Physica::Materials::InstanceNameForSlot(Names[Slot].ToString());
			TestTrue(FString::Printf(TEXT("%s slot %s uses %s"), *Mesh->GetName(), *Names[Slot].ToString(), *Expected),
				Material && Material->GetName() == Expected);
		}
	}
	TestTrue(TEXT("materials checked"), Slots > 30);
	const TArray<FName> BaseSlots = Exhibit->GetBaseMesh()->GetMaterialSlotNames();
	const int32 GlassSlot = BaseSlots.IndexOfByKey(FName(TEXT("M_REL001_ProtectiveGlass")));
	const UMaterialInterface* Glass = GlassSlot != INDEX_NONE ? Exhibit->GetBaseMesh()->GetMaterial(GlassSlot) : nullptr;
	TestTrue(TEXT("the capsule glass is translucent (VIS-012)"), Glass && Glass->GetBlendMode() == BLEND_Translucent);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaExhibitConsoleTest, "Physica.Presentation.Exhibit.ConsoleControls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaExhibitConsoleTest::RunTest(const FString& Parameters)
{
	FExhibitFixture F;
	if (!F.Init(*this))
	{
		return false;
	}
	APhysicaMassEnergyExhibit* Exhibit = F.Exhibit;
	using EControl = EPhysicaConsoleControl;
	const FName Initial = APhysicaMassEnergyExhibit::InitialMassInputId;
	const FName Final = APhysicaMassEnergyExhibit::FinalMassInputId;

	// Placement: on the console panel, axis along its normal, dial pointers at 12 o'clock (up the slope).
	const TCHAR* Labels[] = { TEXT("Mass"), TEXT("Unit"), TEXT("Mode"), TEXT("Precision"), TEXT("Run"), TEXT("Reset") };
	for (int32 Index = 0; Index < Physica::Console::NumDials + Physica::Console::NumButtons; ++Index)
	{
		const EControl Kind = static_cast<EControl>(Index);
		UPhysicaConsoleControlComponent* Control = Exhibit->GetConsoleControl(Kind);
		if (!TestNotNull(FString::Printf(TEXT("control %d"), Index), Control))
		{
			return false;
		}
		TestNotNull(FString::Printf(TEXT("%s has a mesh"), Labels[Index]), Control->GetStaticMesh().Get());
		TestTrue(FString::Printf(TEXT("%s axis along the panel normal"), Labels[Index]), Control->GetUpVector().Equals(PanelNormal(), 1e-4));
		TestTrue(FString::Printf(TEXT("%s on the console"), Labels[Index]), FMath::IsNearlyEqual(Control->GetRelativeLocation().Y, 270.0, 12.0));
		TestTrue(FString::Printf(TEXT("%s blocks the interaction ray"), Labels[Index]),
			Control->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block && Control->GetBodySetup() != nullptr);
		const UTextRenderComponent* Label = Exhibit->GetControlLabel(Kind);
		TestTrue(FString::Printf(TEXT("%s labelled"), Labels[Index]), Label && Label->IsVisible() && Label->Text.ToString() == Labels[Index]);
	}
	UPhysicaConsoleControlComponent* MassDial = Exhibit->GetConsoleControl(EControl::MassDial);
	UPhysicaConsoleControlComponent* RunButton = Exhibit->GetConsoleControl(EControl::RunButton);
	// Blender's +Y pointer arrives as Unreal's -Y: it must point up the slope.
	TestTrue(TEXT("dial pointer at 12 o'clock"), (-MassDial->GetRightVector()).Equals(PanelUpSlope(), 1e-4));
	const UTextRenderComponent* MassLabel = Exhibit->GetControlLabel(EControl::MassDial);
	TestTrue(TEXT("dial label 6 cm below the dial, facing the visitor"),
		FMath::IsNearlyEqual(FVector::DotProduct(MassLabel->GetRelativeLocation() - MassDial->GetRelativeLocation(), -PanelUpSlope()), 6.0, 0.01)
		&& MassLabel->GetForwardVector().Equals(PanelNormal(), 1e-4));

	// Mass dial: changes the marked input; a press marks the next one.
	TestTrue(TEXT("reaction"), Exhibit->SelectMode(APhysicaMassEnergyExhibit::ReactionModeId));
	TestEqual(TEXT("mass dial starts on the first input"), Exhibit->GetDialInputId(), Initial);
	TestEqual(TEXT("panel marks it"), Exhibit->GetPanelModel().DialInputId, Initial);
	MassDial->Turn(1);
	PhysicaTest::TestExact(*this, TEXT("initial 1 g -> 1.1 g"), F.Display(Initial), 1.1);
	TestTrue(TEXT("the dial turned 15 degrees"), FMath::IsNearlyEqual(
		FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(-MassDial->GetRightVector(), PanelUpSlope()))), 15.0, 1e-3));
	MassDial->Turn(-2);
	PhysicaTest::TestExact(*this, TEXT("then down two: 0.99 g"), F.Display(Initial), 0.99);

	// A press is a begin and end of interaction without dragging, through the shared contract.
	FPhysicaInteractionContext Context;
	auto Press = [&Context](UPhysicaConsoleControlComponent* Control)
	{
		IPhysicaInteractable::Execute_BeginInteraction(Control, Context);
		IPhysicaInteractable::Execute_EndInteraction(Control, Context, false);
	};
	Press(MassDial);
	TestEqual(TEXT("press marks the final mass"), Exhibit->GetDialInputId(), Final);
	MassDial->Turn(-3);
	PhysicaTest::TestExact(*this, TEXT("final 0.9 g -> 0.87 g"), F.Display(Final), 0.87);
	Press(MassDial);
	TestEqual(TEXT("press wraps to the first input"), Exhibit->GetDialInputId(), Initial);

	// Dragging a dial: one detent per AxisPerDetent of travel; releasing after a drag is not a press.
	Context.AxisValue = 0.5f;
	IPhysicaInteractable::Execute_BeginInteraction(MassDial, Context);
	Context.AxisValue = 0.5f + 2.5f * Physica::Console::AxisPerDetent;
	IPhysicaInteractable::Execute_UpdateInteraction(MassDial, Context);
	IPhysicaInteractable::Execute_EndInteraction(MassDial, Context, false);
	PhysicaTest::TestExact(*this, TEXT("drag of 2.5 detents turns 2: 0.99 -> 1.0 -> 1.1"), F.Display(Initial), 1.1);
	TestEqual(TEXT("a drag does not move the marker"), Exhibit->GetDialInputId(), Initial);
	Context.AxisValue = 0.f;

	// Unit dial: the marked input's units in data order (mg, g, kg, t).
	UPhysicaConsoleControlComponent* UnitDial = Exhibit->GetConsoleControl(EControl::UnitDial);
	Press(UnitDial);
	TestTrue(TEXT("g -> kg"), F.Row(Initial)->Units.ContainsByPredicate([](const Physica::Presentation::FPanelUnitOption& U) { return U.bSelected && U.Unit == EPhysicaUnit::Kilogram; }));
	PhysicaTest::TestRelative(*this, TEXT("same mass in kg"), F.Display(Initial), 0.0011, 1e-12);
	UnitDial->Turn(-2);
	TestTrue(TEXT("kg back two -> mg"), F.Row(Initial)->Units.ContainsByPredicate([](const Physica::Presentation::FPanelUnitOption& U) { return U.bSelected && U.Unit == EPhysicaUnit::Milligram; }));

	// Precision dial: turn changes figures within the range; a press at the maximum wraps to the minimum.
	UPhysicaConsoleControlComponent* PrecisionDial = Exhibit->GetConsoleControl(EControl::PrecisionDial);
	const int32 Figures = Exhibit->GetPanelModel().SignificantFigures;
	PrecisionDial->Turn(2);
	TestEqual(TEXT("two more figures"), Exhibit->GetPanelModel().SignificantFigures, Figures + 2);
	PrecisionDial->Turn(100);
	const int32 Max = Exhibit->GetPanelModel().MaxSignificantFigures;
	TestEqual(TEXT("clamped at the maximum"), Exhibit->GetPanelModel().SignificantFigures, Max);
	Press(PrecisionDial);
	TestEqual(TEXT("press wraps to the minimum"), Exhibit->GetPanelModel().SignificantFigures, Exhibit->GetPanelModel().MinSignificantFigures);

	// Run button: pressed, it sinks while held and runs on release.
	const FVector RunAt = RunButton->GetRelativeLocation();
	IPhysicaInteractable::Execute_BeginInteraction(RunButton, Context);
	TestTrue(TEXT("button sinks while pressed"), (RunAt - RunButton->GetRelativeLocation()).Equals(PanelNormal() * Physica::Console::ButtonTravelCm, 1e-4));
	TestTrue(TEXT("not run until released"), Exhibit->GetPanelModel().Status != Physica::Presentation::EPanelStatus::Succeeded);
	IPhysicaInteractable::Execute_EndInteraction(RunButton, Context, false);
	TestTrue(TEXT("button back up"), RunButton->GetRelativeLocation().Equals(RunAt, 1e-4));
	TestTrue(TEXT("released: the experiment ran"), Exhibit->GetPanelModel().Status == Physica::Presentation::EPanelStatus::Succeeded);
	TestTrue(TEXT("the beam shows the result"), Exhibit->GetBeamTiltDegrees() > 0.0);

	// A cancelled press does nothing. (The initial mass is shown in mg since the unit dial turn.)
	Exhibit->SetInputFromDisplay(Initial, 1000.0);
	IPhysicaInteractable::Execute_BeginInteraction(RunButton, Context);
	IPhysicaInteractable::Execute_EndInteraction(RunButton, Context, true);
	TestTrue(TEXT("cancelled press does not run"), Exhibit->GetPanelModel().Status != Physica::Presentation::EPanelStatus::Succeeded);

	// Focus accent and availability: Run is unavailable while an input is invalid, and says so.
	IPhysicaInteractable::Execute_BeginFocus(RunButton, Context);
	TestEqual(TEXT("focused run button glows"), StateOf(RunButton), 1.f);
	TestTrue(TEXT("focused feedback"), IPhysicaInteractable::Execute_GetFeedbackState(RunButton) == EPhysicaInteractionFeedback::Focused);
	Exhibit->SetInputFromDisplay(Initial, -1.0);
	TestFalse(TEXT("run unavailable with a negative mass"), IPhysicaInteractable::Execute_CanInteract(RunButton, Context));
	TestTrue(TEXT("unavailable feedback"), IPhysicaInteractable::Execute_GetFeedbackState(RunButton) == EPhysicaInteractionFeedback::Unavailable);
	TestEqual(TEXT("no accent when unavailable"), StateOf(RunButton), 0.f);
	IPhysicaInteractable::Execute_EndFocus(RunButton, Context);
	TestFalse(TEXT("hint text for the run button"), IPhysicaInteractable::Execute_GetContextText(RunButton).IsEmpty());
	TestTrue(TEXT("mass dial hint names the marked input"),
		IPhysicaInteractable::Execute_GetContextText(MassDial).ToString().Contains(Exhibit->GetSession()->GetInputLabel(Initial).ToString()));

	// Reset button restores the defaults; mode dial switches mode and the marker returns to the first input.
	Press(Exhibit->GetConsoleControl(EControl::ResetButton));
	PhysicaTest::TestExact(*this, TEXT("reset: default 1 g"), F.Display(Initial), 1.0);
	Press(MassDial);
	Press(Exhibit->GetConsoleControl(EControl::ModeDial));
	TestEqual(TEXT("mode dial: reaction -> rest energy"), Exhibit->GetSession()->GetMode().Id, APhysicaMassEnergyExhibit::RestEnergyModeId);
	TestEqual(TEXT("marker on the rest mass"), Exhibit->GetDialInputId(), APhysicaMassEnergyExhibit::RestMassInputId);
	return true;
}

#if WITH_EDITOR
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// The built material instances against their definitions file (and so, through
// scripts/tests/test_art_materials.py, against the Blender materials).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaRel001MaterialsTest, "Physica.Assets.REL001.MaterialsMatchDefinitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaRel001MaterialsTest::RunTest(const FString& Parameters)
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("Art"), TEXT("Source"),
		TEXT("PH-REL-001_MassEnergyObservatory"), TEXT("unreal_materials.json")));
	FString Json;
	TSharedPtr<FJsonObject> Root;
	if (!TestTrue(TEXT("definitions readable"), FFileHelper::LoadFileToString(Json, *Path)
		&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) && Root.IsValid()))
	{
		return false;
	}
	const FString Folder = Root->GetStringField(TEXT("destination"));
	const TMap<FString, FString> Masters = {
		{ TEXT("Surface"), TEXT("M_Physica_Surface") }, { TEXT("Glass"), TEXT("M_Physica_Glass") }, { TEXT("Indicator"), TEXT("M_Physica_Indicator") } };
	for (const TSharedPtr<FJsonValue>& Value : Root->GetArrayField(TEXT("instances")))
	{
		const TSharedPtr<FJsonObject> Definition = Value->AsObject();
		const FString Name = Physica::Materials::InstanceNameForSlot(Definition->GetStringField(TEXT("slot")));
		const UMaterialInterface* Instance = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Folder, *Name, *Name));
		if (!TestNotNull(FString::Printf(TEXT("%s built (scripts/Build-ArtMaterials.ps1)"), *Name), Instance))
		{
			continue;
		}
		const FString* Master = Masters.Find(Definition->GetStringField(TEXT("master")));
		TestTrue(FString::Printf(TEXT("%s parent"), *Name), Master && Instance->GetMaterial() && Instance->GetMaterial()->GetName() == *Master);
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Scalar : Definition->GetObjectField(TEXT("scalars"))->Values)
		{
			float Actual = PhysicaTest::NaNf;
			TestTrue(FString::Printf(TEXT("%s %s = %g"), *Name, *Scalar.Key, Scalar.Value->AsNumber()),
				Instance->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(*Scalar.Key)), Actual)
				&& FMath::IsNearlyEqual(Actual, static_cast<float>(Scalar.Value->AsNumber()), 1e-6f));
		}
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Vector : Definition->GetObjectField(TEXT("vectors"))->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>& Channels = Vector.Value->AsArray();
			const FLinearColor Expected(Channels[0]->AsNumber(), Channels[1]->AsNumber(), Channels[2]->AsNumber());
			FLinearColor Actual;
			TestTrue(FString::Printf(TEXT("%s %s = %s"), *Name, *Vector.Key, *Expected.ToString()),
				Instance->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(*Vector.Key)), Actual) && Actual.Equals(Expected, 1e-6f));
		}
	}
	const UMaterialInterface* Glass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Physica_Glass.M_Physica_Glass"));
	TestTrue(TEXT("glass master is translucent"), Glass && Glass->GetBlendMode() == BLEND_Translucent);
	return true;
}
#endif // WITH_EDITOR
