#pragma once

#include "CoreMinimal.h"

class UObject;
class UPackage;

/** Helpers shared by the Physica asset-building commandlets. */
namespace Physica::EditorAssets
{
	/**
	 * A fresh, empty package for PackagePath (e.g. /Game/Art/Materials/M_Physica_Surface).
	 * An existing .uasset at that path is deleted first, so each build starts clean and the
	 * result depends only on the definitions. Returns null (and logs) if the file cannot be removed.
	 */
	UPackage* CreateCleanPackage(const FString& PackagePath);

	/** Saves Asset's package to disk. Logs and returns false on failure. */
	bool SavePackage(UObject* Asset);

	/** The repository root (the folder above the Unreal project). */
	FString GetRepoRoot();
}
