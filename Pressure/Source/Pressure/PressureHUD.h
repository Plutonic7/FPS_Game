// PRESSURE - in-game HUD drawn with the canvas (no widget assets needed).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PressureHUD.generated.h"

class UPressureGameUserSettings;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UFont;

/**
 *  Draws the player's custom crosshair, the stamina arc under it (one segment per dash charge), the
 *  grapple indicators, a speedometer and movement state, the health bar, a minimap in the bottom-left
 *  corner and an optional FPS counter. The crosshair, speedometer and FPS counter follow the settings menu.
 *
 *  Layout is designed at 1080p and scales with the screen height.
 */
UCLASS()
class PRESSURE_API APressureHUD : public AHUD
{
	GENERATED_BODY()

public:
	APressureHUD();
	virtual void DrawHUD() override;

	/** World width the minimap shows across (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapWorldSize = 3000.f;

	/** Size of the minimap on a 1080p screen (pixels). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapScreenSize = 240.f;

	/** How high above you the minimap camera sits (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapCameraHeight = 4000.f;

protected:
	virtual void BeginPlay() override;

private:
	void DrawCrosshair(const FVector2D& Center, const UPressureGameUserSettings& Settings);
	void DrawMovementInfo(const FVector2D& Center, const UPressureGameUserSettings& Settings, float UIScale);
	void DrawStaminaArc(const FVector2D& Center, float Charges, int32 MaxCharges, float UIScale);
	void DrawHealth(float UIScale);
	void DrawMinimap(float UIScale);
	void DrawFPS(float UIScale);

	/** Text with the engine's Roboto font at a real pixel size (crisp at any size, unlike scaling a bitmap font). */
	void DrawHUDText(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, bool bCentreX = false, bool bBold = true);
	FVector2D MeasureHUDText(const FString& Text, float Size, bool bBold = true) const;
	/** An arc of line segments around Center. Angles in degrees, 0 = right, 90 = down (screen space). */
	void DrawArc(const FVector2D& Center, float Radius, float StartDeg, float EndDeg, const FLinearColor& Color, float Thickness);

	UPROPERTY(Transient) TObjectPtr<UFont> HUDFont;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> MinimapCapture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> MinimapTarget;

	float SmoothedFPS = 0.f;
};
