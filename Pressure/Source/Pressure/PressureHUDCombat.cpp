// PRESSURE - the combat HUD: combo meter, weapon slots and health, enemy bar, parry prompt, homing brackets,
// finisher warning and the earned-weapon choice. Every word goes through Text/BigText (PressureTech).

#include "PressureHUD.h"
#include "PressureHUDStyle.h"
#include "CanvasTypes.h"
#include "Combat/PressureComboComponent.h"
#include "Combat/PressurePlayerState.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PressureCharacter.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"
#include "Sound/SoundBase.h"
#include "Weapons/PressureArsenalComponent.h"
#include "Weapons/PressureHarpoonComponent.h"
#include "Weapons/PressureProjectile.h"
#include "Weapons/PressureTarget.h"

using namespace PressureHUDStyle;

namespace
{
	constexpr float IncomingCueRange = 750.f; // about 0.9 s out at the slowed speed
	constexpr float FeedAfterCombo = 3.f; // the feed lingers this long after a combo ends
	constexpr int32 FeedRows = 7;
	constexpr float FinisherHold = 2.f;
	constexpr float ShatterTime = 0.25f;
	constexpr float EnemyRange = 2500.f;
	constexpr float MeterTilt = 7.f;     // degrees, rising to the right
	constexpr float TrailHold = 1.0f;    // health lost stays marked this long before it drains (was 0.35 s)
	constexpr float TrailDrain = 150.f;  // health per second once it drains (was 250 / 180)
	const FLinearColor TrailColor(0.5f, 0.04f, 0.04f, 0.9f); // a dark red, not white

	const TCHAR* RankWord(int32 Rank)
	{
		static const TCHAR* Words[] = { TEXT("DENTED"), TEXT("CRACKING"), TEXT("BURSTING"), TEXT("ABLAZE"), TEXT("SUPERHEATED") };
		return Words[FMath::Clamp(Rank, 0, 4)];
	}
	FLinearColor TierColor(int32 Tier)
	{
		return Tier >= 6 ? HudPurple : Tier == 2 ? HudHeatOrange : HudCyan;
	}
	bool Calm()
	{
		const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
		return Settings && Settings->bReduceMotion;
	}
	FString KeyName(FName Action)
	{
		const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
		return Settings ? Settings->GetKey(Action).GetDisplayName(false).ToString().ToUpper() : FString();
	}
	FVector MiddleOf(const AActor* Who)
	{
		return Who->GetActorLocation() + FVector(0.f, 0.f, Who->IsA<APressureTarget>() ? 100.f : 0.f);
	}
}

// ======================================================================== events

void APressureHUD::ShowHitMarker(bool bKill)
{
	HitMarkerTime = Time;
	bHitMarkerKill = bKill;
	PlayCombatSound(bKill ? TEXT("Combat/S_Kill") : TEXT("Combat/S_HitMarker"));
	if (bKill) { PlayCombatSound(TEXT("Weapons/S_Gore"), 0.9f); } // gore is always on
}

void APressureHUD::ShowParrySwipe(float Delay, EPressureWeapon Weapon)
{
	ParrySwipeTime = Time + Delay;
	SwipeWeapon = Weapon;
}

void APressureHUD::DrawParrySwipe(const FVector2D& Center)
{
	// One bright green stroke that sweeps from the lower right up to the upper left across the crosshair, then fades.
	// Each melee weapon cuts its own trail: the Shoto a quick green backhand, the whip a long orange lash across the view, the greatsword a huge red overhead.
	struct FSlash { FVector2D From, To, Bow; FLinearColor Color; float Width, Duration; };
	const FSlash Slash = SwipeWeapon == EPressureWeapon::ChainWhip ? FSlash{ FVector2D(-380.f, 70.f), FVector2D(400.f, -20.f), FVector2D(0.f, -130.f), HudHeatOrange, 44.f, 0.34f }
		: SwipeWeapon == EPressureWeapon::Greatsword ? FSlash{ FVector2D(320.f, -300.f), FVector2D(-300.f, 230.f), FVector2D(-80.f, -50.f), HudRed, 120.f, 0.5f }
		: FSlash{ FVector2D(340.f, 150.f), FVector2D(-340.f, -190.f), FVector2D(40.f, -55.f), HudParryGreen, 56.f, FPressureArsenalRules::ShotoSwipeTime };
	const float Duration = Slash.Duration;
	const float Age = Time - ParrySwipeTime;
	if (Age < 0.f || Age > Duration)
	{
		return;
	}
	const float T = Age / Duration;
	const float Head = 1.f - FMath::Square(1.f - FMath::Min(T * 2.2f, 1.f)); // the stroke races out...
	const float Tail = FMath::Clamp((T - 0.25f) / 0.75f, 0.f, 1.f);          // ...and its tail catches up
	const float Fade = 1.f - T * T;
	const FVector2D From = Center + FVector2D(S(Slash.From.X), S(Slash.From.Y));
	const FVector2D To = Center + FVector2D(S(Slash.To.X), S(Slash.To.Y));
	auto Arc = [&](float Along)
	{
		const FVector2D Straight = FMath::Lerp(From, To, Along);
		return Straight + FVector2D(S(Slash.Bow.X), S(Slash.Bow.Y)) * FMath::Sin(Along * PI); // bowed like a blade's swing
	};
	// A wide crescent: thin at both ends, fat in the middle, a hot white core inside the green, a red afterimage behind.
	constexpr int32 Segments = 20;
	auto Strip = [&](float Back, float Width, const FLinearColor& Color, const FVector2D& Shift)
	{
		FVector2D PrevL, PrevR;
		for (int32 i = 0; i <= Segments; ++i)
		{
			const float U = i / static_cast<float>(Segments);
			const float Along = FMath::Lerp(Back, Head, U);
			const FVector2D P = Arc(Along) + Shift;
			FVector2D Tangent = Arc(FMath::Min(1.f, Along + 0.02f)) - Arc(FMath::Max(0.f, Along - 0.02f));
			Tangent = Tangent.GetSafeNormal();
			const FVector2D Normal(-Tangent.Y, Tangent.X);
			const float Half = 0.5f * Width * FMath::Sin(U * PI) * (0.35f + 0.65f * U);
			const FVector2D L = P + Normal * Half;
			const FVector2D R = P - Normal * Half;
			if (i > 0)
			{
				Quad(PrevL, L, R, PrevR, Color);
			}
			PrevL = L;
			PrevR = R;
		}
	};
	// Deep and rich: ghost copies lagging behind (each wider, fainter, drifting), then the red afterimage, the body, and a white-hot core.
	for (int32 g = 3; g >= 1; --g)
	{
		Strip(Tail * (1.f - 0.3f * g) * 0.5f, S(Slash.Width * (1.f + 0.3f * g)), HudWithAlpha(Slash.Color, Fade * 0.16f), FVector2D(S(6.f), S(9.f)) * g);
	}
	Strip(Tail * 0.4f, S(Slash.Width * 1.3f), HudWithAlpha(HudRed, Fade * 0.55f), FVector2D(S(8.f), S(10.f)));
	Strip(Tail, S(Slash.Width), HudWithAlpha(Slash.Color, Fade), FVector2D::ZeroVector);
	Strip(Tail, S(Slash.Width * 0.32f), HudWithAlpha(HudWhite, Fade), FVector2D::ZeroVector);
	// Where the cut ends: a flash, and streak sparks thrown out of it.
	const float Hit = FMath::Clamp((T - 0.4f) / 0.6f, 0.f, 1.f);
	if (Head >= 0.99f && Hit < 1.f)
	{
		const FVector2D Spot = Arc(1.f);
		const float Glare = (1.f - Hit) * (1.f - Hit);
		Diamond(Spot, S(30.f) * Glare + S(4.f), HudWithAlpha(HudWhite, Glare), FLinearColor(0.f, 0.f, 0.f, 0.f));
		for (int32 k = 0; k < 9; ++k)
		{
			const float Angle = (k * 40.f + 17.f) * PI / 180.f;
			const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
			const float Len = S(26.f + 14.f * (k % 3)) * (0.3f + Hit);
			DrawLine(Spot.X + Dir.X * Len * 0.4f, Spot.Y + Dir.Y * Len * 0.4f, Spot.X + Dir.X * Len, Spot.Y + Dir.Y * Len, HudWithAlpha(HudWhite, Glare), FMath::Max(1.f, S(2.f)));
		}
	}
}

