// PRESSURE - the game's own font (drawn by ArtSource/Fonts/build_font.py), loaded straight from the TTFs in
// Content/Pressure/Fonts. Requested by the user for ALL in-game text: do not swap it for another face.

#pragma once

#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

/** HUD and menu text. bTitle picks the hollow detailed weight, used only at 30 and up: it is unreadable small. */
inline FSlateFontInfo PressureFont(float Size, bool bTitle = false)
{
	// Wrapped in a UFont because canvas (HUD) text is silently skipped without a font object.
	auto Load = [](const TCHAR* File)
	{
		UFont* Font = NewObject<UFont>();
		Font->AddToRoot();
		Font->FontCacheType = EFontCacheType::Runtime;
		Font->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(TEXT("Regular"),
			FPaths::ProjectContentDir() / TEXT("Pressure/Fonts") / File, EFontHinting::Auto, EFontLoadingPolicy::LazyLoad);
		return Font;
	};
	static const UFont* const Solid = Load(TEXT("PressureTech-Solid.ttf"));
	static const UFont* const Title = Load(TEXT("PressureTech-Title.ttf"));
	return FSlateFontInfo(bTitle && Size >= 30.f ? Title : Solid, FMath::Max(1, FMath::RoundToInt(Size)));
}
