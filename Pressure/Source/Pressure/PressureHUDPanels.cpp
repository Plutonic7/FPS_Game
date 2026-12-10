// PRESSURE - the HUD panels the match and the ship share (layout: PressureHUD.h).

#include "PressureHUD.h"
#include "PressureHUDStyle.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "PressureCharacter.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"
#include "Rendering/SlateRenderer.h"
#include "UI/PressureFont.h"
#include "Weapons/PressureStation.h"

using namespace PressureHUDStyle;

// ======================================================================== text and plates

void APressureHUD::Text(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align, bool bTitle)
{
	if (!Canvas || InText.IsEmpty() || Color.A <= 0.01f)
	{
		return;
	}
	if (Align != 0)
	{
		const float W = Measure(InText, Size, bTitle).X;
		X -= Align == 1 ? W * 0.5f : W;
	}
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X), FMath::RoundToFloat(Y)), FText::FromString(InText), PressureFont(Size, bTitle), Color);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.75f * Color.A));
	Canvas->DrawItem(Item);
}

FVector2D APressureHUD::Measure(const FString& InText, float Size, bool bTitle) const
{
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return FVector2D(InText.Len() * Size * 0.6f, Size * 1.3f);
	}
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(InText, PressureFont(Size, bTitle));
}

void APressureHUD::Panel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Accent)
{
	DrawRect(Fill, X, Y, W, H);
	DrawRect(HudWithAlpha(Accent, FMath::Min(Accent.A, 0.3f)), X, Y, W, 1.f);
	DrawRect(Accent, X, Y, FMath::Min(W * 0.25f, S(48.f)), FMath::Max(1.f, S(2.f)));
}

// ======================================================================== combo

void APressureHUD::NotifyStrike(EPressureMove Move, const TCHAR* Name, bool bFinisher)
{
	const double Now = GetWorld()->GetTimeSeconds();
	Combo.Add(Move, Now, Name);
	if (bFinisher)
	{
		Combo.AddLink(TEXT("THREE HIT"), 30, Move, Now);
	}
}

void APressureHUD::UpdateCombo(float DeltaTime)
{
	const double Now = GetWorld()->GetTimeSeconds();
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

		// Held moves first, so a link made on this frame still sees them.
		const TPair<bool, EPressureMove> Held[] = { { bSliding, EPressureMove::Slide }, { bWallRun, EPressureMove::WallRun },
			{ bGrapple, EPressureMove::Grapple }, { bMantle, EPressureMove::Mantle }, { bBar, EPressureMove::Bar } };
		for (const TPair<bool, EPressureMove>& Pair : Held)
		{
			if (Pair.Key)
			{
				Combo.Hold(Pair.Value, Now);
			}
		}
		// Leaving a wall upwards is a wall jump even though it spends no jump.
		const bool bWallJump = bPrevWallRun && !bWallRun && Move->Velocity.Z > 100.f;
		if (bWallJump || Jumps > PrevJumpCount) { Combo.Add(!bWallJump && Jumps >= 2 ? EPressureMove::DoubleJump : EPressureMove::Jump, Now); }
		if (bDash && !bPrevDash)       { Combo.Add(EPressureMove::Dash, Now); }
		if (bMantle && !bPrevMantle)   { Combo.Add(EPressureMove::Mantle, Now); }
		if (bSliding && !bPrevSliding) { Combo.Add(EPressureMove::Slide, Now); }
		if (bWallRun && !bPrevWallRun) { Combo.Add(EPressureMove::WallRun, Now); }
		if (bGrapple && !bPrevGrapple) { Combo.Add(EPressureMove::Grapple, Now); }
		if (bBar && !bPrevBar)         { Combo.Add(EPressureMove::Bar, Now); }

		bPrevDash = bDash; bPrevSliding = bSliding; bPrevWallRun = bWallRun; bPrevGrapple = bGrapple;
		bPrevMantle = bMantle; bPrevBar = bBar; PrevJumpCount = Jumps;
	}

	// HEAT placeholder: follows the chain's rank, cools off slowly once the chain ends.
	const float Target = Combo.IsLive(Now) ? FMath::Min((Combo.Rank() + 1) * 0.2f, Combo.Score * Combo.Multiplier() / 600.f) : 0.f;
	HeatDisplay = Target > HeatDisplay ? FMath::FInterpTo(HeatDisplay, Target, DeltaTime, 6.f)
		: Combo.IsLive(Now) ? HeatDisplay : FMath::Max(0.f, HeatDisplay - DeltaTime * 0.04f);
}

