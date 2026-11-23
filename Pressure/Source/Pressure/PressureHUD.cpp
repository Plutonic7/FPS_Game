// PRESSURE - in-game HUD.

#include "PressureHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/Character.h"
#include "Misc/App.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"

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
	if (Settings->bShowFPS)
	{
		DrawFPS(UIScale);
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

	// Dash cooldown: a thin bar under the crosshair that fills up, hidden when ready.
	const float Remaining = Move->GetDashCooldownRemaining();
	if (Remaining > 0.f && Move->DashCooldown > 0.f)
	{
		const float Width = 60.f * UIScale;
		const float Height = FMath::Max(2.f, 4.f * UIScale);
		const float X = Center.X - Width * 0.5f;
		const float Y = Center.Y + 40.f * UIScale;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y, Width, Height);
		DrawRect(FLinearColor(1.f, 0.55f, 0.1f, 0.9f), X, Y, Width * (1.f - Remaining / Move->DashCooldown), Height);
	}

	// Grapple: a blue recharge bar below the dash bar...
	const float GrappleRemaining = Move->GetGrappleCooldownRemaining();
	if (GrappleRemaining > 0.f && Move->GrappleCooldown > 0.f)
	{
		const float Width = 60.f * UIScale;
		const float Height = FMath::Max(2.f, 4.f * UIScale);
		const float X = Center.X - Width * 0.5f;
		const float Y = Center.Y + 48.f * UIScale;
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

	UFont* Font = GEngine->GetLargeFont();
	const float TextScale = 1.2f * UIScale;
	const FString Speed = FString::Printf(TEXT("%d"), FMath::RoundToInt(Move->Velocity.Size2D()));
	float W, H;
	GetTextSize(Speed, W, H, Font, TextScale);
	const float BaseY = Canvas->ClipY * 0.80f;
	DrawText(Speed, FLinearColor::White, Center.X - W * 0.5f, BaseY, Font, TextScale);

	const TCHAR* State = Move->IsGrappling() ? TEXT("GRAPPLE") : Move->IsMantling() ? TEXT("MANTLE") : Move->IsSliding() ? TEXT("SLIDE")
		: Move->IsWallRunning() ? TEXT("WALL RUN") : TEXT("u/s");
	const float SmallScale = 0.7f * UIScale;
	float SW, SH;
	GetTextSize(State, SW, SH, Font, SmallScale);
	DrawText(State, FLinearColor(1.f, 0.78f, 0.15f), Center.X - SW * 0.5f, BaseY + H, Font, SmallScale);
}

void APressureHUD::DrawFPS(float UIScale)
{
	const float DeltaTime = FApp::GetDeltaTime();
	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		const float FPS = 1.f / DeltaTime;
		SmoothedFPS = SmoothedFPS <= 0.f ? FPS : FMath::Lerp(SmoothedFPS, FPS, 0.1f);
	}
	if (!GEngine)
	{
		return;
	}
	UFont* Font = GEngine->GetMediumFont();
	const FString Text = FString::Printf(TEXT("%d FPS"), FMath::RoundToInt(SmoothedFPS));
	float W, H;
	GetTextSize(Text, W, H, Font, UIScale);
	DrawText(Text, FLinearColor(0.6f, 1.f, 0.6f), Canvas->ClipX - W - 16.f * UIScale, 12.f * UIScale, Font, UIScale);
}
