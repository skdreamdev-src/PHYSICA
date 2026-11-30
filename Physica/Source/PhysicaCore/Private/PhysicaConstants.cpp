#include "PhysicaConstants.h"

namespace Physica::Constants
{
	namespace
	{
		const FPhysicaConstant GPhysicaConstantTable[] =
		{
			{ TEXT("speed_of_light_vacuum"), TEXT("c"), SpeedOfLightMps, TEXT("m/s"), true, TEXT("https://physics.nist.gov/cuu/Constants/Value/c.html") },
		};
	}

	TConstArrayView<FPhysicaConstant> GetAll()
	{
		return MakeArrayView(GPhysicaConstantTable);
	}

	const FPhysicaConstant* FindById(FStringView Id)
	{
		for (const FPhysicaConstant& Constant : GPhysicaConstantTable)
		{
			if (Id.Equals(Constant.Id, ESearchCase::CaseSensitive))
			{
				return &Constant;
			}
		}
		return nullptr;
	}
}