void APressureHUD::DrawComboMeter(const FVector2D& Center, bool bAlwaysShow)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bLive = Combo.IsLive(Now);
	const float Fade = bLive ? FMath::Clamp((FPressureCombo::Timeout - static_cast<float>(Combo.IdleTime(Now))) / 0.6f, 0.f, 1.f) : 0.f;
	const float A = bAlwaysShow ? 1.f : Fade;
	if (A <= 0.f)
	{
		return;
	}
	static const TCHAR* Ranks[] = { TEXT("D"), TEXT("C"), TEXT("B"), TEXT("A"), TEXT("S") };
	const FLinearColor Colors[] = { HudLabel, HudReserve, HudCyan, HudHeatOrange, HudHeatPink };
	const int32 Rank = bLive ? Combo.Rank() : 0;
	const float X = Center.X + S(300.f);
	const float Y = Center.Y - S(150.f);
	const float W = S(270.f);
	const int32 Rows = bLive ? Combo.Feed.Num() : 0;

	Panel(X, Y, W, S(96.f) + Rows * S(22.f), HudWithAlpha(HudPanelBg, HudPanelBg.A * A), HudWithAlpha(Colors[Rank], A));
	Text(Ranks[Rank], X + S(46.f), Y + S(2.f), S(64.f), HudWithAlpha(Colors[Rank], A), 1);
	Text(TEXT("COMBO"), X + S(94.f), Y + S(14.f), S(13.f), HudWithAlpha(HudLabel, A));
	Text(FString::FromInt(bLive ? FMath::RoundToInt(Combo.Score * Combo.Multiplier()) : 0), X + S(94.f), Y + S(33.f), S(28.f), HudWithAlpha(HudWhite, A));
	if (bLive && Combo.Multiplier() > 1.f)
	{
		Text(FString::Printf(TEXT("×%.2f"), Combo.Multiplier()), X + W - S(12.f), Y + S(14.f), S(16.f), HudWithAlpha(HudGold, A), 2);
	}
	// Time left before the chain drops.
	const float Left = bLive ? FMath::Clamp(1.f - static_cast<float>(Combo.IdleTime(Now)) / FPressureCombo::Timeout, 0.f, 1.f) : 0.f;
	DrawRect(HudWithAlpha(HudDim, HudDim.A * A), X + S(12.f), Y + S(80.f), W - S(24.f), S(3.f));
	DrawRect(HudWithAlpha(Colors[Rank], A), X + S(12.f), Y + S(80.f), (W - S(24.f)) * Left, S(3.f));

	for (int32 i = 0; i < Rows; ++i)
	{
		const FPressureCombo::FEntry& Entry = Combo.Feed[i];
		const float RowY = Y + S(90.f) + i * S(22.f);
		const FLinearColor C = Entry.bLink ? HudGold : HudWhite;
		const float RowA = A * (1.f - i * 0.12f);
		Text(Entry.Name, X + S(12.f), RowY, S(14.f), HudWithAlpha(C, RowA));
		Text(FString::Printf(TEXT("+%d"), Entry.Points), X + W - S(12.f), RowY, S(14.f), HudWithAlpha(C, RowA), 2);
	}
}

// ======================================================================== centre

void APressureHUD::DrawMovementInfo(const FVector2D& Center)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (!Move)
	{
		return;
	}

	DrawStaminaArc(Center, Move->GetDashCharges(), Move->DashMaxCharges);

	if (Character->GetItemLevel(EPressureItem::Grapple) <= 0)
	{
		return;
	}
	// Corner brackets around the crosshair when the grapple is ready and has an anchor in range.
	FHitResult GrappleHit;
	if (Move->GetGrappleCooldownRemaining() <= 0.f && !Move->IsGrappling() && Move->FindGrappleTarget(GrappleHit))
	{
		const float R = S(16.f);
		const float L = S(6.f);
		for (const FVector2D& Corner : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(1, 1)})
		{
			const FVector2D P = Center + Corner * R;
			DrawLine(P.X, P.Y, P.X - Corner.X * L, P.Y, HudCyan, 2.f);
			DrawLine(P.X, P.Y, P.X, P.Y - Corner.Y * L, HudCyan, 2.f);
		}
	}
}

