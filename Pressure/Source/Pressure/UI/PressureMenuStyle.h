// PRESSURE - the menu's look: black boxes with hard square edges, red accents, no textures.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Sound/SlateSound.h"
#include "Sound/SoundBase.h"
#include "UObject/UObjectGlobals.h"

namespace PressureMenuStyle
{
	inline const FLinearColor Red(0.85f, 0.04f, 0.03f);
	inline const FLinearColor RedDark(0.35f, 0.01f, 0.01f);
	inline const FLinearColor Orange(1.f, 0.45f, 0.05f);
	inline const FLinearColor TextMain(0.96f, 0.94f, 0.9f);
	inline const FLinearColor TextDim(0.6f, 0.57f, 0.55f);
	inline const FLinearColor Black(0.f, 0.f, 0.f, 0.88f);
	inline const FLinearColor Edge(1.f, 1.f, 1.f, 0.28f);

	/**
	 *  A flat box with square corners and an optional outline. RoundedBox with FixedRadius 0 is what
	 *  gives the hard edge: the brush's default rounding (HalfHeightRadius) would make a pill.
	 */
	inline FSlateBrush Box(const FLinearColor& Fill, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f,
		const FVector2D& Size = FVector2D(16.f, 16.f))
	{
		FSlateBrush B;
		B.DrawAs = ESlateBrushDrawType::RoundedBox;
		B.TintColor = FSlateColor(Fill);
		B.ImageSize = Size;
		B.OutlineSettings.CornerRadii = FVector4(0.f, 0.f, 0.f, 0.f);
		B.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		B.OutlineSettings.Color = FSlateColor(Outline);
		B.OutlineSettings.Width = OutlineWidth;
		return B;
	}

	/** Quiet menu sounds (2026-12-11): a soft tick on hover, a firmer click on press. Empty if the asset is missing. */
	inline FSlateSound UiSound(bool bClick)
	{
		FSlateSound Sound;
		Sound.SetResourceObject(LoadObject<USoundBase>(nullptr, bClick ? TEXT("/Game/Pressure/Audio/S_UiClick") : TEXT("/Game/Pressure/Audio/S_UiHover")));
		return Sound;
	}

	/** A blocky button: black with a faint outline, red on hover. bActive = the selected tab. */
	inline FButtonStyle Button(bool bActive = false)
	{
		FButtonStyle S;
		S.SetNormal(bActive ? Box(Red, FLinearColor::White, 2.f) : Box(Black, Edge, 2.f))
			.SetHovered(Box(bActive ? Red : FLinearColor(0.55f, 0.02f, 0.015f, 0.95f), FLinearColor::White, 2.f))
			.SetPressed(Box(RedDark, FLinearColor::White, 2.f))
			.SetDisabled(Box(FLinearColor(0.f, 0.f, 0.f, 0.5f), FLinearColor(1.f, 1.f, 1.f, 0.1f), 2.f))
			.SetHoveredSound(UiSound(false))
			.SetPressedSound(UiSound(true))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f));
		return S;
	}
}
