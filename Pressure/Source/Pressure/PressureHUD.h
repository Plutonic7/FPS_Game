// PRESSURE - in-game HUD drawn with the canvas (no widget assets needed).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PressureCombo.h"
#include "PressureHUD.generated.h"

class APressureCharacter;
class APressureMapZone;
class APressureObjectiveMarker;
class UPressureGameUserSettings;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

/**
 *  Layout at 1080p, scaled with screen height:
 *
 *   top centre     objective strip and zone banner (match only)
 *   top right      speedometer, team bank, teammate cards (and FPS if enabled)
 *   bottom left    minimap (match only) and your vitals
 *   bottom centre  HEAT, RESERVE and the dash / grapple / ultimate slots
 *   bottom right   the weapon card: what you are really carrying, with yoyo ammo
 *   centre         crosshair, combo meter to the right, prompts below
 *
 *  APressureShipHUD (the ship hub) draws a subset of the same panels.
 *  Live data: health, class, items, ammo, dash, grapple, speed, zone, phase, objectives.
 *  Placeholders until the systems exist: HEAT (runs on the combo), RESERVE, hearts, team bank,
 *  STAGGER and teammates.
 */
UCLASS()
class PRESSURE_API APressureHUD : public AHUD
{
	GENERATED_BODY()

public:
	APressureHUD();
	virtual void DrawHUD() override;

	/** A hit on the training dummy, for the combo meter. bFinisher = the full three-punch chain. */
	void NotifyStrike(EPressureMove Move, const TCHAR* Name, bool bFinisher);
	/** A short line under the crosshair, e.g. why a key did nothing. */
	void ShowNotice(const FString& InText);
	/** The storage locker's contents (opens and closes with E at the locker). */
	void ToggleStorage() { bStorageOpen = !bStorageOpen; }

	/** World width the minimap shows across (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapWorldSize = 6000.f;

	/** Size of the minimap on a 1080p screen (pixels). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapScreenSize = 240.f;

	/** How high above you the minimap camera sits (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapCameraHeight = 1200.f;

protected:
	virtual void BeginPlay() override;
	/** False on the ship hub: no minimap, objectives or teammates there. */
	virtual bool IsMatchHUD() const { return true; }

	/** Per-frame setup and combo update. False = nothing can be drawn. */
	bool BeginFrame();

	// ---- panels shared with the ship
	void DrawCrosshair(const FVector2D& Center, const UPressureGameUserSettings& Settings);
	void DrawMovementInfo(const FVector2D& Center);
	void DrawVitals();
	void DrawHeatReserve();
	void DrawAbilityStrip();
	void DrawWeaponCard();
	void DrawTopRight(const UPressureGameUserSettings& Settings);
	/** bAlwaysShow: draw it even with no chain going (at the training dummy). */
	void DrawComboMeter(const FVector2D& Center, bool bAlwaysShow);
	void DrawPrompts(const FVector2D& Center);

	// ---- drawing helpers
	/** Text in the game font at a real pixel size. Align: 0 left, 1 centre, 2 right. bTitle: detailed weight. */
	void Text(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align = 0, bool bTitle = false);
	FVector2D Measure(const FString& InText, float Size, bool bTitle = false) const;
	void Diamond(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& Edge);
	/** A dark plate with a thin accent rule along its top. */
	void Panel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Accent);
	float S(float V) const { return V * UIScale; }

	float UIScale = 1.f;
	float Time = 0.f;

private:
	// ---- match-only panels
	void DrawEnemyScan(const FVector2D& Center);
	void DrawObjectiveStrip();
	void DrawBanner();
	void DrawMinimap();
	void DrawWaypoints();
	void DrawStaminaArc(const FVector2D& Center, float Charges, int32 MaxCharges);
	void DrawStorage(const FVector2D& Center);

	// ---- data
	void RefreshMapActors();
	void UpdateZone();
	void UpdateCombo(float DeltaTime);
	void ShowBanner(const FString& Title, const FString& Subtitle, const FLinearColor& Color, float Duration = 2.6f);

	// ---- more drawing helpers
	void Arc(const FVector2D& Center, float Radius, float StartDeg, float EndDeg, const FLinearColor& Color, float Thickness);
	void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color, bool bAdditive = false);
	void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color, bool bAdditive = false);
	/** Convex (or star-shaped around the first point) polygon, filled as a fan. */
	void Poly(const TArray<FVector2D>& Points, const FLinearColor& Color, bool bAdditive = false);
	void Outline(const TArray<FVector2D>& Points, const FLinearColor& Color, float Thickness);
	/** A parallelogram leaning right by Slant pixels. */
	void Slanted(float X, float Y, float W, float H, float Slant, const FLinearColor& Color, bool bAdditive = false);
	void Hexagon(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& Edge);
	void Heart(const FVector2D& C, float Size, const FLinearColor& Color);
	/** A horizontal bar filled with diagonal stripes. */
	void StripedBar(float X, float Y, float W, float H, float Fill, const FLinearColor& A, const FLinearColor& B, float Scroll);
	/** Soft additive glow around a rectangle. */
	void Glow(float X, float Y, float W, float H, const FLinearColor& Color, float Spread);

	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> MinimapCapture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> MinimapTarget;

	TArray<TWeakObjectPtr<APressureMapZone>> Zones;
	TArray<TWeakObjectPtr<APressureObjectiveMarker>> Markers;
	TWeakObjectPtr<APressureMapZone> CurrentZone;
	double LastMapRefresh = -100.0;

	// Banner
	FString BannerTitle, BannerSubtitle;
	FLinearColor BannerColor = FLinearColor::White;
	float BannerTime = 0.f, BannerDuration = 0.f;
	int32 LastPhase = 1;
	bool bWasTransforming = false;

	// Combo
	FPressureCombo Combo;
	float HeatDisplay = 0.f;    // 0..1
	bool bPrevSliding = false, bPrevWallRun = false, bPrevGrapple = false, bPrevMantle = false, bPrevBar = false, bPrevDash = false;
	int32 PrevJumpCount = 0;

	FString Notice;
	float NoticeEnd = 0.f;
	bool bStorageOpen = false;
	float SmoothedFPS = 0.f;
};