void APressureHUD::PlayCombatSound(const TCHAR* Name, float Volume)
{
	if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *(FString(TEXT("/Game/Pressure/Audio/")) + Name)))
	{
		UGameplayStatics::PlaySound2D(this, Sound, Volume);
	}
}

void APressureHUD::AddFeed(const FString& Label, int32 Count, bool bTrick)
{
	if (bFeedEnded)
	{
		Feed.Reset();
		FeedOut.Reset();
		bFeedEnded = false;
	}
	FFeedLine Line{ Label, 0, Time, bTrick };
	const int32 At = Feed.IndexOfByPredicate([&Label](const FFeedLine& Other) { return Other.Name == Label; });
	if (At != INDEX_NONE)
	{
		Line.Count = Feed[At].Count;
		Line.bTrick |= Feed[At].bTrick;
		Feed.RemoveAt(At);
	}
	Line.Count += Count;
	Feed.Insert(Line, 0);
	while (Feed.Num() > FeedRows)
	{
		FFeedLine Gone = Feed.Pop();
		Gone.OutTime = Time;
		FeedOut.Add(Gone);
	}
}

void APressureHUD::SetMomentum(int32 Past, bool bEnded)
{
	const FString Label = FString::Printf(TEXT("MOMENTUM (+%d)"), Past);
	const int32 At = bFeedEnded ? INDEX_NONE : Feed.IndexOfByPredicate([](const FFeedLine& L) { return L.Name.StartsWith(TEXT("MOMENTUM")) && L.Count == 0; });
	if (At == INDEX_NONE)
	{
		if (!bEnded) { AddFeed(Label, 0, true); } // Count 0 marks it live
		return;
	}
	FFeedLine& Line = Feed[At];
	Line.Name = bEnded ? Label + TEXT(" ·  RACKED UP") : Label;
	Line.Count = bEnded ? 1 : 0; // 1 = finished, no longer updated
	if (bEnded) { Line.Time = Time; } // pops once more as it locks
}

void APressureHUD::ShowFinisher(const FString& Word, bool bShatter, const FPressureRules::FFinisherSound& Sound)
{
	FinisherText = Word;
	FinisherTime = Time;
	bFinisherShatter = bShatter;
	bFeedEnded = true;
	FeedEndTime = Time;
	// The finisher sound is layered from the choices that made the word (theme + shape + effect), or one of the special words'.
	// A weak finisher has none of those and stays silent: the combo-failed sound covers it.
	const TArray<FString> Names = FPressureRules::FinisherSoundNames(Sound);
	for (const FString& Name : Names)
	{
		if (USoundBase* Layer = LoadObject<USoundBase>(nullptr, *(FString(TEXT("/Game/Pressure/Audio/")) + Name)))
		{
			UGameplayStatics::PlaySound2D(this, Layer);
		}
	}
}

void APressureHUD::ShowWarning(const FString& Word, float Seconds)
{
	WarningWord = Word;
	WarningEnd = Time + Seconds;
	if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Pressure/Audio/S_GrappleFire")))
	{
		UGameplayStatics::PlaySound2D(this, Sound, 1.f, 0.45f); // shortcut: reused sound, give ultimates their own
	}
}

void APressureHUD::UpdateCombat(float DeltaTime)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character)
	{
		LastHealth = -1.f;
		return;
	}
	const FPressureComboNet& Combo = Character->GetCombo()->Get();
	if (Combo.Rank > ShownRank)
	{
		RankUpTime = Time;
		OldRank = ShownRank;
		static const TCHAR* RankSounds[] = { TEXT(""), TEXT("S_RankUp_C"), TEXT("S_RankUp_B"), TEXT("S_RankUp_A"), TEXT("") }; // S: the finisher sound covers it
		const float Duck = Character->GetArsenal() && Character->GetArsenal()->SecondsSincePerfectCue() < 0.35f ? 0.5f : 1.f; // under a perfect parry
		const TCHAR* RankSound = RankSounds[FMath::Clamp<int32>(Combo.Rank, 0, 4)];
		if (*RankSound)
		{
			USoundBase* Sound = LoadObject<USoundBase>(nullptr, *(FString(TEXT("/Game/Pressure/Audio/")) + RankSound));
			UGameplayStatics::PlaySound2D(this, Sound, Duck);
		}
	}
	ShownRank = Combo.Rank;
	const bool bActive = Combo.Rank > 0 || Combo.bTree;
	if (bWasInCombo && !bActive && !bFeedEnded)
	{
		bFeedEnded = true;
		FeedEndTime = Time;
	}
	bWasInCombo = bActive;
	if (bFeedEnded && Time - FeedEndTime > FeedAfterCombo)
	{
		Feed.Reset();
		FeedOut.Reset();
	}

	// A beep as each enemy shot closes in. One that turns away and comes back (a rally) beeps again.
	TArray<TWeakObjectPtr<APressureProjectile>> Incoming;
	bool bNewShot = false;
	for (TActorIterator<APressureProjectile> It(GetWorld()); It && !Character->IsDead(); ++It)
	{
		if (It->CanBeParriedBy(Character) && It->SecondsToHit(Character) < 100.f
			&& FVector::Dist(It->GetActorLocation(), Character->GetActorLocation()) <= IncomingCueRange)
		{
			bNewShot |= !CuedShots.Contains(*It);
			Incoming.Add(*It);
		}
	}
	CuedShots = MoveTemp(Incoming);
	if (bNewShot && Time >= NextCueTime)
	{
		NextCueTime = Time + 0.35f; // let the riff finish: a nail burst is one warning, not five
		if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Pressure/Audio/S_Incoming")))
		{
			UGameplayStatics::PlaySound2D(this, Sound);
		}
	}

	const float Health = Character->GetHealth();
	if (LastHealth >= 0.f && Health < LastHealth - 0.5f)
	{
		DamageFlashTime = Time;
	}
	else if (LastHealth >= 0.f && Health > LastHealth + 0.5f)
	{
		HealFrom = LastHealth;
		HealTime = Time;
	}
	// The trail holds for a moment after a hit, then drains down to the real health.
	if (Health >= HealthTrail || HealthTrail < 0.f)
	{
		HealthTrail = Health;
	}
	else if (Time - DamageFlashTime > TrailHold)
	{
		HealthTrail = FMath::Max(Health, HealthTrail - DeltaTime * TrailDrain);
	}
	LastHealth = Health;
}

