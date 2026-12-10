// PRESSURE - in-game HUD. See the class comment in PressureHUD.h for the layout.

#include "PressureHUD.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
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

namespace PressureHUDStyle
{
	const FLinearColor HudPanelBg(0.012f, 0.016f, 0.032f, 0.74f);
	const FLinearColor HudPanelLight(0.03f, 0.04f, 0.07f, 0.6f);
	const FLinearColor HudEdge(0.25f, 0.85f, 1.f, 0.55f);
	const FLinearColor HudEdgeDim(0.25f, 0.85f, 1.f, 0.22f);
	const FLinearColor HudLabel(0.68f, 0.78f, 0.9f, 0.85f);
	const FLinearColor HudWhite(0.94f, 0.96f, 1.f, 1.f);
	const FLinearColor HudDim(1.f, 1.f, 1.f, 0.14f);
	const FLinearColor HudCyan(0.25f, 0.85f, 1.f, 1.f);
	const FLinearColor HudHeatPink(1.f, 0.12f, 0.52f, 1.f);
	const FLinearColor HudHeatOrange(1.f, 0.55f, 0.08f, 1.f);
	const FLinearColor HudReserve(0.18f, 0.7f, 1.f, 1.f);
	const FLinearColor HudWest(0.2f, 0.75f, 1.f, 1.f);
	const FLinearColor HudEast(1.f, 0.24f, 0.3f, 1.f);
	const FLinearColor HudGold(1.f, 0.78f, 0.2f, 1.f);
	const FLinearColor HudHostile(1.f, 0.28f, 0.26f, 1.f);
	const FLinearColor HudPurple(0.72f, 0.35f, 1.f, 1.f);

	FLinearColor HudWithAlpha(FLinearColor C, float A) { C.A = A; return C; }
	FString HudClock(float Seconds)
	{
		const int32 T = FMath::Max(0, FMath::CeilToInt(Seconds));
		return FString::Printf(TEXT("%02d:%02d"), T / 60, T % 60);
	}
	/** Cheap repeatable hash in 0..1, for sparks. */
	float HudHash(float N) { return FMath::Frac(FMath::Sin(N * 12.9898f) * 43758.5453f); }
}
using namespace PressureHUDStyle;

APressureHUD::APressureHUD()
{
	// The engine's Roboto (a runtime font): drawn at real pixel sizes, so big text stays sharp.
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	HUDFont = Roboto.Object;
}

void APressureHUD::BeginPlay()
{
	Super::BeginPlay();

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
	ShowBanner(TEXT("PHASE 1 // ESTABLISH THE PRESSURE"), TEXT("UPPER FLOOR  ·  COLLECT 3 REACTOR COMPONENTS AND ACTIVATE THE CORE"), HudHeatOrange, 3.5f);
}

// ======================================================================== frame

void APressureHUD::DrawHUD()
{
	Super::DrawHUD();

	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!Canvas || !Settings)
	{
		return;
	}

	const float DeltaTime = FApp::GetDeltaTime();
	Time += DeltaTime;
	UIScale = Canvas->ClipY / 1080.f;
	const FVector2D Center(FMath::RoundToFloat(Canvas->ClipX * 0.5f), FMath::RoundToFloat(Canvas->ClipY * 0.5f));

	if (GetWorld() && GetWorld()->GetTimeSeconds() - LastMapRefresh > 2.0)
	{
		RefreshMapActors();
	}
	UpdateZone();
	UpdateMovementChain(DeltaTime);

	// Phase change banners.
	if (const UPressureMatchSubsystem* Match = UPressureMatchSubsystem::Get(this))
	{
		if (Match->IsTransforming() && !bWasTransforming)
		{
			ShowBanner(TEXT("REACTOR ONLINE"), TEXT("THE FACILITY IS TRANSFORMING  ·  GROUND FLOOR UNSEALING"), HudHeatOrange, 4.f);
		}
		else if (!Match->IsTransforming() && Match->GetPhase() != LastPhase)
		{
			if (Match->GetPhase() == 2)
			{
				ShowBanner(TEXT("PHASE 2 // CONVERT THE PRESSURE"), TEXT("GROUND FLOOR  ·  ESCORT THE PAYLOAD THROUGH 5 CHECKPOINTS"), HudCyan, 3.5f);
			}
			else
			{
				ShowBanner(TEXT("PHASE 1 // ESTABLISH THE PRESSURE"), TEXT("UPPER FLOOR  ·  COLLECT 3 REACTOR COMPONENTS"), HudHeatOrange, 3.f);
			}
			LastPhase = Match->GetPhase();
		}
		bWasTransforming = Match->IsTransforming();
	}

	// World-space first, so panels sit on top.
	DrawWaypoints();

	DrawCrosshair(Center, *Settings);
	DrawMovementInfo(Center, *Settings);
	DrawEnemyScan(Center);
	DrawLinkPanel(Center);

	DrawObjectiveStrip();
	DrawTeamCards();
	DrawMinimap();
	DrawVitals();
	DrawHeatReserve();
	DrawAbilityStrip();
	DrawWeaponCard();
	DrawBanner();
	if (Settings->bShowFPS)
	{
		DrawFPS();
	}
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

