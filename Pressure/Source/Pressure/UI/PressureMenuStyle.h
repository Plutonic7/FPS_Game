// PRESSURE - the menu's look: black boxes with hard edges and stepped-in (notched) corners like the HUD panels, red accents.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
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
	 *  A box whose four corners step inward, the same shape as the HUD's vitals panels (Quinn 2026-12-12).
	 *  A small texture drawn per fill/outline pair at runtime, 9-sliced so the corners stay pixel-exact at any size.
	 */
	inline FSlateBrush Notched(const FLinearColor& Fill, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f)
	{
		constexpr int32 Px = 32, Notch = 9;
		const int32 W = FMath::Clamp(FMath::RoundToInt(OutlineWidth), 0, 4);
		static TMap<FString, TObjectPtr<UTexture2D>> Cache;
		const FString Key = Fill.ToString() + Outline.ToString() + FString::FromInt(W);
		UTexture2D* Texture = Cache.FindRef(Key);
		if (!Texture)
		{
			auto Inside = [&](int32 X, int32 Y)
			{
				const bool bEdgeX = X < Notch || X >= Px - Notch, bEdgeY = Y < Notch || Y >= Px - Notch;
				return X >= 0 && Y >= 0 && X < Px && Y < Px && !(bEdgeX && bEdgeY);
			};
			TArray<FColor> Pixels;
			Pixels.SetNumZeroed(Px * Px);
			const FColor FillC = Fill.ToFColor(true), LineC = Outline.ToFColor(true);
			for (int32 Y = 0; Y < Px; ++Y)
			{
				for (int32 X = 0; X < Px; ++X)
				{
					if (!Inside(X, Y)) { continue; }
					bool bRim = false;
					for (int32 dy = -W; dy <= W && !bRim; ++dy) { for (int32 dx = -W; dx <= W; ++dx) { bRim |= !Inside(X + dx, Y + dy); } }
					Pixels[Y * Px + X] = bRim ? LineC : FillC;
				}
			}
			Texture = UTexture2D::CreateTransient(Px, Px, PF_B8G8R8A8);
			if (!Texture) { return FSlateBrush(); }
			Texture->Filter = TF_Nearest;
			Texture->SRGB = true;
			void* Data = Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
			FMemory::Memcpy(Data, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
			Texture->GetPlatformData()->Mips[0].BulkData.Unlock();
			Texture->UpdateResource();
			Texture->AddToRoot(); // shared by every menu for the whole run
			Cache.Add(Key, Texture);
		}
		FSlateBrush B;
		B.DrawAs = ESlateBrushDrawType::Box;
		B.SetResourceObject(Texture);
		B.ImageSize = FVector2D(Px, Px);
		B.Margin = FMargin(13.f / Px); // the notch and outline, never stretched
		return B;
	}

	/**
	 *  A flat box with square corners and an optional outline. RoundedBox with FixedRadius 0 is what
	 *  gives the hard edge: the brush's default rounding (HalfHeightRadius) would make a pill.
	 */
	inline FSlateBrush Box(const FLinearColor& Fill, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f,
		const FVector2D& Size = FVector2D(16.f, 16.f))
	{
		if (OutlineWidth > 0.f && Size == FVector2D(16.f, 16.f))
		{
			return Notched(Fill, Outline, OutlineWidth); // every outlined panel and button gets the HUD's notched corners
		}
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
