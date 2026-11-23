// PRESSURE - in-game HUD drawn with the canvas (no widget assets needed).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PressureHUD.generated.h"

class UPressureGameUserSettings;

/**
 *  Draws the player's custom crosshair, a speedometer, the current movement state,
 *  the dash cooldown bar and an optional FPS counter. All of it follows the settings menu.
 */
UCLASS()
class PRESSURE_API APressureHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCrosshair(const FVector2D& Center, const UPressureGameUserSettings& Settings);
	void DrawMovementInfo(const FVector2D& Center, const UPressureGameUserSettings& Settings, float UIScale);
	void DrawFPS(float UIScale);

	float SmoothedFPS = 0.f;
};
