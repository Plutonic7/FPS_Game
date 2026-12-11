// PRESSURE - in-game HUD drawn with the canvas (no widget assets needed).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PressureCombo.h"
#include "PressureStyleMeter.h"
#include "PressureHUD.generated.h"

class APressureCharacter;
class APressureMapZone;
class APressureObjectiveMarker;
class UPressureGameUserSettings;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

/**
 *  ULTRAKILL-style layout at 1080p, scaled with screen height (1280x720 to 4K):
 *
 *   right          style meter: big rank letter, draining bar, feed of recent bonuses
 *   bottom left    status block: weapon and variant, health bar and number, dash charges, grapple
 *   centre         small crosshair (player settings) with a hit marker, notices and prompts below
 *   top right      speedometer and FPS, small, both toggled in Settings > Gameplay (testing aids)
 *   screen edges   red flash when you take damage, pulsing when health is low
 *
 *  Maps with objective markers or zones (the old reactor match) also get the objective strip,
 *  waypoints, minimap and zone banners; maps without them don't draw any of it.
 *  APressureShipHUD (the ship hub) reuses the protected panels.
 *
 *  `pressure.HudDemo 1` feeds scripted style bonuses and hit markers, for previews and screenshots.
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
	/** Flashes the hit marker. Call when one of your attacks damages something; bKill for the killing blow. */
	void ShowHitMarker(bool bKill = false);
	/** Style points for anything the movement combo doesn't see (kills, airshots...). Shows "+ NAME" in the feed. */
	void AddStyleBonus(const FString& Name, int32 Points, bool bHighlight = false);
	/** A short line under the crosshair, e.g. why a key did nothing. */
	void ShowNotice(const FString& InText);
	/** The storage locker's contents (opens and closes with E at the locker). */
	void ToggleStorage() { bStorageOpen = !bStorageOpen; }

	/** 0 = D ... FPressureStyleMeter::NumRanks - 1 = the top rank. */
	int32 GetStyleRank() const { return StyleMeter.Rank; }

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

	/** Per-frame setup and combo/style update. False = nothing can be drawn. */
	bool BeginFrame();

	// ---- panels shared with the ship
	/** The player's crosshair, plus the hit marker. */
	void DrawCrosshair(const FVector2D& Center, const UPressureGameUserSettings& Settings);
	/** Grapple-in-range brackets around the crosshair. */
	void DrawMovementInfo(const FVector2D& Center);
	/** The bottom-left status block (weapon, health, dash, grapple) and the damage flash. */
	void DrawVitals();
	/** Speedometer and FPS, if turned on. */
	void DrawTopRight(const UPressureGameUserSettings& Settings);
	/** The style meter. bAlwaysShow: draw it even with no style yet (at the training dummy). */
	void DrawComboMeter(const FVector2D& Center, bool bAlwaysShow);
	void DrawPrompts(const FVector2D& Center);
	// Folded into DrawVitals / DrawComboMeter; kept so APressureShipHUD compiles until the ship hub is removed.
	void DrawHeatReserve() {}
	void DrawAbilityStrip() {}
	void DrawWeaponCard() {}

	// ---- drawing helpers
	/** Text at a real pixel size. Align: 0 left, 1 centre, 2 right. bTitle: the heavy display face. */
	void Text(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align = 0, bool bTitle = false);
	FVector2D Measure(const FString& InText, float Size, bool bTitle = false) const;
	void Diamond(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& Edge);
	/** A dark plate with a hard accent bar down its left edge. */
	void Panel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Accent);
	float S(float V) const { return V * UIScale; }

	float UIScale = 1.f;
	float Time = 0.f;

private:
	// ---- match-only panels (maps with objective markers)
	bool HasObjectives() const { return Markers.Num() > 0; }
	void DrawNameplates();
	void DrawObjectiveStrip();
	void DrawBanner();
	void DrawMinimap();
	void DrawWaypoints();
	void DrawStorage(const FVector2D& Center);

	// ---- style, hits, damage
	void DrawHitMarker(const FVector2D& Center);
	void DrawDamageFlash(float HealthFraction);
	void DrawStyleFeed(float X, float Y, float W, float Alpha);
	void PushStyleLine(const FString& Name, bool bHighlight);
	void UpdateStyle(float DeltaTime);
	void UpdateHealth(float DeltaTime);
	void TickDemo();

	// ---- data
	void RefreshMapActors();
	void UpdateZone();
	void UpdateCombo(float DeltaTime);
	void ShowBanner(const FString& Title, const FString& Subtitle, const FLinearColor& Color, float Duration = 2.6f);

	// ---- more drawing helpers
	/** Text drawn around its anchor at a scale (for pops), with a hard offset shadow. */
	void BigText(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align, float Scale, float ShadowOffset);
	void Arc(const FVector2D& Center, float Radius, float StartDeg, float EndDeg, const FLinearColor& Color, float Thickness);
	void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color, bool bAdditive = false);
	void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color, bool bAdditive = false);
	/** Convex (or star-shaped around the first point) polygon, filled as a fan. */
	void Poly(const TArray<FVector2D>& Points, const FLinearColor& Color, bool bAdditive = false);
	void Outline(const TArray<FVector2D>& Points, const FLinearColor& Color, float Thickness);
	/** A parallelogram leaning right by Slant pixels. */
	void Slanted(float X, float Y, float W, float H, float Slant, const FLinearColor& Color, bool bAdditive = false);
	/** A horizontal bar filled with diagonal stripes. */
	void StripedBar(float X, float Y, float W, float H, float Fill, const FLinearColor& A, const FLinearColor& B, float Scroll);
	/** Soft additive glow around a rectangle. */
	void Glow(float X, float Y, float W, float H, const FLinearColor& Color, float Spread);
	/** A hollow rectangle with square corners. */
	void Frame(float X, float Y, float W, float H, const FLinearColor& Color, float Thickness);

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

	// Combo (the event source) and the style meter it feeds
	FPressureCombo Combo;
	bool bPrevSliding = false, bPrevWallRun = false, bPrevGrapple = false, bPrevMantle = false, bPrevBar = false, bPrevDash = false;
	int32 PrevJumpCount = 0;
	int32 SeenPushes = 0;
	int64 SeenPoints = 0;
	FPressureStyleMeter StyleMeter;
	float RankUpTime = -10.f;   // HUD Time of the last rank up (scale pop)
	float RankDownTime = -10.f; // and rank down (red flash)

	struct FStyleLine
	{
		FString Name;
		int32 Count = 1;
		float Time = 0.f;   // HUD Time of the last bump
		bool bHighlight = false;
	};
	TArray<FStyleLine> StyleFeed; // newest first

	// Hits and health
	float HitMarkerTime = -10.f;
	bool bHitMarkerKill = false;
	float LastHealth = -1.f;
	float HealthTrail = -1.f;    // lags behind health after a hit (the pale chunk on the bar)
	float DamageFlashTime = -10.f;

	// pressure.HudDemo
	float DemoNext = 0.f;
	int32 DemoStep = 0;

	FString Notice;
	float NoticeEnd = 0.f;
	bool bStorageOpen = false;
	float SmoothedFPS = 0.f;
};
