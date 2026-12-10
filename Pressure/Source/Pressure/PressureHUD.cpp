// PRESSURE - in-game HUD. See the class comment in PressureHUD.h for the layout.

#include "PressureHUD.h"
#include "PressureHUDStyle.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "UI/PressureFont.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "Misc/App.h"
#include "PressureCharacter.h"
#include "PressureGameUserSettings.h"
#include "PressureMapMarkers.h"
#include "PressureMatchSubsystem.h"
#include "PressureMovementComponent.h"
#include "RenderUtils.h"
#include "Rendering/SlateRenderer.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	FString HudClock(float Seconds)
	{
		const int32 T = FMath::Max(0, FMath::CeilToInt(Seconds));
		return FString::Printf(TEXT("%02d:%02d"), T / 60, T % 60);
	}
}
using namespace PressureHUDStyle;

APressureHUD::APressureHUD()
{
}

void APressureHUD::BeginPlay()
{
	Super::BeginPlay();
	if (!IsMatchHUD())
	{
		return;
	}

	// Minimap: an orthographic camera above you rendering base colour only (unlit, so the dark
	// reactor stays readable), into a small texture that DrawMinimap puts on screen.
	MinimapTarget = NewObject<UTextureRenderTarget2D>(this);
	MinimapTarget->ClearColor = FLinearColor(0.01f, 0.015f, 0.03f, 1.f);
	MinimapTarget->InitAutoFormat(256, 256);
	MinimapTarget->UpdateResourceImmediate(true);

	MinimapCapture = NewObject<USceneCaptureComponent2D>(this, TEXT("MinimapCapture"));
	MinimapCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	MinimapCapture->OrthoWidth = MinimapWorldSize;
	MinimapCapture->CaptureSource = ESceneCaptureSource::SCS_BaseColor;
	MinimapCapture->TextureTarget = MinimapTarget;
	MinimapCapture->bCaptureEveryFrame = true;
	MinimapCapture->bCaptureOnMovement = false;
	MinimapCapture->bAlwaysPersistRenderingState = true;
	MinimapCapture->ShowFlags.SetFog(false);
	MinimapCapture->ShowFlags.SetVolumetricFog(false);
	MinimapCapture->ShowFlags.SetMotionBlur(false);
	MinimapCapture->ShowFlags.SetTranslucency(false);
	MinimapCapture->RegisterComponent();

	RefreshMapActors();
	if (!Markers.IsEmpty())
	{
		ShowBanner(TEXT("PHASE 1"), TEXT("COLLECT 3 REACTOR COMPONENTS AND ACTIVATE THE CORE"), HudHeatOrange, 3.5f);
	}
}

// ======================================================================== frame

bool APressureHUD::BeginFrame()
{
	if (!Canvas || !UPressureGameUserSettings::Get())
	{
		return false;
	}
	const float DeltaTime = FApp::GetDeltaTime();
	Time += DeltaTime;
	UIScale = Canvas->ClipY / 1080.f;
	UpdateCombo(DeltaTime);
	return true;
}

void APressureHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!BeginFrame())
	{
		return;
	}
	const UPressureGameUserSettings& Settings = *UPressureGameUserSettings::Get();
	const FVector2D Center(FMath::RoundToFloat(Canvas->ClipX * 0.5f), FMath::RoundToFloat(Canvas->ClipY * 0.5f));

	if (GetWorld()->GetTimeSeconds() - LastMapRefresh > 2.0)
	{
		RefreshMapActors();
	}
	UpdateZone();

	// Phase change banners. A map with no objective markers is a plain arena with no phases to announce.
	if (const UPressureMatchSubsystem* Match = Markers.IsEmpty() ? nullptr : UPressureMatchSubsystem::Get(this))
	{
		if (Match->IsTransforming() && !bWasTransforming)
		{
			ShowBanner(TEXT("REACTOR ONLINE"), TEXT("GROUND FLOOR UNSEALING"), HudHeatOrange, 4.f);
		}
		else if (!Match->IsTransforming() && Match->GetPhase() != LastPhase)
		{
			if (Match->GetPhase() == 2)
			{
				ShowBanner(TEXT("PHASE 2"), TEXT("ESCORT THE PAYLOAD THROUGH 5 CHECKPOINTS"), HudCyan, 3.5f);
			}
			else
			{
				ShowBanner(TEXT("PHASE 1"), TEXT("COLLECT 3 REACTOR COMPONENTS"), HudHeatOrange, 3.f);
			}
			LastPhase = Match->GetPhase();
		}
		bWasTransforming = Match->IsTransforming();
	}

	// World-space first, so panels sit on top.
	DrawWaypoints();

	DrawCrosshair(Center, Settings);
	DrawMovementInfo(Center);
	DrawEnemyScan(Center);
	DrawComboMeter(Center, false);

	DrawObjectiveStrip();
	DrawTopRight(Settings);
	DrawMinimap();
	DrawVitals();
	DrawHeatReserve();
	DrawAbilityStrip();
	DrawWeaponCard();
	DrawPrompts(Center);
	DrawBanner();
}

