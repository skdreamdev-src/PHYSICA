#include "PhysicaIds.h"

namespace Physica::Ids
{
	namespace
	{
		bool IsAsciiUpper(TCHAR C) { return C >= TEXT('A') && C <= TEXT('Z'); }
		bool IsAsciiLower(TCHAR C) { return C >= TEXT('a') && C <= TEXT('z'); }
		bool IsAsciiDigit(TCHAR C) { return C >= TEXT('0') && C <= TEXT('9'); }
		bool IsAsciiLetter(TCHAR C) { return IsAsciiUpper(C) || IsAsciiLower(C); }

		constexpr int32 MaxIdLength = 64;
	}

	bool IsValidWorldId(FStringView Id)
	{
		if (Id.Len() < 5 || Id.Len() > MaxIdLength)
		{
			return false;
		}
		if (Id[0] != TEXT('W') || !IsAsciiDigit(Id[1]) || !IsAsciiDigit(Id[2]) || Id[3] != TEXT('_'))
		{
			return false;
		}
		for (int32 Index = 4; Index < Id.Len(); ++Index)
		{
			const TCHAR C = Id[Index];
			if (!IsAsciiUpper(C) && !IsAsciiDigit(C) && C != TEXT('_'))
			{
				return false;
			}
		}
		return true;
	}

	bool IsValidExperimentId(FStringView Id)
	{
		int32 DashIndex = INDEX_NONE;
		if (!Id.FindChar(TEXT('-'), DashIndex) || DashIndex < 2 || DashIndex > 5 || Id.Len() != DashIndex + 4)
		{
			return false;
		}
		for (int32 Index = 0; Index < DashIndex; ++Index)
		{
			if (!IsAsciiUpper(Id[Index]))
			{
				return false;
			}
		}
		for (int32 Index = DashIndex + 1; Index < Id.Len(); ++Index)
		{
			if (!IsAsciiDigit(Id[Index]))
			{
				return false;
			}
		}
		return true;
	}

	bool IsValidLocalId(FStringView Id)
	{
		if (Id.IsEmpty() || Id.Len() > MaxIdLength || !IsAsciiLetter(Id[0]))
		{
			return false;
		}
		for (const TCHAR C : Id)
		{
			if (!IsAsciiLetter(C) && !IsAsciiDigit(C) && C != TEXT('_'))
			{
				return false;
			}
		}
		return true;
	}
}
