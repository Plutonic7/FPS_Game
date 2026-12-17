// PRESSURE - the crosshair's geometry, shared by the in-game HUD and the settings preview so they always match.

#pragma once

#include "CoreMinimal.h"
#include "PressureGameUserSettings.h"

struct FPressureCrosshairShape
{
	bool bCircle = false;
	float Radius = 0.f;                       // circle style
	float Thick = 1.f;
	TArray<FBox2D, TInlineAllocator<5>> Rects; // every other style, centred on (0, 0) offset by Center

	/** Px: whole-pixel scale (the HUD's UI scale, rounded). */
	static FPressureCrosshairShape Make(const UPressureGameUserSettings& Settings, float Px, const FVector2D& Center)
	{
		FPressureCrosshairShape Shape;
		const float Size = FMath::RoundToFloat(Settings.CrosshairSize) * Px;
		Shape.Thick = FMath::Max(1.f, FMath::RoundToFloat(Settings.CrosshairThickness)) * Px;
		const float Gap = FMath::RoundToFloat(Settings.CrosshairGap) * Px;
		const EPressureCrosshairStyle Style = static_cast<EPressureCrosshairStyle>(Settings.CrosshairStyle);
		if (Style == EPressureCrosshairStyle::Circle)
		{
			Shape.bCircle = true;
			Shape.Radius = Gap + Size * 0.5f;
			return Shape;
		}
		const float HalfThick = FMath::FloorToFloat(Shape.Thick * 0.5f);
		const bool bHasCross = Style == EPressureCrosshairStyle::Cross || Style == EPressureCrosshairStyle::CrossAndDot || Style == EPressureCrosshairStyle::TShape;
		if (bHasCross)
		{
			const float Y0 = Center.Y - HalfThick, X0 = Center.X - HalfThick;
			Shape.Rects.Add(FBox2D(FVector2D(Center.X - Gap - Size, Y0), FVector2D(Center.X - Gap, Y0 + Shape.Thick)));
			Shape.Rects.Add(FBox2D(FVector2D(Center.X + Gap, Y0), FVector2D(Center.X + Gap + Size, Y0 + Shape.Thick)));
			Shape.Rects.Add(FBox2D(FVector2D(X0, Center.Y + Gap), FVector2D(X0 + Shape.Thick, Center.Y + Gap + Size)));
			if (Style != EPressureCrosshairStyle::TShape)
			{
				Shape.Rects.Add(FBox2D(FVector2D(X0, Center.Y - Gap - Size), FVector2D(X0 + Shape.Thick, Center.Y - Gap)));
			}
		}
		if (Style == EPressureCrosshairStyle::Dot || Style == EPressureCrosshairStyle::CrossAndDot)
		{
			const float DotSize = Style == EPressureCrosshairStyle::Dot ? FMath::Max(2.f, Shape.Thick * 2.f) : Shape.Thick;
			const float Half = FMath::FloorToFloat(DotSize * 0.5f);
			Shape.Rects.Add(FBox2D(FVector2D(Center.X - Half, Center.Y - Half), FVector2D(Center.X - Half + DotSize, Center.Y - Half + DotSize)));
		}
		return Shape;
	}
};