// ======================================================================== data

void APressureHUD::RefreshMapActors()
{
	LastMapRefresh = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	Zones.Reset();
	Markers.Reset();
	for (TActorIterator<APressureMapZone> It(GetWorld()); It; ++It) { Zones.Add(*It); }
	for (TActorIterator<APressureObjectiveMarker> It(GetWorld()); It; ++It) { Markers.Add(*It); }

	// Roofs and trusses tagged MinimapHide don't block the overhead minimap camera.
	if (MinimapCapture)
	{
		MinimapCapture->HiddenActors.Reset();
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(TEXT("MinimapHide")))
			{
				MinimapCapture->HiddenActors.Add(*It);
			}
		}
	}
}

void APressureHUD::UpdateZone()
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn)
	{
		return;
	}
	const FVector Loc = Pawn->GetActorLocation();
	APressureMapZone* Best = nullptr;
	for (const TWeakObjectPtr<APressureMapZone>& Weak : Zones)
	{
		APressureMapZone* Z = Weak.Get();
		if (Z && Z->Contains(Loc) && (!Best || Z->GetVolume() < Best->GetVolume()))
		{
			Best = Z;
		}
	}
	if (Best && Best != CurrentZone.Get())
	{
		// Skip the banner during the opening phase banner.
		if (CurrentZone.IsValid() || Time > 3.5f)
		{
			if (Time > 3.5f)
			{
				ShowBanner(Best->ZoneName, Best->SectorCode + TEXT("  //  ") + Best->Level, Best->ThemeColor, 2.2f);
			}
		}
		CurrentZone = Best;
	}
}

void APressureHUD::ShowBanner(const FString& Title, const FString& Subtitle, const FLinearColor& Color, float Duration)
{
	BannerTitle = Title;
	BannerSubtitle = Subtitle;
	BannerColor = Color;
	BannerTime = 0.f;
	BannerDuration = Duration;
}

// ======================================================================== drawing helpers

void APressureHUD::Arc(const FVector2D& Center, float Radius, float StartDeg, float EndDeg, const FLinearColor& Color, float Thickness)
{
	const int32 Segments = FMath::Max(2, FMath::CeilToInt(FMath::Abs(EndDeg - StartDeg) / 4.f));
	FVector2D Prev = Center + Radius * FVector2D(FMath::Cos(FMath::DegreesToRadians(StartDeg)), FMath::Sin(FMath::DegreesToRadians(StartDeg)));
	for (int32 i = 1; i <= Segments; ++i)
	{
		const float Deg = FMath::Lerp(StartDeg, EndDeg, static_cast<float>(i) / Segments);
		const FVector2D P = Center + Radius * FVector2D(FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg)));
		DrawLine(Prev.X, Prev.Y, P.X, P.Y, Color, Thickness);
		Prev = P;
	}
}

void APressureHUD::Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color, bool bAdditive)
{
	if (!Canvas || Color.A <= 0.005f)
	{
		return;
	}
	FCanvasTriangleItem Item(A, B, C, GWhiteTexture);
	Item.SetColor(Color);
	Item.BlendMode = bAdditive ? SE_BLEND_Additive : SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void APressureHUD::Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color, bool bAdditive)
{
	Tri(A, B, C, Color, bAdditive);
	Tri(A, C, D, Color, bAdditive);
}

void APressureHUD::Poly(const TArray<FVector2D>& Points, const FLinearColor& Color, bool bAdditive)
{
	for (int32 i = 1; i + 1 < Points.Num(); ++i)
	{
		Tri(Points[0], Points[i], Points[i + 1], Color, bAdditive);
	}
}

void APressureHUD::Outline(const TArray<FVector2D>& Points, const FLinearColor& Color, float Thickness)
{
	for (int32 i = 0; i < Points.Num(); ++i)
	{
		const FVector2D& A = Points[i];
		const FVector2D& B = Points[(i + 1) % Points.Num()];
		DrawLine(A.X, A.Y, B.X, B.Y, Color, Thickness);
	}
}

void APressureHUD::Slanted(float X, float Y, float W, float H, float Slant, const FLinearColor& Color, bool bAdditive)
{
	Quad(FVector2D(X + Slant, Y), FVector2D(X + W + Slant, Y), FVector2D(X + W, Y + H), FVector2D(X, Y + H), Color, bAdditive);
}

void APressureHUD::Diamond(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& EdgeColor)
{
	const TArray<FVector2D> P = {C + FVector2D(0, -R), C + FVector2D(R, 0), C + FVector2D(0, R), C + FVector2D(-R, 0)};
	Poly(P, Fill);
	if (EdgeColor.A > 0.f)
	{
		Outline(P, EdgeColor, FMath::Max(1.f, S(1.5f)));
	}
}

