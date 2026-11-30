#include "PhysicaUITokens.h"
#include <cmath>

namespace Physica::Tokens
{
	namespace
	{
		// Order matches EPhysicaColorRole.
		const FColor GStandardColors[] =
		{
			FColor(0x0B, 0x0F, 0x14), // Background
			FColor(0x14, 0x1A, 0x22), // Surface
			FColor(0x1D, 0x25, 0x30), // SurfaceRaised
			FColor(0xF2, 0xF5, 0xF8), // TextPrimary
			FColor(0xB8, 0xC2, 0xCC), // TextSecondary
			FColor(0x8A, 0x95, 0xA1), // TextDisabled
			FColor(0xFF, 0xD1, 0x66), // Focus
			FColor(0xFF, 0x8A, 0x80), // Error
			FColor(0x7E, 0xE0, 0xA1), // Success
		};
		const FColor GHighContrastColors[] =
		{
			FColor(0x00, 0x00, 0x00),
			FColor(0x00, 0x00, 0x00),
			FColor(0x0A, 0x0A, 0x0A),
			FColor(0xFF, 0xFF, 0xFF),
			FColor(0xE6, 0xE6, 0xE6),
			FColor(0xBF, 0xBF, 0xBF),
			FColor(0xFF, 0xE1, 0x4D),
			FColor(0xFF, 0x9E, 0x94),
			FColor(0x8C, 0xF0, 0xB0),
		};
		static_assert(UE_ARRAY_COUNT(GStandardColors) == static_cast<int32>(EPhysicaColorRole::Count), "Colour table size");
		static_assert(UE_ARRAY_COUNT(GHighContrastColors) == static_cast<int32>(EPhysicaColorRole::Count), "Colour table size");

		// Order matches EPhysicaAccent. Directions from docs/03; hues are initial picks.
		const FColor GAccents[] =
		{
			FColor(0xED, 0xE6, 0xDA), // Atrium: warm white
			FColor(0xFF, 0xB5, 0x47), // Mechanics: amber
			FColor(0xFF, 0x8A, 0x3D), // Energy & Thermodynamics: orange
			FColor(0x4F, 0xD8, 0xF0), // Electricity & Magnetism: cyan
			FColor(0xE3, 0xDE, 0xFF), // Light & Waves: near-white; the spectrum itself is carried by motif
			FColor(0xB7, 0x9C, 0xFF), // Quantum: violet
			FColor(0xE8, 0xC1, 0x5A), // Relativity: gold (deep blue is the environment colour)
			FColor(0xF4, 0xD5, 0x8D), // Cosmos: pale stellar gold (deep violet environment)
			FColor(0x3F, 0xD6, 0xC1), // Nuclear & Particle: teal (magenta secondary)
		};
		static_assert(UE_ARRAY_COUNT(GAccents) == static_cast<int32>(EPhysicaAccent::Count), "Accent table size");

		const float GFontSizes[] = { 16.0f, 20.0f, 24.0f, 32.0f, 44.0f };
		static_assert(UE_ARRAY_COUNT(GFontSizes) == static_cast<int32>(EPhysicaTextStyle::Count), "Font table size");

		const float GSpacing[] = { 4.0f, 8.0f, 12.0f, 16.0f, 24.0f, 32.0f, 48.0f };

		const float GMotionSeconds[] = { 0.12f, 0.20f, 0.32f };
		static_assert(UE_ARRAY_COUNT(GMotionSeconds) == static_cast<int32>(EPhysicaMotion::Count), "Motion table size");

		double Linearize(uint8 Channel)
		{
			const double C = Channel / 255.0;
			return C <= 0.04045 ? C / 12.92 : std::pow((C + 0.055) / 1.055, 2.4);
		}

		double RelativeLuminance(FColor Color)
		{
			return 0.2126 * Linearize(Color.R) + 0.7152 * Linearize(Color.G) + 0.0722 * Linearize(Color.B);
		}
	}

	FColor GetColor(EPhysicaColorRole Role, bool bHighContrast)
	{
		const int32 Index = FMath::Clamp(static_cast<int32>(Role), 0, static_cast<int32>(EPhysicaColorRole::Count) - 1);
		return bHighContrast ? GHighContrastColors[Index] : GStandardColors[Index];
	}

	FColor GetAccent(EPhysicaAccent Accent, bool bHighContrast)
	{
		// Every accent already exceeds 7:1 on the black high-contrast surfaces, so it is unchanged.
		const int32 Index = FMath::Clamp(static_cast<int32>(Accent), 0, static_cast<int32>(EPhysicaAccent::Count) - 1);
		return GAccents[Index];
	}

	EPhysicaAccent GetAccentForWorld(FStringView WorldId)
	{
		if (WorldId.Len() >= 3 && WorldId[0] == TEXT('W') && FChar::IsDigit(WorldId[1]) && FChar::IsDigit(WorldId[2]))
		{
			const int32 Number = (WorldId[1] - TEXT('0')) * 10 + (WorldId[2] - TEXT('0'));
			if (Number >= 1 && Number <= 8)
			{
				return static_cast<EPhysicaAccent>(Number);
			}
		}
		return EPhysicaAccent::Atrium;
	}

	float GetFontSizePx(EPhysicaTextStyle Style, float TextScale)
	{
		const int32 Index = FMath::Clamp(static_cast<int32>(Style), 0, static_cast<int32>(EPhysicaTextStyle::Count) - 1);
		const float Scale = FMath::IsFinite(TextScale) ? FMath::Clamp(TextScale, MinTextScale, MaxTextScale) : 1.0f;
		return GFontSizes[Index] * Scale;
	}

	float GetSpacingPx(int32 Step)
	{
		return GSpacing[FMath::Clamp(Step, 0, static_cast<int32>(UE_ARRAY_COUNT(GSpacing)) - 1)];
	}

	float GetMotionDurationSeconds(EPhysicaMotion Motion, bool bReducedMotion)
	{
		if (bReducedMotion)
		{
			return 0.0f;
		}
		return GMotionSeconds[FMath::Clamp(static_cast<int32>(Motion), 0, static_cast<int32>(EPhysicaMotion::Count) - 1)];
	}

	double ContrastRatio(FColor A, FColor B)
	{
		const double LA = RelativeLuminance(A);
		const double LB = RelativeLuminance(B);
		return (FMath::Max(LA, LB) + 0.05) / (FMath::Min(LA, LB) + 0.05);
	}
}
