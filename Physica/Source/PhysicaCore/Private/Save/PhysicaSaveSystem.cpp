#include "Save/PhysicaSaveSystem.h"
#include "PhysicaIds.h"
#include "PhysicaLog.h"
#include "PhysicaProjectSettings.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const TCHAR* LexToString(EPhysicaSaveError Error)
{
	switch (Error)
	{
	case EPhysicaSaveError::None:                     return TEXT("None");
	case EPhysicaSaveError::FileNotFound:             return TEXT("FileNotFound");
	case EPhysicaSaveError::ReadFailed:               return TEXT("ReadFailed");
	case EPhysicaSaveError::ParseFailed:              return TEXT("ParseFailed");
	case EPhysicaSaveError::MissingSchemaVersion:     return TEXT("MissingSchemaVersion");
	case EPhysicaSaveError::UnsupportedFutureVersion: return TEXT("UnsupportedFutureVersion");
	case EPhysicaSaveError::MigrationFailed:          return TEXT("MigrationFailed");
	case EPhysicaSaveError::ConvertFailed:            return TEXT("ConvertFailed");
	case EPhysicaSaveError::WriteFailed:              return TEXT("WriteFailed");
	default:                                          return TEXT("Unknown");
	}
}

namespace
{
	float SanitizeFloat(float Value, float Min, float Max, float Default)
	{
		return FMath::IsFinite(Value) ? FMath::Clamp(Value, Min, Max) : Default;
	}

	template <typename EnumType>
	void SanitizeEnum(EnumType& Value, EnumType Last, EnumType Default)
	{
		if (static_cast<uint8>(Value) > static_cast<uint8>(Last))
		{
			Value = Default;
		}
	}

	bool ReadSchemaVersion(const FJsonObject& Object, int32& OutVersion)
	{
		const TSharedPtr<FJsonValue> Field = Object.TryGetField(FPhysicaSaveSerializer::SchemaVersionField);
		double Number = 0.0;
		if (!Field.IsValid() || Field->Type != EJson::Number || !Field->TryGetNumber(Number))
		{
			return false;
		}
		if (!FMath::IsFinite(Number) || Number != FMath::FloorToDouble(Number) || FMath::Abs(Number) > MAX_int32)
		{
			return false;
		}
		OutVersion = static_cast<int32>(Number);
		return true;
	}
}

TConstArrayView<FPhysicaSaveMigration> FPhysicaSaveSerializer::GetMigrations()
{
	// Add one entry per schema bump: { FromVersion, [](FJsonObject& Save) { ...; return true; } }.
	return {};
}

FString FPhysicaSaveSerializer::ToJsonString(const FPhysicaSaveData& Data)
{
	FPhysicaSaveData Normalised = Data;
	Normalised.SchemaVersion = CurrentSchemaVersion;
	Sanitize(Normalised);

	FString Json;
	FJsonObjectConverter::UStructToJsonObjectString(Normalised, Json);
	return Json;
}

EPhysicaSaveError FPhysicaSaveSerializer::FromJsonString(const FString& Json, FPhysicaSaveData& OutData, int32* OutLoadedVersion)
{
	TSharedPtr<FJsonObject> Object;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Object) || !Object.IsValid())
	{
		return EPhysicaSaveError::ParseFailed;
	}

	int32 Version = 0;
	if (!ReadSchemaVersion(*Object, Version))
	{
		return EPhysicaSaveError::MissingSchemaVersion;
	}
	if (OutLoadedVersion)
	{
		*OutLoadedVersion = Version;
	}
	if (Version > CurrentSchemaVersion)
	{
		return EPhysicaSaveError::UnsupportedFutureVersion;
	}
	if (Version < CurrentSchemaVersion)
	{
		const EPhysicaSaveError MigrationError = MigrateToVersion(*Object, CurrentSchemaVersion, GetMigrations());
		if (MigrationError != EPhysicaSaveError::None)
		{
			return MigrationError;
		}
	}

	FPhysicaSaveData Parsed;
	if (!FJsonObjectConverter::JsonObjectToUStruct(Object.ToSharedRef(), &Parsed))
	{
		return EPhysicaSaveError::ConvertFailed;
	}
	Parsed.SchemaVersion = CurrentSchemaVersion;
	Sanitize(Parsed);
	OutData = MoveTemp(Parsed);
	return EPhysicaSaveError::None;
}