void APressureHUD::Hexagon(const FVector2D& C, float R, const FLinearColor& Fill, const FLinearColor& EdgeColor)
{
	TArray<FVector2D> P;
	for (int32 i = 0; i < 6; ++i)
	{
		const float A = FMath::DegreesToRadians(60.f * i - 90.f);
		P.Add(C + R * FVector2D(FMath::Cos(A), FMath::Sin(A)));
	}
	Poly(P, Fill);
	if (EdgeColor.A > 0.f)
	{
		Outline(P, EdgeColor, FMath::Max(1.f, S(2.f)));
	}
}

void APressureHUD::Heart(const FVector2D& C, float Size, const FLinearColor& Color)
{
	// The classic parametric heart, filled as a fan from a point inside it.
	TArray<FVector2D> P;
	P.Add(C + FVector2D(0.f, Size * 0.1f));
	constexpr int32 N = 28;
	for (int32 i = 0; i <= N; ++i)
	{
		const float T = 2.f * PI * i / N;
		const float HX = 16.f * FMath::Pow(FMath::Sin(T), 3.f);
		const float HY = 13.f * FMath::Cos(T) - 5.f * FMath::Cos(2.f * T) - 2.f * FMath::Cos(3.f * T) - FMath::Cos(4.f * T);
		P.Add(C + FVector2D(HX, -HY) * (Size / 17.f));
	}
	Poly(P, Color);
}

void APressureHUD::StripedBar(float X, float Y, float W, float H, float Fill, const FLinearColor& A, const FLinearColor& B, float Scroll)
{
	Fill = FMath::Clamp(Fill, 0.f, 1.f);
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.06f), X, Y, W, H);
	if (Fill <= 0.f)
	{
		return;
	}
	const float FillW = W * Fill;
	// Base gradient: A at the left fading into B at the head.
	constexpr int32 Steps = 12;
	for (int32 i = 0; i < Steps; ++i)
	{
		const float T0 = static_cast<float>(i) / Steps;
		const FLinearColor C = FMath::Lerp(A, B, T0 * Fill);
		DrawRect(C, X + FillW * T0, Y, FillW / Steps + 0.5f, H);
	}
	// Diagonal dark stripes, scrolling.
	const float Pitch = FMath::Max(6.f, H * 1.1f);
	const float Offset = FMath::Fmod(Scroll, Pitch);
	for (float SX = X - Pitch + Offset; SX < X + FillW; SX += Pitch)
	{
		const float X0 = FMath::Max(X, SX);
		const float X1 = FMath::Min(X + FillW, SX + Pitch * 0.45f);
		if (X1 > X0)
		{
			// Clip the slant at the bar ends by simply using a parallelogram inside the fill.
			const float Lean = FMath::Min(H * 0.6f, X1 - X0);
			Quad(FVector2D(X0 + Lean, Y), FVector2D(X1, Y), FVector2D(X1 - Lean, Y + H), FVector2D(X0, Y + H), FLinearColor(0.f, 0.f, 0.f, 0.28f));
		}
	}
	// Bright head line.
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.9f), X + FillW - FMath::Max(1.f, S(2.f)), Y, FMath::Max(1.f, S(2.f)), H);
}

void APressureHUD::Glow(float X, float Y, float W, float H, const FLinearColor& Color, float Spread)
{
	constexpr int32 GlowLayers = 5;
	for (int32 i = 1; i <= GlowLayers; ++i)
	{
		const float E = Spread * i / GlowLayers;
		const float K = Color.A / (GlowLayers + 1); // additive ignores alpha: premultiply
		FCanvasTileItem Tile(FVector2D(X - E, Y - E), FVector2D(W + 2.f * E, H + 2.f * E), FLinearColor(Color.R * K, Color.G * K, Color.B * K, 1.f));
		Tile.BlendMode = SE_BLEND_Additive;
		Canvas->DrawItem(Tile);
	}
}

// ======================================================================== centre