void APressureHUD::AddChainMove(const FString& Name, int32 Points, const FLinearColor& Color)
{
	if (ChainIdle > 3.3f)
	{
		// The last chain is over: start a new one.
		ChainMoves.Reset();
		ChainKinds.Reset();
		ChainScore = 0;
	}
	ChainIdle = 0.f;
	FChainMove Move;
	Move.Name = Name;
	Move.Points = Points;
	Move.Color = Color;
	ChainMoves.Insert(Move, 0);
	if (ChainMoves.Num() > 6)
	{
		ChainMoves.SetNum(6);
	}
	ChainKinds.Add(Name);
	ChainScore += Points;
	ChainMultiplier = FMath::Min(3.f, 1.f + 0.15f * (ChainKinds.Num() - 1) + 0.02f * ChainScore / 10.f);
}

void APressureHUD::UpdateMovementChain(float DeltaTime)
{
	ChainIdle += DeltaTime;
	for (FChainMove& M : ChainMoves) { M.Age += DeltaTime; }

	const ACharacter* Character = Cast<ACharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (Move)
	{
		const bool bSliding = Move->IsSliding();
		const bool bWallRun = Move->IsWallRunning();
		const bool bGrapple = Move->IsGrappling();
		const bool bMantle = Move->IsMantling();
		const bool bBar = Move->IsOnMonkeyBar();
		const bool bDash = Move->IsDashing();
		const int32 Jumps = Character->JumpCurrentCount;

		if (bDash && !bPrevDash)       { AddChainMove(TEXT("DASH"), 20, HudCyan); }
		if (bSliding && !bPrevSliding) { AddChainMove(TEXT("SLIDE"), 15, FLinearColor(0.35f, 1.f, 0.55f)); }
		if (bWallRun && !bPrevWallRun) { AddChainMove(TEXT("WALL RUN"), 40, HudHeatOrange); }
		if (bGrapple && !bPrevGrapple) { AddChainMove(TEXT("GRAPPLE"), 45, FLinearColor(0.35f, 0.55f, 1.f)); }
		if (bMantle && !bPrevMantle)   { AddChainMove(TEXT("MANTLE"), 25, HudGold); }
		if (bBar && !bPrevBar)         { AddChainMove(TEXT("MONKEY BAR"), 60, HudHeatPink); }
		if (Jumps >= 2 && PrevJumpCount < 2) { AddChainMove(TEXT("DOUBLE JUMP"), 10, HudPurple); }

		// Holding a move keeps the chain alive.
		if (bSliding || bWallRun || bGrapple || bBar)
		{
			ChainIdle = FMath::Min(ChainIdle, 0.5f);
		}
		bPrevDash = bDash; bPrevSliding = bSliding; bPrevWallRun = bWallRun; bPrevGrapple = bGrapple;
		bPrevMantle = bMantle; bPrevBar = bBar; PrevJumpCount = Jumps;
	}

	// HEAT placeholder: fills with the chain's value, cools off slowly once the chain ends.
	const float Target = FMath::Clamp(ChainScore * ChainMultiplier / 600.f, 0.f, 1.f);
	if (ChainIdle < 2.5f && Target > HeatDisplay)
	{
		HeatDisplay = FMath::FInterpTo(HeatDisplay, Target, DeltaTime, 6.f);
	}
	else if (ChainIdle > 2.5f)
	{
		HeatDisplay = FMath::Max(0.f, HeatDisplay - DeltaTime * 0.04f);
	}
}

// ======================================================================== drawing helpers

void APressureHUD::Text(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align, bool bBold)
{
	if (!Canvas || !HUDFont || InText.IsEmpty() || Color.A <= 0.01f)
	{
		return;
	}
	if (Align != 0)
	{
		const float W = Measure(InText, Size, bBold).X;
		X -= Align == 1 ? W * 0.5f : W;
	}
	const FSlateFontInfo FontInfo(HUDFont, FMath::Max(1, FMath::RoundToInt(Size)), bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X), FMath::RoundToFloat(Y)), FText::FromString(InText), FontInfo, Color);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.75f * Color.A));
	Canvas->DrawItem(Item);
}

