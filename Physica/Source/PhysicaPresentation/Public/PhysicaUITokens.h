#pragma once

#include "CoreMinimal.h"
#include "PhysicaUITokens.generated.h"

/*
 * Central UI design tokens (docs/11 "Design tokens", backlog P1-009).
 * Initial values chosen for a dark museum palette and checked against WCAG 2.x contrast
 * in tests. They have NOT been reviewed on a real display or headset (DECISIONS D-006);
 * expect tuning after visual review. Never use colour as the only signal (docs/03).
 */

UENUM(BlueprintType)
enum class EPhysicaColorRole : uint8
{
	Background,
	Surface,
	SurfaceRaised,
	TextPrimary,
	TextSecondary,
	TextDisabled,
	Focus,
	Error,
	Success,

	Count UMETA(Hidden)
};

/** World accent per docs/03 "Color system". The hub uses Atrium. */
UENUM(BlueprintType)
enum class EPhysicaAccent : uint8
{
	Atrium,
	Mechanics,
	EnergyThermodynamics,
	ElectricityMagnetism,
	LightWaves,
	Quantum,
	Relativity,
	Cosmos,
	NuclearParticle,

	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EPhysicaTextStyle : uint8
{
	Caption,
	Body,
	Subtitle,
	Title,
	Display,

	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EPhysicaMotion : uint8
{
	Fast,
	Standard,
	Slow,

	Count UMETA(Hidden)
};

namespace Physica::Tokens
{
	/** WCAG 2.x minimums: normal text, enhanced (high-contrast mode), and non-text UI components. */
	inline constexpr double MinTextContrast = 4.5;
	inline constexpr double MinTextContrastHighContrastMode = 7.0;
	inline constexpr double MinComponentContrast = 3.0;

	inline constexpr float MinTextScale = 0.75f;
	inline constexpr float MaxTextScale = 2.0f;

	/** sRGB colour for a role. High-contrast mode uses pure black surfaces and brighter text. */
	PHYSICAPRESENTATION_API FColor GetColor(EPhysicaColorRole Role, bool bHighContrast);

	PHYSICAPRESENTATION_API FColor GetAccent(EPhysicaAccent Accent, bool bHighContrast);

	/** "W06_RELATIVITY" -> Relativity, by world number; anything else -> Atrium. */
	PHYSICAPRESENTATION_API EPhysicaAccent GetAccentForWorld(FStringView WorldId);

	/** Desktop font size in pixels at 1080p, multiplied by the learner's text scale (clamped). */
	PHYSICAPRESENTATION_API float GetFontSizePx(EPhysicaTextStyle Style, float TextScale);

	/** Spacing scale in pixels: 4, 8, 12, 16, 24, 32, 48. Step is clamped to the scale. */
	PHYSICAPRESENTATION_API float GetSpacingPx(int32 Step);

	/** UI transition duration. Reduced motion removes non-essential animation entirely. */
	PHYSICAPRESENTATION_API float GetMotionDurationSeconds(EPhysicaMotion Motion, bool bReducedMotion);

	/** WCAG 2.x contrast ratio between two sRGB colours, from 1 to 21. */
	PHYSICAPRESENTATION_API double ContrastRatio(FColor A, FColor B);
}