// ======================================================================== combo meter (top right)

void APressureHUD::Letters(const FString& Word, float CentreX, float CentreY, float Size, const FLinearColor& Color, int32 Count, float Scatter)
{
	// One letter at a time, so a word can be spelled out or thrown apart. Positions are those of the whole word.
	const float Left = CentreX - Measure(Word, Size, true).X * 0.5f;
	for (int32 i = 0; i < FMath::Min(Count, Word.Len()); ++i)
	{
		const float Offset = Measure(Word.Left(i), Size, true).X;
		const FVector2D Fly = Scatter > 0.f
			? FVector2D((i - Word.Len() * 0.5f) * S(30.f) * Scatter, (FMath::Sin(i * 12.9f) * S(50.f) + S(90.f) * Scatter) * Scatter)
			: FVector2D::ZeroVector;
		BigText(Word.Mid(i, 1), Left + Offset + Fly.X, CentreY + Fly.Y, Size, Color, 0, 1.f, S(3.f));
	}
}

void APressureHUD::DrawMeterOrnament(float X, float BarY, float W, float H, float FillW, float Live, const FLinearColor& Color, int32 Rank, bool bCalm)
{
	// Detail on and around the bar (colours follow the rank): a glossy fill with a sweeping glint, a hot leading edge, flame
	// wisps and rising embers off the fill, two scrolling vines along the top, feathered wings and studs at the ends, and a
	// fine double frame. Reduce motion keeps all of it but holds it still.
	const float T = bCalm ? 0.f : Time;
	const float Power = 0.4f + 0.15f * Rank;
	const FLinearColor Bright = FMath::Lerp(Color, HudWhite, 0.55f);
	auto Line = [&](const FVector2D& A, const FVector2D& B, const FLinearColor& Ink, float Thick) { DrawLine(A.X, A.Y, B.X, B.Y, Ink, Thick); };

	if (FillW > S(2.f))
	{
		// Gloss: a light band on top, a shade on the bottom.
		DrawRect(HudWithAlpha(HudWhite, 0.32f), X, BarY, FillW, H * 0.28f);
		DrawRect(HudWithAlpha(FLinearColor::Black, 0.28f), X, BarY + H * 0.72f, FillW, H * 0.28f);
		// A glint sliding across, slanted, clipped to the fill.
		const float Pos = X + FMath::Fmod(T * W * 0.45f, W * 1.5f) - W * 0.2f;
		for (int32 Row = 0; Row < 4; ++Row)
		{
			const float RowY = BarY + H * (Row + 0.5f) / 4.f;
			const float X0 = FMath::Clamp(Pos + Row * S(3.f), X, X + FillW);
			const float X1 = FMath::Clamp(Pos + Row * S(3.f) + S(22.f), X, X + FillW);
			if (X1 > X0)
			{
				Line(FVector2D(X0, RowY), FVector2D(X1, RowY), HudWithAlpha(HudWhite, 0.55f), H / 4.f);
			}
		}
		// Hot leading edge and a glow above the fill.
		DrawRect(HudWithAlpha(Bright, 0.95f), X + FillW - S(2.f), BarY - S(2.f), S(3.f), H + S(4.f));
		for (int32 Layer = 0; Layer < 3; ++Layer)
		{
			DrawRect(HudWithAlpha(Color, 0.12f * Power / (Layer + 1)), X, BarY - S(3.f) * (Layer + 1), FillW, S(3.f));
		}
		// Flame wisps off the top of the fill, taller at higher ranks.
		for (float Wx = X + S(4.f); Wx < X + FillW - S(3.f); Wx += S(9.f))
		{
			const float Flick = 0.5f + 0.5f * FMath::Sin(T * 7.f + Wx * 0.37f);
			const float Tall = S(4.f + 12.f * Power) * Flick;
			const float Lean = FMath::Sin(T * 4.f + Wx * 0.21f) * S(3.f);
			Line(FVector2D(Wx, BarY), FVector2D(Wx + Lean, BarY - Tall), HudWithAlpha(Bright, 0.3f + 0.3f * Flick), S(1.6f));
		}
		// Embers drifting up.
		const int32 Embers = 3 + 3 * Rank;
		for (int32 i = 0; i < Embers; ++i)
		{
			const float Phase = FMath::Frac(T * 0.55f + i * 0.137f);
			const float Ex = X + FillW * FMath::Frac(i * 0.618f + 0.13f);
			const float Ey = BarY - S(4.f) - Phase * S(30.f);
			DrawRect(HudWithAlpha(Bright, 1.f - Phase), Ex + FMath::Sin(T * 2.f + i) * S(3.f), Ey, S(2.f), S(2.f));
		}
	}

	// Two vines scrolling along the top edge, crossing each other.
	for (int32 Vine = 0; Vine < 2; ++Vine)
	{
		FVector2D Prev(X, BarY - S(10.f));
		for (float Vx = X + S(6.f); Vx <= X + W; Vx += S(6.f))
		{
			const float Wave = FMath::Sin((Vx - X) * 0.055f + T * 1.4f + Vine * PI);
			const FVector2D Next(Vx, BarY - S(11.f) - S(4.f) * Wave);
			Line(Prev, Next, HudWithAlpha(Vx <= X + Live ? Color : HudDim, 0.55f), S(1.4f));
			Prev = Next;
		}
	}
	// Small curls where the vines cross.
	for (float Cx = X + S(28.f); Cx < X + W - S(20.f); Cx += S(57.f))
	{
		Diamond(FVector2D(Cx, BarY - S(11.f)), S(3.5f), HudWithAlpha(Bright, 0.8f), HudWithAlpha(FLinearColor::Black, 0.6f));
	}

	// Wings at both ends: four feathers fanning out, flapping a little.
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		const FVector2D Root(Side < 0 ? X - S(5.f) : X + W + S(5.f), BarY + H * 0.5f);
		const float Flap = 1.f + 0.08f * FMath::Sin(T * 3.f);
		for (int32 Feather = 0; Feather < 4; ++Feather)
		{
			const float Reach = S(16.f + 7.f * Feather) * Flap;
			const float Rise = S(-6.f - 9.f * Feather) * Flap;
			const FVector2D Tip(Root.X + Side * Reach, Root.Y + Rise);
			Line(Root, Tip, HudWithAlpha(Bright, 0.85f - 0.15f * Feather), S(2.2f - 0.3f * Feather));
			Line(Root, FVector2D(Tip.X, Root.Y - Rise * 0.35f), HudWithAlpha(Color, 0.5f - 0.1f * Feather), S(1.6f)); // the lower edge
		}
		Diamond(Root, S(6.f), Bright, HudWithAlpha(FLinearColor::Black, 0.7f));
	}

	// A fine double frame and studs on the corners.
	const FLinearColor Edge = HudWithAlpha(Bright, 0.7f);
	Frame(X - S(4.f), BarY - S(4.f), W + S(8.f), H + S(8.f), HudWithAlpha(Color, 0.55f), S(1.5f));
	Frame(X - S(2.f), BarY - S(2.f), W + S(4.f), H + S(4.f), Edge, S(1.f));
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		Diamond(FVector2D(X - S(4.f) + (Corner & 1) * (W + S(8.f)), BarY - S(4.f) + (Corner >> 1) * (H + S(8.f))), S(3.f), Bright, HudWithAlpha(FLinearColor::Black, 0.7f));
	}
}

