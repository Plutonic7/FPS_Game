// PRESSURE - the HUD panels the match and the ship share (layout: PressureHUD.h).

#include "PressureHUD.h"
#include "PressureHUDStyle.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "PressureCharacter.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"
#include "Rendering/SlateRenderer.h"
#include "UI/PressureFont.h"
#include "Weapons/PressureStation.h"

using namespace PressureHUDStyle;

namespace
{
	TAutoConsoleVariable<int32> CVarHudDemo(TEXT("pressure.HudDemo"), 0,
		TEXT("HUD preview: feeds scripted style bonuses and hit markers. N > 0 climbs the style meter up to rank N-1 (8 = the top rank)."));

	/** How long a line stays in the style feed after its last bump (seconds). */
	constexpr float FeedLife = 4.5f;
	constexpr int32 FeedRows = 7;
}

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
	// A hard drop shadow, not a soft one: it scales with the text so it stays visible at 4K.
	const float Offset = FMath::Max(1.f, FMath::RoundToFloat(Size * (bTitle ? 0.05f : 0.07f)));
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.85f * Color.A), FVector2D(Offset, Offset));
	Canvas->DrawItem(Item);
}

FVector2D APressureHUD::Measure(const FString& InText, float Size, bool bTitle) const
{
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return FVector2D(InText.Len() * Size * 0.5f, Size * 1.3f);
	}
	return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(InText, PressureFont(Size, bTitle));
}

void APressureHUD::BigText(const FString& InText, float X, float Y, float Size, const FLinearColor& Color, int32 Align, float Scale, float ShadowOffset)
{
	// Y is the text's vertical centre, so a scale pop grows evenly around it.
	if (!Canvas || InText.IsEmpty() || Color.A <= 0.01f)
	{
		return;
	}
	const FVector2D Box = Measure(InText, Size, true) * Scale;
	const float Left = X - (Align == 1 ? Box.X * 0.5f : Align == 2 ? Box.X : 0.f);
	FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(Left), FMath::RoundToFloat(Y - Box.Y * 0.5f)), FText::FromString(InText), PressureFont(Size, true), Color);
	Item.Scale = FVector2D(Scale, Scale);
	if (ShadowOffset > 0.f)
	{
		Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.9f * Color.A), FVector2D(ShadowOffset, ShadowOffset));
	}
	Canvas->DrawItem(Item);
}

void APressureHUD::Panel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Accent)
{
	DrawRect(Fill, X, Y, W, H);
	DrawRect(Accent, X, Y, FMath::Max(2.f, S(4.f)), H);
}

// ======================================================================== style events

void APressureHUD::NotifyStrike(EPressureMove Move, const TCHAR* Name, bool bFinisher)
{
	const double Now = GetWorld()->GetTimeSeconds();
	Combo.Add(Move, Now, Name);
	if (bFinisher)
	{
		Combo.AddLink(TEXT("THREE HIT"), 30, Move, Now);
	}
	ShowHitMarker(bFinisher);
}

void APressureHUD::ShowHitMarker(bool bKill)
{
	HitMarkerTime = Time;
	bHitMarkerKill = bKill;
}

void APressureHUD::AddStyleBonus(const FString& Name, int32 Points, bool bHighlight)
{
	PushStyleLine(Name.ToUpper(), bHighlight);
	if (StyleMeter.Add(static_cast<float>(Points)) > 0)
	{
		RankUpTime = Time;
	}
}