void APressureHUD::ShowNotice(const FString& InText)
{
	Notice = InText;
	NoticeEnd = Time + 2.2f;
}

void APressureHUD::DrawPrompts(const FVector2D& Center)
{
	if (Time < NoticeEnd)
	{
		Text(Notice, Center.X, Center.Y + S(70.f), S(18.f), HudWithAlpha(HudGold, FMath::Min(1.f, (NoticeEnd - Time) / 0.4f)), 1);
	}

	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	const APressureStation* Station = Character ? APressureStation::FindInReach(Character) : nullptr;
	if (!Station || Station->Kind != EPressureStationKind::Storage)
	{
		bStorageOpen = false; // walking away shuts the locker
	}
	if (bStorageOpen)
	{
		DrawStorage(Center);
		return;
	}
	if (Station)
	{
		const FString Prompt = Station->Prompt(*Character);
		const float W = Measure(Prompt, S(20.f)).X + S(40.f);
		Panel(Center.X - W * 0.5f, Center.Y + S(120.f), W, S(40.f), HudPanelBg, HudCyan);
		Text(Prompt, Center.X, Center.Y + S(128.f), S(20.f), HudWhite, 1);
	}
}

void APressureHUD::DrawStorage(const FVector2D& Center)
{
	// shortcut: a view-only list; placing furniture and lights comes when ship decorating exists.
	static const TCHAR* Furniture[] = { TEXT("CREW BUNK"), TEXT("GALLEY TABLE"), TEXT("BRIDGE CHAIR"), TEXT("WEAPON RACK"), TEXT("SUPPLY CRATE") };
	static const TCHAR* Lighting[] = { TEXT("STRIP LIGHT  COOL"), TEXT("STRIP LIGHT  RED"), TEXT("FLOOR LAMP"), TEXT("HAZARD BEACON"), TEXT("HOLO PANEL") };

	const float W = S(640.f);
	const float H = S(300.f);
	const float X = Center.X - W * 0.5f;
	const float Y = Center.Y - H * 0.5f;
	Panel(X, Y, W, H, HudWithAlpha(HudPanelBg, 0.92f), HudCyan);
	Text(TEXT("STORAGE"), X + S(24.f), Y + S(14.f), S(30.f), HudWhite, 0, true);
	Text(TEXT("[E]  CLOSE"), X + W - S(24.f), Y + S(24.f), S(14.f), HudLabel, 2);
	const TCHAR* const* Columns[] = { Furniture, Lighting };
	const TCHAR* Titles[] = { TEXT("FURNITURE"), TEXT("LIGHTING") };
	for (int32 c = 0; c < 2; ++c)
	{
		const float CX = X + S(24.f) + c * W * 0.5f;
		Text(Titles[c], CX, Y + S(70.f), S(14.f), HudCyan);
		for (int32 i = 0; i < 5; ++i)
		{
			const float RowY = Y + S(98.f) + i * S(36.f);
			DrawRect(HudDim, CX, RowY, W * 0.5f - S(48.f), S(30.f));
			Text(Columns[c][i], CX + S(10.f), RowY + S(6.f), S(14.f), HudWhite);
		}
	}
}

// ======================================================================== top right

