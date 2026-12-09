// PRESSURE - in-game HUD.

#include "PressureHUD.h"
#include "CanvasItem.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "Misc/App.h"
#include "PressureCharacter.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"
#include "Rendering/SlateRenderer.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor HudCyan(0.25f, 0.85f, 1.f, 1.f);
	const FLinearColor HudPanel(0.02f, 0.03f, 0.05f, 0.55f);
	const FLinearColor HudDim(1.f, 1.f, 1.f, 0.18f);
	const FLinearColor HudLabel(0.75f, 0.85f, 0.95f, 0.85f);
}

APressureHUD::APressureHUD()
{
	// The engine's Roboto (a runtime font): drawn at real pixel sizes, so big text stays sharp.
	static ConstructorHelpers::FObjectFinder<UFont> Roboto(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	HUDFont = Roboto.Object;
}

void APressureHUD::BeginPlay()
{
	Super::BeginPlay();

	// Minimap: a camera looking straight down from above you (orthographic, so it's a flat map),
	// drawing into a small texture that DrawMinimap puts on screen. The HUD only exists on your own
	// machine, so this costs nothing for other players.
	MinimapTarget = NewObject<UTextureRenderTarget2D>(this);
	MinimapTarget->ClearColor = FLinearColor(0.02f, 0.03f, 0.05f, 1.f);
	MinimapTarget->InitAutoFormat(256, 256);
	MinimapTarget->UpdateResourceImmediate(true);

	MinimapCapture = NewObject<USceneCaptureComponent2D>(this, TEXT("MinimapCapture"));
	MinimapCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	MinimapCapture->OrthoWidth = MinimapWorldSize;
	MinimapCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	MinimapCapture->TextureTarget = MinimapTarget;
	MinimapCapture->bCaptureEveryFrame = true;
	MinimapCapture->bCaptureOnMovement = false;
	MinimapCapture->bAlwaysPersistRenderingState = true; // keeps exposure steady between frames
	MinimapCapture->ShowFlags.SetFog(false);
	MinimapCapture->ShowFlags.SetVolumetricFog(false);
	MinimapCapture->ShowFlags.SetMotionBlur(false);
	MinimapCapture->RegisterComponent();
}

void APressureHUD::DrawHUD()
{
	Super::DrawHUD();

	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!Canvas || !Settings)
	{
		return;
	}

	const FVector2D Center(FMath::RoundToFloat(Canvas->ClipX * 0.5f), FMath::RoundToFloat(Canvas->ClipY * 0.5f));
	const float UIScale = Canvas->ClipY / 1080.f; // text scales with resolution; the crosshair stays pixel-exact

	DrawCrosshair(Center, *Settings);
	DrawMovementInfo(Center, *Settings, UIScale);
	DrawMinimap(UIScale);
	DrawHealth(UIScale);
	if (Settings->bShowFPS)
	{
		DrawFPS(UIScale);
	}
}

// ---------------------------------------------------------------- text and shapes

void APressureHUD::DrawHUDText(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, bool bCentreX, bool bBold)
{
	if (!Canvas || !HUDFont)
	{
		return;
	}
	const FSlateFontInfo FontInfo(HUDFont, FMath::Max(1, FMath::RoundToInt(Size)), bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
	Item.bCentreX = bCentreX;
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f * Color.A));
	Canvas->DrawItem(Item);
}

FVector2D APressureHUD::MeasureHUDText(const FString& Text, float Size, bool bBold) const
{
	if (!HUDFont || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return FVector2D(Text.Len() * Size * 0.6f, Size * 1.3f); // rough fallback
	}
	const FSlateFontInfo FontInfo(HUDFont, FMath::Max(1, FMath::RoundToInt(Size)), bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, FontInfo);
}

void APressureHUD::DrawArc(const FVector2D& Center, float Radius, float StartDeg, float EndDeg, const FLinearColor& Color, float Thickness)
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