void APressureHUD::DrawCrosshair(const FVector2D& Center, const UPressureGameUserSettings& Settings)
{
	const FLinearColor Color = Settings.GetCrosshairColor();
	const FLinearColor OutlineColor(0.f, 0.f, 0.f, Color.A);
	const float Size = FMath::RoundToFloat(Settings.CrosshairSize);
	const float Thick = FMath::Max(1.f, FMath::RoundToFloat(Settings.CrosshairThickness));
	const float Gap = FMath::RoundToFloat(Settings.CrosshairGap);
	const EPressureCrosshairStyle Style = static_cast<EPressureCrosshairStyle>(Settings.CrosshairStyle);

	if (Style == EPressureCrosshairStyle::Circle)
	{
		const float Radius = Gap + Size * 0.5f;
		constexpr int32 Segments = 32;
		for (int32 Pass = Settings.bCrosshairOutline ? 0 : 1; Pass < 2; ++Pass)
		{
			const FLinearColor& LineColor = Pass == 0 ? OutlineColor : Color;
			const float LineThickness = Pass == 0 ? Thick + 2.f : Thick;
			for (int32 i = 0; i < Segments; ++i)
			{
				const float A0 = 2.f * PI * i / Segments;
				const float A1 = 2.f * PI * (i + 1) / Segments;
				DrawLine(Center.X + Radius * FMath::Cos(A0), Center.Y + Radius * FMath::Sin(A0),
				         Center.X + Radius * FMath::Cos(A1), Center.Y + Radius * FMath::Sin(A1), LineColor, LineThickness);
			}
		}
		return;
	}

	// Every other style is made of rectangles: collect them, then draw all outlines before all
	// fills so outlines never cover a neighbouring bar.
	TArray<FBox2D, TInlineAllocator<5>> Rects;
	const float HalfThick = FMath::FloorToFloat(Thick * 0.5f);
	const bool bHasCross = Style == EPressureCrosshairStyle::Cross || Style == EPressureCrosshairStyle::CrossAndDot || Style == EPressureCrosshairStyle::TShape;
	if (bHasCross)
	{
		const float Y0 = Center.Y - HalfThick;
		const float X0 = Center.X - HalfThick;
		Rects.Add(FBox2D(FVector2D(Center.X - Gap - Size, Y0), FVector2D(Center.X - Gap, Y0 + Thick)));   // left
		Rects.Add(FBox2D(FVector2D(Center.X + Gap, Y0), FVector2D(Center.X + Gap + Size, Y0 + Thick)));   // right
		Rects.Add(FBox2D(FVector2D(X0, Center.Y + Gap), FVector2D(X0 + Thick, Center.Y + Gap + Size)));   // bottom
		if (Style != EPressureCrosshairStyle::TShape)
		{
			Rects.Add(FBox2D(FVector2D(X0, Center.Y - Gap - Size), FVector2D(X0 + Thick, Center.Y - Gap))); // top
		}
	}
	if (Style == EPressureCrosshairStyle::Dot || Style == EPressureCrosshairStyle::CrossAndDot)
	{
		const float DotSize = Style == EPressureCrosshairStyle::Dot ? FMath::Max(2.f, Thick * 2.f) : Thick;
		const float Half = FMath::FloorToFloat(DotSize * 0.5f);
		Rects.Add(FBox2D(FVector2D(Center.X - Half, Center.Y - Half), FVector2D(Center.X - Half + DotSize, Center.Y - Half + DotSize)));
	}

	if (Settings.bCrosshairOutline)
	{
		for (const FBox2D& R : Rects)
		{
			DrawRect(OutlineColor, R.Min.X - 1.f, R.Min.Y - 1.f, R.GetSize().X + 2.f, R.GetSize().Y + 2.f);
		}
	}
	for (const FBox2D& R : Rects)
	{
		DrawRect(Color, R.Min.X, R.Min.Y, R.GetSize().X, R.GetSize().Y);
	}
}

void APressureHUD::DrawStaminaArc(const FVector2D& Center, float Charges, int32 MaxCharges)
{
	// The arc spans 100 degrees centred straight down, one segment per charge. Ready charges are
	// bright, the refilling one dimmer. The whole arc fades back when you're full.
	if (MaxCharges <= 0)
	{
		return;
	}
	const float Radius = S(34.f);
	const float Thickness = FMath::Max(2.f, S(4.f));
	constexpr float Span = 100.f;
	constexpr float Gap = 6.f;
	const float Left = 90.f + Span * 0.5f;
	const float SegmentSpan = (Span - Gap * (MaxCharges - 1)) / MaxCharges;
	const bool bFull = Charges >= MaxCharges - KINDA_SMALL_NUMBER;
	const float Alpha = bFull ? 0.45f : 0.95f;

	for (int32 i = 0; i < MaxCharges; ++i)
	{
		const float Start = Left - i * (SegmentSpan + Gap);
		const float End = Start - SegmentSpan;
		Arc(Center, Radius, Start, End, FLinearColor(1.f, 1.f, 1.f, 0.15f), Thickness);

		const float Fill = FMath::Clamp(Charges - i, 0.f, 1.f);
		if (Fill > 0.f)
		{
			const bool bReady = Fill >= 1.f;
			FLinearColor C = bReady ? HudCyan : FLinearColor(0.5f, 0.6f, 0.7f, 1.f);
			C.A = bReady ? Alpha : 0.7f;
			Arc(Center, Radius, Start, Start - SegmentSpan * Fill, C, Thickness);
		}
	}
}