void APressureHUD::PushStyleLine(const FString& Name, bool bHighlight)
{
	// The same bonus again while it's still on screen bumps a counter ("+ SLIDE x3") instead of a new line.
	if (StyleFeed.Num() > 0 && StyleFeed[0].Name == Name)
	{
		++StyleFeed[0].Count;
		StyleFeed[0].Time = Time;
		StyleFeed[0].bHighlight |= bHighlight;
		return;
	}
	StyleFeed.Insert({ Name, 1, Time, bHighlight }, 0);
	if (StyleFeed.Num() > FeedRows)
	{
		StyleFeed.SetNum(FeedRows);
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

	TickDemo();
	UpdateStyle(DeltaTime);
	UpdateHealth(DeltaTime);
}

void APressureHUD::UpdateStyle(float DeltaTime)
{
	// Whatever the combo added since last frame: its lines go to the feed (newest last, so the
	// newest ends up on top) and its points to the meter. Moves the repeat penalty made worthless
	// stay out of the feed.
	const int32 NewEntries = FMath::Min(Combo.TotalPushes - SeenPushes, Combo.Feed.Num());
	for (int32 i = NewEntries - 1; i >= 0; --i)
	{
		if (Combo.Feed[i].Points > 0)
		{
			PushStyleLine(Combo.Feed[i].Name, Combo.Feed[i].bLink);
		}
	}
	SeenPushes = Combo.TotalPushes;
	if (StyleMeter.Add(static_cast<float>(Combo.TotalPoints - SeenPoints)) > 0)
	{
		RankUpTime = Time;
	}
	SeenPoints = Combo.TotalPoints;

	if (StyleMeter.Tick(DeltaTime) < 0)
	{
		RankDownTime = Time;
	}
	StyleFeed.RemoveAll([this](const FStyleLine& Line) { return Time - Line.Time > FeedLife; });
}

void APressureHUD::UpdateHealth(float DeltaTime)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character)
	{
		LastHealth = -1.f;
		return;
	}
	const float Health = Character->GetHealth();
	if (LastHealth >= 0.f && Health < LastHealth - 0.5f)
	{
		DamageFlashTime = Time;
		if (StyleMeter.Hit() < 0)
		{
			RankDownTime = Time;
		}
	}
	// The trail holds for a moment after a hit, then drains down to the real health.
	if (Health >= HealthTrail || HealthTrail < 0.f)
	{
		HealthTrail = Health;
	}
	else if (Time - DamageFlashTime > 0.35f)
	{
		HealthTrail = FMath::Max(Health, HealthTrail - DeltaTime * 80.f);
	}
	LastHealth = Health;
}

void APressureHUD::TickDemo()
{
	const int32 Demo = CVarHudDemo.GetValueOnGameThread();
	if (Demo <= 0 || Time < DemoNext)
	{
		return;
	}
	DemoNext = Time + 0.45f;
	struct FDemoStep { const TCHAR* Name; int32 Points; bool bHighlight; };
	static const FDemoStep Steps[] = {
		{ TEXT("SLIDE"), 15, false }, { TEXT("DASH"), 10, false }, { TEXT("WALL RUN"), 35, false }, { TEXT("WALL JUMP"), 45, true },
		{ TEXT("AIRSHOT"), 60, true }, { TEXT("GRAPPLE"), 40, false }, { TEXT("KILL"), 50, false }, { TEXT("MANTLE SLIDE"), 90, true },
		{ TEXT("SLIDE"), 15, false }, { TEXT("SLIDE"), 15, false }, { TEXT("HEADSHOT"), 40, false }, { TEXT("MULTIKILL"), 120, true } };
	const FDemoStep& Step = Steps[DemoStep % UE_ARRAY_COUNT(Steps)];
	++DemoStep;
	const int32 Cap = FMath::Clamp(Demo - 1, 0, FPressureStyleMeter::NumRanks - 1);
	if (StyleMeter.Rank < Cap || (StyleMeter.Rank == Cap && StyleMeter.Fill < 0.6f))
	{
		AddStyleBonus(Step.Name, Step.Points, Step.bHighlight);
	}
	else
	{
		PushStyleLine(Step.Name, Step.bHighlight); // hold at the cap, keep the feed moving
	}
	ShowHitMarker(DemoStep % 4 == 0);
}

// ======================================================================== style meter (right)