void APressureHUD::DrawTopRight(const UPressureGameUserSettings& Settings)
{
	const float W = S(260.f);
	const float X = Canvas->ClipX - S(28.f) - W;
	float Y = S(24.f);

	if (Settings.bShowFPS)
	{
		const float DeltaTime = FApp::GetDeltaTime();
		if (DeltaTime > KINDA_SMALL_NUMBER)
		{
			SmoothedFPS = SmoothedFPS <= 0.f ? 1.f / DeltaTime : FMath::Lerp(SmoothedFPS, 1.f / DeltaTime, 0.1f);
		}
		Text(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt(SmoothedFPS)), X + W, S(4.f), S(12.f), HudLabel, 2);
	}

	const ACharacter* Character = Cast<ACharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (Settings.bShowSpeedometer && Move)
	{
		const float Speed = Move->Velocity.Size2D();
		constexpr float Top = 2000.f; // full scale of the gauge, u/s
		const TCHAR* State = Move->IsGrappling() ? TEXT("GRAPPLE") : Move->IsMantling() ? TEXT("MANTLE") : Move->IsSliding() ? TEXT("SLIDE")
			: Move->IsWallRunning() ? TEXT("WALL RUN") : Move->IsOnMonkeyBar() ? TEXT("BAR  ·  JUMP TO LAUNCH") : Move->IsDashing() ? TEXT("DASH") : TEXT("");
		Panel(X, Y, W, S(86.f), HudPanelBg, HudCyan);
		Text(FString::FromInt(FMath::RoundToInt(Speed)), X + W - S(54.f), Y + S(8.f), S(40.f), HudWhite, 2);
		Text(TEXT("U/S"), X + W - S(12.f), Y + S(30.f), S(14.f), HudLabel, 2);
		Text(State, X + S(12.f), Y + S(12.f), S(12.f), HudGold);
		constexpr int32 Ticks = 24;
		const float TickW = (W - S(24.f)) / Ticks;
		for (int32 i = 0; i < Ticks; ++i)
		{
			const bool bOn = Speed > Top * (i + 0.5f) / Ticks;
			const float H = S(8.f) + S(8.f) * i / Ticks;
			DrawRect(bOn ? (i < Ticks * 2 / 3 ? HudCyan : HudHeatOrange) : HudDim, X + S(12.f) + i * TickW, Y + S(76.f) - H, TickW - S(2.f), H);
		}
		Y += S(94.f);
	}

	if (!IsMatchHUD())
	{
		return;
	}
	// Team bank (placeholder until the economy exists).
	Panel(X, Y, W, S(34.f), HudPanelBg, HudGold);
	Diamond(FVector2D(X + S(18.f), Y + S(17.f)), S(6.f), HudGold, FLinearColor::Transparent);
	Text(TEXT("TEAM BANK"), X + S(32.f), Y + S(10.f), S(12.f), HudLabel);
	Text(TEXT("1,240"), X + W - S(12.f), Y + S(5.f), S(20.f), HudGold, 2);
	Y += S(42.f);

	// Teammate cards. No teams yet: placeholders for Loom and Brace.
	const TCHAR* Names[2] = { TEXT("LOOM"), TEXT("BRACE") };
	for (int32 i = 0; i < 2; ++i, Y += S(44.f))
	{
		const float Fraction = i == 0 ? 1.f : 0.72f;
		Panel(X, Y, W, S(38.f), HudPanelBg, HudWest);
		Text(Names[i], X + S(12.f), Y + S(7.f), S(14.f), HudWhite);
		Text(FString::Printf(TEXT("%d"), FMath::RoundToInt(Fraction * 100.f)), X + W - S(12.f), Y + S(7.f), S(14.f), HudWhite, 2);
		DrawRect(HudDim, X + S(12.f), Y + S(28.f), W - S(24.f), S(4.f));
		DrawRect(HudWithAlpha(HudWhite, 0.85f), X + S(12.f), Y + S(28.f), (W - S(24.f)) * Fraction, S(4.f));
	}
}

// ======================================================================== bottom