void APressureHUD::DrawEnemyScan(const FVector2D& Center)
{
	APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = GetOwningPawn();
	if (!PC || !Pawn)
	{
		return;
	}
	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector ViewDir = ViewRot.Vector();

	// Nameplates over other players (no teams yet, so everyone reads as hostile).
	for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It)
	{
		if (*It == Pawn)
		{
			continue;
		}
		const FVector Head = It->GetActorLocation() + FVector(0.f, 0.f, 120.f);
		if (FVector::DotProduct(Head - ViewLoc, ViewDir) <= 0.f || FVector::Dist(Head, ViewLoc) > 6000.f)
		{
			continue;
		}
		const FVector P = Project(Head, false);
		const FString Name = It->GetPlayerState() ? It->GetPlayerState()->GetPlayerName().Left(14).ToUpper() : TEXT("HOSTILE");
		Diamond(FVector2D(P.X, P.Y - S(6.f)), S(5.f), HudHostile, FLinearColor::Transparent);
		Text(Name, P.X, P.Y - S(30.f), S(12.f), HudHostile, 1);
		const float Frac = It->GetMaxHealth() > 0.f ? It->GetHealth() / It->GetMaxHealth() : 1.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), P.X - S(30.f), P.Y - S(15.f), S(60.f), S(4.f));
		DrawRect(HudHostile, P.X - S(30.f), P.Y - S(15.f), S(60.f) * Frac, S(4.f));
	}

	// Scan card for whoever is under the crosshair.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PressureHUDScan), false, Pawn);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, ViewLoc + ViewDir * 8000.f, ECC_Visibility, Params))
	{
		return;
	}
	const APressureCharacter* Target = Cast<APressureCharacter>(Hit.GetActor());
	if (!Target)
	{
		return;
	}
	const float X = Center.X - S(400.f);
	const float Y = Center.Y - S(190.f);
	const float W = S(250.f);
	const float H = S(132.f);
	Panel(X, Y, W, H, HudPanelBg, HudHostile);
	Text(TEXT("TARGET"), X + S(12.f), Y + S(8.f), S(10.f), HudWithAlpha(HudHostile, 0.9f));
	const FString Name = Target->GetPlayerState() ? Target->GetPlayerState()->GetPlayerName().Left(14).ToUpper() : TEXT("UNKNOWN");
	Text(Name, X + S(12.f), Y + S(20.f), S(24.f), HudWhite);
	Text(FString::Printf(TEXT("RANGE %.1fM"), Hit.Distance / 100.f), X + W - S(12.f), Y + S(28.f), S(11.f), HudLabel, 2);

	// STAGGER: a segmented mechanical meter (placeholder 0 until STAGGER exists).
	const float Stagger = 0.f;
	Text(TEXT("STAGGER"), X + S(12.f), Y + S(56.f), S(10.f), HudLabel);
	Text(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Stagger * 100.f)), X + W - S(12.f), Y + S(56.f), S(10.f), HudLabel, 2);
	constexpr int32 Segs = 12;
	const float SegW = (W - S(24.f) - S(3.f) * (Segs - 1)) / Segs;
	for (int32 i = 0; i < Segs; ++i)
	{
		const bool bOn = (i + 1) <= FMath::RoundToInt(Stagger * Segs);
		Slanted(X + S(12.f) + i * (SegW + S(3.f)), Y + S(72.f), SegW - S(3.f), S(8.f), S(3.f), bOn ? HudHeatOrange : HudDim);
	}

	// Hearts and the finisher the next heart needs (Plan.md, Hearts & finisher requirements).
	for (int32 i = 0; i < 5; ++i)
	{
		Heart(FVector2D(X + S(20.f) + i * S(20.f), Y + S(100.f)), S(7.f), HudHostile);
	}
	Text(TEXT("NEXT FINISH: C+ COMBO"), X + W - S(12.f), Y + S(93.f), S(10.f), HudGold, 2);
}