FVector2D APressureHUD::Measure(const FString& InText, float Size, bool bBold) const
{
	if (!HUDFont || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return FVector2D(InText.Len() * Size * 0.6f, Size * 1.3f);
	}
	const FSlateFontInfo FontInfo(HUDFont, FMath::Max(1, FMath::RoundToInt(Size)), bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(InText, FontInfo);
}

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

void APressureHUD::Panel(float X, float Y, float W, float H, float Cut, const FLinearColor& Fill, const FLinearColor& EdgeColor)
{
	const TArray<FVector2D> P = {
		FVector2D(X, Y), FVector2D(X + W - Cut, Y), FVector2D(X + W, Y + Cut),
		FVector2D(X + W, Y + H), FVector2D(X + Cut, Y + H), FVector2D(X, Y + H - Cut)};
	Poly(P, Fill);
	if (EdgeColor.A > 0.f)
	{
		Outline(P, EdgeColor, 1.f);
		// A short bright accent along the top-left edge.
		DrawLine(X, Y, X + FMath::Min(W * 0.3f, S(60.f)), Y, HudWithAlpha(EdgeColor, FMath::Min(1.f, EdgeColor.A * 2.f)), FMath::Max(1.5f, S(2.f)));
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

void APressureHUD::DrawMovementInfo(const FVector2D& Center, const UPressureGameUserSettings& Settings)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (!Move)
	{
		return;
	}

	DrawStaminaArc(Center, Move->GetDashCharges(), Move->DashMaxCharges);

	// Grapple: a blue recharge bar below the stamina arc...
	const float GrappleRemaining = Move->GetGrappleCooldownRemaining();
	if (GrappleRemaining > 0.f && Move->GrappleCooldown > 0.f)
	{
		const float Width = S(60.f);
		const float Height = FMath::Max(2.f, S(4.f));
		const float X = Center.X - Width * 0.5f;
		const float Y = Center.Y + S(56.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y, Width, Height);
		DrawRect(FLinearColor(0.2f, 0.6f, 1.f, 0.9f), X, Y, Width * (1.f - GrappleRemaining / Move->GrappleCooldown), Height);
	}
	// ...and corner brackets around the crosshair when it's ready and you're aiming at something in range.
	FHitResult GrappleHit;
	if (GrappleRemaining <= 0.f && !Move->IsGrappling() && Move->FindGrappleTarget(GrappleHit))
	{
		const float R = S(16.f);
		const float L = S(6.f);
		const FLinearColor C(0.2f, 0.85f, 1.f, 0.9f);
		for (const FVector2D& Corner : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(1, 1)})
		{
			const FVector2D P = Center + Corner * R;
			DrawLine(P.X, P.Y, P.X - Corner.X * L, P.Y, C, 2.f);
			DrawLine(P.X, P.Y, P.X, P.Y - Corner.Y * L, C, 2.f);
		}
	}

	if (!Settings.bShowSpeedometer)
	{
		return;
	}

	// Speed and movement state, small, under the crosshair (out of the way of the bottom strip).
	const FString Speed = FString::Printf(TEXT("%d"), FMath::RoundToInt(Move->Velocity.Size2D()));
	const float BaseY = Center.Y + S(72.f);
	Text(Speed, Center.X, BaseY, S(20.f), HudWithAlpha(HudWhite, 0.85f), 1);
	const TCHAR* State = Move->IsGrappling() ? TEXT("GRAPPLE") : Move->IsMantling() ? TEXT("MANTLE") : Move->IsSliding() ? TEXT("SLIDE")
		: Move->IsWallRunning() ? TEXT("WALL RUN") : Move->IsOnMonkeyBar() ? TEXT("MONKEY BAR  -  JUMP TO LAUNCH") : TEXT("U/S");
	Text(State, Center.X, BaseY + S(24.f), S(11.f), HudWithAlpha(HudGold, 0.9f), 1);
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

void APressureHUD::DrawLinkPanel(const FVector2D& Center)
{
	// Fade: full while the chain is live, then fades over 0.8 s once it has been idle for 2.5 s.
	const bool bActive = ChainMoves.Num() > 0 && ChainIdle < 3.3f;
	const float X = Center.X + S(130.f);
	const float Y = Center.Y - S(120.f);

	if (!bActive)
	{
		// Idle: a quiet "awaiting chain" tag (from the minimal mockup).
		Panel(X, Y + S(60.f), S(170.f), S(34.f), S(8.f), HudWithAlpha(HudPanelBg, 0.35f), HudEdgeDim);
		Text(TEXT("D"), X + S(12.f), Y + S(61.f), S(24.f), HudWithAlpha(HudWhite, 0.35f));
		Text(TEXT("MOVEMENT LINK"), X + S(40.f), Y + S(65.f), S(10.f), HudWithAlpha(HudLabel, 0.6f));
		Text(TEXT("awaiting chain"), X + S(40.f), Y + S(78.f), S(10.f), HudWithAlpha(HudLabel, 0.4f), 0, false);
		return;
	}
	const float Alpha = FMath::Clamp(1.f - (ChainIdle - 2.5f) / 0.8f, 0.f, 1.f);
	const float Value = ChainScore * ChainMultiplier;
	const TCHAR* Rank = Value >= 550.f ? TEXT("S") : Value >= 320.f ? TEXT("A") : Value >= 160.f ? TEXT("B") : Value >= 60.f ? TEXT("C") : TEXT("D");
	const FLinearColor RankColor = Value >= 550.f ? HudHeatPink : Value >= 320.f ? HudGold : Value >= 160.f ? FLinearColor(0.35f, 1.f, 0.6f) : Value >= 60.f ? FLinearColor(0.55f, 0.8f, 1.f) : FLinearColor(0.7f, 0.7f, 0.75f);

	const float W = S(270.f);
	const float H = S(96.f) + S(22.f) * ChainMoves.Num();
	Panel(X, Y, W, H, S(12.f), HudWithAlpha(HudPanelBg, 0.72f * Alpha), HudWithAlpha(RankColor, 0.6f * Alpha));
	DrawRect(HudWithAlpha(RankColor, Alpha), X, Y, S(4.f), H);

	// The rank letter on a slanted plate, with a glow pulse when it's fresh.
	const float Pulse = FMath::Clamp(1.f - ChainMoves[0].Age * 3.f, 0.f, 1.f);
	Slanted(X + S(14.f), Y + S(14.f), S(62.f), S(66.f), S(12.f), HudWithAlpha(RankColor, 0.22f * Alpha));
	Glow(X + S(20.f), Y + S(18.f), S(56.f), S(58.f), HudWithAlpha(RankColor, (0.25f + 0.5f * Pulse) * Alpha), S(14.f));
	Text(Rank, X + S(50.f), Y + S(4.f), S(70.f), HudWithAlpha(RankColor, Alpha), 1);

	Text(TEXT("MOVEMENT LINK  //  OWNER: YOU"), X + S(96.f), Y + S(14.f), S(10.f), HudWithAlpha(HudLabel, Alpha));
	Text(FString::Printf(TEXT("%d"), ChainScore), X + S(96.f), Y + S(26.f), S(34.f), HudWithAlpha(HudWhite, Alpha));
	Text(FString::Printf(TEXT("×%.2f MULTIPLIER"), ChainMultiplier), X + S(96.f), Y + S(66.f), S(12.f), HudWithAlpha(RankColor, Alpha));

	// Feed: newest on top and biggest, older lines smaller and fainter.
	float LineY = Y + S(92.f);
	for (int32 i = 0; i < ChainMoves.Num(); ++i)
	{
		const FChainMove& M = ChainMoves[i];
		const float Size = FMath::Max(S(11.f), S(17.f) - S(1.6f) * i);
		const float LineAlpha = Alpha * FMath::Max(0.35f, 1.f - 0.14f * i);
		const float SlideIn = FMath::Clamp(M.Age * 8.f, 0.f, 1.f);
		const float LX = X + S(16.f) + (1.f - SlideIn) * S(30.f);
		Slanted(LX, LineY + Size * 0.25f, S(8.f), Size * 0.75f, S(4.f), HudWithAlpha(M.Color, LineAlpha));
		Text(TEXT("+") + M.Name, LX + S(18.f), LineY, Size, HudWithAlpha(M.Color, LineAlpha * SlideIn));
		Text(FString::Printf(TEXT("%d"), M.Points), X + W - S(16.f), LineY, Size, HudWithAlpha(HudWhite, LineAlpha * SlideIn), 2);
		LineY += S(22.f);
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
	Panel(X, Y, W, H, S(12.f), HudPanelBg, HudWithAlpha(HudHostile, 0.6f));
	Text(TEXT("HOSTILE SIGNATURE  //  TRACKED"), X + S(12.f), Y + S(8.f), S(10.f), HudWithAlpha(HudHostile, 0.9f));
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
	Text(TEXT("VULNERABLE: NO"), X + S(12.f), Y + S(113.f), S(9.f), HudWithAlpha(HudLabel, 0.7f));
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

	Panel(X, Y, W, H, S(14.f), HudPanelBg, HudWithAlpha(Accent, 0.6f));
	DrawRect(HudWithAlpha(Accent, 0.9f), X + S(14.f), Y + H - S(2.f), W - S(28.f), S(2.f));

	Text(TEXT("VESPER SYSTEMS  //  LIVE COMBAT LINK"), X + W * 0.5f, Y + S(6.f), S(9.f), HudWithAlpha(HudLabel, 0.7f), 1);
	const FString Title = bTransforming ? TEXT("REACTOR TRANSFORMATION")
		: (Phase == 1 ? TEXT("PHASE 1  ·  UPPER FLOOR") : TEXT("PHASE 2  ·  GROUND FLOOR"));
	const float Flash = bTransforming ? 0.6f + 0.4f * FMath::Sin(Time * 14.f) : 1.f;
	Text(Title, X + W * 0.5f, Y + S(17.f), S(19.f), HudWithAlpha(HudWhite, Flash), 1);

	// Timer tab.
	const float Remaining = Match ? Match->GetPhaseDuration() - Match->GetPhaseElapsed() : 0.f;
	Text(HudClock(Remaining), X + W - S(20.f), Y + S(19.f), S(16.f), HudWithAlpha(Accent, 0.95f), 2);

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
	const float H = S(84.f);

	// Hard-angled plate with accent rails (DOOM Eternal style).
	Slanted(CX - W * 0.5f, Y, W, H, S(18.f), HudWithAlpha(HudPanelBg, 0.82f * A));
	Glow(CX - W * 0.5f, Y, W, H, HudWithAlpha(BannerColor, 0.12f * A), S(18.f));
	DrawRect(HudWithAlpha(BannerColor, A), CX - W * 0.5f - S(40.f), Y - S(6.f), W * 0.45f, S(3.f));
	DrawRect(HudWithAlpha(BannerColor, A), CX + W * 0.05f + S(40.f), Y + H + S(3.f), W * 0.45f, S(3.f));
	Diamond(FVector2D(CX - W * 0.5f - S(52.f), Y - S(5.f)), S(6.f), HudWithAlpha(BannerColor, A), FLinearColor::Transparent);
	Diamond(FVector2D(CX + W * 0.5f + S(52.f), Y + H + S(5.f)), S(6.f), HudWithAlpha(BannerColor, A), FLinearColor::Transparent);

	Text(BannerTitle, CX, Y + S(8.f), TitleSize, HudWithAlpha(HudWhite, A), 1);
	Text(BannerSubtitle, CX, Y + S(56.f), S(13.f), HudWithAlpha(BannerColor, A), 1);
}

// ======================================================================== left

void APressureHUD::DrawTeamCards()
{
	// Two teammate cards stacked above the minimap. No teams yet: placeholders for Loom and Brace.
	const float Margin = S(28.f);
	const float CardW = S(240.f);
	const float CardH = S(42.f);
	const float MapTop = Canvas->ClipY - Margin - S(24.f) - MinimapScreenSize * UIScale;
	const TCHAR* Names[2] = {TEXT("LOOM"), TEXT("BRACE")};
	const TCHAR* Roles[2] = {TEXT("COMBO EXTENSION"), TEXT("PARRY / COUNTER")};
	for (int32 i = 0; i < 2; ++i)
	{
		const float Y = MapTop - S(14.f) - (2 - i) * (CardH + S(8.f));
		Panel(Margin, Y, CardW, CardH, S(8.f), HudPanelBg, HudEdgeDim);
		DrawRect(HudWest, Margin, Y, S(3.f), CardH);
		Hexagon(FVector2D(Margin + S(24.f), Y + CardH * 0.5f), S(14.f), HudWithAlpha(HudWest, 0.18f), HudWithAlpha(HudWest, 0.7f));
		Text(FString(Names[i]).Left(1), Margin + S(24.f), Y + CardH * 0.5f - S(9.f), S(14.f), HudWhite, 1);
		Text(Names[i], Margin + S(46.f), Y + S(5.f), S(14.f), HudWhite);
		Text(Roles[i], Margin + CardW - S(10.f), Y + S(8.f), S(8.f), HudWithAlpha(HudLabel, 0.7f), 2);
		// Health and RESERVE, thin.
		DrawRect(HudDim, Margin + S(46.f), Y + S(25.f), CardW - S(58.f), S(5.f));
		DrawRect(HudWithAlpha(HudWhite, 0.85f), Margin + S(46.f), Y + S(25.f), (CardW - S(58.f)) * (i == 0 ? 1.f : 0.72f), S(5.f));
		DrawRect(HudWithAlpha(HudReserve, 0.8f), Margin + S(46.f), Y + S(32.f), (CardW - S(58.f)) * 0.5f, S(2.f));
	}
}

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

	Panel(X - S(5.f), Y - S(18.f), Size + S(10.f), Size + S(48.f), S(12.f), HudPanelBg, HudEdge);
	Text(TEXT("TACTICAL"), X + S(2.f), Y - S(15.f), S(9.f), HudWithAlpha(HudCyan, 0.8f));
	DrawTexture(MinimapTarget, X, Y, Size, Size, 0.f, 0.f, 1.f, 1.f, FLinearColor(0.55f, 0.85f, 1.f, 1.f), BLEND_Opaque);
	// Scanline tint.
	for (float LY = Y; LY < Y + Size; LY += S(4.f))
	{
		DrawRect(FLinearColor(0.f, 0.02f, 0.05f, 0.18f), X, LY, Size, 1.f);
	}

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

void APressureHUD::DrawVitals()
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || Character->GetMaxHealth() <= 0.f)
	{
		return;
	}
	const float Margin = S(28.f);
	const float X = Margin + MinimapScreenSize * UIScale + S(26.f);
	const float Bottom = Canvas->ClipY - Margin;
	const float W = S(340.f);
	const float H = S(104.f);
	const float Y = Bottom - H;

	Panel(X, Y, W, H, S(12.f), HudPanelBg, HudEdgeDim);

	// Hero portrait in a hexagon (placeholder hero: Vesper).
	const FVector2D Hex(X + S(46.f), Y + H * 0.5f);
	Hexagon(Hex, S(36.f), HudWithAlpha(HudWest, 0.16f), HudWithAlpha(HudWest, 0.85f));
	Hexagon(Hex, S(28.f), HudWithAlpha(HudWest, 0.1f), FLinearColor::Transparent);
	Text(TEXT("V"), Hex.X, Hex.Y - S(18.f), S(28.f), HudWhite, 1);
	Text(TEXT("VESPER"), Hex.X, Y + H - S(16.f), S(9.f), HudWithAlpha(HudWest, 0.9f), 1);

	const float CX = X + S(94.f);
	const float Fraction = FMath::Clamp(Character->GetHealth() / Character->GetMaxHealth(), 0.f, 1.f);
	const bool bLow = Fraction <= 0.3f;
	const FLinearColor Fill = bLow ? FLinearColor(1.f, 0.25f, 0.2f, 0.95f) : FLinearColor(0.93f, 0.96f, 1.f, 0.95f);

	// Hearts (5, Plan.md section 10).
	Text(TEXT("HEARTS"), CX, Y + S(10.f), S(9.f), HudLabel);
	for (int32 i = 0; i < 5; ++i)
	{
		Heart(FVector2D(CX + S(58.f) + i * S(19.f), Y + S(17.f)), S(7.f), FLinearColor(1.f, 0.2f, 0.35f, 0.95f));
	}

	const FString Number = FString::Printf(TEXT("%d"), FMath::CeilToInt(Character->GetHealth()));
	const float NumberSize = S(40.f);
	Text(Number, CX, Y + S(26.f), NumberSize, Fill);
	const float NumW = Measure(Number, NumberSize).X;
	Text(TEXT("SUIT INTEGRITY"), CX + NumW + S(10.f), Y + S(50.f), S(10.f), HudLabel);
	Text(FString::Printf(TEXT("/ %d"), FMath::RoundToInt(Character->GetMaxHealth())), CX + NumW + S(10.f), Y + S(33.f), S(13.f), HudWithAlpha(HudLabel, 0.7f));

	// Segmented health bar (DOOM / Overwatch style).
	const float BarW = W - (CX - X) - S(16.f);
	const float BarH = S(12.f);
	const float BarY = Y + H - S(24.f);
	constexpr int32 Segments = 10;
	const float SegGap = S(3.f);
	const float SegW = (BarW - SegGap * (Segments - 1)) / Segments;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float SegX = CX + i * (SegW + SegGap);
		Slanted(SegX, BarY, SegW - S(3.f), BarH, S(3.f), HudDim);
		const float SegFill = FMath::Clamp(Fraction * Segments - i, 0.f, 1.f);
		if (SegFill > 0.f)
		{
			Slanted(SegX, BarY, (SegW - S(3.f)) * SegFill, BarH, S(3.f), Fill);
		}
	}
	if (bLow)
	{
		Glow(CX, BarY, BarW, BarH, FLinearColor(1.f, 0.1f, 0.1f, 0.25f + 0.2f * FMath::Sin(Time * 8.f)), S(8.f));
	}
}