void APressureHUD::DrawVitals()
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || Character->GetMaxHealth() <= 0.f)
	{
		return;
	}
	const float Margin = S(28.f);
	const float X = IsMatchHUD() ? Margin + MinimapScreenSize * UIScale + S(26.f) : Margin;
	const float W = S(340.f);
	const float H = S(100.f);
	const float Y = Canvas->ClipY - Margin - H;
	const float Fraction = FMath::Clamp(Character->GetHealth() / Character->GetMaxHealth(), 0.f, 1.f);
	const bool bLow = Fraction <= 0.3f;
	const FLinearColor Fill = bLow ? HudHostile : HudWhite;

	Panel(X, Y, W, H, HudPanelBg, bLow ? HudHostile : HudCyan);
	const EPressureClass Class = Character->GetLoadoutClass();
	Text(Class == EPressureClass::None ? TEXT("RECRUIT") : FPressureLoadoutRules::Kit(Class).Name, X + S(16.f), Y + S(10.f), S(14.f), HudCyan);
	for (int32 i = 0; i < 5; ++i) // hearts: placeholder, Plan.md section 10
	{
		Heart(FVector2D(X + W - S(100.f) + i * S(20.f), Y + S(19.f)), S(7.f), HudHostile);
	}
	const FString Number = FString::FromInt(FMath::CeilToInt(Character->GetHealth()));
	Text(Number, X + S(16.f), Y + S(28.f), S(40.f), Fill);
	Text(FString::Printf(TEXT("/ %d"), FMath::RoundToInt(Character->GetMaxHealth())), X + S(24.f) + Measure(Number, S(40.f)).X, Y + S(46.f), S(14.f), HudLabel);

	constexpr int32 Segments = 20;
	const float SegW = (W - S(32.f)) / Segments;
	for (int32 i = 0; i < Segments; ++i)
	{
		DrawRect(HudDim, X + S(16.f) + i * SegW, Y + H - S(18.f), SegW - S(2.f), S(8.f));
		const float SegFill = FMath::Clamp(Fraction * Segments - i, 0.f, 1.f);
		if (SegFill > 0.f)
		{
			DrawRect(Fill, X + S(16.f) + i * SegW, Y + H - S(18.f), (SegW - S(2.f)) * SegFill, S(8.f));
		}
	}
}

void APressureHUD::DrawHeatReserve()
{
	const float W = S(460.f);
	const float X = Canvas->ClipX * 0.5f - W * 0.5f;
	const float Y = Canvas->ClipY - S(122.f);
	constexpr float Engage = 0.4f;
	const bool bCanFight = HeatDisplay >= Engage;

	Text(TEXT("HEAT"), X, Y - S(20.f), S(13.f), HudHeatPink);
	Text(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(HeatDisplay * 100.f)), X + W, Y - S(20.f), S(13.f), HudWhite, 2);
	StripedBar(X, Y, W, S(10.f), HeatDisplay, HudHeatPink, HudHeatOrange, Time * S(30.f));
	DrawRect(bCanFight ? HudGold : HudWithAlpha(HudWhite, 0.5f), X + W * Engage - 1.f, Y - S(4.f), 2.f, S(14.f));

	// RESERVE (placeholder until parries exist).
	DrawRect(HudDim, X, Y + S(15.f), W, S(3.f));
	DrawRect(HudReserve, X, Y + S(15.f), W * 0.72f, S(3.f));
}