void APressureHUD::DrawWaypoints()
{
	APlayerController* PC = GetOwningPlayerController();
	const UPressureMatchSubsystem* Match = UPressureMatchSubsystem::Get(this);
	if (!PC || !Match)
	{
		return;
	}
	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector ViewDir = ViewRot.Vector();
	const FVector2D ScreenCentre(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	const FVector2D Bounds(Canvas->ClipX * 0.5f - S(70.f), Canvas->ClipY * 0.5f - S(90.f));

	for (const TWeakObjectPtr<APressureObjectiveMarker>& Weak : Markers)
	{
		const APressureObjectiveMarker* M = Weak.Get();
		if (!M || (M->Phase != 0 && M->Phase != Match->GetPhase()))
		{
			continue;
		}
		const FString Code = M->GetCodeFor(Match->AttackingSide);
		if (Code.IsEmpty())
		{
			continue;
		}
		const FVector Loc = M->GetActorLocation();
		const float Dist = FVector::Dist(Loc, ViewLoc) / 100.f;
		const bool bBehind = FVector::DotProduct(Loc - ViewLoc, ViewDir) <= 0.f;
		FVector2D P;
		if (!bBehind)
		{
			const FVector Proj = Project(Loc, false);
			P = FVector2D(Proj.X, Proj.Y);
		}
		else
		{
			// Behind you: mirror the direction so the marker hugs the screen edge on the correct side.
			const FVector Local = ViewRot.UnrotateVector(Loc - ViewLoc);
			P = ScreenCentre + FVector2D(Local.Y, -Local.Z).GetSafeNormal() * Bounds.Size();
		}
		// Keep it on screen.
		const FVector2D Off = P - ScreenCentre;
		const float Scale = FMath::Max(FMath::Abs(Off.X) / Bounds.X, FMath::Abs(Off.Y) / Bounds.Y);
		const bool bClamped = bBehind || Scale > 1.f;
		if (Scale > 1.f)
		{
			P = ScreenCentre + Off / Scale;
		}
		// Fade when right on top of it, and near the crosshair so it doesn't hide targets.
		const float NearFade = FMath::Clamp((Dist - 4.f) / 6.f, 0.25f, 1.f);
		const float CentreFade = bClamped ? 1.f : FMath::Clamp((Off.Size() - S(40.f)) / S(80.f), 0.35f, 1.f);
		const float A = NearFade * CentreFade;

		const float R = S(15.f);
		Glow(P.X - R * 0.5f, P.Y - R * 0.5f, R, R, HudWithAlpha(M->Color, 0.35f * A), S(10.f));
		Diamond(P, R, HudWithAlpha(HudPanelBg, 0.8f * A), HudWithAlpha(M->Color, A));
		Diamond(P, R * 0.55f, HudWithAlpha(M->Color, 0.35f * A), FLinearColor::Transparent);
		Text(Code, P.X, P.Y - S(8.f), S(11.f), HudWithAlpha(HudWhite, A), 1);
		FString WaypointLabel = M->Label;
		if (WaypointLabel.IsEmpty())
		{
			WaypointLabel = Code == TEXT("CP1") ? TEXT("DEPARTURE") : Code == TEXT("CP2") ? TEXT("MIDWAY APPROACH") : Code == TEXT("CP3") ? TEXT("REACTOR EVENT")
				: Code == TEXT("CP4") ? TEXT("FINAL APPROACH") : TEXT("ENEMY CORE");
		}
		if (!bClamped)
		{
			Text(WaypointLabel, P.X, P.Y + R + S(4.f), S(10.f), HudWithAlpha(M->Color, 0.9f * A), 1);
		}
		Text(FString::Printf(TEXT("%dm"), FMath::RoundToInt(Dist)), P.X, P.Y + R + S(bClamped ? 4.f : 17.f), S(11.f), HudWithAlpha(HudWhite, 0.85f * A), 1);
	}
}

// ======================================================================== top

void APressureHUD::DrawObjectiveStrip()
{
	const UPressureMatchSubsystem* Match = UPressureMatchSubsystem::Get(this);
	const int32 Phase = Match ? Match->GetPhase() : 1;
	const bool bTransforming = Match && Match->IsTransforming();
	const bool bArena = Markers.IsEmpty();

	const float W = S(600.f);
	const float H = S(78.f);
	const float X = Canvas->ClipX * 0.5f - W * 0.5f;
	const float Y = S(16.f);
	const FLinearColor Accent = bTransforming ? HudHeatOrange : (Phase == 1 ? HudHeatOrange : HudCyan);

	// Score wings in team colours.
	const float WingW = S(86.f);
	Slanted(X - WingW + S(8.f), Y + S(8.f), WingW, S(44.f), -S(10.f), HudWithAlpha(HudWest, 0.22f));
	Slanted(X + W - S(8.f), Y + S(8.f), WingW, S(44.f), S(10.f), HudWithAlpha(HudEast, 0.22f));
	DrawRect(HudWest, X - WingW + S(4.f), Y + S(8.f), S(3.f), S(44.f));
	DrawRect(HudEast, X + W + WingW - S(7.f), Y + S(8.f), S(3.f), S(44.f));
	const int32 WestScore = Match ? (Phase == 1 ? Match->ComponentsWest : (Match->AttackingSide > 0 ? Match->CheckpointsCleared : 0)) : 0;
	const int32 EastScore = Match ? (Phase == 1 ? Match->ComponentsEast : (Match->AttackingSide < 0 ? Match->CheckpointsCleared : 0)) : 0;
	Text(TEXT("WEST"), X - WingW * 0.5f + S(4.f), Y + S(10.f), S(10.f), HudWest, 1);
	Text(FString::FromInt(WestScore), X - WingW * 0.5f + S(4.f), Y + S(20.f), S(24.f), HudWhite, 1);
	Text(TEXT("EAST"), X + W + WingW * 0.5f - S(4.f), Y + S(10.f), S(10.f), HudEast, 1);
	Text(FString::FromInt(EastScore), X + W + WingW * 0.5f - S(4.f), Y + S(20.f), S(24.f), HudWhite, 1);

	Panel(X, Y, W, H, HudPanelBg, Accent);
	DrawRect(HudWithAlpha(Accent, 0.9f), X + S(14.f), Y + H - S(2.f), W - S(28.f), S(2.f));

	const FString Title = bArena ? TEXT("ARENA")
		: bTransforming ? TEXT("REACTOR TRANSFORMATION")
		: (Phase == 1 ? TEXT("PHASE 1  ·  UPPER FLOOR") : TEXT("PHASE 2  ·  GROUND FLOOR"));
	const float Flash = bTransforming ? 0.6f + 0.4f * FMath::Sin(Time * 14.f) : 1.f;
	Text(Title, X + W * 0.5f, Y + S(17.f), S(19.f), HudWithAlpha(HudWhite, Flash), 1);

	// Timer tab.
	// Arena: the clock counts up, there is no match length yet.
	const float Clock = !Match ? 0.f : bArena ? Match->GetPhaseElapsed() : Match->GetPhaseDuration() - Match->GetPhaseElapsed();
	Text(HudClock(Clock), X + W - S(20.f), Y + S(19.f), S(16.f), HudWithAlpha(Accent, 0.95f), 2);

	if (bArena)
	{
		return;
	}

	const float RowY = Y + S(50.f);
	if (bTransforming)
	{
		const float T = Match->GetTransformAlpha();
		StripedBar(X + S(40.f), RowY, W - S(80.f), S(8.f), T, HudHeatPink, HudHeatOrange, Time * S(40.f));
		Text(TEXT("GROUND FLOOR UNSEALING"), X + W * 0.5f, RowY + S(10.f), S(9.f), HudLabel, 1);
		return;
	}
	if (Phase == 1)
	{
		// Three component diamonds and the instruction.
		const int32 Have = Match ? FMath::Max(Match->ComponentsWest, Match->ComponentsEast) : 0;
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector2D C(X + S(48.f) + i * S(34.f), RowY + S(6.f));
			const bool bHave = i < Have;
			Diamond(C, S(11.f), bHave ? HudWithAlpha(HudPurple, 0.9f) : HudWithAlpha(HudPanelBg, 0.9f), HudWithAlpha(HudPurple, 0.9f));
			Text(FString::Printf(TEXT("C%d"), i + 1), C.X, C.Y - S(7.f), S(9.f), HudWhite, 1);
		}
		Text(FString::Printf(TEXT("COLLECT REACTOR COMPONENTS  %d/3  ·  THEN ACTIVATE THE CORE"), Have), X + S(160.f), RowY, S(11.f), HudLabel);
	}
	else
	{
		// Payload track: five checkpoints, the payload marker between them.
		const float TX = X + S(60.f);
		const float TW = W - S(120.f);
		const int32 Cleared = Match ? Match->CheckpointsCleared : 0;
		DrawRect(HudDim, TX, RowY + S(5.f), TW, S(3.f));
		DrawRect(HudWithAlpha(HudCyan, 0.9f), TX, RowY + S(5.f), TW * Cleared / 4.f, S(3.f));
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector2D C(TX + TW * i / 4.f, RowY + S(6.f));
			const bool bDone = i < Cleared;
			const bool bNext = i == Cleared;
			Diamond(C, S(bNext ? 11.f : 9.f), bDone ? HudWithAlpha(HudCyan, 0.9f) : HudWithAlpha(HudPanelBg, 0.95f), bNext ? HudGold : HudWithAlpha(HudCyan, 0.8f));
			Text(FString::Printf(TEXT("%d"), i + 1), C.X, C.Y - S(7.f), S(9.f), HudWhite, 1);
		}
		Text(Match && Match->AttackingSide > 0 ? TEXT("WEST ATTACKING") : TEXT("EAST ATTACKING"), X + W * 0.5f, RowY + S(13.f), S(8.f), HudWithAlpha(HudLabel, 0.7f), 1);
	}
}