void APressureHUD::DrawMovementInfo(const FVector2D& Center, const UPressureGameUserSettings& Settings, float UIScale)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (!Move || !GEngine)
	{
		return;
	}

	// Stamina: an arc under the crosshair, one segment per dash charge.
	DrawStaminaArc(Center, Move->GetDashCharges(), Move->DashMaxCharges, UIScale);

	// Grapple: a blue recharge bar below the stamina arc...
	const float GrappleRemaining = Move->GetGrappleCooldownRemaining();
	if (GrappleRemaining > 0.f && Move->GrappleCooldown > 0.f)
	{
		const float Width = 60.f * UIScale;
		const float Height = FMath::Max(2.f, 4.f * UIScale);
		const float X = Center.X - Width * 0.5f;
		const float Y = Center.Y + 56.f * UIScale;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y, Width, Height);
		DrawRect(FLinearColor(0.2f, 0.6f, 1.f, 0.9f), X, Y, Width * (1.f - GrappleRemaining / Move->GrappleCooldown), Height);
	}
	// ...and corner brackets around the crosshair when it's ready and you're aiming at something in range.
	FHitResult GrappleHit;
	if (GrappleRemaining <= 0.f && !Move->IsGrappling() && Move->FindGrappleTarget(GrappleHit))
	{
		const float R = 16.f * UIScale;
		const float L = 6.f * UIScale;
		const FLinearColor Cyan(0.2f, 0.85f, 1.f, 0.9f);
		for (const FVector2D& Corner : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(1, 1)})
		{
			const FVector2D P = Center + Corner * R;
			DrawLine(P.X, P.Y, P.X - Corner.X * L, P.Y, Cyan, 2.f);
			DrawLine(P.X, P.Y, P.X, P.Y - Corner.Y * L, Cyan, 2.f);
		}
	}

	if (!Settings.bShowSpeedometer)
	{
		return;
	}

	// Speed and movement state, below the centre of the screen. Larger text than before.
	const FString Speed = FString::Printf(TEXT("%d"), FMath::RoundToInt(Move->Velocity.Size2D()));
	const float SpeedSize = 30.f * UIScale;
	const float BaseY = Canvas->ClipY * 0.78f;
	DrawHUDText(Speed, Center.X, BaseY, SpeedSize, FLinearColor::White, true);

	const TCHAR* State = Move->IsGrappling() ? TEXT("GRAPPLE") : Move->IsMantling() ? TEXT("MANTLE") : Move->IsSliding() ? TEXT("SLIDE")
		: Move->IsWallRunning() ? TEXT("WALL RUN") : Move->IsOnMonkeyBar() ? TEXT("MONKEY BAR  -  JUMP TO LAUNCH") : TEXT("u/s");
	DrawHUDText(State, Center.X, BaseY + MeasureHUDText(Speed, SpeedSize).Y, 17.f * UIScale, FLinearColor(1.f, 0.78f, 0.15f), true);
}

void APressureHUD::DrawStaminaArc(const FVector2D& Center, float Charges, int32 MaxCharges, float UIScale)
{
	// The arc spans 100 degrees centred straight down (90 = down on screen), split into one segment
	// per charge with small gaps. Charges fill left to right. Ready charges are bright; the one
	// refilling fills up dimmer. The whole arc fades back when you're full.
	if (MaxCharges <= 0)
	{
		return;
	}
	const float Radius = 34.f * UIScale;
	const float Thickness = FMath::Max(2.f, 4.f * UIScale);
	constexpr float Span = 100.f;
	constexpr float Gap = 6.f;
	const float Left = 90.f + Span * 0.5f;
	const float SegmentSpan = (Span - Gap * (MaxCharges - 1)) / MaxCharges;
	const bool bFull = Charges >= MaxCharges - KINDA_SMALL_NUMBER;
	const float Alpha = bFull ? 0.45f : 0.95f;

	for (int32 i = 0; i < MaxCharges; ++i)
	{
		// Going left to right on screen means the angle goes down.
		const float Start = Left - i * (SegmentSpan + Gap);
		const float End = Start - SegmentSpan;
		DrawArc(Center, Radius, Start, End, FLinearColor(1.f, 1.f, 1.f, 0.15f), Thickness);

		const float Fill = FMath::Clamp(Charges - i, 0.f, 1.f);
		if (Fill > 0.f)
		{
			const bool bReady = Fill >= 1.f;
			FLinearColor Color = bReady ? HudCyan : FLinearColor(0.5f, 0.6f, 0.7f, 1.f);
			Color.A = bReady ? Alpha : 0.7f;
			DrawArc(Center, Radius, Start, Start - SegmentSpan * Fill, Color, Thickness);
		}
	}
}

void APressureHUD::DrawHealth(float UIScale)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || Character->GetMaxHealth() <= 0.f)
	{
		return;
	}

	// Bottom left, just right of the minimap: a label, a big number and a bar split into 10 segments.
	const float Margin = 28.f * UIScale;
	const float X = Margin + MinimapScreenSize * UIScale + 24.f * UIScale;
	const float BarW = 320.f * UIScale;
	const float BarH = 16.f * UIScale;
	const float BarY = Canvas->ClipY - Margin - BarH;

	const float Fraction = FMath::Clamp(Character->GetHealth() / Character->GetMaxHealth(), 0.f, 1.f);
	const FLinearColor Fill = Fraction > 0.3f ? FLinearColor(0.92f, 0.95f, 1.f, 0.95f) : FLinearColor(1.f, 0.25f, 0.2f, 0.95f);

	const FString Number = FString::Printf(TEXT("%d"), FMath::CeilToInt(Character->GetHealth()));
	const float NumberSize = 34.f * UIScale;
	const FVector2D NumberDims = MeasureHUDText(Number, NumberSize);
	DrawHUDText(Number, X, BarY - NumberDims.Y - 2.f * UIScale, NumberSize, Fill);
	DrawHUDText(TEXT("HEALTH"), X + NumberDims.X + 10.f * UIScale, BarY - 22.f * UIScale, 13.f * UIScale, HudLabel);

	DrawRect(HudPanel, X - 3.f * UIScale, BarY - 3.f * UIScale, BarW + 6.f * UIScale, BarH + 6.f * UIScale);
	constexpr int32 Segments = 10;
	const float SegGap = 3.f * UIScale;
	const float SegW = (BarW - SegGap * (Segments - 1)) / Segments;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float SegX = X + i * (SegW + SegGap);
		DrawRect(HudDim, SegX, BarY, SegW, BarH);
		const float SegFill = FMath::Clamp(Fraction * Segments - i, 0.f, 1.f);
		if (SegFill > 0.f)
		{
			DrawRect(Fill, SegX, BarY, SegW * SegFill, BarH);
		}
	}
}