void APressureHUD::DrawComboMeter(const FVector2D& Center, bool bAlwaysShow)
{
	if (!StyleMeter.IsActive() && StyleFeed.Num() == 0 && !bAlwaysShow)
	{
		return;
	}
	const int32 Rank = StyleMeter.Rank;
	const bool bTop = Rank == FPressureStyleMeter::NumRanks - 1;
	FLinearColor RankColor = HudRankColor(Rank);
	if (bTop)
	{
		// White-hot, flickering through red.
		RankColor = FMath::Lerp(HudRankColor(Rank), HudRed, 0.5f + 0.5f * FMath::Sin(Time * 23.f));
	}

	const float W = S(340.f);
	const float X = Canvas->ClipX - S(36.f) - W;
	const float Y = Canvas->ClipY * 0.2f;
	const int32 Rows = StyleFeed.Num();
	const float HeaderH = S(134.f);
	const float RowH = S(24.f);
	const float H = HeaderH + (Rows > 0 ? Rows * RowH + S(10.f) : 0.f);

	// Lost a rank: the plate flashes red for a moment.
	const float DownFlash = FMath::Clamp(1.f - (Time - RankDownTime) / 0.35f, 0.f, 1.f);
	Panel(X, Y, W, H, FMath::Lerp(HudWithAlpha(HudPanelBg, 0.62f), HudWithAlpha(HudBlood, 0.7f), DownFlash), RankColor);

	// Rank up: a quick scale pop. Rank S and up: a shake that grows with the rank.
	const float PopAge = Time - RankUpTime;
	const float Pop = PopAge >= 0.f && PopAge < 0.3f ? 1.f + 0.55f * FMath::Pow(1.f - PopAge / 0.3f, 3.f) : 1.f;
	FVector2D Shake = FVector2D::ZeroVector;
	if (Rank >= 4)
	{
		const float Amp = S(0.9f) * (Rank - 3);
		Shake = FVector2D(FMath::Sin(Time * 71.3f) + 0.5f * FMath::Sin(Time * 131.7f), FMath::Cos(Time * 57.1f) + 0.5f * FMath::Sin(Time * 113.9f)) * Amp;
	}

	const float Inner = W - S(28.f);
	if (bTop)
	{
		// The top rank has no letter: the word fills the header.
		const FString Word = FPressureStyleMeter::Word(Rank);
		const float Base = S(66.f);
		const float Size = FMath::Min(Base, Base * Inner / FMath::Max(1.f, Measure(Word, Base, true).X));
		Glow(X + S(14.f), Y + S(24.f), Inner, S(56.f), HudWithAlpha(HudRed, 0.35f), S(14.f));
		BigText(Word, X + S(14.f) + Inner * 0.5f + Shake.X, Y + S(58.f) - 0.15f * Size + Shake.Y, Size, RankColor, 1, Pop, S(4.f));
	}
	else
	{
		// Big letter on the left, the rank's word beside it.
		const FString Letter = FPressureStyleMeter::Letter(Rank);
		const float LetterBox = S(118.f);
		const float Base = S(80.f);
		const float Size = FMath::Min(Base, Base * LetterBox / FMath::Max(1.f, Measure(Letter, Base, true).X));
		// BigText centres the line box; Anton capitals sit ~0.15 x size below its middle.
		const FVector2D LC(X + S(14.f) + LetterBox * 0.5f + Shake.X, Y + S(58.f) - 0.15f * Size + Shake.Y);
		// A blood-red offset copy behind the letter gives it a hard, printed edge.
		BigText(Letter, LC.X + S(5.f), LC.Y + S(4.f), Size, HudWithAlpha(HudBlood, 0.9f), 1, Pop, 0.f);
		BigText(Letter, LC.X, LC.Y, Size, RankColor, 1, Pop, 0.f);

		const FString Word = FPressureStyleMeter::Word(Rank);
		const float WordX = X + S(14.f) + LetterBox + S(12.f);
		const float WordRoom = X + W - S(14.f) - WordX;
		const float WordBase = S(30.f);
		const float WordSize = FMath::Min(WordBase, WordBase * WordRoom / FMath::Max(1.f, Measure(Word, WordBase, true).X));
		Text(Word, WordX + Shake.X * 0.5f, Y + S(66.f) - 0.9f * WordSize, WordSize, RankColor, 0, true);
		Text(TEXT("STYLE"), WordX, Y + S(30.f) - 0.72f * S(15.f), S(15.f), HudLabel);
	}

	// The draining bar: rank colour on black, a white head, a red flash when a rank is lost.
	const float BarX = X + S(14.f);
	const float BarY = Y + HeaderH - S(22.f);
	const float BarH = S(10.f);
	DrawRect(HudWithAlpha(FLinearColor::Black, 0.8f), BarX - S(2.f), BarY - S(2.f), Inner + S(4.f), BarH + S(4.f));
	DrawRect(HudWithAlpha(HudWhite, 0.07f), BarX, BarY, Inner, BarH);
	const float FillW = Inner * FMath::Clamp(StyleMeter.Fill, 0.f, 1.f);
	if (FillW > 0.f)
	{
		DrawRect(RankColor, BarX, BarY, FillW, BarH);
		DrawRect(HudWithAlpha(HudWhite, 0.9f), BarX + FillW - FMath::Max(1.f, S(3.f)), BarY, FMath::Max(1.f, S(3.f)), BarH);
	}
	if (DownFlash > 0.f)
	{
		DrawRect(HudWithAlpha(HudRed, DownFlash), BarX, BarY, Inner, BarH);
	}

	DrawStyleFeed(X + S(14.f), Y + HeaderH, Inner, 1.f);
}

