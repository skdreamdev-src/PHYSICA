#include "PhysicaTestUtils.h"
#include "Save/PhysicaSaveSystem.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FPhysicaChallengeRecord MakeChallenge(const TCHAR* Id, int32 Attempts, bool bCompleted)
	{
		FPhysicaChallengeRecord Record;
		Record.ChallengeId = Id;
		Record.Attempts = Attempts;
		Record.bCompleted = bCompleted;
		return Record;
	}

	FString MakeTempDirectory()
	{
		return FPaths::Combine(FPaths::AutomationTransientDir(), TEXT("PhysicaSaveTests"), FGuid::NewGuid().ToString());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSaveRoundTripTest, "Physica.Core.Save.RoundTrip", PHYSICA_TEST_FLAGS)
bool FPhysicaSaveRoundTripTest::RunTest(const FString& Parameters)
{
	FPhysicaSaveData Data;
	Data.Audio.MusicVolume = 0.25f;
	Data.Audio.bMasterMuted = true;
	Data.Accessibility.TextScale = 1.5f;
	Data.Accessibility.bReducedMotion = true;
	Data.Comfort.Locomotion = EPhysicaLocomotionMode::Smooth;
	Data.Comfort.Stance = EPhysicaPlayStance::Seated;
	Data.Comfort.DominantHand = EPhysicaHandedness::Left;
	Data.Progress.bOnboardingCompleted = true;
	Data.Progress.CompletedLessonIds = { TEXT("LES-REL-001") };
	Data.Progress.Challenges.Add(MakeChallenge(TEXT("CH-REL-001"), 2, true));
	Data.Resume.WorldId = TEXT("W06_RELATIVITY");
	Data.Resume.ExhibitId = TEXT("REL-001");

	const FString Json = FPhysicaSaveSerializer::ToJsonString(Data);
	TestTrue(TEXT("JSON records the schema version"), Json.Contains(TEXT("\"schemaVersion\": 1")));

	FPhysicaSaveData Loaded;
	int32 LoadedVersion = 0;
	TestEqual(TEXT("loads"), FString(LexToString(FPhysicaSaveSerializer::FromJsonString(Json, Loaded, &LoadedVersion))), FString(TEXT("None")));
	TestEqual(TEXT("loaded version"), LoadedVersion, 1);
	TestEqual(TEXT("music volume"), Loaded.Audio.MusicVolume, 0.25f);
	TestTrue(TEXT("master muted"), Loaded.Audio.bMasterMuted);
	TestEqual(TEXT("text scale"), Loaded.Accessibility.TextScale, 1.5f);
	TestTrue(TEXT("reduced motion"), Loaded.Accessibility.bReducedMotion);
	TestTrue(TEXT("locomotion"), Loaded.Comfort.Locomotion == EPhysicaLocomotionMode::Smooth);
	TestTrue(TEXT("stance"), Loaded.Comfort.Stance == EPhysicaPlayStance::Seated);
	TestTrue(TEXT("hand"), Loaded.Comfort.DominantHand == EPhysicaHandedness::Left);
	TestTrue(TEXT("onboarding"), Loaded.Progress.bOnboardingCompleted);
	TestTrue(TEXT("lessons"), Loaded.Progress.CompletedLessonIds == Data.Progress.CompletedLessonIds);
	if (TestEqual(TEXT("challenge count"), Loaded.Progress.Challenges.Num(), 1))
	{
		TestEqual(TEXT("challenge attempts"), Loaded.Progress.Challenges[0].Attempts, 2);
		TestTrue(TEXT("challenge completed"), Loaded.Progress.Challenges[0].bCompleted);
	}
	TestEqual(TEXT("resume world"), Loaded.Resume.WorldId, Data.Resume.WorldId);
	TestEqual(TEXT("resume exhibit"), Loaded.Resume.ExhibitId, Data.Resume.ExhibitId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSaveToleranceTest, "Physica.Core.Save.MissingAndUnknownFields", PHYSICA_TEST_FLAGS)
bool FPhysicaSaveToleranceTest::RunTest(const FString& Parameters)
{
	FPhysicaSaveData Loaded;
	Loaded.Audio.MasterVolume = 0.1f;
	TestEqual(TEXT("minimal save loads"), FString(LexToString(FPhysicaSaveSerializer::FromJsonString(TEXT("{\"schemaVersion\": 1}"), Loaded))), FString(TEXT("None")));
	TestEqual(TEXT("missing fields take defaults"), Loaded.Audio.MasterVolume, FPhysicaAudioSettings().MasterVolume);
	TestTrue(TEXT("captions default on"), Loaded.Accessibility.bCaptionsEnabled);
	TestTrue(TEXT("teleport by default"), Loaded.Comfort.Locomotion == EPhysicaLocomotionMode::Teleport);
	TestTrue(TEXT("snap turn by default"), Loaded.Comfort.Turn == EPhysicaTurnMode::Snap);

	TestEqual(TEXT("unknown fields are ignored"),
		FString(LexToString(FPhysicaSaveSerializer::FromJsonString(TEXT("{\"schemaVersion\": 1, \"someFutureField\": 42}"), Loaded))), FString(TEXT("None")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSaveRejectionTest, "Physica.Core.Save.RejectsBadFiles", PHYSICA_TEST_FLAGS)
bool FPhysicaSaveRejectionTest::RunTest(const FString& Parameters)
{
	struct FCase { const TCHAR* Json; const TCHAR* Expected; };
	AddExpectedMessage(TEXT("Save migration: no step from schema version 0 to 1."), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1, false);

	const FCase Cases[] =
	{
		{ TEXT(""),                          TEXT("ParseFailed") },
		{ TEXT("not json"),                  TEXT("ParseFailed") },
		{ TEXT("[1, 2]"),                    TEXT("ParseFailed") },
		{ TEXT("{}"),                        TEXT("MissingSchemaVersion") },
		{ TEXT("{\"schemaVersion\": \"1\"}"), TEXT("MissingSchemaVersion") },
		{ TEXT("{\"schemaVersion\": 1.5}"),  TEXT("MissingSchemaVersion") },
		{ TEXT("{\"schemaVersion\": 2}"),    TEXT("UnsupportedFutureVersion") },
		{ TEXT("{\"schemaVersion\": 0}"),    TEXT("MigrationFailed") },
	};
	for (const FCase& Case : Cases)
	{
		FPhysicaSaveData Data;
		TestEqual(FString::Printf(TEXT("'%s'"), Case.Json), FString(LexToString(FPhysicaSaveSerializer::FromJsonString(Case.Json, Data))), FString(Case.Expected));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSaveMigrationTest, "Physica.Core.Save.MigrationChain", PHYSICA_TEST_FLAGS)
bool FPhysicaSaveMigrationTest::RunTest(const FString& Parameters)
{
	// The production chain is empty at schema 1, so the mechanism is tested with test-only steps.
	auto MakeVersion1 = []()
	{
		TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetNumberField(FPhysicaSaveSerializer::SchemaVersionField, 1);
		TSharedRef<FJsonObject> Audio = MakeShared<FJsonObject>();
		Audio->SetNumberField(TEXT("masterVolume"), 0.5);
		Object->SetObjectField(TEXT("audio"), Audio);
		return Object;
	};

	const TArray<FPhysicaSaveMigration> Steps =
	{
		{ 2, [](FJsonObject& Save) { Save.SetBoolField(TEXT("addedInV3"), true); return true; } },
		{ 1, [](FJsonObject& Save)
			{
				const TSharedPtr<FJsonObject>* Audio = nullptr;
				if (!Save.TryGetObjectField(TEXT("audio"), Audio))
				{
					return false;
				}
				Save.SetObjectField(TEXT("sound"), *Audio);
				Save.RemoveField(TEXT("audio"));
				return true;
			} },
	};

	TSharedRef<FJsonObject> Save = MakeVersion1();
	TestEqual(TEXT("1 -> 3 succeeds"), FString(LexToString(FPhysicaSaveSerializer::MigrateToVersion(*Save, 3, Steps))), FString(TEXT("None")));
	TestEqual(TEXT("version is 3"), static_cast<int32>(Save->GetNumberField(FPhysicaSaveSerializer::SchemaVersionField)), 3);
	TestTrue(TEXT("step 1 ran"), Save->HasField(TEXT("sound")) && !Save->HasField(TEXT("audio")));
	TestTrue(TEXT("step 2 ran"), Save->HasField(TEXT("addedInV3")));

	// The failure cases below log by design.
	AddExpectedMessage(TEXT("Save migration: no step from schema version 1 to 2."), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1, false);
	AddExpectedMessage(TEXT("Save migration from schema version 1 failed."), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1, false);

	TSharedRef<FJsonObject> Gap = MakeVersion1();
	TestEqual(TEXT("missing step fails"), FString(LexToString(FPhysicaSaveSerializer::MigrateToVersion(*Gap, 3, MakeArrayView(&Steps[0], 1)))), FString(TEXT("MigrationFailed")));

	const TArray<FPhysicaSaveMigration> Failing = { { 1, [](FJsonObject&) { return false; } } };
	TSharedRef<FJsonObject> Broken = MakeVersion1();
	TestEqual(TEXT("failing step fails"), FString(LexToString(FPhysicaSaveSerializer::MigrateToVersion(*Broken, 2, Failing))), FString(TEXT("MigrationFailed")));

	TSharedRef<FJsonObject> Newer = MakeVersion1();
	TestEqual(TEXT("downgrade refused"), FString(LexToString(FPhysicaSaveSerializer::MigrateToVersion(*Newer, 0, Steps))), FString(TEXT("UnsupportedFutureVersion")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSaveSanitizeTest, "Physica.Core.Save.Sanitize", PHYSICA_TEST_FLAGS)
bool FPhysicaSaveSanitizeTest::RunTest(const FString& Parameters)
{
	FPhysicaSaveData Data;
	Data.Audio.MasterVolume = PhysicaTest::NaNf;
	Data.Audio.MusicVolume = 5.0f;
	Data.Audio.VoiceVolume = -1.0f;
	Data.Accessibility.TextScale = 10.0f;
	Data.Comfort.SnapTurnDegrees = 1.0f;
	Data.Comfort.Turn = static_cast<EPhysicaTurnMode>(7);
	Data.Progress.CompletedLessonIds = { TEXT("A"), TEXT(""), TEXT("  "), TEXT("A"), TEXT(" B ") };
	Data.Progress.Challenges = { MakeChallenge(TEXT("C1"), -3, false), MakeChallenge(TEXT("C1"), 5, true), MakeChallenge(TEXT(""), 1, true) };
	Data.Resume.WorldId = TEXT("not a world");
	Data.Resume.ExhibitId = TEXT("REL-001");

	FPhysicaSaveSerializer::Sanitize(Data);

	TestEqual(TEXT("NaN volume -> default"), Data.Audio.MasterVolume, 1.0f);
	TestEqual(TEXT("volume clamped high"), Data.Audio.MusicVolume, 1.0f);
	TestEqual(TEXT("volume clamped low"), Data.Audio.VoiceVolume, 0.0f);
	TestEqual(TEXT("text scale clamped"), Data.Accessibility.TextScale, 2.0f);
	TestEqual(TEXT("snap turn clamped"), Data.Comfort.SnapTurnDegrees, 15.0f);
	TestTrue(TEXT("invalid enum -> default"), Data.Comfort.Turn == EPhysicaTurnMode::Snap);
	TestTrue(TEXT("lessons cleaned"), Data.Progress.CompletedLessonIds == TArray<FString>{ TEXT("A"), TEXT("B") });
	if (TestEqual(TEXT("challenges deduplicated"), Data.Progress.Challenges.Num(), 1))
	{
		TestEqual(TEXT("negative attempts clamped"), Data.Progress.Challenges[0].Attempts, 0);
	}
	TestTrue(TEXT("invalid resume cleared"), Data.Resume.WorldId.IsEmpty() && Data.Resume.ExhibitId.IsEmpty());

	FPhysicaSaveData Orphan;
	Orphan.Resume.ExhibitId = TEXT("REL-001");
	FPhysicaSaveSerializer::Sanitize(Orphan);
	TestTrue(TEXT("exhibit without world cleared"), Orphan.Resume.ExhibitId.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSaveStoreTest, "Physica.Core.Save.StoreAndBackup", PHYSICA_TEST_FLAGS)
bool FPhysicaSaveStoreTest::RunTest(const FString& Parameters)
{
	// The fallback paths below log by design.
	AddExpectedMessage(TEXT("unusable (ParseFailed); loaded backup instead."), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1, false);
	AddExpectedMessage(TEXT("unusable (UnsupportedFutureVersion) and no usable backup; using defaults."), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1, false);

	const FString Directory = MakeTempDirectory();
	const FPhysicaSaveStore Store(FPaths::Combine(Directory, TEXT("PhysicaSave.json")));
	IFileManager& FileManager = IFileManager::Get();

	FPhysicaSaveData Loaded;
	FPhysicaSaveStore::FLoadResult Result = Store.Load(Loaded);
	TestEqual(TEXT("first run: no file"), FString(LexToString(Result.Error)), FString(TEXT("FileNotFound")));
	TestEqual(TEXT("first run: defaults"), Loaded.Audio.MasterVolume, 1.0f);

	FPhysicaSaveData First;
	First.Audio.MusicVolume = 0.3f;
	TestEqual(TEXT("first save"), FString(LexToString(Store.Save(First))), FString(TEXT("None")));
	TestTrue(TEXT("save file exists"), FileManager.FileExists(*Store.GetFilePath()));
	TestFalse(TEXT("no temp file left"), FileManager.FileExists(*Store.GetTempPath()));
	TestFalse(TEXT("no backup after first save"), FileManager.FileExists(*Store.GetBackupPath()));

	FPhysicaSaveData Second;
	Second.Audio.MusicVolume = 0.6f;
	TestEqual(TEXT("second save"), FString(LexToString(Store.Save(Second))), FString(TEXT("None")));
	TestTrue(TEXT("backup exists after second save"), FileManager.FileExists(*Store.GetBackupPath()));

	Result = Store.Load(Loaded);
	TestEqual(TEXT("loads latest"), FString(LexToString(Result.Error)), FString(TEXT("None")));
	TestFalse(TEXT("latest is not the backup"), Result.bUsedBackup);
	TestEqual(TEXT("latest value"), Loaded.Audio.MusicVolume, 0.6f);

	// A corrupted main file falls back to the previous save.
	FFileHelper::SaveStringToFile(TEXT("{ corrupted"), *Store.GetFilePath());
	Result = Store.Load(Loaded);
	TestEqual(TEXT("corrupt main still loads"), FString(LexToString(Result.Error)), FString(TEXT("None")));
	TestTrue(TEXT("used backup"), Result.bUsedBackup);
	TestEqual(TEXT("primary error recorded"), FString(LexToString(Result.PrimaryError)), FString(TEXT("ParseFailed")));
	TestEqual(TEXT("backup value"), Loaded.Audio.MusicVolume, 0.3f);

	// A save from a newer build is reported, not silently replaced with defaults.
	FFileHelper::SaveStringToFile(TEXT("{\"schemaVersion\": 99}"), *Store.GetFilePath());
	FFileHelper::SaveStringToFile(TEXT("{\"schemaVersion\": 99}"), *Store.GetBackupPath());
	Result = Store.Load(Loaded);
	TestEqual(TEXT("future version reported"), FString(LexToString(Result.Error)), FString(TEXT("UnsupportedFutureVersion")));

	FileManager.DeleteDirectory(*Directory, /*RequireExists*/ false, /*Tree*/ true);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
