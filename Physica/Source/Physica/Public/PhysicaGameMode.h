#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PhysicaGameMode.generated.h"

/**
 * The project's default game mode (DefaultEngine.ini GlobalDefaultGameMode): a desktop visitor
 * (APhysicaVisitorCharacter) with APhysicaPlayerController. The VR pawn joins when the OpenXR
 * plugin and target headset are decided (DECISIONS D-006, D-007; backlog P1-008).
 */
UCLASS()
class PHYSICA_API APhysicaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APhysicaGameMode();
};
