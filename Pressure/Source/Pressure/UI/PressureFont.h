// PRESSURE - the game's fonts, loaded straight from the TTFs in Content/Pressure/Fonts
// (staged as loose files: DirectoriesToAlwaysStageAsUFS in DefaultGame.ini).
//
//   Body     VT323 (Peter Hull), a VT320 terminal face: labels, feeds, menus.
//   Display  Anton (Vernon Adams), a heavy condensed grotesque: rank letters, big numbers, titles.
//
// Both are SIL Open Font License 1.1 (commercial use allowed, may be bundled with the game, the
// font itself may not be sold on its own). Licence texts sit next to the TTFs (*-OFL.txt).
// The older in-house PressureTech TTFs are still in the folder for the 3D signs (Scripts/import_fonts.py).

#pragma once

#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

namespace PressureFontDetail
{
	/** VT323 draws small for its em size; this brings its capitals up to roughly the old font's height. */
	constexpr float BodyScale = 1.3f;

	inline const UFont* Load(const TCHAR* File)
	{
		// Wrapped in a UFont because canvas (HUD) text is silently skipped without a font object.
		UFont* Font = NewObject<UFont>();
		Font->AddToRoot();
		Font->FontCacheType = EFontCacheType::Runtime;
		Font->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(TEXT("Regular"),
			FPaths::ProjectContentDir() / TEXT("Pressure/Fonts") / File, EFontHinting::Auto, EFontLoadingPolicy::LazyLoad);
		return Font;
	}
}

/** HUD and menu text at a pixel size. bDisplay picks the heavy condensed face for big, punchy text. */
inline FSlateFontInfo PressureFont(float Size, bool bDisplay = false)
{
	static const UFont* const Body = PressureFontDetail::Load(TEXT("VT323-Regular.ttf"));
	static const UFont* const Display = PressureFontDetail::Load(TEXT("Anton-Regular.ttf"));
	return bDisplay ? FSlateFontInfo(Display, FMath::Max(1, FMath::RoundToInt(Size)))
		: FSlateFontInfo(Body, FMath::Max(1, FMath::RoundToInt(Size * PressureFontDetail::BodyScale)));
}