void APressureHUD::DrawComboMeter(const FVector2D& Center, bool bAlwaysShow)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || !Canvas || !Canvas->Canvas)
	{
		return;
	}
	const FPressureComboNet& Combo = Character->GetCombo()->Get();
	const bool bBoost = Character->GetCombo()->IsBoostCarried();
	const bool bFinisher = !FinisherText.IsEmpty() && Time - FinisherTime < FinisherHold;
	if (!bAlwaysShow && !bFinisher && !bBoost && Combo.Rank == 0 && !Combo.bTree && Combo.Bar <= 0.f && Feed.Num() == 0)
	{
		return;
	}

	const float W = S(360.f);
	const float X = Canvas->ClipX - S(64.f) - W;
	const float Y = S(70.f);
	const FVector Pivot(X + W * 0.5f, Y + S(90.f), 0.f);
	Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(-Pivot) * FRotationMatrix(FRotator(0.f, -MeterTilt, 0.f)) * FTranslationMatrix(Pivot));

	const bool bCalm = Calm();
	const int32 Rank = Combo.Rank;
	const FLinearColor Color = HudRankColor(Rank);
	const float TitleX = X + W * 0.5f;
	const float TitleY = Y + S(40.f);
	const FVector2D Shake = !bCalm && Rank >= 1
		? FVector2D(FMath::Sin(Time * 71.3f), FMath::Cos(Time * 57.1f)) * S(0.8f) * Rank : FVector2D::ZeroVector;

	if (bFinisher)
	{
		const float Age = Time - FinisherTime;
		const float Fade = FMath::Clamp((FinisherHold - Age) / 0.4f, 0.f, 1.f);
		const FLinearColor Hot = HudWithAlpha(bFinisherShatter ? HudLabel : HudRankColor(4), Fade);
		if (bFinisherShatter && !bCalm && Age < 0.6f)
		{
			Letters(BuiltWord, TitleX, TitleY, S(56.f), HudWithAlpha(Hot, 1.f - Age / 0.6f), BuiltWord.Len(), Age * 2.f);
		}
		const float Size = FMath::Min(S(66.f), S(66.f) * W / FMath::Max(1.f, Measure(FinisherText, S(66.f), true).X));
		const float Crash = bCalm ? 1.f : 1.f + 0.35f * FMath::Square(FMath::Clamp(1.f - Age / 0.18f, 0.f, 1.f));
		BigText(FinisherText, TitleX, TitleY, Size, Hot, 1, Crash, S(4.f));
	}
	else if (Rank == 3 && Combo.bTree)
	{
		// The finisher's name spells itself out as the A bar fills.
		BuiltWord = FPressureRules::UltimateWord(Combo.Element, Combo.Shape);
		// A big white "A" sits right against the word, so the rank reads at a glance.
		const float Size = FMath::Min(S(64.f), S(64.f) * (W - S(70.f)) / FMath::Max(1.f, Measure(BuiltWord, S(64.f), true).X));
		const float WordX = TitleX + S(32.f);
		const float WordW = Measure(BuiltWord, Size, true).X;
		BigText(TEXT("A"), WordX - WordW * 0.5f - S(34.f) + Shake.X, TitleY + Shake.Y, Size * 1.4f, HudWhite, 1, 1.f, S(4.f));
		Letters(BuiltWord, WordX, TitleY, Size, HudWithAlpha(Color, 0.18f), BuiltWord.Len(), 0.f);
		const int32 Count = bCalm ? BuiltWord.Len() : 1 + FMath::FloorToInt(Combo.Bar * BuiltWord.Len());
		Letters(BuiltWord, WordX + Shake.X, TitleY + Shake.Y, Size, Color, Count, 0.f);
		Text(TEXT("A  ·  ") + FPressureRules::PathLine(Combo.Element, Combo.Shape), TitleX, Y + S(76.f), S(15.f), HudLabel, 1);
	}
	else
	{
		// The rank word, first letter big and white, the rest in the rank colour (2026-12-11: no separate rank letter).
		const FString Word = RankWord(Rank);
		constexpr float FirstScale = 1.4f;
		const FString Rest = Word.RightChop(1);
		const FString First = Word.Left(1);
		const float Base = S(58.f);
		const float Wide = Measure(First, Base * FirstScale, true).X + Measure(Rest, Base, true).X;
		const float Size = FMath::Min(Base, Base * W / FMath::Max(1.f, Wide));
		const float Age = Time - RankUpTime;
		const bool bSlam = !bCalm && Age >= 0.f && Age < ShatterTime;
		if (bSlam)
		{
			const FString Old = RankWord(OldRank);
			Letters(Old, TitleX, TitleY, Size, HudWithAlpha(HudRankColor(OldRank), 1.f - Age / ShatterTime), Old.Len(), Age / ShatterTime);
		}
		const float Slam = bSlam ? 1.f + 0.8f * FMath::Square(1.f - Age / ShatterTime) : 1.f;
		const float FirstW = Measure(First, Size * FirstScale, true).X * Slam;
		const float RestW = Measure(Rest, Size, true).X * Slam;
		const float RestH = Measure(Rest, Size, true).Y * Slam;
		const float FirstH = Measure(First, Size * FirstScale, true).Y * Slam;
		const float Left = TitleX + Shake.X - (FirstW + RestW) * 0.5f;
		const float CentreY = TitleY + Shake.Y;
		// Both sit on one baseline: a text box is about 0.3 of its height from its centre to the baseline.
		BigText(First, Left, CentreY + 0.3f * (RestH - FirstH), Size * FirstScale, HudWhite, 0, Slam, S(4.f));
		BigText(Rest, Left + FirstW, CentreY, Size, Color, 0, Slam, S(4.f));
	}

	// ---- one bar: the rank charge fills it, and the time (or head start) left burns it away from the right edge
	const float BarY = Y + S(100.f);
	const float BarH = S(12.f);
	const bool bHeadStart = Combo.HeadStart > 0.f;
	const bool bTimed = Combo.bTree || bHeadStart;
	const float Target = !bTimed ? 1.f : FMath::Clamp(Combo.bTree ? Combo.TimeLeft / FPressureRules::ComboTime : Combo.HeadStart / FPressureRules::HeadStartTime, 0.f, 1.f);
	// Drain smoothly between the server's updates, and jump back up when time is added.
	ShownLeft = Target > ShownLeft ? Target : FMath::FInterpTo(ShownLeft, Target, GetWorld()->GetDeltaSeconds(), 12.f);
	// No separate line: the charge itself drains as the time runs down, and goes red when it is nearly out.
	const FLinearColor BarColor = bHeadStart ? HudCyan : bTimed && ShownLeft < 0.3f ? FMath::Lerp(HudRed, Color, ShownLeft / 0.3f) : Color;
	if (Rank < 4) // the bar is gone at S: the rank is full, nothing left to charge
	{
	DrawRect(HudWithAlpha(FLinearColor::Black, 0.85f), X - S(2.f), BarY - S(2.f), W + S(4.f), BarH + S(4.f));
	const float FillW = W * FMath::Clamp(Combo.Bar, 0.f, 1.f) * ShownLeft;
	DrawRect(BarColor, X, BarY, FillW, BarH);
	DrawMeterOrnament(X, BarY, W, BarH, FillW, W, BarColor, Rank, bCalm);
	}
	FString Reward;
	if (Rank == 3)
	{
		Reward = TEXT("FINISH WITH SHOTO: +150 HEALTH");
	}
	if (bBoost)
	{
		Reward = TEXT("BOOST CARRIED: +150 ON NEXT S");
	}
	else if (bHeadStart)
	{
		Reward = TEXT("HEAD START: LAND A HIT");
	}
	Text(Reward, X + W, BarY + S(26.f), S(13.f), bBoost ? FLinearColor(0.3f, 1.f, 0.4f) : HudLabel, 2);

	// ---- the feed, newest on top
	const float Fade = bFeedEnded ? FMath::Clamp((FeedAfterCombo - (Time - FeedEndTime)) / 0.6f, 0.f, 1.f) : 1.f;
	// Rows fade and shrink toward the bottom of the list, and one that falls off slides down and fades out.
	auto DrawRow = [&](const FFeedLine& Line, float Position, float Extra, float OutAlpha)
	{
		const float Down = FMath::Clamp(Position / (FeedRows - 1), 0.f, 1.f);
		const float Alpha = Fade * OutAlpha * (1.f - 0.85f * Down);
		const float Size = S(21.f) * (1.f - 0.25f * Down);
		const float Pop = bCalm || OutAlpha < 1.f ? 1.f : 1.f + 0.2f * FMath::Clamp(1.f - (Time - Line.Time) / 0.18f, 0.f, 1.f);
		const float RowY = BarY + S(58.f) + Position * S(28.f) + Extra;
		// A fresh line shudders as it lands.
		const float Fresh = bCalm || OutAlpha < 1.f ? 0.f : FMath::Clamp(1.f - (Time - Line.Time) / 0.25f, 0.f, 1.f);
		const float JX = Fresh * S(5.f) * FMath::Sin(Time * 90.f);
		const FLinearColor Ink = HudWithAlpha(Line.bTrick ? HudHeatOrange : HudWhite, Alpha);
		const FString Row = Line.Count > 1 ? FString::Printf(TEXT("%s (X%d)"), *Line.Name, Line.Count) : Line.Name;
		BigText(Row, X + W + JX, RowY, Size, Ink, 2, Pop, S(2.f));
		if (Line.bTrick) // a symbol as well as the colour
		{
			Diamond(FVector2D(X + W - Measure(Row, Size, true).X * Pop - S(14.f), RowY), S(7.f), Ink, HudWithAlpha(HudWhite, Alpha));
		}
	};
	for (int32 i = 0; i < Feed.Num(); ++i)
	{
		DrawRow(Feed[i], static_cast<float>(i), 0.f, 1.f);
	}
	constexpr float SlideOutTime = 0.3f;
	for (int32 i = FeedOut.Num() - 1; i >= 0; --i)
	{
		const float Age = Time - FeedOut[i].OutTime;
		if (Age >= SlideOutTime)
		{
			FeedOut.RemoveAt(i);
			continue;
		}
		DrawRow(FeedOut[i], static_cast<float>(FeedRows - 1), bCalm ? 0.f : Age / SlideOutTime * S(26.f), 1.f - Age / SlideOutTime);
	}
	Canvas->Canvas->PopTransform();
}

