#include "PhysicaTestUtils.h"
#include "Algo/AnyOf.h"
#include "Algo/Count.h"
#include "PhysicaContentCatalog.h"
#include "PhysicaExhibitPanel.h"
#include "PhysicaExperimentSession.h"

namespace
{
	using namespace Physica::Presentation;

	const FPanelInputRow* FindRow(const FExhibitPanelModel& Model, FName Id)
	{
		return Model.Inputs.FindByPredicate([Id](const FPanelInputRow& Row) { return Row.Id == Id; });
	}

	int32 CountSelected(const TArray<FPanelModeOption>& Modes)
	{
		return Algo::CountIf(Modes, [](const FPanelModeOption& Mode) { return Mode.bSelected; });
	}

	const FPanelUnitOption* SelectedUnit(const FPanelInputRow& Row)
	{
		return Row.Units.FindByPredicate([](const FPanelUnitOption& Unit) { return Unit.bSelected; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaExhibitPanelModelTest, "Physica.Presentation.Exhibit.PanelModel", PHYSICA_TEST_FLAGS)
bool FPhysicaExhibitPanelModelTest::RunTest(const FString& Parameters)
{
	FPhysicaContentCatalog Catalog;
	FPhysicaContentCatalog::FLoadOptions Options;
	Options.bApplyReleaseGate = false;
	Catalog.Load(Options);
	const FPhysicaExperimentDefinition* Definition = Catalog.FindExperiment(TEXT("REL-001"));
	if (!TestNotNull(TEXT("REL-001 definition"), Definition))
	{
		return false;
	}
	FPhysicaExperimentSession Session(*Definition);
	const FName Mass(TEXT("m_kg"));
	const FName Initial(TEXT("m_initial_kg"));
	const FName Final(TEXT("m_final_kg"));

	// Fresh session: rest-energy mode, defaults valid, ready to run, no result shown.
	FExhibitPanelModel Model = MakeExhibitPanelModel(Session);
	TestEqual(TEXT("title from the definition"), Model.Title.ToString(), Definition->Title);
	TestEqual(TEXT("every mode offered"), Model.Modes.Num(), Definition->Modes.Num());
	TestEqual(TEXT("exactly one mode selected"), CountSelected(Model.Modes), 1);
	TestTrue(TEXT("first mode selected"), Model.Modes.Num() > 0 && Model.Modes[0].bSelected && Model.Modes[0].Id == Session.GetMode().Id);
	TestTrue(TEXT("each mode carries its fidelity label"), Model.Modes.Num() > 1
		&& Model.Modes[0].FidelityLabel.ToString() == TEXT("Scientifically Accurate Model")
		&& Model.Modes[1].FidelityLabel.ToString() == TEXT("Simplified Educational Model"));
	TestEqual(TEXT("selected mode's fidelity label"), Model.FidelityLabel.ToString(), Session.GetFidelityLabel().ToString());
	TestTrue(TEXT("ready"), Model.Status == EPanelStatus::Ready);
	TestTrue(TEXT("run and reset enabled"), Model.bCanRun && Model.bCanReset);
	TestEqual(TEXT("no outputs before a run"), Model.Outputs.Num(), 0);
	TestTrue(TEXT("no equation before a run"), Model.SubstitutedEquation.IsEmpty());
	TestEqual(TEXT("significant figures"), Model.SignificantFigures, Session.GetSignificantFigures());
	TestTrue(TEXT("significant figures range"), Model.MinSignificantFigures == Definition->DisplaySignificantFigures.Min && Model.MaxSignificantFigures == Definition->DisplaySignificantFigures.Max);

	// The mass row mirrors the session exactly: value text, value, unit choices, bounds in the display unit.
	const FPanelInputRow* MassRow = FindRow(Model, Mass);
	if (!TestNotNull(TEXT("mass row"), MassRow))
	{
		return false;
	}
	TestEqual(TEXT("one row per input"), Model.Inputs.Num(), Session.GetMode().Inputs.Num());
	TestEqual(TEXT("label"), MassRow->Label.ToString(), Session.GetInputLabel(Mass).ToString());
	TestEqual(TEXT("value text is the session's"), MassRow->ValueText.ToString(), Session.FormatInput(Mass).ToString());
	TestEqual(TEXT("default shown as 1 g"), MassRow->DisplayValue, 1.0, 1e-12);
	TestEqual(TEXT("four unit choices"), MassRow->Units.Num(), 4);
	const FPanelUnitOption* Unit = SelectedUnit(*MassRow);
	TestTrue(TEXT("grams selected"), Unit && Unit->Unit == EPhysicaUnit::Gram && Unit->Symbol.ToString() == TEXT("g"));
	TestTrue(TEXT("minimum 0 g"), MassRow->DisplayMin.IsSet() && MassRow->DisplayMin.GetValue() == 0.0);
	TestTrue(TEXT("maximum 1000 kg shown as 1e6 g"), MassRow->DisplayMax.IsSet() && FMath::IsNearlyEqual(MassRow->DisplayMax.GetValue(), 1.0e6, 1e-6));
	TestFalse(TEXT("no problem"), MassRow->bHasProblem);

	// Switching the unit changes how the value and bounds are shown, not the value itself.
	TestTrue(TEXT("show in kg"), Session.SetDisplayUnit(Mass, EPhysicaUnit::Kilogram));
	Model = MakeExhibitPanelModel(Session);
	MassRow = FindRow(Model, Mass);
	Unit = MassRow ? SelectedUnit(*MassRow) : nullptr;
	TestTrue(TEXT("kg selected"), Unit && Unit->Unit == EPhysicaUnit::Kilogram);
	TestTrue(TEXT("value now 0.001 kg"), MassRow && FMath::IsNearlyEqual(MassRow->DisplayValue, 1e-3, 1e-15));
	TestTrue(TEXT("maximum now 1000 kg"), MassRow && MassRow->DisplayMax.IsSet() && FMath::IsNearlyEqual(MassRow->DisplayMax.GetValue(), 1000.0, 1e-9));

	// Run: every output is listed with the session's own text, plus the substituted equation.
	TestTrue(TEXT("rest energy runs"), Session.Run());
	Model = MakeExhibitPanelModel(Session);
	TestTrue(TEXT("succeeded"), Model.Status == EPanelStatus::Succeeded);
	TestEqual(TEXT("one output row per output"), Model.Outputs.Num(), Session.GetMode().Outputs.Num());
	for (const FPanelOutputRow& Row : Model.Outputs)
	{
		TestFalse(*FString::Printf(TEXT("%s has text"), *Row.Id.ToString()), Row.ValueText.IsEmpty());
		TestEqual(*FString::Printf(TEXT("%s text is the session's"), *Row.Id.ToString()), Row.ValueText.ToString(), Session.FormatOutput(Row.Id).ToString());
		TestEqual(*FString::Printf(TEXT("%s label"), *Row.Id.ToString()), Row.Label.ToString(), Session.GetOutputLabel(Row.Id).ToString());
	}
	TestEqual(TEXT("equation is the session's"), Model.SubstitutedEquation.ToString(), Session.FormatSubstitutedEquation().ToString());
	TestFalse(TEXT("equation filled in"), Model.SubstitutedEquation.IsEmpty());

	// Significant figures are clamped to the experiment's range and reach the output text.
	TestEqual(TEXT("clamped to the maximum"), Session.SetSignificantFigures(99), Definition->DisplaySignificantFigures.Max);
	Model = MakeExhibitPanelModel(Session);
	TestEqual(TEXT("model shows the clamped value"), Model.SignificantFigures, Definition->DisplaySignificantFigures.Max);
	TestTrue(TEXT("output text follows"), Model.Outputs.Num() > 0 && Model.Outputs[0].ValueText.ToString() == Session.FormatOutput(Model.Outputs[0].Id).ToString());

	// Reaction mode: an invalid entry disables Run and points at the input with the session's message.
	TestTrue(TEXT("reaction mode"), Session.SelectMode(TEXT("reaction_mass_defect")));
	TestTrue(TEXT("negative final mass entered"), Session.SetInputFromDisplay(Final, -1.0));
	Model = MakeExhibitPanelModel(Session);
	TestEqual(TEXT("second mode selected"), CountSelected(Model.Modes), 1);
	TestTrue(TEXT("reaction mode is the selected one"), Model.Modes.Num() > 1 && Model.Modes[1].bSelected);
	TestTrue(TEXT("input problem"), Model.Status == EPanelStatus::InputProblem);
	TestFalse(TEXT("run disabled"), Model.bCanRun);
	TestTrue(TEXT("reset still enabled"), Model.bCanReset);
	const FPhysicaSessionProblem Problem = Session.CheckInputs();
	TestEqual(TEXT("status says how to fix it"), Model.StatusMessage.ToString(), Problem.Message.ToString());
	const FPanelInputRow* FinalRow = FindRow(Model, Final);
	const FPanelInputRow* InitialRow = FindRow(Model, Initial);
	TestTrue(TEXT("final-mass row flagged"), FinalRow && FinalRow->bHasProblem && FinalRow->ProblemMessage.ToString() == Problem.Message.ToString());
	TestTrue(TEXT("initial-mass row not flagged"), InitialRow && !InitialRow->bHasProblem);
	TestEqual(TEXT("no outputs"), Model.Outputs.Num(), 0);

	// Running anyway fails; the panel shows the failure on the same input.
	TestFalse(TEXT("run fails"), Session.Run());
	Model = MakeExhibitPanelModel(Session);
	TestTrue(TEXT("failed"), Model.Status == EPanelStatus::Failed);
	TestFalse(TEXT("run still disabled"), Model.bCanRun);
	TestEqual(TEXT("failure message is the session's"), Model.StatusMessage.ToString(), Session.GetLastProblem().Message.ToString());
	FinalRow = FindRow(Model, Final);
	TestTrue(TEXT("final-mass row still flagged"), FinalRow && FinalRow->bHasProblem);
	TestEqual(TEXT("no outputs after a failure"), Model.Outputs.Num(), 0);
	TestTrue(TEXT("no equation after a failure"), Model.SubstitutedEquation.IsEmpty());

	// Reset clears the problem.
	Session.Reset();
	Model = MakeExhibitPanelModel(Session);
	TestTrue(TEXT("ready after reset"), Model.Status == EPanelStatus::Ready);
	TestTrue(TEXT("run enabled after reset"), Model.bCanRun);
	TestTrue(TEXT("no flagged rows"), !Algo::AnyOf(Model.Inputs, [](const FPanelInputRow& Row) { return Row.bHasProblem; }));

	// No session at all (e.g. Shipping before review): nothing to press, and the panel says so.
	const FExhibitPanelModel Unavailable = MakeUnavailablePanelModel(TEXT("REL-001"));
	TestTrue(TEXT("unavailable"), Unavailable.Status == EPanelStatus::Unavailable);
	TestTrue(TEXT("no controls"), !Unavailable.bCanRun && !Unavailable.bCanReset && Unavailable.Modes.Num() == 0 && Unavailable.Inputs.Num() == 0);
	TestFalse(TEXT("explains why"), Unavailable.StatusMessage.IsEmpty());
	return true;
}
