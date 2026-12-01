#include "PhysicaGameMode.h"
#include "PhysicaPlayerController.h"
#include "PhysicaVisitorCharacter.h"

APhysicaGameMode::APhysicaGameMode()
{
	DefaultPawnClass = APhysicaVisitorCharacter::StaticClass();
	PlayerControllerClass = APhysicaPlayerController::StaticClass();
}