// ======================================================================== bottom centre

void APressureHUD::DrawHeatReserve()
{
	const float W = S(560.f);
	const float X = Canvas->ClipX * 0.5f - W * 0.5f;
	const float StripTop = Canvas->ClipY - S(28.f) - S(54.f);
	const float ReserveH = S(5.f);
	const float ReserveY = StripTop - S(16.f) - ReserveH;
	const float HeatH = S(16.f);
	const float HeatY = ReserveY - S(5.f) - HeatH;

	const float Heat = HeatDisplay;
	constexpr float Engage = 0.4f;
	const bool bCanFight = Heat >= Engage;
	const float Flare = bCanFight ? 0.6f + 0.4f * FMath::Sin(Time * 6.f) : 0.f;

	// Ornate frame: double rails, angled end caps, small flourishes that brighten as HEAT fills.
	const FLinearColor FrameColor = FMath::Lerp(HudWithAlpha(HudHeatPink, 0.35f), HudWithAlpha(HudHeatOrange, 0.9f), FMath::Max(Heat, Flare * 0.6f));
	const float FX = X - S(14.f);
	const float FW = W + S(28.f);
	const float FY = HeatY - S(8.f);
	const float FH = HeatH + ReserveH + S(19.f);
	Quad(FVector2D(FX + S(10.f), FY), FVector2D(FX + FW - S(10.f), FY), FVector2D(FX + FW, FY + FH * 0.5f), FVector2D(FX, FY + FH * 0.5f), HudWithAlpha(HudPanelBg, 0.7f));
	Quad(FVector2D(FX, FY + FH * 0.5f), FVector2D(FX + FW, FY + FH * 0.5f), FVector2D(FX + FW - S(10.f), FY + FH), FVector2D(FX + S(10.f), FY + FH), HudWithAlpha(HudPanelBg, 0.7f));
	Outline({FVector2D(FX + S(10.f), FY), FVector2D(FX + FW - S(10.f), FY), FVector2D(FX + FW, FY + FH * 0.5f),
	         FVector2D(FX + FW - S(10.f), FY + FH), FVector2D(FX + S(10.f), FY + FH), FVector2D(FX, FY + FH * 0.5f)}, FrameColor, 1.5f);
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		// Swirl-ish flourishes: three diminishing chevrons beyond each end cap.
		const float EX = Side < 0 ? FX : FX + FW;
		for (int32 k = 0; k < 3; ++k)
		{
			const float Off = S(8.f) + k * S(7.f);
			const float Hh = FH * (0.4f - k * 0.1f);
			const FLinearColor C = HudWithAlpha(FrameColor, FrameColor.A * (1.f - k * 0.28f));
			DrawLine(EX + Side * Off, FY + FH * 0.5f - Hh, EX + Side * (Off + S(6.f)), FY + FH * 0.5f, C, 1.5f);
			DrawLine(EX + Side * (Off + S(6.f)), FY + FH * 0.5f, EX + Side * Off, FY + FH * 0.5f + Hh, C, 1.5f);
		}
	}

	// HEAT.
	Glow(X, HeatY, W * Heat, HeatH, HudWithAlpha(HudHeatPink, 0.15f + 0.35f * Heat + 0.2f * Flare), S(10.f));
	StripedBar(X, HeatY, W, HeatH, Heat, HudHeatPink, HudHeatOrange, Time * S(30.f));

	// Sparks off the bar's head, more of them as it fills.
	if (Heat > 0.02f)
	{
		const int32 Count = 4 + FMath::RoundToInt(Heat * 22.f);
		const float HeadX = X + W * Heat;
		for (int32 i = 0; i < Count; ++i)
		{
			const float Life = FMath::Frac(Time * (0.8f + HudHash(i) * 0.9f) + HudHash(i * 3.1f));
			const float SX = HeadX - HudHash(i * 7.3f) * FMath::Min(W * Heat, S(140.f)) + Life * S(10.f) * (HudHash(i * 1.7f) - 0.3f);
			const float SY = HeatY + HeatH * 0.5f - Life * S(26.f) * (0.5f + HudHash(i * 5.9f));
			const float Sz = FMath::Max(1.f, S(2.5f) * (1.f - Life));
			const FLinearColor SparkColor = FMath::Lerp(HudHeatOrange, FLinearColor(1.f, 0.9f, 0.6f), HudHash(i * 2.3f)) * (1.f - Life);
			FCanvasTileItem Spark(FVector2D(SX, SY), FVector2D(Sz, Sz), FLinearColor(SparkColor.R, SparkColor.G, SparkColor.B, 1.f));
			Spark.BlendMode = SE_BLEND_Additive;
			Canvas->DrawItem(Spark);
		}
	}

	// Threshold ticks: ENGAGE (you can only fight above it) and ULT at full.
	const float EngageX = X + W * Engage;
	DrawRect(bCanFight ? HudGold : HudWithAlpha(HudWhite, 0.6f), EngageX - 1.f, HeatY - S(5.f), 2.f, HeatH + S(5.f));
	Text(TEXT("HEAT"), X, HeatY - S(26.f), S(14.f), HudHeatPink);
	Text(bCanFight ? TEXT("ENGAGE READY") : TEXT("ENGAGE 40"), EngageX + S(5.f), HeatY - S(21.f), S(9.f), bCanFight ? HudGold : HudLabel);
	Text(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Heat * 100.f)), X + W, HeatY - S(26.f), S(16.f), HudWhite, 2);

	// RESERVE (placeholder: full until parries exist), paired underneath.
	const float ReserveFill = 0.72f;
	DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.06f), X, ReserveY, W, ReserveH);
	Glow(X, ReserveY, W * ReserveFill, ReserveH, HudWithAlpha(HudReserve, 0.25f), S(5.f));
	DrawRect(HudReserve, X, ReserveY, W * ReserveFill, ReserveH);
	Text(TEXT("RESERVE"), X, ReserveY + S(6.f), S(9.f), HudReserve);
	Text(TEXT("72 / 100"), X + W, ReserveY + S(6.f), S(9.f), HudWithAlpha(HudReserve, 0.9f), 2);
}