EPhysicaSaveError FPhysicaSaveSerializer::MigrateToVersion(FJsonObject& Object, int32 TargetVersion, TConstArrayView<FPhysicaSaveMigration> Migrations)
{
	int32 Version = 0;
	if (!ReadSchemaVersion(Object, Version))
	{
		return EPhysicaSaveError::MissingSchemaVersion;
	}
	if (Version > TargetVersion)
	{
		return EPhysicaSaveError::UnsupportedFutureVersion;
	}

	while (Version < TargetVersion)
	{
		const FPhysicaSaveMigration* Step = Migrations.FindByPredicate(
			[Version](const FPhysicaSaveMigration& Migration) { return Migration.FromVersion == Version; });
		if (!Step || !Step->Apply)
		{
			UE_LOG(LogPhysica, Warning, TEXT("Save migration: no step from schema version %d to %d."), Version, Version + 1);
			return EPhysicaSaveError::MigrationFailed;
		}
		if (!Step->Apply(Object))
		{
			UE_LOG(LogPhysica, Warning, TEXT("Save migration from schema version %d failed."), Version);
			return EPhysicaSaveError::MigrationFailed;
		}
		++Version;
		Object.SetNumberField(SchemaVersionField, Version);
	}
	return EPhysicaSaveError::None;
}

void FPhysicaSaveSerializer::Sanitize(FPhysicaSaveData& Data)
{
	const FPhysicaAudioSettings AudioDefaults;
	FPhysicaAudioSettings& Audio = Data.Audio;
	Audio.MasterVolume = SanitizeFloat(Audio.MasterVolume, 0.0f, 1.0f, AudioDefaults.MasterVolume);
	Audio.MusicVolume = SanitizeFloat(Audio.MusicVolume, 0.0f, 1.0f, AudioDefaults.MusicVolume);
	Audio.AmbienceVolume = SanitizeFloat(Audio.AmbienceVolume, 0.0f, 1.0f, AudioDefaults.AmbienceVolume);
	Audio.VoiceVolume = SanitizeFloat(Audio.VoiceVolume, 0.0f, 1.0f, AudioDefaults.VoiceVolume);
	Audio.UIVolume = SanitizeFloat(Audio.UIVolume, 0.0f, 1.0f, AudioDefaults.UIVolume);
	Audio.SFXVolume = SanitizeFloat(Audio.SFXVolume, 0.0f, 1.0f, AudioDefaults.SFXVolume);
	Audio.AccessibilityCueVolume = SanitizeFloat(Audio.AccessibilityCueVolume, 0.0f, 1.0f, AudioDefaults.AccessibilityCueVolume);

	const FPhysicaAccessibilitySettings AccessibilityDefaults;
	FPhysicaAccessibilitySettings& Accessibility = Data.Accessibility;
	Accessibility.TextScale = SanitizeFloat(Accessibility.TextScale, 0.75f, 2.0f, AccessibilityDefaults.TextScale);
	Accessibility.CaptionTextScale = SanitizeFloat(Accessibility.CaptionTextScale, 0.75f, 2.0f, AccessibilityDefaults.CaptionTextScale);

	const FPhysicaComfortSettings ComfortDefaults;
	FPhysicaComfortSettings& Comfort = Data.Comfort;
	Comfort.SnapTurnDegrees = SanitizeFloat(Comfort.SnapTurnDegrees, 15.0f, 90.0f, ComfortDefaults.SnapTurnDegrees);
	Comfort.SmoothTurnDegreesPerSecond = SanitizeFloat(Comfort.SmoothTurnDegreesPerSecond, 30.0f, 180.0f, ComfortDefaults.SmoothTurnDegreesPerSecond);
	Comfort.SmoothMoveSpeedMps = SanitizeFloat(Comfort.SmoothMoveSpeedMps, 0.5f, 3.0f, ComfortDefaults.SmoothMoveSpeedMps);
	SanitizeEnum(Comfort.Locomotion, EPhysicaLocomotionMode::Smooth, ComfortDefaults.Locomotion);
	SanitizeEnum(Comfort.Turn, EPhysicaTurnMode::Smooth, ComfortDefaults.Turn);
	SanitizeEnum(Comfort.Stance, EPhysicaPlayStance::Seated, ComfortDefaults.Stance);
	SanitizeEnum(Comfort.DominantHand, EPhysicaHandedness::Left, ComfortDefaults.DominantHand);

	FPhysicaProgress& Progress = Data.Progress;
	TSet<FString> SeenLessons;
	Progress.CompletedLessonIds.RemoveAll([&SeenLessons](FString& LessonId)
	{
		LessonId.TrimStartAndEndInline();
		bool bAlreadySeen = false;
		if (!LessonId.IsEmpty())
		{
			SeenLessons.Add(LessonId, &bAlreadySeen);
		}
		return LessonId.IsEmpty() || bAlreadySeen;
	});

	TSet<FString> SeenChallenges;
	Progress.Challenges.RemoveAll([&SeenChallenges](FPhysicaChallengeRecord& Record)
	{
		Record.ChallengeId.TrimStartAndEndInline();
		Record.Attempts = FMath::Max(0, Record.Attempts);
		bool bAlreadySeen = false;
		if (!Record.ChallengeId.IsEmpty())
		{
			SeenChallenges.Add(Record.ChallengeId, &bAlreadySeen);
		}
		return Record.ChallengeId.IsEmpty() || bAlreadySeen;
	});

	FPhysicaResumeState& Resume = Data.Resume;
	if (!Resume.WorldId.IsEmpty() && !Physica::Ids::IsValidWorldId(Resume.WorldId))
	{
		Resume = FPhysicaResumeState();
	}
	if (Resume.WorldId.IsEmpty())
	{
		Resume.ExhibitId.Reset();
	}
}

