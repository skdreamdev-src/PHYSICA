#include "PhysicaModel.h"
#include "Models/PhysicaBuiltInModels.h"

const FPhysicaModelPort* FPhysicaModelSignature::FindInput(FName Id) const
{
	return Inputs.FindByPredicate([Id](const FPhysicaModelPort& Port) { return Port.Id == Id; });
}

const FPhysicaModelPort* FPhysicaModelSignature::FindOutput(FName Id) const
{
	return Outputs.FindByPredicate([Id](const FPhysicaModelPort& Port) { return Port.Id == Id; });
}

const FPhysicaModelOption* FPhysicaModelSignature::FindOption(FName Id) const
{
	return Options.FindByPredicate([Id](const FPhysicaModelOption& Option) { return Option.Id == Id; });
}

namespace Physica::Models
{
	namespace
	{
		const TArray<const IPhysicaModel*>& AllModels()
		{
			static const TArray<const IPhysicaModel*> Models = []()
			{
				TArray<const IPhysicaModel*> List(Private::GetBuiltInModels());
				List.Append(Private::GetWorldModels());
				return List;
			}();
			return Models;
		}
	}

	const IPhysicaModel* Find(FName ModelId)
	{
		for (const IPhysicaModel* Model : AllModels())
		{
			if (Model->GetId() == ModelId)
			{
				return Model;
			}
		}
		return nullptr;
	}

	TArray<FName> GetRegisteredIds()
	{
		TArray<FName> Ids;
		for (const IPhysicaModel* Model : AllModels())
		{
			Ids.Add(Model->GetId());
		}
		return Ids;
	}
}
