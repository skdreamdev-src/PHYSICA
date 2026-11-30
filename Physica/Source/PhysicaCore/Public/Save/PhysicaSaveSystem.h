#pragma once

#include "CoreMinimal.h"
#include "Save/PhysicaSaveTypes.h"

class FJsonObject;

enum class EPhysicaSaveError : uint8
{
	None,
	FileNotFound,
	ReadFailed,
	ParseFailed,
	MissingSchemaVersion,
	UnsupportedFutureVersion,
	MigrationFailed,
	ConvertFailed,
	WriteFailed,
};

PHYSICACORE_API const TCHAR* LexToString(EPhysicaSaveError Error);

/** Upgrades a save JSON object from FromVersion to FromVersion + 1, in place. Returns false on failure. */
struct FPhysicaSaveMigration
{
	int32 FromVersion = 0;
	TFunction<bool(FJsonObject&)> Apply;
};

/**
 * Converts save data to and from JSON. The file is human-readable on purpose, so
 * learners and educators can see exactly what is stored (docs/14).
 * Field names follow FJsonObjectConverter: the first letter lower-cased ("schemaVersion").
 */
class PHYSICACORE_API FPhysicaSaveSerializer
{
public:
	static constexpr int32 CurrentSchemaVersion = 1;
	static constexpr const TCHAR* SchemaVersionField = TEXT("schemaVersion");

	/** The production migration chain. Empty while CurrentSchemaVersion is 1. */
	static TConstArrayView<FPhysicaSaveMigration> GetMigrations();

	static FString ToJsonString(const FPhysicaSaveData& Data);

	/**
	 * Parses, migrates to CurrentSchemaVersion, converts and sanitises.
	 * Unknown fields are ignored and missing fields keep their defaults.
	 */
	static EPhysicaSaveError FromJsonString(const FString& Json, FPhysicaSaveData& OutData, int32* OutLoadedVersion = nullptr);

	/** Applies Migrations step by step until the object's schemaVersion equals TargetVersion. */
	static EPhysicaSaveError MigrateToVersion(FJsonObject& Object, int32 TargetVersion, TConstArrayView<FPhysicaSaveMigration> Migrations);

	/** Clamps settings to their documented ranges, replaces NaN with defaults, drops invalid or duplicate IDs. */
	static void Sanitize(FPhysicaSaveData& Data);
};

/**
 * Reads and writes one save file. Writes go to a temporary file that then replaces
 * the save, and the previous save is kept as a .bak, so a crash mid-write cannot
 * destroy progress. Loading falls back to the .bak when the main file is unusable.
 */
class PHYSICACORE_API FPhysicaSaveStore
{
public:
	struct FLoadResult
	{
		EPhysicaSaveError Error = EPhysicaSaveError::None;
		/** Why the main file was not used, when bUsedBackup is true. */
		EPhysicaSaveError PrimaryError = EPhysicaSaveError::None;
		bool bUsedBackup = false;
		int32 LoadedVersion = 0;
	};

	explicit FPhysicaSaveStore(FString InFilePath);

	/** The configured save path from UPhysicaProjectSettings. */
	static FPhysicaSaveStore CreateDefault();

	const FString& GetFilePath() const { return FilePath; }
	FString GetBackupPath() const;
	FString GetTempPath() const;

	EPhysicaSaveError Save(const FPhysicaSaveData& Data) const;

	/**
	 * On FileNotFound, OutData is left at defaults; that is the normal first-run case.
	 * On UnsupportedFutureVersion (save written by a newer build), callers must not
	 * Save() over the file without asking the user, or newer progress is lost.
	 */
	FLoadResult Load(FPhysicaSaveData& OutData) const;

private:
	FString FilePath;
};