void APressureHUD::DrawMinimap(float UIScale)
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn || !MinimapCapture || !MinimapTarget)
	{
		return;
	}

	// Move the overhead camera with you and turn it with your view, so up on the map is where you face.
	const float Yaw = (PlayerOwner ? PlayerOwner->GetControlRotation() : Pawn->GetActorRotation()).Yaw;
	MinimapCapture->OrthoWidth = MinimapWorldSize;
	MinimapCapture->SetWorldLocationAndRotation(Pawn->GetActorLocation() + FVector(0.f, 0.f, MinimapCameraHeight), FRotator(-90.f, Yaw, 0.f));

	const float Size = MinimapScreenSize * UIScale;
	const float Margin = 28.f * UIScale;
	const float X = Margin;
	const float Y = Canvas->ClipY - Margin - Size;
	const FVector2D MapCentre(X + Size * 0.5f, Y + Size * 0.5f);

	DrawRect(HudPanel, X - 4.f * UIScale, Y - 4.f * UIScale, Size + 8.f * UIScale, Size + 8.f * UIScale);
	DrawTexture(MinimapTarget, X, Y, Size, Size, 0.f, 0.f, 1.f, 1.f, FLinearColor::White, BLEND_Opaque);

	// Other players: dots, kept inside the map's edge.
	const float PixelsPerCm = Size / MinimapWorldSize;
	const FRotator YawRot(0.f, Yaw, 0.f);
	const FVector Forward = YawRot.Vector();
	const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It)
	{
		if (*It == Pawn)
		{
			continue;
		}
		const FVector Offset = It->GetActorLocation() - Pawn->GetActorLocation();
		FVector2D P(FVector::DotProduct(Offset, Right) * PixelsPerCm, -FVector::DotProduct(Offset, Forward) * PixelsPerCm);
		const float Edge = Size * 0.5f - 5.f * UIScale;
		P.X = FMath::Clamp(P.X, -Edge, Edge);
		P.Y = FMath::Clamp(P.Y, -Edge, Edge);
		const float Dot = 8.f * UIScale;
		DrawRect(FLinearColor(1.f, 0.3f, 0.25f, 1.f), MapCentre.X + P.X - Dot * 0.5f, MapCentre.Y + P.Y - Dot * 0.5f, Dot, Dot);
	}

	// You: an arrow in the middle pointing up (the way you're facing).
	const float A = 9.f * UIScale;
	const FVector2D Tip = MapCentre + FVector2D(0.f, -A);
	const FVector2D BackLeft = MapCentre + FVector2D(-A * 0.7f, A * 0.8f);
	const FVector2D BackRight = MapCentre + FVector2D(A * 0.7f, A * 0.8f);
	const float LineW = FMath::Max(1.5f, 2.5f * UIScale);
	DrawLine(Tip.X, Tip.Y, BackLeft.X, BackLeft.Y, HudCyan, LineW);
	DrawLine(Tip.X, Tip.Y, BackRight.X, BackRight.Y, HudCyan, LineW);
	DrawLine(BackLeft.X, BackLeft.Y, MapCentre.X, MapCentre.Y + A * 0.3f, HudCyan, LineW);
	DrawLine(BackRight.X, BackRight.Y, MapCentre.X, MapCentre.Y + A * 0.3f, HudCyan, LineW);

	// Thin frame.
	const FLinearColor Frame(0.25f, 0.85f, 1.f, 0.6f);
	DrawLine(X, Y, X + Size, Y, Frame, 1.5f);
	DrawLine(X + Size, Y, X + Size, Y + Size, Frame, 1.5f);
	DrawLine(X + Size, Y + Size, X, Y + Size, Frame, 1.5f);
	DrawLine(X, Y + Size, X, Y, Frame, 1.5f);
}

void APressureHUD::DrawFPS(float UIScale)
{
	const float DeltaTime = FApp::GetDeltaTime();
	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		const float FPS = 1.f / DeltaTime;
		SmoothedFPS = SmoothedFPS <= 0.f ? FPS : FMath::Lerp(SmoothedFPS, FPS, 0.1f);
	}
	const FString Text = FString::Printf(TEXT("%d FPS"), FMath::RoundToInt(SmoothedFPS));
	const float Size = 18.f * UIScale;
	const FVector2D Dims = MeasureHUDText(Text, Size);
	DrawHUDText(Text, Canvas->ClipX - Dims.X - 16.f * UIScale, 12.f * UIScale, Size, FLinearColor(0.6f, 1.f, 0.6f));
}