void APressureHUD::DrawBanner()
{
	if (BannerDuration <= 0.f || BannerTime >= BannerDuration)
	{
		return;
	}
	BannerTime += FApp::GetDeltaTime();
	const float In = FMath::Clamp(BannerTime / 0.18f, 0.f, 1.f);
	const float Out = FMath::Clamp((BannerDuration - BannerTime) / 0.4f, 0.f, 1.f);
	const float A = FMath::Min(In, Out);

	const float CX = Canvas->ClipX * 0.5f;
	const float Y = Canvas->ClipY * 0.2f;
	const float TitleSize = S(40.f);
	const float TitleW = Measure(BannerTitle, TitleSize).X;
	const float W = FMath::Max(TitleW + S(120.f), S(520.f)) * (0.85f + 0.15f * In);
	const float H = S(96.f);

	// Hard-angled plate with accent rails (DOOM Eternal style).
	Slanted(CX - W * 0.5f, Y, W, H, S(18.f), HudWithAlpha(HudPanelBg, 0.82f * A));
	Glow(CX - W * 0.5f, Y, W, H, HudWithAlpha(BannerColor, 0.12f * A), S(18.f));
	DrawRect(HudWithAlpha(BannerColor, A), CX - W * 0.5f - S(40.f), Y - S(6.f), W * 0.45f, S(3.f));
	DrawRect(HudWithAlpha(BannerColor, A), CX + W * 0.05f + S(40.f), Y + H + S(3.f), W * 0.45f, S(3.f));
	Diamond(FVector2D(CX - W * 0.5f - S(52.f), Y - S(5.f)), S(6.f), HudWithAlpha(BannerColor, A), FLinearColor::Transparent);
	Diamond(FVector2D(CX + W * 0.5f + S(52.f), Y + H + S(5.f)), S(6.f), HudWithAlpha(BannerColor, A), FLinearColor::Transparent);

	Text(BannerTitle, CX, Y + S(8.f), TitleSize, HudWithAlpha(HudWhite, A), 1);
	Text(BannerSubtitle, CX, Y + S(69.f), S(13.f), HudWithAlpha(BannerColor, A), 1);
}

