#include "PhysicaTestUtils.h"
#include "PhysicaExperimentData.h"
#include "PhysicaModel.h"
#include "Relativity/MassEnergy.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace Physica;

namespace
{
	/**
	 * A small valid definition used as the starting point for every "broken data" case.
	 * The reaction mode deliberately takes grams and reports MJ to exercise unit conversion,
	 * and allows energy input to exercise model options.
	 */
	const TCHAR* const FixtureDefinition = TEXT(R"JSON({
		"schema": "physica.experiment",
		"schema_version": 2,
		"id": "TST-001",
		"version": "1.0.0",
		"world_id": "W06_RELATIVITY",
		"title": "Validator fixture",
		"review_status": "draft",
		"learning_objectives": ["Exercise the validator."],
		"constants": ["speed_of_light_vacuum"],
		"modes": [
			{"id": "rest_energy", "title": "Rest energy", "fidelity": "Scientifically Accurate Model",
			 "model_id": "relativity.rest_energy", "equation": "E0 = m * c^2",
			 "inputs": [{"id": "m_kg", "type": "double", "unit": "kg", "default": 0.001, "min": 0, "max": 1000}],
			 "outputs": [{"id": "E0_J", "unit": "J"}]},
			{"id": "reaction", "title": "Reaction", "fidelity": "Simplified Educational Model",
			 "model_id": "relativity.reaction_mass_defect", "model_options": {"sign_convention": "allow_energy_input"},
			 "equation": "E_release = (m_initial - m_final) * c^2",
			 "inputs": [{"id": "m_initial_kg", "type": "double", "unit": "g", "default": 1, "min": 0},
			            {"id": "m_final_kg", "type": "double", "unit": "g", "default": 0.9, "min": 0}],
			 "outputs": [{"id": "E_release_J", "unit": "MJ"}]}
		],
		"assumptions": ["Fixture assumption."],
		"limitations": ["Fixture limitation."],
		"tests": [
			{"name": "one_gram", "mode": "rest_energy", "input": {"m_kg": 0.001}, "expected": {"E0_J": 89875517873681.764}, "relative_tolerance": 1e-12},
			{"name": "absorbed_in_grams", "mode": "reaction", "input": {"m_initial_kg": 0.9, "m_final_kg": 1}, "expected": {"E_release_J": -8987551.7873681764}, "relative_tolerance": 1e-12}
		],
		"references": ["https://physics.nist.gov/cuu/Constants/Value/c.html"]
	})JSON");

	TSharedRef<FJsonObject> ParseFixture()
	{
		TSharedPtr<FJsonObject> Root;
		FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(FixtureDefinition)), Root);
		check(Root.IsValid());
		return Root.ToSharedRef();
	}

	FString ToJson(const TSharedRef<FJsonObject>& Root)
	{
		FString Json;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
		FJsonSerializer::Serialize(Root, Writer);
		return Json;
	}

	TSharedPtr<FJsonObject> ArrayItem(const FJsonObject& Object, const TCHAR* Field, int32 Index)
	{
		return Object.GetArrayField(Field)[Index]->AsObject();
	}

	const TSet<FString> KnownWorlds = { TEXT("W06_RELATIVITY") };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaFixtureValidTest, "Physica.Experiments.Validation.FixtureIsValid", PHYSICA_TEST_FLAGS)
