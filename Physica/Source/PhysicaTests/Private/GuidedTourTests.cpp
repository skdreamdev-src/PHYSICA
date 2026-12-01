#include "PhysicaTestUtils.h"
#include "PhysicaConsoleControl.h"
#include "PhysicaContentCatalog.h"
#include "PhysicaGuidedTour.h"
#include "PhysicaLessonRunner.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaPlainLanguage.h"
#include "SPhysicaTourPanel.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/ScopeExit.h"

// Plain-language results and the guided tour (owner request 2026-12-01: "everybody can
// understand"). The wording's science is the lesson's and is logged for review; these tests
// check the arithmetic, the tour's flow and that every way of doing a step counts.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaPlainNumbersTest, "Physica.Presentation.Plain.Numbers", PHYSICA_TEST_FLAGS)
bool FPhysicaPlainNumbersTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Plain;
	TestEqual(TEXT("1 g of rest energy in words"), NumberInWords(8.9875517873681764e13).ToString(), FString(TEXT("90 trillion")));
	TestEqual(TEXT("kWh in words"), NumberInWords(24965421.6).ToString(), FString(TEXT("25 million")));
	TestEqual(TEXT("below a million: digits"), NumberInWords(284800.0).ToString(), FString(TEXT("280,000")));
	TestEqual(TEXT("small numbers keep two figures"), NumberInWords(4.49).ToString(), FString(TEXT("4.5")));
	TestEqual(TEXT("rounding up moves to the next word"), NumberInWords(999999.0).ToString(), FString(TEXT("1 million")));
	TestEqual(TEXT("billion"), NumberInWords(3.2e9).ToString(), FString(TEXT("3.2 billion")));
	TestTrue(TEXT("beyond quintillions: a power of ten"), NumberInWords(1e22).ToString().Contains(TEXT("10^22")));
	TestTrue(TEXT("NaN gives nothing"), NumberInWords(PhysicaTest::NaN).IsEmpty());

	TestEqual(TEXT("hours"), DescribeDuration(3.0 * 3600.0).ToString(), FString(TEXT("about 3 hours")));
	TestEqual(TEXT("one year, singular"), DescribeDuration(SecondsPerYear).ToString(), FString(TEXT("about 1 year")));
	TestEqual(TEXT("seconds"), DescribeDuration(45.0).ToString(), FString(TEXT("about 45 seconds")));

	// 1 g: 8.988e13 J = 2.497e7 kWh, and 8.988e12 s of a 10 W bulb = 284,800 years.
	const TArray<FText> Lines = DescribeEnergy(8.9875517873681764e13);
	if (TestEqual(TEXT("three everyday lines"), Lines.Num(), 3))
	{
		TestEqual(TEXT("joules"), Lines[0].ToString(), FString(TEXT("That is about 90 trillion joules of energy.")));
		TestEqual(TEXT("electricity"), Lines[1].ToString(), FString(TEXT("As electricity, it would be about 25 million kilowatt-hours.")));
		TestEqual(TEXT("bulb"), Lines[2].ToString(), FString(TEXT("It could keep a 10-watt LED bulb lit for about 280,000 years.")));
	}
	TestEqual(TEXT("no energy, no lines"), DescribeEnergy(0.0).Num(), 0);
	TestEqual(TEXT("negative energy, no lines"), DescribeEnergy(-5.0).Num(), 0);
	return true;
}

namespace
{
	struct FTourFixture
	{
		FPhysicaContentCatalog Catalog;
		const FPhysicaLessonDefinition* Lesson = nullptr;
		const FPhysicaExperimentDefinition* Experiment = nullptr;

		bool Init(FAutomationTestBase& Test)
		{
			FPhysicaContentCatalog::FLoadOptions Options;
			Options.bApplyReleaseGate = false;
			Catalog.Load(Options);
			Lesson = Catalog.FindLesson(TEXT("LES-REL-001"));
			Experiment = Catalog.FindExperiment(TEXT("REL-001"));
			return Test.TestNotNull(TEXT("lesson"), Lesson) && Test.TestNotNull(TEXT("experiment"), Experiment);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaTourViewTest, "Physica.Presentation.Tour.View", PHYSICA_TEST_FLAGS)
bool FPhysicaTourViewTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Presentation;
	FTourFixture F;
	if (!F.Init(*this))
	{
		return false;
	}
	FPhysicaLessonRunner Runner(*F.Lesson);
	FTourContext Context;
	Context.Runner = &Runner;
	Context.Glossary = &F.Catalog.GetGlossary();
	Context.Experiment = F.Experiment;
	Context.CurrentModeId = TEXT("rest_energy");

