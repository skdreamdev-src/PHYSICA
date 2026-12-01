#include "PhysicaEditorAssets.h"
#include "PhysicaLog.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace Physica::EditorAssets
{
	UPackage* CreateCleanPackage(const FString& PackagePath)
	{
		const FString Filename = FPackageName::LongPackageNameToFilename(PackagePath, FPackageName::GetAssetPackageExtension());
		if (FindPackage(nullptr, *PackagePath) == nullptr && IFileManager::Get().FileExists(*Filename))
		{
			if (!IFileManager::Get().Delete(*Filename, false, true))
			{
				UE_LOG(LogPhysica, Error, TEXT("Cannot replace %s: deleting %s failed."), *PackagePath, *Filename);
				return nullptr;
			}
		}
		return CreatePackage(*PackagePath);
	}

	bool SavePackage(UObject* Asset)
	{
		UPackage* Package = Asset ? Asset->GetOutermost() : nullptr;
		if (!Package)
		{
			return false;
		}
		FAssetRegistryModule::AssetCreated(Asset);
		Package->MarkPackageDirty();
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		Args.SaveFlags = SAVE_NoError;
		if (!UPackage::SavePackage(Package, Asset, *Filename, Args))
		{
			UE_LOG(LogPhysica, Error, TEXT("Saving %s to %s failed."), *Package->GetName(), *Filename);
			return false;
		}
		UE_LOG(LogPhysica, Display, TEXT("Saved %s"), *Package->GetName());
		return true;
	}

	FString GetRepoRoot()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("..")));
	}
}
