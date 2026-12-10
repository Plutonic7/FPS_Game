// PRESSURE - in-game HUD drawn with the canvas (no widget assets needed).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PressureHUD.generated.h"

class APressureCharacter;
class APressureMapZone;
class APressureObjectiveMarker;
class UPressureGameUserSettings;
class UPressureMovementComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UFont;

/**
 *  The PRESSURE HUD ("Vesper Systems // Live Combat Link"). Layout at 1080p, scaled with screen height:
 *
 *   top centre     objective strip: phase, timer, team score, component diamonds (Phase 1) or the
 *                  5-checkpoint payload track (Phase 2). A DOOM-style banner flashes on zone change
 *                  and during the Reactor transformation.
 *   top right      FPS counter (optional).
 *   left           teammate cards (Deadzone co-op style) above the minimap.
 *   bottom left    minimap with objective diamonds and the current sector name under it,
 *                  then your vitals: hexagon portrait, health number + segmented bar, 5 hearts.
 *   bottom centre  HEAT (hot pink -> orange, framed, sparks as it fills) paired with a thin RESERVE
 *                  bar underneath, then the ability strip (weapons, equipment, dash, grapple, ultimate).
 *   bottom right   team bank and the weapon card (name, fusion level, big ammo count).
 *   centre         crosshair, stamina arc, grapple brackets; the LINK panel (DmC-style rank letter,
 *                  score x multiplier, a feed whose newest line is biggest) to the right of it;
 *                  the enemy scan card (STAGGER meter, hearts, next finisher) above-left when aiming
 *                  at another player; objective waypoints in the world.
 *
 *  Live data: health, dash charges, grapple cooldown, movement state, speed, zone, phase and
 *  objectives. Placeholders until the systems exist: HEAT and the LINK panel run on movement chains
 *  (dash, slide, wall run, grapple, mantle, monkey bar, double jump), RESERVE, ammo, team bank,
 *  STAGGER, hearts and teammates show fixed values.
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
	float MinimapWorldSize = 6000.f;

	/** Size of the minimap on a 1080p screen (pixels). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapScreenSize = 240.f;

	/** How high above you the minimap camera sits (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Minimap")
	float MinimapCameraHeight = 1200.f;

protected:
	virtual void BeginPlay() override;

private:
	// ---- panels
	void DrawCrosshair(const FVector2D& Center, const UPressureGameUserSettings& Settings);
	void DrawMovementInfo(const FVector2D& Center, const UPressureGameUserSettings& Settings);
	void DrawStaminaArc(const FVector2D& Center, float Charges, int32 MaxCharges);
	void DrawObjectiveStrip();
	void DrawBanner();
	void DrawTeamCards();
	void DrawMinimap();
	void DrawVitals();
	void DrawHeatReserve();
	void DrawAbilityStrip();
	void DrawWeaponCard();
	void DrawLinkPanel(const FVector2D& Center);
	void DrawEnemyScan(const FVector2D& Center);
	void DrawWaypoints();
	void DrawFPS();

	// ---- data
	void RefreshMapActors();
	void UpdateZone();
	void UpdateMovementChain(float DeltaTime);
	void AddChainMove(const FString& Name, int32 Points, const FLinearColor& Color);
	void ShowBanner(const FString& Title, const FString& Subtitle, const FLinearColor& Color, float Duration = 2.6f);

	// ---- drawing helpers
	/** Text with the engine's Roboto font at a real pixel size. Align: 0 left, 1 centre, 2 right. */
	void Text(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align = 0, bool bBold = true);
	FVector2D Measure(const FString& InText, float Size, bool bBold = true) const;
	void Arc(const FVector2D& Center, float Radius, float StartDeg, float EndDeg, const FLinearColor& Color, float Thickness);
	void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color, bool bAdditive = false);
	void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color, bool bAdditive = false);
	/** Convex (or star-shaped around the first point) polygon, filled as a fan. */
	void Poly(const TArray<FVector2D>& Points, const FLinearColor& Color, bool bAdditive = false);
	void Outline(const TArray<FVector2D>& Points, const FLinearColor& Color, float Thickness);
	/** A panel with the top-right and bottom-left corners cut at 45 degrees (the industrial frame). */
	void Panel(float X, float Y, float W, float H, float Cut, const FLinearColor& Fill, const FLinearColor& Edge);
	/** A parallelogram leaning right by Slant pixels. */
	void Slanted(float X, float Y, float W, float H, float Slant, const FLinearColor& Color, bool bAdditive = false);
	void Diamond(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& Edge);
	void Hexagon(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& Edge);
	void Heart(const FVector2D& C, float Size, const FLinearColor& Color);
	/** A horizontal bar filled with diagonal stripes (HEAT / RESERVE style). */
	void StripedBar(float X, float Y, float W, float H, float Fill, const FLinearColor& A, const FLinearColor& B, float Scroll);
	/** Soft additive glow around a rectangle. */
	void Glow(float X, float Y, float W, float H, const FLinearColor& Color, float Spread);

	float S(float V) const { return V * UIScale; }

	UPROPERTY(Transient) TObjectPtr<UFont> HUDFont;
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

	// Movement chain (placeholder for combo links)
	struct FChainMove { FString Name; int32 Points = 0; FLinearColor Color; float Age = 0.f; };
	TArray<FChainMove> ChainMoves;
	int32 ChainScore = 0;
	float ChainMultiplier = 1.f;
	float ChainIdle = 99.f;     // seconds since the last move
	float HeatDisplay = 0.f;    // 0..1
	TSet<FString> ChainKinds;
	bool bPrevSliding = false, bPrevWallRun = false, bPrevGrapple = false, bPrevMantle = false, bPrevBar = false, bPrevDash = false;
	int32 PrevJumpCount = 0;

	float UIScale = 1.f;
	float Time = 0.f;
	float SmoothedFPS = 0.f;
};