bool FPhysicaFixtureValidTest::RunTest(const FString& Parameters)
{
	FPhysicaExperimentDefinition Definition;
	FPhysicaValidationReport Report;
	const bool bOk = Experiments::ParseDefinition(FixtureDefinition, TEXT("fixture"), KnownWorlds, Definition, Report);
	if (!TestTrue(TEXT("fixture parses"), bOk) || !TestEqual(TEXT("no issues"), Report.Issues.Num(), 0))
	{
		AddError(Report.ToString());
		return false;
	}

	TestEqual(TEXT("modes"), Definition.Modes.Num(), 2);
	TestTrue(TEXT("reaction unit is grams"), Definition.Modes[1].Inputs[0].Unit == EPhysicaUnit::Gram);
	TestEqual(TEXT("model option kept"), Definition.Modes[1].ModelOptions.FindRef(TEXT("sign_convention")), FString(TEXT("allow_energy_input")));

	for (const Experiments::FDataTestResult& Result : Experiments::RunDataTests(Definition))
	{
		TestTrue(FString::Printf(TEXT("fixture test %s: %s"), *Result.TestName, *Result.Detail), Result.bPassed);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaInvalidDefinitionsTest, "Physica.Experiments.Validation.InvalidDataIsReported", PHYSICA_TEST_FLAGS)
bool FPhysicaInvalidDefinitionsTest::RunTest(const FString& Parameters)
{
	struct FCase
	{
		const TCHAR* Name;
		TFunction<void(FJsonObject&)> Mutate;
		const TCHAR* Path;
		const TCHAR* Fragment;
	};

	const TArray<FCase> Cases =
	{
		{ TEXT("missing schema"), [](FJsonObject& R) { R.RemoveField(TEXT("schema")); }, TEXT("schema"), TEXT("is required") },
		{ TEXT("old schema version"), [](FJsonObject& R) { R.SetNumberField(TEXT("schema_version"), 1); }, TEXT("schema_version"), TEXT("not supported") },
		{ TEXT("document-style id"), [](FJsonObject& R) { R.SetStringField(TEXT("id"), TEXT("EXP-REL-001")); }, TEXT("id"), TEXT("must look like") },
		{ TEXT("bad version"), [](FJsonObject& R) { R.SetStringField(TEXT("version"), TEXT("1.0")); }, TEXT("version"), TEXT("MAJOR.MINOR.PATCH") },
		{ TEXT("unknown world"), [](FJsonObject& R) { R.SetStringField(TEXT("world_id"), TEXT("W99_UNKNOWN")); }, TEXT("world_id"), TEXT("not in the world registry") },
		{ TEXT("wrong JSON type"), [](FJsonObject& R) { R.SetNumberField(TEXT("title"), 5); }, TEXT("title"), TEXT("must be a string") },
		{ TEXT("bad review status"), [](FJsonObject& R) { R.SetStringField(TEXT("review_status"), TEXT("done")); }, TEXT("review_status"), TEXT("must be one of") },
		{ TEXT("combined fidelity label"), [](FJsonObject& R) { ArrayItem(R, TEXT("modes"), 0)->SetStringField(TEXT("fidelity"), TEXT("Scientifically Accurate Model (rest); Simplified Educational Model (reaction)")); }, TEXT("modes[0].fidelity"), TEXT("exactly one of") },
		{ TEXT("unknown model"), [](FJsonObject& R) { ArrayItem(R, TEXT("modes"), 0)->SetStringField(TEXT("model_id"), TEXT("relativity.nope")); }, TEXT("modes[0].model_id"), TEXT("unknown model") },
		{ TEXT("unit typo"), [](FJsonObject& R) { ArrayItem(*ArrayItem(R, TEXT("modes"), 0), TEXT("inputs"), 0)->SetStringField(TEXT("unit"), TEXT("KG")); }, TEXT("modes[0].inputs[0].unit"), TEXT("unknown unit") },
		{ TEXT("wrong quantity"), [](FJsonObject& R) { ArrayItem(*ArrayItem(R, TEXT("modes"), 0), TEXT("inputs"), 0)->SetStringField(TEXT("unit"), TEXT("J")); }, TEXT("modes[0].inputs[0].unit"), TEXT("must measure mass") },
		{ TEXT("default below min"), [](FJsonObject& R) { ArrayItem(*ArrayItem(R, TEXT("modes"), 0), TEXT("inputs"), 0)->SetNumberField(TEXT("min"), 0.01); }, TEXT("modes[0].inputs[0].default"), TEXT("below min") },
		{ TEXT("enum input"), [](FJsonObject& R) { ArrayItem(*ArrayItem(R, TEXT("modes"), 0), TEXT("inputs"), 0)->SetStringField(TEXT("type"), TEXT("enum")); }, TEXT("modes[0].inputs[0].type"), TEXT("not supported") },
		{ TEXT("input not in model"), [](FJsonObject& R) { ArrayItem(*ArrayItem(R, TEXT("modes"), 0), TEXT("inputs"), 0)->SetStringField(TEXT("id"), TEXT("mass")); }, TEXT("modes[0].inputs"), TEXT("requires an input \"m_kg\"") },
		{ TEXT("bad model option"), [](FJsonObject& R) { ArrayItem(R, TEXT("modes"), 1)->GetObjectField(TEXT("model_options"))->SetStringField(TEXT("sign_convention"), TEXT("sometimes")); }, TEXT("modes[1].model_options.sign_convention"), TEXT("must be one of") },
		{ TEXT("duplicate mode id"), [](FJsonObject& R) { ArrayItem(R, TEXT("modes"), 1)->SetStringField(TEXT("id"), TEXT("rest_energy")); }, TEXT("modes[1].id"), TEXT("duplicate mode id") },
		{ TEXT("missing limitations"), [](FJsonObject& R) { R.RemoveField(TEXT("limitations")); }, TEXT("limitations"), TEXT("is required") },
		{ TEXT("empty assumptions"), [](FJsonObject& R) { R.SetArrayField(TEXT("assumptions"), {}); }, TEXT("assumptions"), TEXT("at least 1") },
		{ TEXT("unknown constant"), [](FJsonObject& R) { R.SetArrayField(TEXT("constants"), { MakeShared<FJsonValueString>(TEXT("planck")) }); }, TEXT("constants[0]"), TEXT("unknown constant") },
		{ TEXT("expected unknown output"), [](FJsonObject& R)
			{
				TSharedRef<FJsonObject> Expected = MakeShared<FJsonObject>();
				Expected->SetNumberField(TEXT("E_J"), 1.0);
				ArrayItem(R, TEXT("tests"), 0)->SetObjectField(TEXT("expected"), Expected);
			}, TEXT("tests[0].expected.E_J"), TEXT("no output") },
		{ TEXT("no tolerance"), [](FJsonObject& R) { ArrayItem(R, TEXT("tests"), 0)->RemoveField(TEXT("relative_tolerance")); }, TEXT("tests[0]"), TEXT("relative_tolerance or absolute_tolerance") },
		{ TEXT("ambiguous tolerance"), [](FJsonObject& R) { ArrayItem(R, TEXT("tests"), 0)->SetNumberField(TEXT("tolerance"), 1e-12); }, TEXT("tests[0].tolerance"), TEXT("ambiguous") },
		{ TEXT("test names unknown mode"), [](FJsonObject& R) { ArrayItem(R, TEXT("tests"), 0)->SetStringField(TEXT("mode"), TEXT("nope")); }, TEXT("tests[0].mode"), TEXT("no mode") },
		{ TEXT("test missing input"), [](FJsonObject& R) { ArrayItem(R, TEXT("tests"), 0)->SetObjectField(TEXT("input"), MakeShared<FJsonObject>()); }, TEXT("tests[0].input"), TEXT("is missing \"m_kg\"") },
		{ TEXT("template names unknown value"), [](FJsonObject& R) { ArrayItem(R, TEXT("modes"), 0)->SetStringField(TEXT("equation_template"), TEXT("E0 = {mass} c^2")); }, TEXT("modes[0].equation_template"), TEXT("placeholder {mass}") },
		{ TEXT("template unbalanced braces"), [](FJsonObject& R) { ArrayItem(R, TEXT("modes"), 0)->SetStringField(TEXT("equation_template"), TEXT("E0 = {m_kg c^2")); }, TEXT("modes[0].equation_template"), TEXT("unmatched") },
		{ TEXT("default display unit not offered"), [](FJsonObject& R) { ArrayItem(*ArrayItem(R, TEXT("modes"), 0), TEXT("inputs"), 0)->SetStringField(TEXT("default_display_unit"), TEXT("g")); }, TEXT("modes[0].inputs[0].default_display_unit"), TEXT("must be one of display_units") },
		{ TEXT("non-http reference"), [](FJsonObject& R) { R.SetArrayField(TEXT("references"), { MakeShared<FJsonValueString>(TEXT("ftp://example.org/c")) }); }, TEXT("references[0]"), TEXT("http(s)") },
	};

	for (const FCase& Case : Cases)
	{
		const TSharedRef<FJsonObject> Root = ParseFixture();
		Case.Mutate(*Root);

		FPhysicaExperimentDefinition Definition;
		FPhysicaValidationReport Report;
		const bool bOk = Experiments::ParseDefinition(ToJson(Root), TEXT("fixture"), KnownWorlds, Definition, Report);
		TestFalse(FString::Printf(TEXT("%s: rejected"), Case.Name), bOk);
		if (!TestTrue(FString::Printf(TEXT("%s: error at %s containing '%s'"), Case.Name, Case.Path, Case.Fragment), Report.HasErrorAt(Case.Path, Case.Fragment)))
		{
			AddInfo(FString::Printf(TEXT("%s report:\n%s"), Case.Name, *Report.ToString()));
		}
	}

	// Not JSON at all.
	{
		FPhysicaExperimentDefinition Definition;
		FPhysicaValidationReport Report;
		TestFalse(TEXT("truncated JSON rejected"), Experiments::ParseDefinition(TEXT("{ \"schema\": "), TEXT("fixture"), KnownWorlds, Definition, Report));
		TestTrue(TEXT("truncated JSON reported at $"), Report.HasErrorAt(TEXT("$"), TEXT("not valid JSON")));
	}

	// The handoff's original example format gets a pointer to the conversion decision.
	{
		FPhysicaExperimentDefinition Definition;
		FPhysicaValidationReport Report;
		const TCHAR* HandoffStyle = TEXT(R"({"id": "REL-001", "fidelity": "x", "caveats": [], "reference_test": {"m_kg": 0.001}})");
		TestFalse(TEXT("handoff example format rejected"), Experiments::ParseDefinition(HandoffStyle, TEXT("fixture"), KnownWorlds, Definition, Report));
		TestTrue(TEXT("handoff example format explained"), Report.HasErrorAt(TEXT("$"), TEXT("D-013")));
	}

	// Unknown fields are warnings, not errors.
	{
		const TSharedRef<FJsonObject> Root = ParseFixture();
		Root->SetStringField(TEXT("titel"), TEXT("typo"));
		FPhysicaExperimentDefinition Definition;
		FPhysicaValidationReport Report;
		TestTrue(TEXT("unknown field still loads"), Experiments::ParseDefinition(ToJson(Root), TEXT("fixture"), KnownWorlds, Definition, Report));
		TestEqual(TEXT("unknown field warns"), Report.NumWarnings(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDuplicateExperimentTest, "Physica.Experiments.Validation.DuplicateIdsAcrossFiles", PHYSICA_TEST_FLAGS)
bool FPhysicaDuplicateExperimentTest::RunTest(const FString& Parameters)
{
	const FString Directory = FPaths::Combine(FPaths::AutomationTransientDir(), TEXT("PhysicaExperimentTests"), FGuid::NewGuid().ToString());
	FFileHelper::SaveStringToFile(FixtureDefinition, *FPaths::Combine(Directory, TEXT("A.json")));
	FFileHelper::SaveStringToFile(FixtureDefinition, *FPaths::Combine(Directory, TEXT("B.json")));

	TArray<FPhysicaExperimentDefinition> Definitions;
	FPhysicaValidationReport Report;
	TestFalse(TEXT("duplicate IDs fail the load"), Experiments::LoadDirectory(Directory, KnownWorlds, Definitions, Report));
	TestEqual(TEXT("first definition kept"), Definitions.Num(), 1);
	TestTrue(TEXT("duplicate reported"), Report.HasErrorAt(TEXT("id"), TEXT("already defined in A.json")));

	IFileManager::Get().DeleteDirectory(*Directory, false, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaProjectDataTest, "Physica.Experiments.ProjectData.LoadsCleanly", PHYSICA_TEST_FLAGS)
bool FPhysicaProjectDataTest::RunTest(const FString& Parameters)
{
	TArray<FPhysicaWorldInfo> Worlds;
	TArray<FPhysicaExperimentDefinition> Definitions;
	FPhysicaValidationReport Report;
	const bool bOk = Experiments::LoadProjectData(Worlds, Definitions, Report);
	if (!TestTrue(TEXT("project data loads"), bOk) || !TestEqual(TEXT("no warnings either"), Report.Issues.Num(), 0))
	{
		AddError(Report.ToString());
	}

	TestEqual(TEXT("eight worlds"), Worlds.Num(), 8);

	const FPhysicaExperimentDefinition* Rel001 = Definitions.FindByPredicate([](const FPhysicaExperimentDefinition& D) { return D.Id == TEXT("REL-001"); });
	if (!TestNotNull(TEXT("REL-001 present"), Rel001))
	{
		return false;
	}
	TestEqual(TEXT("REL-001 world"), Rel001->WorldId, FString(TEXT("W06_RELATIVITY")));
	TestTrue(TEXT("REL-001 is pending review (not approved)"), Rel001->ReviewStatus == EPhysicaReviewStatus::PendingReview);

	const FPhysicaExperimentMode* Rest = Rel001->FindMode(TEXT("rest_energy"));
	const FPhysicaExperimentMode* Reaction = Rel001->FindMode(TEXT("reaction_mass_defect"));
	if (TestNotNull(TEXT("rest mode"), Rest) && TestNotNull(TEXT("reaction mode"), Reaction))
	{
		// A-008: rest energy and reaction energy are separate modes with their own labels.
		TestTrue(TEXT("rest energy is an accurate model"), Rest->Fidelity == EPhysicaFidelity::ScientificallyAccurateModel);
		TestTrue(TEXT("reaction is a simplified model"), Reaction->Fidelity == EPhysicaFidelity::SimplifiedEducationalModel);
		TestTrue(TEXT("mass offered in mg, g, kg, t"), Rest->Inputs[0].DisplayUnits == TArray<EPhysicaUnit>{ EPhysicaUnit::Milligram, EPhysicaUnit::Gram, EPhysicaUnit::Kilogram, EPhysicaUnit::Tonne });
	}
	TestEqual(TEXT("display precision default"), Rel001->DisplaySignificantFigures.Default, 4);
	TestTrue(TEXT("has assumptions, limitations and tests"), Rel001->Assumptions.Num() > 0 && Rel001->Limitations.Num() > 0 && Rel001->Tests.Num() > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaDataDrivenTest, "Physica.Experiments.ProjectData.DataDrivenTestsPass", PHYSICA_TEST_FLAGS)
bool FPhysicaDataDrivenTest::RunTest(const FString& Parameters)
{
	TArray<FPhysicaWorldInfo> Worlds;
	TArray<FPhysicaExperimentDefinition> Definitions;
	FPhysicaValidationReport Report;
	Experiments::LoadProjectData(Worlds, Definitions, Report);
	TestTrue(TEXT("at least one experiment"), Definitions.Num() > 0);

	for (const FPhysicaExperimentDefinition& Definition : Definitions)
	{
		const TArray<Experiments::FDataTestResult> Results = Experiments::RunDataTests(Definition);
		TestTrue(FString::Printf(TEXT("%s has tests"), *Definition.Id), Results.Num() > 0);
		for (const Experiments::FDataTestResult& Result : Results)
		{
			const FString What = FString::Printf(TEXT("%s/%s"), *Definition.Id, *Result.TestName);
			TestTrue(FString::Printf(TEXT("%s: %s"), *What, *Result.Detail), Result.bPassed);
			if (Result.bPassed)
			{
				AddInfo(FString::Printf(TEXT("%s passed: %s"), *What, *Result.Detail));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaEvaluationTest, "Physica.Experiments.Evaluation.InputsAndModels", PHYSICA_TEST_FLAGS)
bool FPhysicaEvaluationTest::RunTest(const FString& Parameters)
{
	FPhysicaExperimentDefinition Definition;
	FPhysicaValidationReport Report;
	if (!TestTrue(TEXT("fixture parses"), Experiments::ParseDefinition(FixtureDefinition, TEXT("fixture"), KnownWorlds, Definition, Report)))
	{
		return false;
	}
	const FPhysicaExperimentMode& Rest = Definition.Modes[0];

	// EXP-REL-001 acceptance 12: the calculation is independent of presentation. The data path
	// must return exactly what the physics service returns.
	const Experiments::FModeEvaluation OneGram = Experiments::EvaluateMode(Rest, { { TEXT("m_kg"), 0.001 } });
	TestTrue(TEXT("valid"), OneGram.IsValid());
	PhysicaTest::TestExact(*this, TEXT("data path == physics service"), OneGram.Outputs.FindRef(TEXT("E0_J")), Relativity::ComputeRestEnergy(0.001).RestEnergyJ);

	struct FCase { TMap<FName, double> Inputs; const TCHAR* Error; };
	const FCase Cases[] =
	{
		{ {}, Experiments::EvalErrors::MissingInput },
		{ { { TEXT("m_kg"), 1.0 }, { TEXT("mass"), 1.0 } }, Experiments::EvalErrors::UnknownInput },
		{ { { TEXT("m_kg"), PhysicaTest::NaN } }, Experiments::EvalErrors::NonFiniteInput },
		{ { { TEXT("m_kg"), PhysicaTest::Infinity } }, Experiments::EvalErrors::NonFiniteInput },
		{ { { TEXT("m_kg"), -1.0 } }, Experiments::EvalErrors::BelowMinimum },
		{ { { TEXT("m_kg"), 2000.0 } }, Experiments::EvalErrors::AboveMaximum },
	};
	for (const FCase& Case : Cases)
	{
		const Experiments::FModeEvaluation Result = Experiments::EvaluateMode(Rest, Case.Inputs);
		TestEqual(FString::Printf(TEXT("expected %s"), Case.Error), Result.Error.ToString(), FString(Case.Error));
	}

	TestNotNull(TEXT("rest energy model registered"), Models::Find(TEXT("relativity.rest_energy")));
	TestNotNull(TEXT("reaction model registered"), Models::Find(TEXT("relativity.reaction_mass_defect")));
	TestNull(TEXT("unknown model"), Models::Find(TEXT("relativity.nope")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
