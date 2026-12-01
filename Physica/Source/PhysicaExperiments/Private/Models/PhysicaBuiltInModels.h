#pragma once

#include "CoreMinimal.h"

class IPhysicaModel;

namespace Physica::Models::Private
{
	/** Every model compiled into the game. Add new models here as worlds are produced. */
	TConstArrayView<const IPhysicaModel*> GetBuiltInModels();

	/** Signature-experiment models for the eight worlds (WorldModels.cpp). */
	TConstArrayView<const IPhysicaModel*> GetWorldModels();
}