	// Welcome: the lesson's question and the choice.
	FTourView View = MakeTourView(Context);
	TestTrue(TEXT("welcome"), View.Stage == ETourStage::Welcome);
	TestEqual(TEXT("welcome asks the lesson's question"), View.Body.ToString(), F.Lesson->Hook);
	TestTrue(TEXT("welcome can start"), View.bCanNext);

	// Step 1: the welcome narration.
	Context.bStarted = true;
	View = MakeTourView(Context);
	TestTrue(TEXT("first step"), View.Stage == ETourStage::Step);
	TestEqual(TEXT("step label"), View.StepLabel.ToString(), FString::Printf(TEXT("Step 1 of %d"), F.Lesson->Steps.Num()));
	TestEqual(TEXT("narration shown"), View.Body.ToString(), F.Lesson->FindNarration(F.Lesson->Steps[0].NarrationId)->Text);
	TestFalse(TEXT("no back on the first step"), View.bCanBack);

	// Step 2: the three letters as words to know.
	Runner.Advance();
	View = MakeTourView(Context);
	if (TestEqual(TEXT("three words to know"), View.Terms.Num(), 3))
	{
		TestEqual(TEXT("E"), View.Terms[0].Symbol.ToString(), FString(TEXT("E0")));
		TestEqual(TEXT("m"), View.Terms[1].Symbol.ToString(), FString(TEXT("m")));
		TestEqual(TEXT("c"), View.Terms[2].Symbol.ToString(), FString(TEXT("c")));
		TestEqual(TEXT("c's unit"), View.Terms[2].Unit.ToString(), FString(TEXT("in m/s")));
	}

	// Step 3: an action, waiting for a run; it names the value and can be done for the visitor.
	Runner.Advance();
	View = MakeTourView(Context);
	TestEqual(TEXT("what to do"), View.ToDo.ToString(), FString(TEXT("Set Rest mass to 1 g (Mass dial or the panel), then press Run.")));
	TestTrue(TEXT("can do it for me"), View.bCanDoForMe);
	TestFalse(TEXT("cannot go on before running"), View.bCanNext);
	Runner.NotifyModeRun(TEXT("rest_energy"), true);
	View = MakeTourView(Context);
	TestTrue(TEXT("done after the run"), View.bActionDone && View.bCanNext);

	// Step 5: a prediction with friendly feedback.
	Runner.Advance();
	Runner.Advance();
	View = MakeTourView(Context);
	TestEqual(TEXT("four answers"), View.Options.Num(), 4);
	FPhysicaAnswerResult Answer = Runner.SubmitAnswer(TEXT("quadruples"));
	Context.LastAnswer = &Answer;
	Context.LastAnswerOption = TEXT("quadruples");
	View = MakeTourView(Context);
	TestTrue(TEXT("a wrong answer gets feedback and may continue"), !View.Feedback.IsEmpty() && !View.bAnsweredCorrectly && View.bCanNext);
	TestTrue(TEXT("the chosen answer is marked"), View.Options.ContainsByPredicate([](const FTourOption& O) { return O.bChosen && O.Id == TEXT("quadruples"); }));
	Answer = Runner.SubmitAnswer(TEXT("doubles"));
	Context.LastAnswerOption = TEXT("doubles");
	View = MakeTourView(Context);
	TestTrue(TEXT("the right answer is confirmed with the explanation"), View.bAnsweredCorrectly && View.Feedback.ToString().StartsWith(TEXT("Yes, it doubles.")) && View.Feedback.ToString().Contains(TEXT("twice the mass, twice the rest energy")));
	Context.LastAnswer = nullptr;
	Context.LastAnswerOption = NAME_None;

	// The reaction step, seen from rest-energy mode: it says to switch mode first.
	Runner.Advance();
	Runner.NotifyModeRun(TEXT("rest_energy"), true);
	Runner.Advance();
	View = MakeTourView(Context);
	TestTrue(TEXT("switch mode first"), View.ToDo.ToString().StartsWith(TEXT("Switch to Reaction mass difference")));
	TestTrue(TEXT("names both masses"), View.ToDo.ToString().Contains(TEXT("Total initial mass to 1 g and Total final mass to 0.9 g")));