void APressureHUD::DrawStyleFeed(float X, float Y, float W, float Alpha)
{
	for (int32 i = 0; i < StyleFeed.Num(); ++i)
	{
		const FStyleLine& Line = StyleFeed[i];
		const float Age = Time - Line.Time;
		const float Fade = FMath::Clamp((FeedLife - Age) / 0.6f, 0.f, 1.f) * Alpha;
		// New lines slide in from the right; a bumped line flashes white.
		const float Slide = Line.Count == 1 ? S(36.f) * FMath::Square(FMath::Clamp(1.f - Age / 0.14f, 0.f, 1.f)) : 0.f;
		const float Flash = FMath::Clamp(1.f - Age / 0.2f, 0.f, 1.f);
		const FLinearColor Base = Line.bHighlight ? HudHeatOrange : HudWhite;
		const FLinearColor C = HudWithAlpha(FMath::Lerp(Base, FLinearColor::White, Flash), Fade);
		const float RowY = Y + i * S(24.f);
		Text(TEXT("+ ") + Line.Name, X + Slide, RowY, S(19.f), C);
		if (Line.Count > 1)
		{
			Text(FString::Printf(TEXT("x%d"), Line.Count), X + W, RowY, S(19.f), HudWithAlpha(HudHeatOrange, Fade), 2);
		}
	}
}

// ======================================================================== centre