// ======================================================================== around the crosshair and the world

void APressureHUD::DrawCombatOverlay(const FVector2D& Center)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character)
	{
		return;
	}
	if (Character->IsDead())
	{
		DrawPickChoice(Center);
		return;
	}
	const UPressureArsenalComponent* Arsenal = Character->GetArsenal();
	const FPressureComboNet& Combo = Character->GetCombo()->Get();
	using S_ = UPressureGameUserSettings;

	DrawParrySwipe(Center);
	DrawHomingBrackets(*Character);
	DrawEnemyBar(*Character);

	// What the combo suggests next (x1.5 points), right of the crosshair.
	if (Combo.bTree)
	{
		float Y = Center.Y - S(30.f);
		auto Row = [&](const FString& Key, EPressureWeapon W)
		{
			if (Combo.Lit & FPressureRules::Bit(W))
			{
				const FString Line = FString::Printf(TEXT("[%s]  %s"), *Key, FPressureArsenalRules::Spec(W).Name);
				Text(Line, Center.X + S(90.f), Y, S(15.f), TierColor(FPressureRules::Tier(W)));
				Y += S(19.f);
			}
		};
		for (int32 i = 0; i < FPressureArsenalRules::NumSlots; ++i)
		{
			if (Arsenal->GetSlot(i) < EPressureWeapon::Count)
			{
				Row(FString::FromInt(i + 1), Arsenal->GetSlot(i));
			}
		}
		Row(KeyName(S_::ActionMelee), EPressureWeapon::Shoto);
		Row(KeyName(S_::ActionGrapple), EPressureWeapon::Grapple);
	}

	// At C from movement alone, only a weapon hit carries the combo on.
	if (Combo.Rank == 1 && !Combo.bTree)
	{
		const float Pulse = Calm() ? 1.f : 0.65f + 0.35f * FMath::Sin(Time * 2.f * PI * 2.f);
		Text(TEXT("USE A WEAPON TO CONTINUE THE COMBO"), Center.X, Center.Y + S(95.f), S(20.f), HudWithAlpha(HudWhite, Pulse), 1, true);
	}

	// A wall run is possible: steer along the wall. Shows on the wall's side, the bar fills as you close in.
	bool bWallRight = false;
	float WallClose = 0.f;
	if (const UPressureMovementComponent* Move = Character->GetPressureMovement(); Move && Move->CouldWallRunSoon(bWallRight, WallClose))
	{
		const bool bAbout = WallClose > 0.8f;
		const FLinearColor Ink = bAbout ? HudWhite : HudCyan;
		const float WX = Center.X + (bWallRight ? S(110.f) : -S(110.f));
		Text(bWallRight ? TEXT("WALL RUN  >") : TEXT("<  WALL RUN"), WX, Center.Y - S(10.f), S(bAbout ? 26.f : 20.f), Ink, bWallRight ? 0 : 2, true);
		DrawRect(Ink, bWallRight ? WX : WX - S(120.f), Center.Y + S(22.f), S(120.f) * WallClose, S(5.f));
	}

	// What V would do, left of and below the crosshair.
	const float PromptX = Center.X - S(90.f);
	const float PromptY = Center.Y + S(50.f);
	float Seconds = 0.f;
	if (Arsenal->FindParryable(Seconds))
	{
		const bool bNow = Seconds <= FPressureRules::PerfectParry;
		Text(FString::Printf(TEXT("[%s]  %s"), *KeyName(S_::ActionMelee), bNow ? TEXT("NOW!") : TEXT("PARRY")),
			PromptX, PromptY, S(bNow ? 30.f : 22.f), bNow ? HudWhite : HudHeatOrange, 2, true);
		DrawRect(HudHeatOrange, PromptX - S(120.f), PromptY + S(36.f), S(120.f) * FMath::Clamp(Seconds / FPressureRules::ParryPrompt, 0.f, 1.f), S(5.f));
	}
	else if (Arsenal->FindSmackable())
	{
		Text(FString::Printf(TEXT("[%s]  SMACK THE AXE"), *KeyName(S_::ActionMelee)), PromptX, PromptY, S(22.f), HudHeatOrange, 2, true);
	}
	if (const float Super = Arsenal->GetSuperJumpLeft(); Super > 0.f)
	{
		Text(FString::Printf(TEXT("SUPER JUMP (%s)"), *KeyName(S_::ActionJump)), PromptX, PromptY + S(50.f), S(26.f), HudWhite, 2, true);
		DrawRect(HudWhite, PromptX - S(150.f), PromptY + S(86.f), S(150.f) * FMath::Clamp(Super / 0.9f, 0.f, 1.f), S(5.f));
	}
	const float Coin = Arsenal->GetCoinHover();
	if (Coin > 0.f)
	{
		const FVector2D At(Canvas->ClipX * 0.33f, Center.Y);
		Diamond(At, S(22.f), HudGold, HudWhite);
		DrawRect(HudGold, At.X - S(30.f), At.Y + S(30.f), S(60.f) * FMath::Min(Coin, 1.f), S(4.f));
		Text(FString::Printf(TEXT("[FIRE] SHOOT   [%s] SPLIT"), *KeyName(S_::ActionMelee)), At.X, At.Y + S(40.f), S(15.f), HudWhite, 1);
	}

	// An ultimate is coming for you.
	if (Time < WarningEnd)
	{
		const float Pulse = Calm() ? 1.f : 0.7f + 0.3f * FMath::Sin(Time * 2.f * PI * 3.f);
		Frame(0.f, 0.f, Canvas->ClipX, Canvas->ClipY, HudWithAlpha(HudRed, Pulse), S(14.f));
		Text(WarningWord + TEXT("  INCOMING"), Center.X, Center.Y - S(190.f), S(52.f), HudWithAlpha(HudRed, Pulse), 1, true);
		Text(FString::Printf(TEXT("[%s]  DASH TO ESCAPE"), *KeyName(S_::ActionDash)), Center.X, Center.Y - S(122.f), S(24.f), HudWhite, 1, true);
	}
}