	// To the end: the recap and the limitation note.
	while (!Runner.IsComplete())
	{
		if (Runner.GetCurrentStep().Kind == EPhysicaLessonStepKind::Action)
		{
			Runner.NotifyModeRun(Runner.GetCurrentStep().ActionModeId, true);
		}
		if (const FPhysicaQuestion* Question = Runner.GetCurrentQuestion())
		{
			Runner.SubmitAnswer(Question->CorrectOptionId);
		}
		if (!Runner.Advance())
		{
			AddError(TEXT("the tour got stuck"));
			return false;
		}
	}
	View = MakeTourView(Context);
	TestTrue(TEXT("finished"), View.Stage == ETourStage::Finished);
	TestEqual(TEXT("limitation note shown"), View.Note.ToString(), F.Lesson->LimitationNote);
	return true;
}

// Editor-only: the exhibit needs its imported meshes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaTourPanelTest, "Physica.Presentation.Tour.PanelDrivesExhibit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPhysicaTourPanelTest::RunTest(const FString& Parameters)
{
	if (!FSlateApplication::IsInitialized())
	{
		AddInfo(TEXT("Slate is not running; skipped."));
		return true;
	}
	FTourFixture F;
	if (!F.Init(*this))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("world"), World))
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
	APhysicaMassEnergyExhibit* Exhibit = World->SpawnActor<APhysicaMassEnergyExhibit>();
	if (!TestNotNull(TEXT("exhibit"), Exhibit) || !TestTrue(TEXT("REL-001"), Exhibit->StartExperiment(*F.Experiment)))
	{
		return false;
	}
	using namespace Physica::Presentation;
	const TSharedRef<SPhysicaTourPanel> Tour = SNew(SPhysicaTourPanel).Exhibit(Exhibit).Lesson(F.Lesson).Glossary(&F.Catalog.GetGlossary());
	TestTrue(TEXT("opens on the welcome"), Tour->GetView().Stage == ETourStage::Welcome);
	Tour->ExploreAlone();
	TestTrue(TEXT("explore alone folds it away"), Tour->IsCollapsed());
	Tour->StartTour();
	TestTrue(TEXT("started"), !Tour->IsCollapsed() && Tour->GetView().Stage == ETourStage::Step);

	// Step 3 done for the visitor: 1 g, run, result on the panel in everyday words.
	Tour->Next();
	Tour->Next();
	TestTrue(TEXT("do it for me"), Tour->DoForMe());
	TestTrue(TEXT("the step is done"), Tour->GetView().bActionDone);
	const Physica::Presentation::FExhibitPanelModel Model = Exhibit->GetPanelModel();
	TestTrue(TEXT("what this means: four lines"), Model.Meaning.Num() == 4 && Model.Meaning[0].ToString().Contains(TEXT("90 trillion joules")));
	TestTrue(TEXT("and what it is not"), Model.Meaning.Num() == 4 && Model.Meaning[3].ToString().Contains(TEXT("release only a tiny part")));

	// Step 6: done with the console instead, as a visitor would: Mass dial to 2 g, then the Run button.
	Tour->Next();
	Tour->Next();
	TestEqual(TEXT("the prediction"), Tour->GetView().Options.Num(), 4);
	Tour->Answer(TEXT("doubles"));
	Tour->Next();
	TestFalse(TEXT("waiting for the double run"), Tour->GetView().bActionDone);
	TestTrue(TEXT("2 g in SI"), Exhibit->SetInputSI(APhysicaMassEnergyExhibit::RestMassInputId, 0.002));
	PhysicaTest::TestRelative(*this, TEXT("shown as 2 g"), Exhibit->GetPanelModel().Inputs[0].DisplayValue, 2.0, 1e-12);
	FPhysicaInteractionContext Press;
	UPhysicaConsoleControlComponent* RunButton = Exhibit->GetConsoleControl(EPhysicaConsoleControl::RunButton);
	IPhysicaInteractable::Execute_BeginInteraction(RunButton, Press);
	IPhysicaInteractable::Execute_EndInteraction(RunButton, Press, false);
	TestTrue(TEXT("a run on the console counts for the tour"), Tour->GetView().bActionDone);

	// Step 7: reaction mode done for the visitor; the panel says where the energy comes from.
	Tour->Next();
	TestTrue(TEXT("reaction done for me"), Tour->DoForMe());
	TestEqual(TEXT("in reaction mode"), Exhibit->GetSession()->GetMode().Id, APhysicaMassEnergyExhibit::ReactionModeId);
	const TArray<FText> Meaning = Exhibit->DescribeResultPlainly();
	TestTrue(TEXT("names the lost and the remaining mass"), Meaning.Num() == 4
		&& Meaning[3].ToString().Contains(TEXT("0.1000 g")) && Meaning[3].ToString().Contains(TEXT("0.9000 g")));

	// Back and forward keep the work done.
	Tour->Back();
	TestTrue(TEXT("back to the double step, still done"), Tour->GetView().bActionDone);
	Tour->Next();
	TestTrue(TEXT("forward again, still done"), Tour->GetView().bActionDone);
	return true;
}