void APressureHUD::DrawAbilityStrip()
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!Move || !Settings)
	{
		return;
	}
	const float SlotW = S(62.f);
	const float Gap = S(10.f);
	const float Y = Canvas->ClipY - S(28.f) - SlotW;
	float X = Canvas->ClipX * 0.5f - (SlotW * 3.f + Gap * 2.f) * 0.5f;

	auto Slot = [&](const FString& Key, const TCHAR* Name, bool bReady, float Cooldown, const FString& Middle, const FLinearColor& Accent)
	{
		Panel(X, Y, SlotW, SlotW, HudPanelBg, HudWithAlpha(Accent, bReady ? 1.f : 0.25f));
		if (Cooldown > 0.f)
		{
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.08f), X, Y + SlotW * Cooldown, SlotW, SlotW * (1.f - Cooldown));
		}
		Text(Key, X + SlotW * 0.5f, Y + S(6.f), S(10.f), HudLabel, 1);
		Text(Middle, X + SlotW * 0.5f, Y + S(20.f), S(20.f), HudWithAlpha(HudWhite, bReady ? 1.f : 0.45f), 1);
		Text(Name, X + SlotW * 0.5f, Y + SlotW - S(15.f), S(10.f), HudWithAlpha(bReady ? Accent : HudLabel, 0.95f), 1);
		X += SlotW + Gap;
	};
	auto KeyName = [&](FName Action) { return Settings->GetKey(Action).GetDisplayName(false).ToString().ToUpper().Replace(TEXT("LEFT "), TEXT("L ")); };

	const int32 Charges = FMath::FloorToInt(Move->GetDashCharges() + KINDA_SMALL_NUMBER);
	Slot(KeyName(UPressureGameUserSettings::ActionDash), TEXT("DASH"), Charges > 0, 0.f, FString::FromInt(Charges), HudCyan);

	const bool bHasGrapple = Character->GetItemLevel(EPressureItem::Grapple) > 0;
	const float Remaining = bHasGrapple ? Move->GetGrappleCooldownRemaining() : 0.f;
	Slot(KeyName(UPressureGameUserSettings::ActionGrapple), TEXT("GRAPPLE"), bHasGrapple && Remaining <= 0.f,
		Remaining > 0.f && Move->GrappleCooldown > 0.f ? Remaining / Move->GrappleCooldown : 0.f,
		!bHasGrapple ? FString(TEXT("--")) : Remaining > 0.f ? FString::Printf(TEXT("%.1f"), Remaining) : FString(TEXT("OK")), HudCyan);

	Slot(TEXT("F"), TEXT("ULT"), HeatDisplay >= 0.999f, 0.f, FString::Printf(TEXT("%d"), FMath::RoundToInt(HeatDisplay * 100.f)), HudHeatPink);
}

void APressureHUD::DrawWeaponCard()
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!Character || !Settings)
	{
		return;
	}
	const float W = S(310.f);
	const float H = S(124.f);
	const float X = Canvas->ClipX - S(28.f) - W;
	const float Y = Canvas->ClipY - S(28.f) - H;
	const int32 Level = Character->GetItemLevel(EPressureItem::Yoyo);

	Panel(X, Y, W, H, HudPanelBg, HudGold);
	Text(Level > 0 ? TEXT("TWIN ORBIT") : TEXT("FISTS"), X + S(16.f), Y + H - S(52.f), S(22.f), HudWhite);

	// Infinity, drawn: the font has no glyph for it.
	auto Infinity = [&](float IX, float IY, float R, const FLinearColor& Color)
	{
		Arc(FVector2D(IX - R, IY), R, 0.f, 360.f, Color, 2.f);
		Arc(FVector2D(IX + R, IY), R, 0.f, 360.f, Color, 2.f);
	};

	if (Level <= 0)
	{
		Text(TEXT("3 HIT CHAIN"), X + S(16.f), Y + H - S(18.f), S(10.f), HudLabel);
		Infinity(X + W - S(46.f), Y + S(46.f), S(13.f), HudWhite);
		return;
	}
	const bool bReloading = Character->IsReloading();
	const int32 Ammo = Character->GetYoyoAmmo();
	const FLinearColor AmmoColor = Ammo <= 2 ? HudHostile : HudWhite;
	Text(FString::Printf(TEXT("LV.%d"), Level), X + S(16.f), Y + H - S(16.f), S(10.f), HudPurple);
	Text(FString::FromInt(Ammo), X + W - S(84.f), Y + S(14.f), S(52.f), AmmoColor, 2);
	Text(TEXT("/"), X + W - S(70.f), Y + S(42.f), S(18.f), HudLabel);
	Infinity(X + W - S(32.f), Y + S(52.f), S(8.f), HudLabel);
	for (int32 i = 0; i < FPressureLoadoutRules::YoyoClip; ++i)
	{
		DrawRect(i < Ammo ? HudGold : HudDim, X + S(16.f) + i * S(14.f), Y + S(18.f), S(10.f), S(22.f));
	}
	Text(bReloading ? FString(TEXT("RELOADING")) : FString::Printf(TEXT("[%s]  RELOAD"), *Settings->GetKey(UPressureGameUserSettings::ActionReload).GetDisplayName(false).ToString().ToUpper()),
		X + W - S(14.f), Y + H - S(18.f), S(10.f), bReloading ? HudGold : HudLabel, 2);
}