void APressureHUD::DrawMovementInfo(const FVector2D& Center)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (!Move || Character->GetItemLevel(EPressureItem::Grapple) <= 0)
	{
		return;
	}
	// Square corner brackets around the crosshair when the grapple is ready and has an anchor in range.
	FHitResult GrappleHit;
	if (Move->GetGrappleCooldownRemaining() <= 0.f && !Move->IsGrappling() && Move->FindGrappleTarget(GrappleHit))
	{
		const float R = S(18.f);
		const float L = S(7.f);
		const float T = FMath::Max(2.f, FMath::RoundToFloat(S(2.f)));
		for (const FVector2D& Corner : {FVector2D(-1, -1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(1, 1)})
		{
			const FVector2D P = Center + Corner * R;
			DrawRect(HudCyan, Corner.X < 0 ? P.X : P.X - L, Corner.Y < 0 ? P.Y : P.Y - T, L, T);
			DrawRect(HudCyan, Corner.X < 0 ? P.X : P.X - T, Corner.Y < 0 ? P.Y : P.Y - L, T, L);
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
		Text(Notice, Center.X, Center.Y + S(64.f), S(20.f), HudWithAlpha(HudHeatOrange, FMath::Min(1.f, (NoticeEnd - Time) / 0.4f)), 1);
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
		DrawRect(HudWithAlpha(FLinearColor::Black, 0.75f), Center.X - W * 0.5f, Center.Y + S(120.f), W, S(40.f));
		DrawRect(HudRed, Center.X - W * 0.5f, Center.Y + S(120.f), W, S(3.f));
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
	Panel(X, Y, W, H, HudWithAlpha(HudPanelBg, 0.92f), HudRed);
	Text(TEXT("STORAGE"), X + S(24.f), Y + S(14.f), S(30.f), HudWhite, 0, true);
	Text(TEXT("[E]  CLOSE"), X + W - S(24.f), Y + S(24.f), S(14.f), HudLabel, 2);
	const TCHAR* const* Columns[] = { Furniture, Lighting };
	const TCHAR* Titles[] = { TEXT("FURNITURE"), TEXT("LIGHTING") };
	for (int32 c = 0; c < 2; ++c)
	{
		const float CX = X + S(24.f) + c * W * 0.5f;
		Text(Titles[c], CX, Y + S(70.f), S(14.f), HudHeatOrange);
		for (int32 i = 0; i < 5; ++i)
		{
			const float RowY = Y + S(98.f) + i * S(36.f);
			DrawRect(HudDim, CX, RowY, W * 0.5f - S(48.f), S(30.f));
			Text(Columns[c][i], CX + S(10.f), RowY + S(6.f), S(14.f), HudWhite);
		}
	}
}

// ======================================================================== top right (testing aids)

void APressureHUD::DrawTopRight(const UPressureGameUserSettings& Settings)
{
	const float Right = Canvas->ClipX - S(16.f);
	float Y = S(10.f);

	if (Settings.bShowFPS)
	{
		const float DeltaTime = FApp::GetDeltaTime();
		if (DeltaTime > KINDA_SMALL_NUMBER)
		{
			SmoothedFPS = SmoothedFPS <= 0.f ? 1.f / DeltaTime : FMath::Lerp(SmoothedFPS, 1.f / DeltaTime, 0.1f);
		}
		Text(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt(SmoothedFPS)), Right, Y, S(13.f), HudLabel, 2);
		Y += S(20.f);
	}

	const ACharacter* Character = Cast<ACharacter>(GetOwningPawn());
	const UPressureMovementComponent* Move = Character ? Cast<UPressureMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (Settings.bShowSpeedometer && Move)
	{
		const float Speed = Move->Velocity.Size2D();
		constexpr float Top = 2000.f; // full scale of the bar, u/s
		const TCHAR* State = Move->IsGrappling() ? TEXT("GRAPPLE") : Move->IsMantling() ? TEXT("MANTLE") : Move->IsSliding() ? TEXT("SLIDE")
			: Move->IsWallRunning() ? TEXT("WALL RUN") : Move->IsOnMonkeyBar() ? TEXT("BAR") : Move->IsDashing() ? TEXT("DASH") : TEXT("");
		const FString Line = FString::Printf(TEXT("%s%s%d U/S"), State, *State ? TEXT("  ") : TEXT(""), FMath::RoundToInt(Speed));
		Text(Line, Right, Y, S(15.f), HudWhite, 2);
		const float BarW = S(140.f);
		const float BarY = Y + S(22.f);
		DrawRect(HudDim, Right - BarW, BarY, BarW, S(3.f));
		DrawRect(Speed > Top * 0.6f ? HudHeatOrange : HudWhite, Right - BarW, BarY, BarW * FMath::Min(1.f, Speed / Top), S(3.f));
	}
}

// ======================================================================== bottom left: status block

void APressureHUD::DrawDamageFlash(float HealthFraction)
{
	// Red creeping in from the screen edges: a hard hit flash, and a slow pulse when health is low.
	const float HitAge = Time - DamageFlashTime;
	float A = HitAge >= 0.f && HitAge < 0.45f ? 0.8f * (1.f - HitAge / 0.45f) : 0.f;
	if (HealthFraction > 0.f && HealthFraction <= 0.3f)
	{
		A = FMath::Max(A, 0.3f + 0.12f * FMath::Sin(Time * 5.f));
	}
	if (A <= 0.01f)
	{
		return;
	}
	const float ClipX = Canvas->ClipX;
	const float ClipY = Canvas->ClipY;
	constexpr int32 Bands = 8;
	const float Step = S(14.f);
	for (int32 i = 0; i < Bands; ++i)
	{
		const FLinearColor C = HudWithAlpha(HudRed, A * (1.f - static_cast<float>(i) / Bands) * 0.5f);
		const float In = i * Step;
		DrawRect(C, 0.f, In, ClipX, Step);                  // top
		DrawRect(C, 0.f, ClipY - In - Step, ClipX, Step);   // bottom
		DrawRect(C, In, 0.f, Step, ClipY);                  // left
		DrawRect(C, ClipX - In - Step, 0.f, Step, ClipY);   // right
	}
}

void APressureHUD::DrawVitals()
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || Character->GetMaxHealth() <= 0.f)
	{
		return;
	}
	const UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(Character->GetCharacterMovement());
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	const float MaxHealth = Character->GetMaxHealth();
	const float Health = FMath::Clamp(Character->GetHealth(), 0.f, MaxHealth);
	const float Fraction = Health / MaxHealth;
	const bool bLow = Fraction <= 0.3f;
	DrawDamageFlash(Fraction);

	// Rows are placed by the centre of their capitals (measured): Anton caps are ~1.1 x size tall,
	// centred ~0.9 x size below the draw point; VT323 capitals are centred ~0.72 x size down.
	auto DisplayTop = [](float CapCentre, float Size) { return CapCentre - 0.9f * Size; };
	auto BodyTop = [](float CapCentre, float Size) { return CapCentre - 0.72f * Size; };

	const float Margin = S(32.f);
	const float W = S(400.f);
	const float H = S(120.f);
	// Beside the minimap on objective maps, in the corner everywhere else.
	const float X = MinimapTarget ? Margin + MinimapScreenSize * UIScale + S(20.f) : Margin;
	const float Y = Canvas->ClipY - Margin - H;
	const float Pad = S(16.f);
	const float Inner = W - 2.f * Pad;
	Panel(X, Y, W, H, HudWithAlpha(HudPanelBg, 0.62f), HudRed);

	// ---- weapon and variant (top row)
	const float WeaponMid = Y + S(22.f);
	const int32 YoyoLevel = Character->GetItemLevel(EPressureItem::Yoyo);
	const FLinearColor VariantColors[] = { HudWhite, HudHeatOrange, HudRed, HudGold };
	const FLinearColor Variant = VariantColors[FMath::Clamp(YoyoLevel, 0, 3)];
	DrawRect(Variant, X + Pad, WeaponMid - S(6.f), S(12.f), S(12.f));
	Text(YoyoLevel > 0 ? TEXT("TWIN ORBIT") : TEXT("FISTS"), X + Pad + S(20.f), DisplayTop(WeaponMid, S(24.f)), S(24.f), HudWhite, 0, true);
	if (YoyoLevel > 0)
	{
		const int32 Ammo = Character->GetYoyoAmmo();
		const int32 Clip = FPressureLoadoutRules::YoyoClip;
		const float Pip = S(7.f);
		const float PipGap = S(3.f);
		const float PipsW = Clip * (Pip + PipGap) - PipGap;
		const float PipX = X + W - Pad - PipsW;
		for (int32 i = 0; i < Clip; ++i)
		{
			DrawRect(i < Ammo ? (Ammo <= 2 ? HudRed : HudWhite) : HudDim, PipX + i * (Pip + PipGap), WeaponMid - S(7.f), Pip, S(14.f));
		}
		const bool bReloading = Character->IsReloading();
		const FString Sub = bReloading ? FString(TEXT("RELOADING")) : FString::Printf(TEXT("V%d"), YoyoLevel);
		Text(Sub, PipX - S(10.f), BodyTop(WeaponMid, S(15.f)), S(15.f),
			bReloading ? HudWithAlpha(HudHeatOrange, 0.6f + 0.4f * FMath::Sin(Time * 14.f)) : HudWithAlpha(Variant, 0.9f), 2);
	}
	else
	{
		const FString Key = Settings ? Settings->GetKey(UPressureGameUserSettings::ActionMelee).GetDisplayName(false).ToString().ToUpper() : FString();
		Text(Key.IsEmpty() ? FString(TEXT("3 HIT CHAIN")) : FString::Printf(TEXT("[%s]  3 HIT CHAIN"), *Key),
			X + W - Pad, BodyTop(WeaponMid, S(15.f)), S(15.f), HudLabel, 2);
	}
	DrawRect(HudDim, X + Pad, Y + S(42.f), Inner, FMath::Max(1.f, S(1.f)));

	// ---- health: chunky number and bar (middle row)
	const float BarX = X + Pad + S(80.f);
	const float BarW = X + W - Pad - BarX;
	const float BarY = Y + S(52.f);
	const float BarH = S(32.f);
	const float LowPulse = bLow ? 0.5f + 0.5f * FMath::Sin(Time * 9.f) : 0.f;
	const FLinearColor NumberColor = bLow ? FMath::Lerp(HudRed, HudWhite, LowPulse) : HudWhite;
	Text(FString::FromInt(FMath::CeilToInt(Health)), BarX - S(10.f), DisplayTop(BarY + BarH * 0.5f, S(40.f)), S(40.f), NumberColor, 2, true);

	DrawRect(HudWithAlpha(FLinearColor::Black, 0.85f), BarX, BarY, BarW, BarH);
	const float TrailFrac = FMath::Clamp(HealthTrail / MaxHealth, Fraction, 1.f);
	DrawRect(HudWithAlpha(FLinearColor(1.f, 0.85f, 0.75f), 0.85f), BarX, BarY, BarW * TrailFrac, BarH); // recent damage
	DrawRect(HudRed, BarX, BarY, BarW * Fraction, BarH);
	DrawRect(HudWithAlpha(FLinearColor(1.f, 0.42f, 0.32f), 0.8f), BarX, BarY, BarW * Fraction, FMath::Max(1.f, S(3.f))); // top highlight
	// Notches every 10 health, so chunks read at a glance.
	for (float Mark = 10.f; Mark < MaxHealth; Mark += 10.f)
	{
		DrawRect(HudWithAlpha(FLinearColor::Black, 0.55f), BarX + BarW * Mark / MaxHealth, BarY, FMath::Max(1.f, S(2.f)), BarH);
	}
	Frame(BarX, BarY, BarW, BarH, HudWithAlpha(bLow ? HudRed : HudWhite, bLow ? 0.5f + 0.5f * LowPulse : 0.25f), FMath::Max(1.f, S(1.5f)));

	// ---- dash charges, then the grapple recharge (bottom row)
	if (!Move)
	{
		return;
	}
	const float SY = Y + S(96.f);
	const float SH = S(10.f);
	const bool bHasGrapple = Character->GetItemLevel(EPressureItem::Grapple) > 0;
	const float GrappleW = bHasGrapple ? S(72.f) : 0.f;
	const float DashX = BarX;
	const float DashW = X + W - Pad - DashX - (bHasGrapple ? GrappleW + S(10.f) : 0.f);
	const int32 MaxCharges = FMath::Max(1, Move->DashMaxCharges);
	const float Charges = Move->GetDashCharges();
	const float SegGap = S(5.f);
	const float SegW = (DashW - SegGap * (MaxCharges - 1)) / MaxCharges;
	for (int32 i = 0; i < MaxCharges; ++i)
	{
		const float SX = DashX + i * (SegW + SegGap);
		DrawRect(HudWithAlpha(FLinearColor::Black, 0.8f), SX, SY, SegW, SH);
		const float Fill = FMath::Clamp(Charges - i, 0.f, 1.f);
		if (Fill >= 1.f)
		{
			DrawRect(HudCyan, SX, SY, SegW, SH);
		}
		else if (Fill > 0.f)
		{
			DrawRect(HudWithAlpha(HudCyan, 0.35f), SX, SY, SegW * Fill, SH);
		}
	}
	if (bHasGrapple)
	{
		const float GX = X + W - Pad - GrappleW;
		const float Remaining = Move->GetGrappleCooldownRemaining();
		const float Ready = Move->GrappleCooldown > 0.f ? 1.f - FMath::Clamp(Remaining / Move->GrappleCooldown, 0.f, 1.f) : 1.f;
		DrawRect(HudWithAlpha(FLinearColor::Black, 0.8f), GX, SY, GrappleW, SH);
		DrawRect(Ready >= 1.f ? HudWhite : HudWithAlpha(HudWhite, 0.3f), GX, SY, GrappleW * Ready, SH);
	}
}
