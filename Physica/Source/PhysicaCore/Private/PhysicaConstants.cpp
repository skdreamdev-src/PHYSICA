#include "PhysicaConstants.h"

namespace Physica::Constants
{
	namespace
	{
		const FPhysicaConstant GPhysicaConstantTable[] =
		{
			{ TEXT("speed_of_light_vacuum"), TEXT("c"), SpeedOfLightMps, TEXT("m/s"), true, TEXT("https://physics.nist.gov/cuu/Constants/Value/c.html") },
			{ TEXT("newtonian_gravitation"), TEXT("G"), GravitationalConstant, TEXT("m^3/(kg s^2)"), false, TEXT("https://physics.nist.gov/cgi-bin/cuu/Value?bg") },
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
