#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/SlateTypes.h"

/** Slate helpers shared by the exhibit panel and the guided tour, so both look the same. */
namespace Physica::SlateStyle
{
	inline const FSlateColorBrush& WhiteBrush()
	{
		static const FSlateColorBrush Brush(FLinearColor::White);
		return Brush;
	}

	inline FLinearColor Scaled(const FLinearColor& Color, float Factor)
	{
		return FLinearColor(Color.R * Factor, Color.G * Factor, Color.B * Factor, Color.A);
	}

	/**
	 * A button drawn in exact token colours with an outline. The engine's default button image
	 * darkened the focus colour until selected labels were hard to read, and a plain fill left
	 * unselected buttons at about 1.2:1 against the panel (visual review, D-017). The outline
	 * gives the 3:1 non-text contrast; hover and press add a focus-coloured outline.
	 */
	inline FButtonStyle MakeButtonStyle(const FLinearColor& Fill, const FLinearColor& Outline, const FLinearColor& Focus)
	{
		constexpr float Radius = 4.f;
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(Fill, Radius, Outline, 1.f));
		Style.SetHovered(FSlateRoundedBoxBrush(Fill, Radius, Focus, 2.f));
		Style.SetPressed(FSlateRoundedBoxBrush(Scaled(Fill, 0.75f), Radius, Focus, 2.f));
		Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(Fill.R, Fill.G, Fill.B, 0.4f), Radius, FLinearColor(Outline.R, Outline.G, Outline.B, 0.4f), 1.f));
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	/** Slate font sizes are points at 96 DPI; the tokens are pixels. */
	inline int32 PointsFromPixels(float Pixels)
	{
		return FMath::Max(1, FMath::RoundToInt(Pixels * 0.75f));
	}
}