// ======================================================================== left

void APressureHUD::DrawMinimap()
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn || !MinimapCapture || !MinimapTarget)
	{
		return;
	}

	const float Yaw = (PlayerOwner ? PlayerOwner->GetControlRotation() : Pawn->GetActorRotation()).Yaw;
	MinimapCapture->OrthoWidth = MinimapWorldSize;
	MinimapCapture->SetWorldLocationAndRotation(Pawn->GetActorLocation() + FVector(0.f, 0.f, MinimapCameraHeight), FRotator(-90.f, Yaw, 0.f));

	const float Size = MinimapScreenSize * UIScale;
	const float Margin = S(28.f);
	const float X = Margin;
	const float Y = Canvas->ClipY - Margin - S(24.f) - Size;
	const FVector2D MapCentre(X + Size * 0.5f, Y + Size * 0.5f);

	Panel(X - S(5.f), Y - S(18.f), Size + S(10.f), Size + S(48.f), HudPanelBg, HudEdge);
	Text(TEXT("MAP"), X + S(2.f), Y - S(15.f), S(9.f), HudWithAlpha(HudCyan, 0.8f));
	DrawTexture(MinimapTarget, X, Y, Size, Size, 0.f, 0.f, 1.f, 1.f, FLinearColor(0.55f, 0.85f, 1.f, 1.f), BLEND_Opaque);
	const float PixelsPerCm = Size / MinimapWorldSize;
	const FRotator YawRot(0.f, Yaw, 0.f);
	const FVector Forward = YawRot.Vector();
	const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	const float MapEdge = Size * 0.5f - S(8.f);
	auto ToMap = [&](const FVector& World, bool& bClamped)
	{
		const FVector Offset = World - Pawn->GetActorLocation();
		FVector2D P(FVector::DotProduct(Offset, Right) * PixelsPerCm, -FVector::DotProduct(Offset, Forward) * PixelsPerCm);
		bClamped = FMath::Abs(P.X) > MapEdge || FMath::Abs(P.Y) > MapEdge;
		P.X = FMath::Clamp(P.X, -MapEdge, MapEdge);
		P.Y = FMath::Clamp(P.Y, -MapEdge, MapEdge);
		return MapCentre + P;
	};

	// Objectives as diamonds.
	if (const UPressureMatchSubsystem* Match = UPressureMatchSubsystem::Get(this))
	{
		for (const TWeakObjectPtr<APressureObjectiveMarker>& Weak : Markers)
		{
			const APressureObjectiveMarker* M = Weak.Get();
			if (!M || (M->Phase != 0 && M->Phase != Match->GetPhase()) || M->GetCodeFor(Match->AttackingSide).IsEmpty())
			{
				continue;
			}
			bool bClamped = false;
			const FVector2D P = ToMap(M->GetActorLocation(), bClamped);
			Diamond(P, S(bClamped ? 5.f : 7.f), HudWithAlpha(M->Color, 0.85f), HudWithAlpha(HudWhite, 0.8f));
		}
	}

	// Other players.
	for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It)
	{
		if (*It == Pawn)
		{
			continue;
		}
		bool bClamped = false;
		const FVector2D P = ToMap(It->GetActorLocation(), bClamped);
		const float Dot = S(8.f);
		DrawRect(HudHostile, P.X - Dot * 0.5f, P.Y - Dot * 0.5f, Dot, Dot);
	}

	// You: a filled arrow.
	const float A = S(9.f);
	Tri(MapCentre + FVector2D(0.f, -A), MapCentre + FVector2D(A * 0.7f, A * 0.8f), MapCentre + FVector2D(0.f, A * 0.35f), HudCyan);
	Tri(MapCentre + FVector2D(0.f, -A), MapCentre + FVector2D(0.f, A * 0.35f), MapCentre + FVector2D(-A * 0.7f, A * 0.8f), HudCyan);

	// Sector readout under the map ("Sector 9 of 30 . Cleared" from the Deadzone reference).
	const APressureMapZone* Zone = CurrentZone.Get();
	const FString Sector = Zone ? Zone->SectorCode + TEXT("  ·  ") + Zone->ZoneName : TEXT("UNCHARTED");
	const FLinearColor ZoneColor = Zone ? Zone->ThemeColor : HudLabel;
	DrawRect(HudWithAlpha(ZoneColor, 0.9f), X, Y + Size + S(7.f), S(3.f), S(14.f));
	Text(Sector, X + S(8.f), Y + Size + S(6.f), S(11.f), HudWhite);
	if (Zone)
	{
		Text(Zone->Level, X + Size - S(14.f), Y - S(15.f), S(9.f), HudWithAlpha(ZoneColor, 0.85f), 2);
	}
}
