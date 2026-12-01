#include "PhysicaTestUtils.h"
#include "PhysicaCaptions.h"
#include "PhysicaExperimentData.h"
#include "PhysicaLessonData.h"
#include "PhysicaLessonRunner.h"
#include "PhysicaReleaseGate.h"
#include "PhysicaProjectSettings.h"
#include "Save/PhysicaSaveTypes.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	const TCHAR* const SampleVtt = TEXT(
		"WEBVTT - REL-001 narration sample\n"
		"\n"
		"NOTE This block is a comment and is skipped.\n"
		"\n"
		"n01\n"
		"00:00:00.500 --> 00:00:03.000 align:center\n"
		"<v Narrator>Welcome to the Mass-Energy Observatory.\n"
		"\n"
		"00:03.200 --> 00:06.000\n"
		"Mass &amp; energy are <i>connected</i>.\n"
		"\n");

	struct FLessonFixture
	{
		TArray<FPhysicaExperimentDefinition> Experiments;
		TMap<FString, const FPhysicaExperimentDefinition*> ById;
		FPhysicaGlossary Glossary;
		TArray<FPhysicaLessonDefinition> Lessons;
		FPhysicaValidationReport Report;

		FLessonFixture()
		{
			TArray<FPhysicaWorldInfo> Worlds;
			Physica::Experiments::LoadProjectData(Worlds, Experiments, Report);
			for (const FPhysicaExperimentDefinition& Experiment : Experiments)
			{
				ById.Add(Experiment.Id, &Experiment);
			}
			Physica::Lessons::LoadProjectLessons(Experiments, Glossary, Lessons, Report);
		}

		const FPhysicaLessonDefinition* Find(const TCHAR* Id) const
		{
			return Lessons.FindByPredicate([Id](const FPhysicaLessonDefinition& Lesson) { return Lesson.Id == Id; });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCaptionParseTest, "Physica.Education.Captions.WebVTT", PHYSICA_TEST_FLAGS)
bool FPhysicaCaptionParseTest::RunTest(const FString& Parameters)
{
	double Seconds = 0.0;
	TestTrue(TEXT("hh:mm:ss.ttt"), Physica::Captions::ParseTimestamp(TEXT("01:02:03.456"), Seconds));
	PhysicaTest::TestRelative(*this, TEXT("hh:mm:ss.ttt value"), Seconds, 3723.456, 1e-12);
	TestTrue(TEXT("mm:ss.ttt"), Physica::Captions::ParseTimestamp(TEXT("02:03.400"), Seconds));
	PhysicaTest::TestRelative(*this, TEXT("mm:ss.ttt value"), Seconds, 123.4, 1e-12);
	for (const TCHAR* Bad : { TEXT("1:02.000"), TEXT("00:60.000"), TEXT("00:00:01,000"), TEXT("00:01.5"), TEXT("abc") })
	{
		TestFalse(FString::Printf(TEXT("rejects '%s'"), Bad), Physica::Captions::ParseTimestamp(Bad, Seconds));
	}

	FPhysicaCaptionTrack Track;
	FPhysicaValidationReport Report;
	if (!TestTrue(TEXT("sample parses"), Physica::Captions::ParseWebVTT(SampleVtt, TEXT("sample.vtt"), Track, Report)))
	{
		AddError(Report.ToString());
		return false;
	}
	if (TestEqual(TEXT("two cues"), Track.Cues.Num(), 2))
	{
		TestEqual(TEXT("cue id"), Track.Cues[0].Id, FString(TEXT("n01")));
		TestEqual(TEXT("speaker from voice tag"), Track.Cues[0].Speaker, FString(TEXT("Narrator")));
		TestEqual(TEXT("tags and entities removed"), Track.Cues[1].Text, FString(TEXT("Mass & energy are connected.")));
	}
	TestEqual(TEXT("nothing before the first cue"), Track.GetActiveCues(0.2).Num(), 0);
	TestEqual(TEXT("first cue at 1 s"), Track.GetActiveCues(1.0).Num(), 1);
	TestEqual(TEXT("gap between cues"), Track.GetActiveCues(3.1).Num(), 0);
	TestEqual(TEXT("end is exclusive"), Track.GetActiveCues(6.0).Num(), 0);
	PhysicaTest::TestExact(*this, TEXT("duration"), Track.GetDurationSeconds(), 6.0);
	TestEqual(TEXT("transcript"), Track.GetTranscript(), FString(TEXT("Narrator: Welcome to the Mass-Energy Observatory.\nMass & energy are connected.")));

	struct FCase { const TCHAR* Text; const TCHAR* Fragment; };
	const FCase Bad[] =
	{
		{ TEXT("00:00.000 --> 00:01.000\nNo header\n"), TEXT("must start with") },
		{ TEXT("WEBVTT\n\n00:00.000 -> 00:01.000\nArrow typo\n"), TEXT("no timing line") },
		{ TEXT("WEBVTT\n\n00:02.000 --> 00:01.000\nBackwards\n"), TEXT("ends before it starts") },
		{ TEXT("WEBVTT\n\n00:05.000 --> 00:06.000\nB\n\n00:01.000 --> 00:02.000\nA\n"), TEXT("start-time order") },
		{ TEXT("WEBVTT\n\n00:00.000 --> 00:01.000\n"), TEXT("no cues") },
	};
	for (const FCase& Case : Bad)
	{
		FPhysicaCaptionTrack Broken;
		FPhysicaValidationReport BrokenReport;
		TestFalse(FString::Printf(TEXT("rejects: %s"), Case.Fragment), Physica::Captions::ParseWebVTT(Case.Text, TEXT("bad.vtt"), Broken, BrokenReport));
		TestTrue(FString::Printf(TEXT("reports: %s"), Case.Fragment), BrokenReport.ToString().Contains(Case.Fragment));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaCaptionReadabilityTest, "Physica.Education.Captions.Readability", PHYSICA_TEST_FLAGS)
bool FPhysicaCaptionReadabilityTest::RunTest(const FString& Parameters)
{
	FPhysicaCaptionTrack Track;
	FPhysicaValidationReport Report;
	Physica::Captions::ParseWebVTT(TEXT(
		"WEBVTT\n\n"
		"ok\n00:00.000 --> 00:03.000\nA comfortable caption.\n\n"
		"long\n00:03.000 --> 00:09.000\nThis single caption line is far longer than forty-two characters.\n\n"
		"fast\n00:09.000 --> 00:09.500\nToo much text for half a second.\n"), TEXT("r.vtt"), Track, Report);
	Physica::Captions::CheckReadability(Track, TEXT("r.vtt"), Report);
	TestEqual(TEXT("no errors"), Report.NumErrors(), 0);
	const FString Text = Report.ToString();
	TestTrue(TEXT("long line warned"), Text.Contains(TEXT("long: line of")));
	TestTrue(TEXT("short cue warned"), Text.Contains(TEXT("fast: shown for 0.50 s")));
	TestTrue(TEXT("reading speed warned"), Text.Contains(TEXT("characters per second")));
	TestFalse(TEXT("comfortable cue not warned"), Text.Contains(TEXT("ok:")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaLessonDataTest, "Physica.Education.Lessons.ProjectDataLoads", PHYSICA_TEST_FLAGS)
bool FPhysicaLessonDataTest::RunTest(const FString& Parameters)
{
	const FLessonFixture Fixture;
	if (!TestEqual(TEXT("no issues in experiment, glossary and lesson data"), Fixture.Report.Issues.Num(), 0))
	{
		AddError(Fixture.Report.ToString());
	}
	TestTrue(TEXT("glossary has terms"), Fixture.Glossary.Terms.Num() >= 7);

	const FPhysicaLessonDefinition* Lesson = Fixture.Find(TEXT("LES-REL-001"));
	if (!TestNotNull(TEXT("LES-REL-001 loads"), Lesson))
	{
		return false;
	}
	TestEqual(TEXT("linked experiment"), Lesson->ExperimentId, FString(TEXT("REL-001")));
	TestTrue(TEXT("pending review, not approved"), Lesson->ReviewStatus == EPhysicaReviewStatus::PendingReview);
	TestTrue(TEXT("1-3 objectives"), Lesson->Objectives.Num() >= 1 && Lesson->Objectives.Num() <= 3);
	TestFalse(TEXT("all three explanation levels"), Lesson->Explanations.Discover.IsEmpty() || Lesson->Explanations.Explore.IsEmpty() || Lesson->Explanations.Investigate.IsEmpty());

	// CLAUDE.md 1.4: no recording exists yet, so nothing may claim to be final narration.
	for (const FPhysicaNarrationLine& Line : Lesson->Narration)
	{
		TestFalse(FString::Printf(TEXT("%s is pending, not final"), *Line.Id.ToString()), Line.IsFinal());
	}
	FPhysicaNarrationLine Placeholder;
	Placeholder.AudioAsset = TEXT("/Game/Audio/VO/Temp.Temp");
	Placeholder.CaptionFile = TEXT("PhysicaData/Captions/temp.vtt");
	Placeholder.bPlaceholderAudio = true;
	TestFalse(TEXT("placeholder audio is never final"), Placeholder.IsFinal());
	Placeholder.bPlaceholderAudio = false;
	TestTrue(TEXT("recorded audio with captions is final"), Placeholder.IsFinal());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaLessonRunnerTest, "Physica.Education.Lessons.GuidedWalkthrough", PHYSICA_TEST_FLAGS)
bool FPhysicaLessonRunnerTest::RunTest(const FString& Parameters)
{
	const FLessonFixture Fixture;
	const FPhysicaLessonDefinition* Lesson = Fixture.Find(TEXT("LES-REL-001"));
	if (!TestNotNull(TEXT("lesson"), Lesson))
	{
		return false;
	}
	FPhysicaLessonRunner Runner(*Lesson);
	auto StepId = [&Runner]() { return Runner.GetCurrentStep().Id.ToString(); };

	TestEqual(TEXT("starts at welcome"), StepId(), FString(TEXT("welcome")));
	TestNotNull(TEXT("welcome has narration"), Runner.GetCurrentNarration());
	TestTrue(TEXT("advance welcome"), Runner.Advance());
	TestTrue(TEXT("advance symbols"), Runner.Advance());

	// Action steps need a real, successful run in the named mode.
	TestEqual(TEXT("first run step"), StepId(), FString(TEXT("first_run")));
	TestFalse(TEXT("cannot skip the experiment"), Runner.Advance());
	Runner.NotifyModeRun(TEXT("reaction_mass_defect"), true);
	TestFalse(TEXT("wrong mode does not count"), Runner.CanAdvance());
	Runner.NotifyModeRun(TEXT("rest_energy"), false);
	TestFalse(TEXT("failed run does not count"), Runner.CanAdvance());
	TestFalse(TEXT("answers are refused outside questions"), Runner.SubmitAnswer(TEXT("doubles")).bAccepted);
	Runner.NotifyModeRun(TEXT("rest_energy"), true);
	TestTrue(TEXT("successful run counts"), Runner.Advance());
	TestTrue(TEXT("advance why_square"), Runner.Advance());

	// Prediction: any answer continues, with specific feedback.
	TestEqual(TEXT("prediction step"), StepId(), FString(TEXT("predict_double")));
	TestFalse(TEXT("must answer first"), Runner.CanAdvance());
	const FPhysicaAnswerResult Guess = Runner.SubmitAnswer(TEXT("quadruples"));
	TestTrue(TEXT("answer accepted"), Guess.bAccepted);
	TestFalse(TEXT("quadruples is not correct"), Guess.bCorrect);
	TestTrue(TEXT("feedback explains the misconception"), Guess.Feedback.ToString().Contains(TEXT("it is c that is squared")));
	TestFalse(TEXT("explanation shown"), Guess.Explanation.IsEmpty());
	TestFalse(TEXT("unknown option refused"), Runner.SubmitAnswer(TEXT("triples")).bAccepted);
	TestTrue(TEXT("wrong prediction still continues"), Runner.Advance());
	TestEqual(TEXT("prediction remembered"), Runner.GetFirstAnswer(TEXT("double_mass")).ToString(), FString(TEXT("quadruples")));

	Runner.NotifyModeRun(TEXT("rest_energy"), true);
	TestTrue(TEXT("advance test_double"), Runner.Advance());
	TestEqual(TEXT("reaction step"), StepId(), FString(TEXT("reaction_mode")));
	Runner.NotifyModeRun(TEXT("rest_energy"), true);
	TestFalse(TEXT("reaction step needs reaction mode"), Runner.CanAdvance());
	Runner.NotifyModeRun(TEXT("reaction_mass_defect"), true);
	TestTrue(TEXT("advance reaction_mode"), Runner.Advance());
	TestTrue(TEXT("advance mass_difference"), Runner.Advance());

	// Challenge: wrong, then right.
	TestEqual(TEXT("challenge step"), StepId(), FString(TEXT("challenge")));
	TestFalse(TEXT("released is wrong"), Runner.SubmitAnswer(TEXT("released")).bCorrect);
	const FPhysicaAnswerResult Right = Runner.SubmitAnswer(TEXT("rest_energy"));
	TestTrue(TEXT("rest energy is right"), Right.bCorrect);
	TestEqual(TEXT("two attempts"), Right.Attempts, 2);
	TestTrue(TEXT("advance challenge"), Runner.Advance());

	// Replay works without losing progress.
	TestTrue(TEXT("go back"), Runner.GoBack());
	TestTrue(TEXT("answered challenge can continue again"), Runner.Advance());

	TestEqual(TEXT("recap last"), StepId(), FString(TEXT("recap")));
	FPhysicaProgress Progress;
	Runner.ApplyToProgress(Progress);
	TestEqual(TEXT("nothing recorded before completion"), Progress.CompletedLessonIds.Num(), 0);
	TestTrue(TEXT("finish"), Runner.Advance());
	TestTrue(TEXT("complete"), Runner.IsComplete());
	TestFalse(TEXT("cannot advance past the end"), Runner.Advance());

	Runner.ApplyToProgress(Progress);
	TestTrue(TEXT("lesson recorded"), Progress.CompletedLessonIds.Contains(TEXT("LES-REL-001")));
	if (TestEqual(TEXT("one challenge record"), Progress.Challenges.Num(), 1))
	{
		TestEqual(TEXT("challenge id"), Progress.Challenges[0].ChallengeId, FString(TEXT("LES-REL-001:rest_vs_released")));
		TestEqual(TEXT("attempts recorded"), Progress.Challenges[0].Attempts, 2);
		TestTrue(TEXT("completed"), Progress.Challenges[0].bCompleted);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaLessonValidationTest, "Physica.Education.Lessons.InvalidDataIsReported", PHYSICA_TEST_FLAGS)
bool FPhysicaLessonValidationTest::RunTest(const FString& Parameters)
{
	const FLessonFixture Fixture;
	FString Base;
	const FString LessonPath = FPaths::Combine(GetDefault<UPhysicaProjectSettings>()->GetLessonDataDirectoryPath(), TEXT("LES-REL-001.json"));
	if (!TestTrue(TEXT("lesson file readable"), FFileHelper::LoadFileToString(Base, *LessonPath)))
	{
		return false;
	}

	auto Parse = [](const FString& Json) { TSharedPtr<FJsonObject> Root; FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root); return Root; };
	auto Write = [](const TSharedPtr<FJsonObject>& Root) { FString Out; FJsonSerializer::Serialize(Root.ToSharedRef(), TJsonWriterFactory<>::Create(&Out)); return Out; };
	auto Item = [](const FJsonObject& Root, const TCHAR* Field, int32 Index) { return Root.GetArrayField(Field)[Index]->AsObject(); };

	struct FCase { const TCHAR* Name; TFunction<void(FJsonObject&)> Mutate; const TCHAR* Path; const TCHAR* Fragment; };
	const TArray<FCase> Cases =
	{
		{ TEXT("too many objectives"), [](FJsonObject& R)
			{
				TArray<TSharedPtr<FJsonValue>> Objectives = R.GetArrayField(TEXT("objectives"));
				Objectives.Add(MakeShared<FJsonValueString>(TEXT("A fourth objective.")));
				R.SetArrayField(TEXT("objectives"), Objectives);
			}, TEXT("objectives"), TEXT("1 to 3") },
		{ TEXT("option without feedback"), [&Item](FJsonObject& R) { Item(*Item(R, TEXT("questions"), 0), TEXT("options"), 0)->RemoveField(TEXT("feedback")); }, TEXT("questions[0].options[0].feedback"), TEXT("is required") },
		{ TEXT("correct not an option"), [&Item](FJsonObject& R) { Item(R, TEXT("questions"), 0)->SetStringField(TEXT("correct"), TEXT("triples")); }, TEXT("questions[0].correct"), TEXT("not one of the options") },
		{ TEXT("unknown mode in action"), [&Item](FJsonObject& R) { Item(R, TEXT("steps"), 2)->GetObjectField(TEXT("action"))->SetStringField(TEXT("mode"), TEXT("annihilation")); }, TEXT("steps[2].action.mode"), TEXT("has no mode") },
		{ TEXT("unknown narration"), [&Item](FJsonObject& R) { Item(R, TEXT("steps"), 0)->SetStringField(TEXT("narration"), TEXT("n99")); }, TEXT("steps[0].narration"), TEXT("no narration line") },
		{ TEXT("unknown glossary term"), [](FJsonObject& R) { R.SetArrayField(TEXT("glossary_terms"), { MakeShared<FJsonValueString>(TEXT("aether")) }); }, TEXT("glossary_terms[0]"), TEXT("no glossary term") },
		{ TEXT("no recap at end"), [&Item](FJsonObject& R) { Item(R, TEXT("steps"), 9)->SetStringField(TEXT("kind"), TEXT("explain")); }, TEXT("steps"), TEXT("last step must be a recap") },
		{ TEXT("no challenge"), [&Item](FJsonObject& R)
			{
				const TSharedPtr<FJsonObject> Step = Item(R, TEXT("steps"), 8);
				Step->SetStringField(TEXT("kind"), TEXT("prediction"));
			}, TEXT("steps"), TEXT("challenge step") },
		{ TEXT("unknown experiment"), [](FJsonObject& R) { R.SetStringField(TEXT("experiment_id"), TEXT("QM-404")); }, TEXT("experiment_id"), TEXT("no loaded experiment") },
		{ TEXT("action input the mode does not have"), [&Item](FJsonObject& R)
			{
				TSharedPtr<FJsonObject> Inputs = MakeShared<FJsonObject>();
				Inputs->SetNumberField(TEXT("velocity"), 1.0);
				Item(R, TEXT("steps"), 2)->GetObjectField(TEXT("action"))->SetObjectField(TEXT("inputs"), Inputs);
			}, TEXT("steps[2].action.inputs.velocity"), TEXT("has no input") },
		{ TEXT("action input out of range"), [&Item](FJsonObject& R)
			{
				TSharedPtr<FJsonObject> Inputs = MakeShared<FJsonObject>();
				Inputs->SetNumberField(TEXT("m_kg"), -1.0);
				Item(R, TEXT("steps"), 2)->GetObjectField(TEXT("action"))->SetObjectField(TEXT("inputs"), Inputs);
			}, TEXT("steps[2].action.inputs.m_kg"), TEXT("allowed range") },
		{ TEXT("terms not strings"), [&Item](FJsonObject& R) { Item(R, TEXT("steps"), 1)->SetArrayField(TEXT("terms"), { MakeShared<FJsonValueNumber>(3.0) }); },
			TEXT("steps[1].terms"), TEXT("glossary term ids") },
		{ TEXT("term not in the glossary"), [&Item](FJsonObject& R) { Item(R, TEXT("steps"), 1)->SetArrayField(TEXT("terms"), { MakeShared<FJsonValueString>(TEXT("aether")) }); },
			TEXT("steps[1].terms"), TEXT("no glossary term") },
		{ TEXT("missing investigate layer"), [](FJsonObject& R) { R.GetObjectField(TEXT("explanations"))->RemoveField(TEXT("investigate")); }, TEXT("explanations.investigate"), TEXT("is required") },
	};

	for (const FCase& Case : Cases)
	{
		const TSharedPtr<FJsonObject> Root = Parse(Base);
		if (!TestNotNull(TEXT("base parses"), Root.Get()))
		{
			return false;
		}
		Case.Mutate(*Root);
		FPhysicaLessonDefinition Lesson;
		FPhysicaValidationReport Report;
		TestFalse(FString::Printf(TEXT("%s: rejected"), Case.Name), Physica::Lessons::ParseLesson(Write(Root), TEXT("lesson"), Fixture.ById, &Fixture.Glossary, Lesson, Report));
		if (!TestTrue(FString::Printf(TEXT("%s: error at %s containing '%s'"), Case.Name, Case.Path, Case.Fragment), Report.HasErrorAt(Case.Path, Case.Fragment)))
		{
			AddInfo(Report.ToString());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaReleaseGateTest, "Physica.Education.ReleaseGate.OnlyApprovedContentShips", PHYSICA_TEST_FLAGS)
bool FPhysicaReleaseGateTest::RunTest(const FString& Parameters)
{
	using namespace Physica::Lessons;

	// Tests never run in Shipping, so the gate is off here; content stays visible for review.
	TestFalse(TEXT("gate is off outside Shipping"), ShouldEnforceReleaseGate());
	TestTrue(TEXT("approved is releasable"), IsReleasable(EPhysicaReviewStatus::Approved));
	TestFalse(TEXT("pending review is not"), IsReleasable(EPhysicaReviewStatus::PendingReview));
	TestFalse(TEXT("draft is not"), IsReleasable(EPhysicaReviewStatus::Draft));

	auto MakeExperiment = [](const TCHAR* Id, EPhysicaReviewStatus Status)
	{
		FPhysicaExperimentDefinition Experiment;
		Experiment.Id = Id;
		Experiment.ReviewStatus = Status;
		return Experiment;
	};
	auto MakeLesson = [](const TCHAR* Id, const TCHAR* ExperimentId, EPhysicaReviewStatus Status)
	{
		FPhysicaLessonDefinition Lesson;
		Lesson.Id = Id;
		Lesson.ExperimentId = ExperimentId;
		Lesson.ReviewStatus = Status;
		return Lesson;
	};

	TArray<FPhysicaExperimentDefinition> Experiments = {
		MakeExperiment(TEXT("EXP-A"), EPhysicaReviewStatus::Approved),
		MakeExperiment(TEXT("EXP-B"), EPhysicaReviewStatus::PendingReview),
		MakeExperiment(TEXT("EXP-C"), EPhysicaReviewStatus::Draft) };
	TArray<FPhysicaLessonDefinition> Lessons = {
		MakeLesson(TEXT("LES-A"), TEXT("EXP-A"), EPhysicaReviewStatus::Approved),       // kept
		MakeLesson(TEXT("LES-A2"), TEXT("EXP-A"), EPhysicaReviewStatus::Draft),         // lesson not approved
		MakeLesson(TEXT("LES-B"), TEXT("EXP-B"), EPhysicaReviewStatus::Approved) };     // experiment withheld

	const FReleaseGateResult Result = ApplyReleaseGate(Experiments, Lessons);
	TestEqual(TEXT("one experiment ships"), Experiments.Num(), 1);
	TestEqual(TEXT("it is the approved one"), Experiments.Num() == 1 ? Experiments[0].Id : FString(), FString(TEXT("EXP-A")));
	TestEqual(TEXT("one lesson ships"), Lessons.Num(), 1);
	TestEqual(TEXT("it is the approved lesson of the approved experiment"), Lessons.Num() == 1 ? Lessons[0].Id : FString(), FString(TEXT("LES-A")));
	TestTrue(TEXT("withheld experiments reported"), Result.RemovedExperimentIds == TArray<FString>{ TEXT("EXP-B"), TEXT("EXP-C") });
	TestTrue(TEXT("withheld lessons reported"), Result.RemovedLessonIds == TArray<FString>{ TEXT("LES-A2"), TEXT("LES-B") });

	// Today's project data: nothing has passed science review, so a Shipping build would show none of it.
	FLessonFixture Project;
	const int32 LoadedExperiments = Project.Experiments.Num();
	TestTrue(TEXT("project data loaded"), LoadedExperiments >= 9 && Project.Lessons.Num() >= 1);
	const FReleaseGateResult ProjectResult = ApplyReleaseGate(Project.Experiments, Project.Lessons);
	TestEqual(TEXT("no project experiment is approved yet"), ProjectResult.RemovedExperimentIds.Num(), LoadedExperiments);
	TestEqual(TEXT("no project lesson ships yet"), Project.Lessons.Num(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