void APressureHUD::DrawHomingBrackets(const APressureCharacter& Me)
{
	for (TActorIterator<APressureProjectile> It(GetWorld()); It; ++It)
	{
		const AActor* Target = It->GetHomingTarget();
		FVector Eye;
		FRotator Look;
		GetOwningPlayerController()->GetPlayerViewPoint(Eye, Look);
		if (It->GetSource() != &Me || !Target || !PressureCombat::IsAlive(Target) || !PressureCombat::CanSee(GetWorld(), Eye, Target)
			|| FVector::DotProduct(MiddleOf(Target) - Eye, Look.Vector()) <= 0.f)
		{
			continue;
		}
		const FVector P = Project(MiddleOf(Target), false);
		// Tightens as the shot closes.
		const float Gap = S(26.f) + (Calm() ? S(12.f) : S(50.f) * FMath::Clamp(FVector::Dist(It->GetActorLocation(), MiddleOf(Target)) / 2000.f, 0.f, 1.f));
		const float L = S(22.f);
		const float T = FMath::Max(2.f, S(4.f));
		DrawRect(HudHeatOrange, P.X - L * 0.5f, P.Y - Gap - T, L, T);
		DrawRect(HudHeatOrange, P.X - L * 0.5f, P.Y + Gap, L, T);
		DrawRect(HudHeatOrange, P.X - Gap - T, P.Y - L * 0.5f, T, L);
		DrawRect(HudHeatOrange, P.X + Gap, P.Y - L * 0.5f, T, L);
	}
}

