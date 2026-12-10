// PRESSURE - the HUD palette, shared by the HUD source files.

#pragma once

#include "CoreMinimal.h"

namespace PressureHUDStyle
{
	inline const FLinearColor HudPanelBg(0.006f, 0.008f, 0.014f, 0.68f);
	inline const FLinearColor HudEdge(0.55f, 0.85f, 1.f, 0.6f);
	inline const FLinearColor HudEdgeDim(0.55f, 0.75f, 0.95f, 0.22f);
	inline const FLinearColor HudLabel(0.55f, 0.63f, 0.74f, 0.95f);
	inline const FLinearColor HudWhite(0.94f, 0.96f, 1.f, 1.f);
	inline const FLinearColor HudDim(1.f, 1.f, 1.f, 0.12f);
	inline const FLinearColor HudCyan(0.25f, 0.85f, 1.f, 1.f);
	inline const FLinearColor HudRed(0.85f, 0.04f, 0.03f, 1.f);
	inline const FLinearColor HudHeatPink(1.f, 0.12f, 0.52f, 1.f);
	inline const FLinearColor HudHeatOrange(1.f, 0.55f, 0.08f, 1.f);
	inline const FLinearColor HudReserve(0.18f, 0.7f, 1.f, 1.f);
	inline const FLinearColor HudWest(0.2f, 0.75f, 1.f, 1.f);
	inline const FLinearColor HudEast(1.f, 0.24f, 0.3f, 1.f);
	inline const FLinearColor HudGold(1.f, 0.78f, 0.2f, 1.f);
	inline const FLinearColor HudHostile(1.f, 0.28f, 0.26f, 1.f);
	inline const FLinearColor HudPurple(0.72f, 0.35f, 1.f, 1.f);

	inline FLinearColor HudWithAlpha(FLinearColor C, float A) { C.A = A; return C; }
}