void APressureHUD::DrawAbilityStrip()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;

	struct FSlot { const TCHAR* Key; const TCHAR* Name; int32 Kind; };
	// Kind: 0 primary, 1 secondary, 2 equipment, 3 dash, 4 grapple, 5 ultimate
	const FSlot Slots[] = {
		{TEXT("1"), TEXT("YOYO"), 0}, {TEXT("2"), TEXT("HYDRO-9"), 1}, {TEXT("3"), TEXT("EQUIP A"), 2}, {TEXT("4"), TEXT("EQUIP B"), 2},
		{TEXT("SHIFT"), TEXT("DASH"), 3}, {TEXT("Q"), TEXT("GRAPPLE"), 4}, {TEXT("F"), TEXT("ULT"), 5}};
	constexpr int32 Num = UE_ARRAY_COUNT(Slots);
	const float SlotW = S(54.f);
	const float Gap = S(8.f);
	const float GroupGap = S(18.f);
	const float Total = Num * SlotW + (Num - 1) * Gap + GroupGap * 2.f;
	float X = Canvas->ClipX * 0.5f - Total * 0.5f;
	const float Y = Canvas->ClipY - S(28.f) - SlotW;

	for (int32 i = 0; i < Num; ++i)
	{
		const FSlot& Sl = Slots[i];
		if (i == 2 || i == 4)
		{
			X += GroupGap;
		}
		const bool bActive = i == 0;
		float Cooldown = 0.f; // 0..1 remaining
		FLinearColor Accent = HudCyan;
		bool bReady = true;
		if (Sl.Kind == 4 && Move && Move->GrappleCooldown > 0.f)
		{
			Cooldown = Move->GetGrappleCooldownRemaining() / Move->GrappleCooldown;
			bReady = Cooldown <= 0.f;
		}
		if (Sl.Kind == 5)
		{
			Accent = HudHeatPink;
			bReady = HeatDisplay >= 0.999f;
		}
		if (Sl.Kind == 0 || Sl.Kind == 1)
		{
			Accent = HudGold;
		}

		Panel(X, Y, SlotW, SlotW, S(8.f), bActive ? HudWithAlpha(Accent, 0.16f) : HudPanelBg, bActive ? HudWithAlpha(Accent, 0.9f) : HudEdgeDim);
		// Icon.
		const FVector2D C(X + SlotW * 0.5f, Y + SlotW * 0.45f);
		const FLinearColor IconColor = HudWithAlpha(bReady ? Accent : HudWhite, bReady ? 0.95f : 0.35f);
		switch (Sl.Kind)
		{
		case 0: // yo-yos: two rings joined
			Arc(C + FVector2D(-S(9.f), 0.f), S(7.f), 0.f, 360.f, IconColor, 2.f);
			Arc(C + FVector2D(S(9.f), 0.f), S(7.f), 0.f, 360.f, IconColor, 2.f);
			DrawLine(C.X - S(2.f), C.Y, C.X + S(2.f), C.Y, IconColor, 1.f);
			break;
		case 1: // sidearm silhouette
			DrawRect(IconColor, C.X - S(12.f), C.Y - S(5.f), S(22.f), S(6.f));
			Quad(C + FVector2D(-S(8.f), S(1.f)), C + FVector2D(-S(2.f), S(1.f)), C + FVector2D(-S(4.f), S(10.f)), C + FVector2D(-S(10.f), S(10.f)), IconColor);
			break;
		case 2:
			Hexagon(C, S(9.f), HudWithAlpha(IconColor, 0.15f), IconColor);
			break;
		case 3: // two chevrons = two charges
		{
			const float Charges = Move ? Move->GetDashCharges() : 2.f;
			for (int32 k = 0; k < 2; ++k)
			{
				const float OX = -S(6.f) + k * S(10.f);
				const FLinearColor CC = HudWithAlpha(HudCyan, Charges >= k + 1 ? 0.95f : 0.25f);
				DrawLine(C.X + OX - S(4.f), C.Y - S(8.f), C.X + OX + S(4.f), C.Y, CC, 2.5f);
				DrawLine(C.X + OX + S(4.f), C.Y, C.X + OX - S(4.f), C.Y + S(8.f), CC, 2.5f);
			}
			break;
		}
		case 4: // hook
			Arc(C + FVector2D(0.f, S(2.f)), S(7.f), 0.f, 180.f, IconColor, 2.f);
			DrawLine(C.X - S(7.f), C.Y + S(2.f), C.X - S(7.f), C.Y - S(9.f), IconColor, 2.f);
			Diamond(C + FVector2D(S(7.f), S(-1.f)), S(3.f), IconColor, FLinearColor::Transparent);
			break;
		default: // ultimate
			Diamond(C, S(11.f), HudWithAlpha(HudHeatPink, bReady ? 0.5f : 0.1f), IconColor);
			Diamond(C, S(4.f), IconColor, FLinearColor::Transparent);
			break;
		}
		// Cooldown sweep from the top.
		if (Cooldown > 0.f)
		{
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X + 1.f, Y + 1.f, SlotW - 2.f, (SlotW - 2.f) * Cooldown);
			Text(FString::Printf(TEXT("%.1f"), Move->GetGrappleCooldownRemaining()), C.X, C.Y - S(9.f), S(14.f), HudWhite, 1);
		}
		if (Sl.Kind == 5 && !bReady)
		{
			Text(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(HeatDisplay * 100.f)), C.X, C.Y - S(7.f), S(11.f), HudWithAlpha(HudWhite, 0.7f), 1);
		}
		Text(Sl.Key, X + S(4.f), Y + S(2.f), S(9.f), HudWithAlpha(HudLabel, 0.9f));
		Text(Sl.Name, X + SlotW * 0.5f, Y + SlotW - S(13.f), S(8.f), HudWithAlpha(HudWhite, 0.75f), 1);
		X += SlotW + Gap;
	}
}