void APressureHUD::DrawEnemyBar(const APressureCharacter& Me)
{
	FVector Eye;
	FRotator Look;
	GetOwningPlayerController()->GetPlayerViewPoint(Eye, Look);
	auto Visible = [&](const AActor* Who)
	{
		return Who && PressureCombat::IsAlive(Who) && PressureCombat::IsEnemy(&Me, Who) && FVector::Dist(Who->GetActorLocation(), Eye) <= EnemyRange
			&& FVector::DotProduct(MiddleOf(Who) - Eye, Look.Vector()) > 0.f && PressureCombat::CanSee(GetWorld(), Eye, Who);
	};
	const AActor* Shown = nullptr;
	for (TActorIterator<APressureProjectile> It(GetWorld()); It && !Shown; ++It)
	{
		if (It->GetSource() == &Me && Visible(It->GetHomingTarget()))
		{
			Shown = It->GetHomingTarget();
		}
	}
	if (!Shown)
	{
		float Best = 0.5f; // within 60 degrees of the crosshair
		auto Consider = [&](const AActor* Who)
		{
			const float Dot = FVector::DotProduct((MiddleOf(Who) - Eye).GetSafeNormal(), Look.Vector());
			if (Dot > Best && Visible(Who))
			{
				Shown = Who;
				Best = Dot;
			}
		};
		for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It) { Consider(*It); }
		for (TActorIterator<APressureTarget> It(GetWorld()); It; ++It) { Consider(*It); }
	}
	if (!Shown)
	{
		EnemyShown.Reset();
		return;
	}
	const float Health = PressureCombat::Health(Shown);
	if (EnemyShown.Get() != Shown || Health > EnemyTrail)
	{
		EnemyShown = Shown;
		EnemyTrail = Health;
		EnemyLastHealth = Health;
	}
	else
	{
		if (Health < EnemyLastHealth - 0.5f)
		{
			EnemyHoldUntil = Time + TrailHold;
		}
		EnemyLastHealth = Health;
		if (Time >= EnemyHoldUntil)
		{
			EnemyTrail = FMath::Max(Health, EnemyTrail - GetWorld()->GetDeltaSeconds() * TrailDrain);
		}
	}
	const float W = S(520.f);
	const float X = Canvas->ClipX * 0.5f - W * 0.5f;
	const float Y = HasObjectives() ? S(110.f) : S(34.f); // below the objective strip when there is one
	Text(PressureCombat::Name(Shown), X + W * 0.5f, Y, S(20.f), HudWhite, 1, true);
	DrawRect(HudWithAlpha(FLinearColor::Black, 0.8f), X - S(2.f), Y + S(28.f), W + S(4.f), S(18.f));
	DrawRect(TrailColor, X, Y + S(30.f), W * FMath::Clamp(EnemyTrail / FPressureRules::MaxHealth, 0.f, 1.f), S(14.f));
	DrawRect(HudRed, X, Y + S(30.f), W * FMath::Clamp(Health / FPressureRules::MaxHealth, 0.f, 1.f), S(14.f));
}

void APressureHUD::DrawPickChoice(const FVector2D& Center)
{
	const APressurePlayerState* State = GetOwningPlayerController() ? GetOwningPlayerController()->GetPlayerState<APressurePlayerState>() : nullptr;
	if (!State || FPressureRules::PicksPending(State->SCombos, State->PicksTaken) <= 0)
	{
		return;
	}
	const TArray<EPressureWeapon> Options = State->PickOptions();
	const float W = S(520.f);
	const float X = Center.X - W * 0.5f;
	const float Y = Center.Y - S(160.f);
	Panel(X, Y, W, S(110.f) + Options.Num() * S(34.f), HudWithAlpha(HudPanelBg, 0.92f), HudHeatOrange);
	Text(TEXT("EARNED A WEAPON"), Center.X, Y + S(12.f), S(30.f), HudWhite, 1, true);
	const FString Replaces = State->Intermediate1 < EPressureWeapon::Count
		? FString::Printf(TEXT("REPLACES %s"), FPressureArsenalRules::Spec(State->Intermediate0).Name) : FString(TEXT("FILLS AN EMPTY SLOT"));
	Text(Replaces, Center.X, Y + S(52.f), S(15.f), HudLabel, 1);
	for (int32 i = 0; i < Options.Num(); ++i)
	{
		Text(FString::Printf(TEXT("%d    %s"), i + 1, FPressureArsenalRules::Spec(Options[i]).Name), X + S(120.f), Y + S(86.f) + i * S(34.f), S(22.f), HudWhite);
	}
}

// ======================================================================== bottom left: weapons, health, movement

