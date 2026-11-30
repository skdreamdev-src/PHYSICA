#include "PhysicaTestUtils.h"
#include "PhysicaExperimentSession.h"
#include "Relativity/MassEnergy.h"
#include "Internationalization/Internationalization.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	TOptional<FPhysicaExperimentSession> MakeRel001Session(FAutomationTestBase& Test)
	{
		TArray<FPhysicaWorldInfo> Worlds;
		TArray<FPhysicaExperimentDefinition> Definitions;
		FPhysicaValidationReport Report;
		Physica::Experiments::LoadProjectData(Worlds, Definitions, Report);
		const FPhysicaExperimentDefinition* Rel001 = Definitions.FindByPredicate([](const FPhysicaExperimentDefinition& D) { return D.Id == TEXT("REL-001"); });
		if (!Test.TestNotNull(TEXT("REL-001 loads"), Rel001))
		{
			Test.AddError(Report.ToString());
			return {};
		}
		FPhysicaExperimentSession Session(*Rel001);
		Session.SetCulture(FInternationalization::Get().GetInvariantCulture());
		return Session;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSessionRestEnergyTest, "Physica.Experiments.Session.RestEnergyFlow", PHYSICA_TEST_FLAGS)
bool FPhysicaSessionRestEnergyTest::RunTest(const FString& Parameters)
{
	TOptional<FPhysicaExperimentSession> Maybe = MakeRel001Session(*this);
	if (!Maybe.IsSet())
	{
		return false;
	}
	FPhysicaExperimentSession& Session = Maybe.GetValue();
	const FName Mass(TEXT("m_kg"));
	const FName Energy(TEXT("E0_J"));

	// Spec guided flow step 3: default sample is 1 g.
	TestEqual(TEXT("default mode"), Session.GetMode().Id.ToString(), FString(TEXT("rest_energy")));
	TestEqual(TEXT("default shown as 1 g"), Session.FormatInput(Mass).ToString(), FString(TEXT("1.000 g")));
	TestEqual(TEXT("fidelity label"), Session.GetFidelityLabel().ToString(), FString(TEXT("Scientifically Accurate Model")));
	TestEqual(TEXT("input label"), Session.GetInputLabel(Mass).ToString(), FString(TEXT("Rest mass")));
	TestTrue(TEXT("no result before running"), Session.FormatOutput(Energy).IsEmpty());

	// Unit selector changes the display, not the stored value.
	TestTrue(TEXT("mg is offered"), Session.SetDisplayUnit(Mass, EPhysicaUnit::Milligram));
	PhysicaTest::TestRelative(*this, TEXT("1 g shown in mg"), Session.GetInputInDisplayUnit(Mass).Get(0.0), 1000.0, 1e-15);
	TestFalse(TEXT("joules are not a mass unit"), Session.SetDisplayUnit(Mass, EPhysicaUnit::Joule));
	TestTrue(TEXT("back to g"), Session.SetDisplayUnit(Mass, EPhysicaUnit::Gram));

	// Enter 2 g and run: the session must return exactly what the physics service returns.
	TestTrue(TEXT("2 g accepted"), Session.SetInputFromDisplay(Mass, 2.0));
	TestFalse(TEXT("NaN rejected"), Session.SetInputFromDisplay(Mass, PhysicaTest::NaN));
	TestTrue(TEXT("runs"), Session.Run());
	PhysicaTest::TestExact(*this, TEXT("E0 for 2 g"), Session.GetLastEvaluation().Outputs.FindRef(Energy), Physica::Relativity::ComputeRestEnergy(0.002).RestEnergyJ);
	TestTrue(TEXT("formatted result"), Session.FormatOutput(Energy).ToString().StartsWith(TEXT("1.798 ")));
	TestTrue(TEXT("result in TJ"), Session.FormatOutput(Energy, EPhysicaUnit::Terajoule).ToString().StartsWith(TEXT("179.8 TJ")));

	const FString Equation = Session.FormatSubstitutedEquation().ToString();
	TestTrue(FString::Printf(TEXT("substituted equation '%s' names the mass"), *Equation), Equation.StartsWith(TEXT("E0 = 2.000 g ")));
	TestTrue(FString::Printf(TEXT("substituted equation '%s' shows c exactly"), *Equation), Equation.Contains(TEXT("299792458 m/s")));
	TestTrue(FString::Printf(TEXT("substituted equation '%s' ends with the result"), *Equation), Equation.EndsWith(TEXT(" J")) && Equation.Contains(TEXT("1.798")));

	// Editing an input clears the old result so a stale value is never shown.
	Session.SetInputFromDisplay(Mass, 3.0);
	TestTrue(TEXT("edit clears result"), Session.GetState() == EPhysicaSessionState::NotRun && Session.FormatOutput(Energy).IsEmpty());

	// Precision control is clamped to the spec's 2-8 range.
	TestEqual(TEXT("sig figs clamp high"), Session.SetSignificantFigures(20), 8);
	TestEqual(TEXT("sig figs clamp low"), Session.SetSignificantFigures(1), 2);

	Session.Reset();
	PhysicaTest::TestExact(*this, TEXT("reset restores 1 g"), Session.GetInputInDisplayUnit(Mass).Get(0.0), 1.0);
	TestEqual(TEXT("run count kept"), Session.GetRunCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSessionProblemsTest, "Physica.Experiments.Session.RecoveryMessages", PHYSICA_TEST_FLAGS)
bool FPhysicaSessionProblemsTest::RunTest(const FString& Parameters)
{
	TOptional<FPhysicaExperimentSession> Maybe = MakeRel001Session(*this);
	if (!Maybe.IsSet())
	{
		return false;
	}
	FPhysicaExperimentSession& Session = Maybe.GetValue();
	const FName Mass(TEXT("m_kg"));

	TestFalse(TEXT("defaults are valid"), Session.CheckInputs().HasProblem());

	Session.SetInputFromDisplay(Mass, -1.0);
	const FPhysicaSessionProblem Negative = Session.CheckInputs();
	TestEqual(TEXT("negative mass code"), Negative.Code.ToString(), FString(TEXT("below_minimum")));
	TestTrue(FString::Printf(TEXT("message '%s' says how to recover"), *Negative.Message.ToString()), Negative.Message.ToString().Contains(TEXT("Rest mass must be at least 0 g")));
	TestFalse(TEXT("run refuses"), Session.Run());
	TestTrue(TEXT("failed state"), Session.GetState() == EPhysicaSessionState::Failed);
	TestEqual(TEXT("last problem matches"), Session.GetLastProblem().Code.ToString(), FString(TEXT("below_minimum")));

	Session.SetInputFromDisplay(Mass, 2.0e6); // 2000 kg, above the exhibit's 1000 kg range
	TestTrue(TEXT("too large explained"), Session.CheckInputs().Message.ToString().Contains(TEXT("can be at most")));

	// Reaction mode: final > initial is refused in positive-release mode, with an explanation.
	TestTrue(TEXT("reaction mode"), Session.SelectMode(TEXT("reaction_mass_defect")));
	TestEqual(TEXT("reaction label"), Session.GetFidelityLabel().ToString(), FString(TEXT("Simplified Educational Model")));
	TestTrue(TEXT("defaults run"), Session.Run());
	TestTrue(TEXT("default release ~8.988e12 J"), Session.FormatOutput(TEXT("E_release_J")).ToString().StartsWith(TEXT("8.988 ")));

	Session.SetInputFromDisplay(TEXT("m_final_kg"), 1.5);
	TestFalse(TEXT("final > initial refused"), Session.Run());
	const FPhysicaSessionProblem Reversed = Session.GetLastProblem();
	TestEqual(TEXT("reversed code"), Reversed.Code.ToString(), FString(TEXT("final_mass_exceeds_initial")));
	TestTrue(TEXT("reversed explained"), Reversed.Message.ToString().Contains(TEXT("final mass is larger")));
	TestFalse(TEXT("unknown mode refused"), Session.SelectMode(TEXT("nope")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