// ======================================================================== bottom right

void APressureHUD::DrawWeaponCard()
{
	const float Margin = S(28.f);
	const float W = S(310.f);
	const float H = S(124.f);
	const float X = Canvas->ClipX - Margin - W;
	const float Y = Canvas->ClipY - Margin - H;

	// Team bank chip above the card.
	const float BankY = Y - S(40.f);
	Panel(X + S(110.f), BankY, W - S(110.f), S(30.f), S(8.f), HudPanelBg, HudWithAlpha(HudGold, 0.45f));
	DrawRect(HudGold, X + S(110.f), BankY, S(3.f), S(30.f));
	Diamond(FVector2D(X + S(128.f), BankY + S(15.f)), S(6.f), HudGold, FLinearColor::Transparent);
	Text(TEXT("TEAM BANK"), X + S(142.f), BankY + S(9.f), S(10.f), HudLabel);
	Text(TEXT("1,240"), X + W - S(12.f), BankY + S(3.f), S(20.f), HudGold, 2);

	Panel(X, Y, W, H, S(14.f), HudPanelBg, HudWithAlpha(HudGold, 0.4f));
	Text(TEXT("ACTIVE WEAPON  //  01"), X + S(14.f), Y + S(8.f), S(9.f), HudWithAlpha(HudGold, 0.9f));
	Text(TEXT("READY"), X + W - S(18.f), Y + S(8.f), S(9.f), FLinearColor(0.4f, 1.f, 0.6f), 2);

	// Yo-yo glyph: two orbs with a dashed tether.
	const FVector2D G(X + S(60.f), Y + S(46.f));
	for (int32 k = -1; k <= 1; k += 2)
	{
		const FVector2D O = G + FVector2D(k * S(26.f), 0.f);
		Arc(O, S(13.f), 0.f, 360.f, k < 0 ? HudCyan : HudPurple, 2.f);
		Arc(O, S(6.f), 0.f, 360.f, HudWithAlpha(HudWhite, 0.7f), 1.5f);
	}
	for (int32 d = 0; d < 4; ++d)
	{
		DrawLine(G.X - S(12.f) + d * S(7.f), G.Y, G.X - S(9.f) + d * S(7.f), G.Y, HudWithAlpha(HudWhite, 0.6f), 1.f);
	}

	Text(TEXT("TWIN ORBIT"), X + S(14.f), Y + S(66.f), S(20.f), HudWhite);
	Text(TEXT("ENERGY YO-YO  //  PRIMARY"), X + S(14.f), Y + S(90.f), S(9.f), HudLabel);
	// Fusion level tag.
	Panel(X + S(14.f), Y + H - S(16.f) - S(2.f), S(84.f), S(14.f), S(4.f), HudWithAlpha(HudPurple, 0.25f), HudWithAlpha(HudPurple, 0.8f));
	Text(TEXT("FUSION LV.1"), X + S(56.f), Y + H - S(17.f), S(9.f), HudWhite, 1);

	Text(TEXT("24"), X + W - S(72.f), Y + S(20.f), S(48.f), HudWhite, 2);
	Text(TEXT("/ 120"), X + W - S(16.f), Y + S(48.f), S(14.f), HudWithAlpha(HudLabel, 0.9f), 2);
	Text(TEXT("RELOAD [R]"), X + W - S(16.f), Y + H - S(18.f), S(9.f), HudWithAlpha(HudLabel, 0.7f), 2);
}

void APressureHUD::DrawFPS()
{
	const float DeltaTime = FApp::GetDeltaTime();
	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		const float FPS = 1.f / DeltaTime;
		SmoothedFPS = SmoothedFPS <= 0.f ? FPS : FMath::Lerp(SmoothedFPS, FPS, 0.1f);
	}
	Text(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt(SmoothedFPS)), Canvas->ClipX - S(16.f), S(12.f), S(16.f), FLinearColor(0.6f, 1.f, 0.6f), 2);
}