void APressureHUD::DrawVitals()
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || Character->GetMaxHealth() <= 0.f)
	{
		return;
	}
	const UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(Character->GetCharacterMovement());
	const UPressureArsenalComponent* Arsenal = Character->GetArsenal();
	const FPressureComboNet& Combo = Character->GetCombo()->Get();
	const float MaxHealth = Character->GetMaxHealth();
	const float Health = FMath::Clamp(Character->GetHealth(), 0.f, MaxHealth);
	const bool bLow = Health / MaxHealth < 0.25f;
	const bool bCalm = Calm();
	DrawDamageFlash(Health / MaxHealth);

	auto CapTop = [](float CapCentre, float Size) { return CapCentre - 0.76f * Size; };
	const float Margin = S(32.f);
	const float W = S(480.f);
	const float H = S(124.f);
	const float X = MinimapTarget ? Margin + MinimapScreenSize * UIScale + S(20.f) : Margin;
	const float Y = Canvas->ClipY - Margin - H;
	const float Pad = S(14.f);
	const float Inner = W - 2.f * Pad;
	// Slanted boxes, like the combo meter but sharper: each weapon slot, the health bar and the dash/grapple bars stand alone.
	const float Slant = S(8.f);
	auto Box = [&](float BX, float BY, float BW, float BH, const FLinearColor& Fill, const FLinearColor& Edge, float Thick)
	{
		Slanted(BX, BY, BW, BH, Slant, Fill);
		Outline({ FVector2D(BX + Slant, BY), FVector2D(BX + BW + Slant, BY), FVector2D(BX + BW, BY + BH), FVector2D(BX, BY + BH) }, Edge, Thick);
	};

	// ---- seven slots, each in its own box. Lit ones get a bright frame, a chevron and an aura that fades with the combo timer.
	const float SlotW = (Inner - Slant) / FPressureArsenalRules::NumSlots;
	const float Aura = Combo.bTree ? FMath::Clamp(Combo.TimeLeft / FPressureRules::ComboTime, 0.15f, 1.f) : 0.f;
	for (int32 i = 0; i < FPressureArsenalRules::NumSlots; ++i)
	{
		const EPressureWeapon Weapon = Arsenal->GetSlot(i);
		const float SX = X + Pad + i * SlotW + S(3.f);
		const float SW = SlotW - S(6.f);
		const float SY = Y;
		const float SH = S(40.f);
		if (Weapon >= EPressureWeapon::Count)
		{
			Box(SX, SY, SW, SH, HudWithAlpha(FLinearColor::Black, 0.5f), HudDim, 1.f);
			Text(FString::FromInt(i + 1), SX + Slant * 0.5f + SW * 0.5f, CapTop(SY + SH * 0.5f, S(12.f)), S(12.f), HudDim, 1);
			continue;
		}
		const int32 Tier = FPressureRules::Tier(Weapon);
		const int32 Max = FPressureArsenalRules::Spec(Weapon).MaxCharges;
		const int32 Left = Arsenal->GetCharges().Get(Weapon);
		const bool bCurrent = Arsenal->GetCurrent() == Weapon;
		const bool bLit = Combo.bTree && (Combo.Lit & FPressureRules::Bit(Weapon)) != 0;
		const float CX = SX + Slant * 0.5f + SW * 0.5f;
		if (bLit)
		{
			Glow(SX, SY, SW, SH, HudWithAlpha(TierColor(Tier), 0.6f * Aura), S(7.f));
		}
		Box(SX, SY, SW, SH, bCurrent ? HudWithAlpha(HudRed, 0.8f) : HudWithAlpha(FLinearColor::Black, 0.7f),
			bLit ? TierColor(Tier) : bCurrent ? HudWhite : HudWithAlpha(HudWhite, 0.3f), bLit ? FMath::Max(2.f, S(2.f)) : FMath::Max(1.f, S(1.5f)));
		if (bLit)
		{
			Tri(FVector2D(CX - S(6.f), SY - S(3.f)), FVector2D(CX + S(6.f), SY - S(3.f)), FVector2D(CX, SY - S(10.f)), HudWhite);
			if (!bCalm) // little sparks running round the frame
			{
				const float Run = FMath::Frac(Time * 0.9f + i * 0.17f);
				DrawRect(HudWithAlpha(HudWhite, Aura), SX + Slant + Run * SW, SY - S(2.f), S(7.f), S(2.f));
				DrawRect(HudWithAlpha(HudWhite, Aura), SX + (1.f - Run) * SW - S(7.f), SY + SH, S(7.f), S(2.f));
			}
		}
		const FLinearColor Ink = Max > 0 && Left <= 0 ? HudWithAlpha(HudLabel, 0.35f) : HudWhite; // dim only when out of charges
		Text(FString::FromInt(i + 1), CX, CapTop(SY + S(10.f), S(11.f)), S(11.f), Ink, 1);
		Text(FPressureArsenalRules::Spec(Weapon).Short, CX, CapTop(SY + S(25.f), S(13.f)), S(13.f), Ink, 1);
		// Tier as marks too, not just colour: one, two or three.
		for (int32 t = 0; t < (Tier >= 6 ? 3 : Tier); ++t)
		{
			DrawRect(TierColor(Tier), SX + Slant + S(3.f) + t * S(6.f), SY + S(3.f), S(4.f), S(4.f));
		}
		const float Pip = S(6.f);
		const float PipsX = CX - Max * (Pip + S(2.f)) * 0.5f;
		for (int32 p = 0; p < Max; ++p)
		{
			DrawRect(p < Left ? HudHeatOrange : HudDim, PipsX + p * (Pip + S(2.f)), SY + S(34.f), Pip, S(4.f));
		}
		if ((FPressureRules::IsIntermediate(Weapon) || Weapon == EPressureWeapon::Greatsword) && Arsenal->GetCooldownLeft(Weapon) > 0.f)
		{
			DrawRect(HudRed, SX, SY + SH + S(2.f), SW * (1.f - Arsenal->GetCooldownLeft(Weapon)), S(3.f));
		}
	}

	// ---- health: seven slanted blocks of 50, a pale damage trail, a green heal fill, a red pulse under a quarter
	const float BarX = X + Pad + S(86.f);
	const float BarW = X + W - Pad - BarX - Slant;
	const float BarY = Y + S(54.f);
	const float BarH = S(28.f);
	const float Pulse = bLow ? (bCalm ? 1.f : 0.5f + 0.5f * FMath::Sin(Time * 2.f * PI * 1.5f)) : 0.f;
	Text(FString::FromInt(FMath::CeilToInt(Health)), BarX - S(10.f), CapTop(BarY + BarH * 0.5f, S(38.f)), S(38.f),
		bLow ? FMath::Lerp(HudRed, HudWhite, Pulse) : HudWhite, 2, true);
	constexpr int32 Blocks = 7;
	const float Gap = S(4.f);
	const float BlockW = (BarW - Gap * (Blocks - 1)) / Blocks;
	const float BlockHealth = MaxHealth / Blocks;
	const bool bHealing = Time - HealTime < 0.7f;
	for (int32 i = 0; i < Blocks; ++i)
	{
		const float BX = BarX + i * (BlockW + Gap);
		auto Part = [&](float Amount) { return BlockW * FMath::Clamp((Amount - i * BlockHealth) / BlockHealth, 0.f, 1.f); };
		Slanted(BX, BarY, BlockW, BarH, Slant, HudWithAlpha(FLinearColor::Black, 0.85f));
		Slanted(BX, BarY, Part(HealthTrail), BarH, Slant, TrailColor);
		Slanted(BX, BarY, Part(Health), BarH, Slant, bHealing ? FLinearColor(0.2f, 0.9f, 0.3f) : HudRed);
		if (bHealing)
		{
			Slanted(BX, BarY, Part(HealFrom), BarH, Slant, HudRed);
		}
		Outline({ FVector2D(BX + Slant, BarY), FVector2D(BX + BlockW + Slant, BarY), FVector2D(BX + BlockW, BarY + BarH), FVector2D(BX, BarY + BarH) },
			HudWithAlpha(bLow ? HudRed : HudWhite, bLow ? 0.4f + 0.6f * Pulse : 0.25f), FMath::Max(1.f, S(1.5f)));
	}

	// ---- dash charges (cyan), then the grapple recharge (white, a diamond at its end), each labelled
	if (!Move)
	{
		return;
	}
	const float SY = Y + S(98.f);
	const float SH = S(12.f);
	const float GrappleW = S(90.f);
	const float GX = X + W - Pad - GrappleW - Slant;
	const float DashW = GX - S(24.f) - BarX;
	const int32 MaxCharges = FMath::Max(1, Move->DashMaxCharges);
	const float Charges = Move->GetDashCharges();
	const float SegGap = S(5.f);
	const float SegW = (DashW - SegGap * (MaxCharges - 1)) / MaxCharges;
	Text(TEXT("DASH"), BarX - S(10.f), CapTop(SY + SH * 0.5f, S(12.f)), S(12.f), HudCyan, 2);
	for (int32 i = 0; i < MaxCharges; ++i)
	{
		const float SX = BarX + i * (SegW + SegGap);
		Slanted(SX, SY, SegW, SH, Slant, HudWithAlpha(FLinearColor::Black, 0.8f));
		const float Fill = FMath::Clamp(Charges - i, 0.f, 1.f);
		if (Fill > 0.f)
		{
			Slanted(SX, SY, SegW * Fill, SH, Slant, Fill >= 1.f ? HudCyan : HudWithAlpha(HudCyan, 0.35f));
		}
	}
	const float Remaining = Move->GetGrappleCooldownRemaining();
	const float Ready = Move->GrappleCooldown > 0.f ? 1.f - FMath::Clamp(Remaining / Move->GrappleCooldown, 0.f, 1.f) : 1.f;
	Text(TEXT("GRAPPLE"), GX + GrappleW * 0.5f, CapTop(SY - S(8.f), S(11.f)), S(11.f), HudLabel, 1);
	Slanted(GX, SY, GrappleW, SH, Slant, HudWithAlpha(FLinearColor::Black, 0.8f));
	Slanted(GX, SY, GrappleW * Ready, SH, Slant, Ready >= 1.f ? HudWhite : HudWithAlpha(HudWhite, 0.3f));
	Diamond(FVector2D(GX + GrappleW + Slant + S(8.f), SY + SH * 0.5f), S(6.f), Ready >= 1.f ? HudWhite : HudWithAlpha(HudWhite, 0.3f), HudWithAlpha(HudWhite, 0.8f));
}
