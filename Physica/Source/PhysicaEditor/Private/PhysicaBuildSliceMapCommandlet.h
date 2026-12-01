#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "PhysicaBuildSliceMapCommandlet.generated.h"

/**
 * Builds the playable slice map, /Game/Maps/L_REL001_Observatory: the engine's lit default
 * template turned into a review gallery for World 06 ("a deep blue observatory": deep blue
 * backdrop, dark floor, the sun as a key light from the front right), with the Mass-Energy
 * Observatory at the origin and the player start 1.55 m in front of its console screen, facing it.
 *
 *   UnrealEditor-Cmd Physica.uproject -run=PhysicaBuildSliceMap
 *
 * Run by scripts/Build-SliceMap.ps1. The map holds placement only; everything the exhibit
 * shows comes from code and data, so rebuilding the map loses nothing. It is a test map for
 * the vertical slice, not the atrium (P2-001, which needs D-006).
 */
UCLASS()
class UPhysicaBuildSliceMapCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UPhysicaBuildSliceMapCommandlet();
	virtual int32 Main(const FString& Params) override;

	static constexpr const TCHAR* MapPath = TEXT("/Game/Maps/L_REL001_Observatory");
};
