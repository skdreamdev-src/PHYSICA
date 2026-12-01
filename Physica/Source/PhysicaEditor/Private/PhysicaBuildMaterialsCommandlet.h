#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "PhysicaBuildMaterialsCommandlet.generated.h"

/**
 * Builds the Physica master materials (/Game/Art/Materials) and an exhibit's material
 * instances from its definitions file, replacing the flat colours the FBX importer makes.
 *
 *   UnrealEditor-Cmd Physica.uproject -run=PhysicaBuildMaterials -definitions=<unreal_materials.json>
 *
 * Run by scripts/Build-ArtMaterials.ps1. Every value comes from the definitions file, which
 * copies the asset's Blender materials (model.py), so Blender and Unreal stay in step.
 * Returns 0 on success, 1 if any definition, parameter or save failed.
 */
UCLASS()
class UPhysicaBuildMaterialsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UPhysicaBuildMaterialsCommandlet();
	virtual int32 Main(const FString& Params) override;
};