FPhysicaSaveStore::FPhysicaSaveStore(FString InFilePath)
	: FilePath(MoveTemp(InFilePath))
{
}

FPhysicaSaveStore FPhysicaSaveStore::CreateDefault()
{
	return FPhysicaSaveStore(GetDefault<UPhysicaProjectSettings>()->GetSaveFilePath());
}

FString FPhysicaSaveStore::GetBackupPath() const
{
	return FilePath + TEXT(".bak");
}

FString FPhysicaSaveStore::GetTempPath() const
{
	return FilePath + TEXT(".tmp");
}

EPhysicaSaveError FPhysicaSaveStore::Save(const FPhysicaSaveData& Data) const
{
	IFileManager& FileManager = IFileManager::Get();
	FileManager.MakeDirectory(*FPaths::GetPath(FilePath), /*Tree*/ true);

	const FString TempPath = GetTempPath();
	if (!FFileHelper::SaveStringToFile(FPhysicaSaveSerializer::ToJsonString(Data), *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogPhysica, Error, TEXT("Save: could not write temporary file %s"), *TempPath);
		return EPhysicaSaveError::WriteFailed;
	}

	if (FileManager.FileExists(*FilePath) && FileManager.Copy(*GetBackupPath(), *FilePath, /*Replace*/ true) != COPY_OK)
	{
		// Not fatal: the new save is still written; only the fallback copy is stale.
		UE_LOG(LogPhysica, Warning, TEXT("Save: could not refresh backup %s"), *GetBackupPath());
	}

	if (!FileManager.Move(*FilePath, *TempPath, /*Replace*/ true))
	{
		UE_LOG(LogPhysica, Error, TEXT("Save: could not replace %s"), *FilePath);
		return EPhysicaSaveError::WriteFailed;
	}
	return EPhysicaSaveError::None;
}

FPhysicaSaveStore::FLoadResult FPhysicaSaveStore::Load(FPhysicaSaveData& OutData) const
{
	auto TryLoad = [](const FString& Path, FPhysicaSaveData& Data, int32& Version)
	{
		if (!IFileManager::Get().FileExists(*Path))
		{
			return EPhysicaSaveError::FileNotFound;
		}
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *Path))
		{
			return EPhysicaSaveError::ReadFailed;
		}
		return FPhysicaSaveSerializer::FromJsonString(Json, Data, &Version);
	};

	FLoadResult Result;
	FPhysicaSaveData Loaded;
	int32 Version = 0;
	const EPhysicaSaveError PrimaryError = TryLoad(FilePath, Loaded, Version);
	if (PrimaryError == EPhysicaSaveError::None)
	{
		OutData = MoveTemp(Loaded);
		Result.LoadedVersion = Version;
		return Result;
	}

	FPhysicaSaveData BackupData;
	int32 BackupVersion = 0;
	if (TryLoad(GetBackupPath(), BackupData, BackupVersion) == EPhysicaSaveError::None)
	{
		UE_LOG(LogPhysica, Warning, TEXT("Save: %s unusable (%s); loaded backup instead."), *FilePath, LexToString(PrimaryError));
		OutData = MoveTemp(BackupData);
		Result.bUsedBackup = true;
		Result.PrimaryError = PrimaryError;
		Result.LoadedVersion = BackupVersion;
		return Result;
	}

	if (PrimaryError != EPhysicaSaveError::FileNotFound)
	{
		UE_LOG(LogPhysica, Warning, TEXT("Save: %s unusable (%s) and no usable backup; using defaults."), *FilePath, LexToString(PrimaryError));
	}
	OutData = FPhysicaSaveData();
	Result.Error = PrimaryError;
	return Result;
}
