// PRESSURE - the combat HUD: combo meter, weapon slots and health, enemy bar, parry prompt, homing brackets,
// finisher warning and the earned-weapon choice. Every word goes through Text/BigText (PressureTech).

#include "PressureHUD.h"
#include "PressureHUDStyle.h"
#include "CanvasTypes.h"
#include "Camera/CameraComponent.h"
#include "Combat/PressureComboComponent.h"
#include "Combat/PressurePlayerState.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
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

// The trail of a melee blade: it comes strictly off the weapon, ribbon by ribbon, from where the blade's base and tip have been.
void APressureHUD::DrawBladeTrail(const FVector2D& Center)
{
	const APressureCharacter* Character = Cast<APressureCharacter>(GetOwningPawn());
	if (!Character || !Character->GetArsenal() || !Character->GetFirstPersonCameraComponent() || !GetWorld())
	{
		return;
	}
	const TArray<UPressureArsenalComponent::FBladeSample>& Trail = Character->GetArsenal()->GetBladeTrail();
	if (Trail.Num() < 2)
	{
		return;
	}
	const EPressureWeapon W = Character->GetArsenal()->GetTrailWeapon();
	const FLinearColor Color = W == EPressureWeapon::ChainWhip ? FLinearColor(1.f, 0.62f, 0.08f) : // the kusarigama's trail is all gold
		 W == EPressureWeapon::Greatsword ? HudRed : W == EPressureWeapon::Axe ? HudCyan : HudParryGreen;
	const float Life = W == EPressureWeapon::Greatsword ? 0.5f : 0.35f;
	const float Now = GetWorld()->GetTimeSeconds();
	const float Focal = Canvas->ClipX * 0.5f / FMath::Tan(FMath::DegreesToRadians(Character->GetFirstPersonCameraComponent()->FirstPersonFieldOfView * 0.5f));
	auto Project = [&](const FVector& P, FVector2D& Out)
	{
		if (P.X < 20.f) { return false; }
		Out = Center + FVector2D(P.Y, -P.Z) / P.X * Focal;
		return true;
	};
	// Three passes: a wide faint ghost, the coloured body, and a white-hot edge along the tip.
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		for (int32 i = 0; i + 1 < Trail.Num(); ++i)
		{
			const auto& A = Trail[i];
			const auto& B = Trail[i + 1];
			const float Age = FMath::Clamp((Now - 0.5f * (A.Time + B.Time)) / Life, 0.f, 1.f);
			const float Alpha = FMath::Square(1.f - Age);
			if (Alpha <= 0.01f) { continue; }
			const float Grow = Pass == 0 ? 0.45f : 0.f; // the ghost reaches past the blade on both sides
			FVector2D P0, P1, P2, P3;
			const FVector DA = (A.Tip - A.Base) * Grow, DB = (B.Tip - B.Base) * Grow;
			if (!Project(A.Base - DA, P0) || !Project(A.Tip + DA, P1) || !Project(B.Tip + DB, P2) || !Project(B.Base - DB, P3))
			{
				continue;
			}
			if (Pass == 2)
			{
				if (W == EPressureWeapon::ChainWhip) { continue; } // the kusarigama's trail is all gold
				DrawLine(P1.X, P1.Y, P2.X, P2.Y, HudWithAlpha(HudWhite, Alpha), FMath::Max(2.f, S(5.f)));
			}
			else
			{
				Quad(P0, P1, P2, P3, HudWithAlpha(Pass == 0 ? (W == EPressureWeapon::ChainWhip ? FLinearColor(1.f, 0.62f, 0.08f) : HudRed) : Color, Alpha * (Pass == 0 ? (W == EPressureWeapon::ChainWhip ? 0.25f : 0.35f) : 0.9f)));
			}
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

void APressureHUD::DrawBrushStrokes(float TitleX, float TitleY, float W, int32 Rank, bool bCalm)
{
	// Painted look from plain polygons: each stroke is three bristle bands of ragged, tapered quads. Rows of the table are
	// ordered by the rank that unlocks them. The "boil" re-rolls the ragged edges ~10x a second, like hand-drawn animation.
	struct FStroke { float Cx, Cy, Len, Thick, Angle; int32 MinRank; int32 Ink; }; // Ink: 0 base red, 1 rank accent, 2 dark, 3 hot core
	static const FStroke Strokes[8] = {
		{ 0.00f,   4.f, 0.90f, 16.f,  -4.f, 0, 2 },
		{ 0.10f, -10.f, 0.80f, 22.f,  -9.f, 1, 0 },
		{ -0.05f, 8.f, 1.00f, 30.f, -14.f, 2, 1 },
		{ 0.20f, -22.f, 0.60f, 14.f, -20.f, 2, 0 },
		{ 0.00f,   0.f, 1.15f, 40.f, -10.f, 3, 1 },
		{ -0.30f, 26.f, 0.70f, 18.f,  -6.f, 3, 0 },
		{ 0.10f,  -4.f, 1.30f, 50.f, -12.f, 4, 3 },
		{ -0.15f, 16.f, 0.90f, 22.f,  -3.f, 4, 0 } };
	const float Fresh = FMath::Clamp(ShownLeft / 0.4f, 0.f, 1.f);
	const int32 Boil = bCalm ? 0 : FMath::FloorToInt(Time * 10.f) % 4;
	const float Dt = GetWorld()->GetDeltaSeconds();
	for (int32 i = 0; i < 8; ++i)
	{
		const FStroke& St = Strokes[i];
		const float Target = Rank >= St.MinRank ? 0.35f + 0.65f * Fresh : 0.f;
		StrokeShown[i] = bCalm ? Target : FMath::FInterpTo(StrokeShown[i], Target, Dt, 14.f);
		const float Shown = StrokeShown[i];
		if (Shown < 0.02f)
		{
			continue;
		}
		const FLinearColor Accent = HudRankColor(Rank);
		const FLinearColor Ink = St.Ink == 0 ? HudRed : St.Ink == 1 ? Accent : St.Ink == 2 ? HudBlood : FMath::Lerp(Accent, HudWhite, 0.5f);
		const float Rad = FMath::DegreesToRadians(St.Angle);
		const FVector2D Dir(FMath::Cos(Rad), FMath::Sin(Rad));
		const FVector2D Nor(-Dir.Y, Dir.X);
		const FVector2D Mid(TitleX + St.Cx * W, TitleY + S(St.Cy));
		const float Len = St.Len * W * Shown;
		constexpr int32 Segs = 10;
		for (int32 Band = 0; Band < 3; ++Band)
		{
			const float Fray = 1.f - 0.4f * (1.f - Fresh) * (0.5f + 0.5f * FMath::Sin(Band * 5.1f + i)); // dry bristles run short
			const float BandLen = Len * Fray * (0.88f + 0.12f * FMath::Sin(Band * 3.7f + i * 2.3f + Boil));
			const float V0 = (Band / 3.f - 0.5f) * 2.f + 0.03f;
			const float V1 = ((Band + 1) / 3.f - 0.5f) * 2.f - 0.03f;
			const FLinearColor Col = HudWithAlpha(Ink, (St.Ink == 2 ? 0.55f : 0.32f) * Shown * (0.75f + 0.25f * Band / 2.f));
			for (int32 k = 0; k < Segs; ++k)
			{
				const float T0 = static_cast<float>(k) / Segs, T1 = static_cast<float>(k + 1) / Segs;
				auto Profile = [&](float T, float V)
				{
					const float Taper = FMath::Pow(FMath::Sin(PI * FMath::Clamp(T, 0.f, 1.f)), 0.6f);
					const float Rag = 0.8f + 0.2f * FMath::Sin(T * 23.f + Band * 4.1f + i * 1.9f + Boil * 1.7f);
					return Mid + Dir * ((T - 0.5f) * BandLen) + Nor * (V * 0.5f * S(St.Thick) * Taper * Rag);
				};
				Quad(Profile(T0, V0), Profile(T1, V0), Profile(T1, V1), Profile(T0, V1), Col);
			}
		}
		if (St.Thick >= 22.f) // a drip or two off the lower edge
		{
			for (int32 d = 0; d < 2; ++d)
			{
				const float T = 0.3f + 0.35f * d + 0.03f * Boil;
				const FVector2D Root = Mid + Dir * ((T - 0.5f) * Len) + Nor * (0.4f * S(St.Thick));
				Quad(Root, Root + FVector2D(S(3.f), 0.f), Root + FVector2D(S(2.f), S(8.f + 6.f * d) * Shown), Root + FVector2D(S(0.5f), S(8.f + 6.f * d) * Shown), HudWithAlpha(HudBlood, 0.7f * Shown));
			}
		}
	}
}

void APressureHUD::DrawRankFraming(int32 Rank, bool bCalm)
{
	// Ragged brush tips along the screen edges: A reaches the corners only, S runs the whole edge. Depth is capped at ~5.5% of
	// the short side and the middle of every edge is shallower, so the middle of the screen is never covered (competitive play).
	const float Target = Rank >= 4 ? 1.f : Rank == 3 ? 0.5f : 0.f;
	FrameShown = bCalm ? Target : FMath::FInterpTo(FrameShown, Target, GetWorld()->GetDeltaSeconds(), 6.f);
	if (FrameShown < 0.02f)
	{
		return;
	}
	const float Cw = Canvas->ClipX, Ch = Canvas->ClipY;
	const float Max = 0.055f * FMath::Min(Cw, Ch);
	const int32 Boil = bCalm ? 0 : FMath::FloorToInt(Time * 10.f) % 4;
	const FLinearColor Accent = HudRankColor(Rank);
	constexpr int32 Tips = 22;
	for (int32 Edge = 0; Edge < 4; ++Edge)
	{
		const bool bHoriz = Edge < 2;
		const float Length = bHoriz ? Cw : Ch;
		for (int32 n = 0; n < Tips; ++n)
		{
			const float T0 = static_cast<float>(n) / Tips, T1 = static_cast<float>(n + 1) / Tips;
			const float Corner = FMath::Min(FMath::Min(T0, 1.f - T1), 0.18f) / 0.18f; // 0 at the corner ... 1 once 18% along
			const float MidFade = Rank >= 4 ? 1.f - 0.5f * Corner : 1.f - Corner; // A: corners only; S: shallower mid-edge
			if (MidFade <= 0.02f)
			{
				continue;
			}
			const float Rag = 0.55f + 0.45f * FMath::Abs(FMath::Sin(n * 12.9f + Edge * 3.3f + Boil * 1.3f));
			const float Depth = Max * Rag * MidFade * FrameShown;
			const float A0 = T0 * Length, A1 = T1 * Length, AM = (T0 + T1) * 0.5f * Length;
			// base on the edge, tip pointing inward; Sign flips the inward direction for the far edges
			const float Sign = (Edge & 1) ? -1.f : 1.f;
			auto P = [&](float Along, float In)
			{
				return bHoriz ? FVector2D(Along, Sign > 0.f ? In : Ch - In) : FVector2D(Sign > 0.f ? In : Cw - In, Along);
			};
			Tri(P(A0, 0.f), P(A1, 0.f), P(AM + S(4.f) * Boil, Depth), HudWithAlpha(HudRed, 0.28f * FrameShown));
			if (Rank >= 4)
			{
				Tri(P(A0 + (A1 - A0) * 0.2f, 0.f), P(A1 - (A1 - A0) * 0.2f, 0.f), P(AM, Depth * 0.55f), HudWithAlpha(Accent, 0.22f * FrameShown));
			}
		}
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
		FMemory::Memzero(StrokeShown);
		FrameShown = 0.f;
		return;
	}

	const float W = S(360.f);
	const float X = Canvas->ClipX - S(64.f) - W;
	const float Y = S(70.f);
	const FVector Pivot(X + W * 0.5f, Y + S(90.f), 0.f);
	Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(-Pivot) * FRotationMatrix(FRotator(0.f, -MeterTilt, 0.f)) * FTranslationMatrix(Pivot));

	DrawRankFraming(Combo.Rank, Calm());
	const bool bCalm = Calm();
	const int32 Rank = Combo.Rank;
	const FLinearColor Color = HudRankColor(Rank);
	const float TitleX = X + W * 0.5f;
	const float TitleY = Y + S(40.f);
	DrawBrushStrokes(TitleX, TitleY, W, Rank, bCalm);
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
		// The rank word. The first letter takes the rank accent and grows with the rank (quiet at D/C, loudest at A/S).
		const FString Word = RankWord(Rank);
		const float FirstScale = 1.1f + 0.15f * Rank; // D 1.1 ... B 1.4 ... S 1.7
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
		const float Slam = bSlam ? 1.f + (0.3f + 0.15f * Rank) * FMath::Square(1.f - Age / ShatterTime) : 1.f;
		const float FirstW = Measure(First, Size * FirstScale, true).X * Slam;
		const float RestW = Measure(Rest, Size, true).X * Slam;
		const float RestH = Measure(Rest, Size, true).Y * Slam;
		const float FirstH = Measure(First, Size * FirstScale, true).Y * Slam;
		const float Left = TitleX + Shake.X - (FirstW + RestW) * 0.5f;
		const float CentreY = TitleY + Shake.Y;
		// Both sit on one baseline: a text box is about 0.3 of its height from its centre to the baseline.
		if (Rank >= 2) // a soft glow behind the big letter
		{
			BigText(First, Left, CentreY + 0.3f * (RestH - FirstH), Size * FirstScale * 1.12f, HudWithAlpha(Color, 0.22f * (Rank - 1)), 0, Slam, S(4.f));
		}
		BigText(First, Left, CentreY + 0.3f * (RestH - FirstH), Size * FirstScale, Color, 0, Slam, S(4.f));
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

	DrawBladeTrail(Center);
	DrawHomingBrackets(*Character);
	DrawDashHoming(*Character);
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

void APressureHUD::DrawDashHoming(const APressureCharacter& Me)
{
	const UPressureMovementComponent* Move = Me.GetPressureMovement();
	if (!Move || !GetWorld() || !GetOwningPlayerController())
	{
		return;
	}
	// On after a grapple bounce off an enemy or a greatsword super jump; off once you dash or use a weapon. The brackets fade in and out.
	const bool bActive = Move->HomingActive();
	HomingFade = FMath::FInterpConstantTo(HomingFade, bActive ? 1.f : 0.f, GetWorld()->GetDeltaSeconds(), bActive ? 8.f : 4.f);
	if (HomingFade <= 0.f)
	{
		HomingLast = nullptr;
		return;
	}
	FVector Eye;
	FRotator Look;
	GetOwningPlayerController()->GetPlayerViewPoint(Eye, Look);
	const FVector Dir = Look.Vector();
	AActor* Best = bActive ? PressureCombat::AimedEnemy(&Me, Eye, Dir, Move->HomingDegrees, Move->DashAssistRange) : HomingLast.Get();
	if (bActive)
	{
		HomingLast = Best;
	}
	// A hexagon drawn as the middle of each edge, like the brackets around targets in the reference.
	auto Bracket = [&](const AActor* Who, float Alpha, bool bBest)
	{
		const FVector Mid = MiddleOf(Who);
		const float Dist = FVector::Dist(Eye, Mid);
		if (FVector::DotProduct(Mid - Eye, Dir) <= 0.f || Dist < 1.f)
		{
			return;
		}
		const FVector P = Project(Mid, false);
		float R = FMath::Clamp(S(2600.f) / Dist * 0.5f, S(18.f), S(54.f));
		if (bBest && !Calm()) { R *= 1.f + 0.07f * FMath::Sin(Time * 9.f); }
		const FLinearColor Ink = HudWithAlpha(bBest ? FLinearColor(1.f, 0.95f, 0.85f) : FLinearColor(0.9f, 0.8f, 0.7f), Alpha);
		FVector2D V[6];
		for (int32 k = 0; k < 6; ++k)
		{
			const float Angle = FMath::DegreesToRadians(60.f * k);
			V[k] = FVector2D(P.X + R * FMath::Cos(Angle), P.Y + R * FMath::Sin(Angle));
		}
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector2D A = FMath::Lerp(V[k], V[(k + 1) % 6], 0.22f), B = FMath::Lerp(V[k], V[(k + 1) % 6], 0.78f);
			DrawLine(A.X, A.Y, B.X, B.Y, HudWithAlpha(Ink, 0.25f * Alpha), FMath::Max(4.f, S(5.f)));
			DrawLine(A.X, A.Y, B.X, B.Y, Ink, FMath::Max(1.5f, S(bBest ? 2.5f : 1.5f)));
		}
		if (bBest)
		{
			// Three quick pulses in the last second before it expires.
			const float Left = Move->HomingRemaining();
			const float Beat = Left < 1.f ? FMath::Pow(FMath::Abs(FMath::Sin(Left * UE_PI * 3.f)), 2.f) : 0.f;
			Text(TEXT("DASH"), P.X, P.Y + R + S(6.f), S(11.f + 5.f * Beat), HudWithAlpha(HudParryGreen, Alpha * (0.7f + 0.3f * Beat)), 1);
		}
	};
	if (bActive)
	{
		const float MinDot = FMath::Cos(FMath::DegreesToRadians(Move->HomingDegrees));
		auto Consider = [&](AActor* Who)
		{
			const FVector To = MiddleOf(Who) - Eye;
			if (Who != Best && FVector::DotProduct(To.GetSafeNormal(), Dir) > MinDot && To.Size() <= Move->DashAssistRange
				&& PressureCombat::IsAlive(Who) && PressureCombat::IsEnemy(&Me, Who) && PressureCombat::CanSee(GetWorld(), Eye, Who))
			{
				Bracket(Who, 0.45f * HomingFade, false);
			}
		};
		for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It) { Consider(*It); }
		for (TActorIterator<APressureTarget> It(GetWorld()); It; ++It) { Consider(*It); }
	}
	if (Best && PressureCombat::IsAlive(Best))
	{
		Bracket(Best, HomingFade, true);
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
	if (!HudChrome) { HudChrome = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Pressure/UI/T_HudChrome.T_HudChrome")); }
	if (!HudGoldArt) { HudGoldArt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Pressure/UI/T_HudGold.T_HudGold")); }
	if (!HudGlass) { HudGlass = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Pressure/UI/T_HudGlass.T_HudGlass")); }

	// The look is the reference render itself (2172 x 724): a glass backing, then the frames and lettering added over it. The live parts are
	// drawn on top in the picture's own pixel positions: covers over the red and purple bars where they are spent, the number, the weapon names.
	constexpr float ImgW = 2172.f, ImgH = 724.f;
	const float K = S(720.f) / ImgW;
	const float Margin = S(24.f);
	const FVector2D Origin((MinimapTarget ? Margin + MinimapScreenSize * UIScale + S(20.f) : Margin) - 45.f * K, Canvas->ClipY - Margin - 600.f * K);
	// The whole block is turned a couple of degrees about its bottom left corner so it sits in the scene instead of looking pasted on.
	constexpr float TiltDegrees = -2.f;
	const FVector2D Pivot = Origin + FVector2D(45.f, 600.f) * K;
	// Only the health row shakes: a kick when you are hurt, and a steady rattle at A and S. Nothing else on the block moves. None with Reduce motion.
	if (VitalsLastHealth >= 0.f && Health < VitalsLastHealth - 0.5f)
	{
		VitalsShakeStart = Time;
		VitalsShakeAmp = FMath::Clamp((VitalsLastHealth - Health) / 40.f, 0.35f, 1.f);
	}
	VitalsLastHealth = Health;
	FVector2D HealthShake = FVector2D::ZeroVector;
	if (!bCalm)
	{
		const float Hurt = FMath::Square(FMath::Clamp(1.f - (Time - VitalsShakeStart) / 0.35f, 0.f, 1.f)) * VitalsShakeAmp;
		const float Heat = Combo.bTree && Combo.Rank >= 3 ? (Combo.Rank >= 4 ? 3.f : 1.6f) : 0.f;
		const float Amp = S(6.f) * Hurt + S(1.f) * Heat;
		HealthShake = FVector2D(Amp * (FMath::Sin(Time * 47.f) + 0.6f * FMath::Sin(Time * 83.f + 1.f)), Amp * (FMath::Sin(Time * 59.f + 2.f) + 0.6f * FMath::Sin(Time * 71.f)));
	}
	FVector2D PartOffset = FVector2D::ZeroVector; // the red blocks' covers follow the shaking row
	const float Cs = FMath::Cos(FMath::DegreesToRadians(TiltDegrees)), Sn = FMath::Sin(FMath::DegreesToRadians(TiltDegrees));
	auto P = [&](float x, float y)
	{
		const FVector2D d = Origin + FVector2D(x, y) * K - Pivot;
		return Pivot + FVector2D(d.X * Cs - d.Y * Sn, d.X * Sn + d.Y * Cs);
	};
	// A rectangular slice of a texture (u0..u1 across, v0..v1 down, as fractions of the picture), tilted like everything else and moved by Offset.
	auto Strip = [&](UTexture2D* Tex, float u0, float u1, float v0, float v1, const FLinearColor& Tint, bool bAdditive, const FVector2D& Offset)
	{
		if (!Tex || !Tex->GetResource())
		{
			return;
		}
		const FVector2D A = P(u0 * ImgW, v0 * ImgH) + Offset, B = P(u1 * ImgW, v0 * ImgH) + Offset, C = P(u1 * ImgW, v1 * ImgH) + Offset, D = P(u0 * ImgW, v1 * ImgH) + Offset;
		FCanvasTriangleItem One(A, B, C, FVector2D(u0, v0), FVector2D(u1, v0), FVector2D(u1, v1), Tex->GetResource());
		FCanvasTriangleItem Two(A, C, D, FVector2D(u0, v0), FVector2D(u1, v1), FVector2D(u0, v1), Tex->GetResource());
		for (FCanvasTriangleItem* Half : { &One, &Two })
		{
			Half->SetColor(Tint);
			Half->BlendMode = bAdditive ? SE_BLEND_Additive : SE_BLEND_Translucent;
			Canvas->DrawItem(*Half);
		}
	};
	auto Art = [&](UTexture2D* Tex, bool bAdditive) { Strip(Tex, 0.f, 1.f, 0.f, 1.f, FLinearColor::White, bAdditive, FVector2D::ZeroVector); };
	// The part of a slanted bar between two fractions of its width (the bar's top edge starts at x0 and is w wide; the bottom edge leans back by lean).
	auto Part = [&](float y0, float y1, float x0, float w, float lean, float f0, float f1, const FLinearColor& Color)
	{
		Quad(P(x0 + w * f0, y0) + PartOffset, P(x0 + w * f1, y0) + PartOffset, P(x0 + w * f1 - lean, y1) + PartOffset, P(x0 + w * f0 - lean, y1) + PartOffset, Color);
	};
	auto CapTop = [](float CapCentre, float Size) { return CapCentre - 0.76f * Size; };
	const float Thin = FMath::Max(1.f, S(1.5f));
	Art(HudGlass, false);
	// The chrome is drawn in three bands so the health row (the middle one) can shake on its own.
	struct FBand { float V0, V1; bool bShakes; bool bBlood; };
	const FBand Bands[] = { {0.f, 315.f / ImgH, false, true}, {315.f / ImgH, 470.f / ImgH, true, true}, {470.f / ImgH, 1.f, false, false} };
	for (const FBand& B : Bands) // everything that is not gold: drawn as it is, never shining
	{
		// The weapon slots and the health row keep the crimson, blood-streaked look (the glow with no gold): brighter, and slowly pulsing.
		const float Blood = B.bBlood ? (bCalm ? 1.6f : 1.6f + 0.35f * FMath::Sin(Time * 1.6f + (B.bShakes ? 0.f : 1.f))) : 1.f;
		Strip(HudChrome, 0.f, 1.f, B.V0, B.V1, B.bBlood ? FLinearColor(Blood, Blood * 0.8f, Blood * 0.8f, 1.f) : FLinearColor::White, true, B.bShakes ? HealthShake : FVector2D::ZeroVector);
	}
	// The gold shines: a bright band rises up through the frames every few seconds, and the glow breathes. Horizontal slices of the art, each lit by how near the band is.
	const float Phase = FMath::Fmod(Time, 4.5f) / 1.5f;
	const float Band = !bCalm && Phase <= 1.f ? FMath::Lerp(1.12f, -0.12f, Phase) : -2.f; // v: 1 is the bottom of the picture
	const float Breathe = bCalm ? 1.f : 0.92f + 0.08f * FMath::Sin(Time * 2.f);
	for (const FBand& B : Bands)
	{
		if (B.bShakes) { continue; } // the health row is crimson, not gold
		const int32 Slices = FMath::Max(1, FMath::CeilToInt((B.V1 - B.V0) * 48.f));
		for (int32 k = 0; k < Slices; ++k)
		{
			const float v0 = FMath::Lerp(B.V0, B.V1, static_cast<float>(k) / Slices), v1 = FMath::Lerp(B.V0, B.V1, static_cast<float>(k + 1) / Slices);
			const float d = 0.5f * (v0 + v1) - Band;
			const float Shine = FMath::Exp(-d * d / (2.f * 0.05f * 0.05f));
			// The weapon slots are crimson too, but keep gold at their very ends (beside slots 1 and 7).
			const int32 Spans = B.bBlood ? 2 : 1;
			for (int32 Span = 0; Span < Spans; ++Span)
			{
			const float u0 = !B.bBlood ? 0.f : Span == 0 ? 0.f : 0.885f, u1 = !B.bBlood ? 1.f : Span == 0 ? 0.135f : 1.f;
			Strip(HudGoldArt, u0, u1, v0, FMath::Min(1.f, v1 + 0.002f), FLinearColor(Breathe + Shine * 1.4f, Breathe + Shine * 1.1f, Breathe + Shine * 0.7f, 1.f), true,
				FVector2D::ZeroVector);
			}
		}
	}

	// ---- seven weapon slots
	const float Aura = Combo.bTree ? FMath::Clamp(Combo.TimeLeft / FPressureRules::ComboTime, 0.15f, 1.f) : 0.f;
	for (int32 i = 0; i < FPressureArsenalRules::NumSlots; ++i)
	{
		const EPressureWeapon Weapon = Arsenal->GetSlot(i);
		if (Weapon >= EPressureWeapon::Count)
		{
			continue;
		}
		const float dx = 244.8f * i;
		// The slot's own shape in the art: a leaning hexagon (measured from the picture).
		const TArray<FVector2D> Shape = { P(277.f + dx, 132.f), P(466.f + dx, 132.f), P(480.f + dx, 147.f), P(392.f + dx, 283.f), P(259.f + dx, 283.f), P(221.f + dx, 278.f), P(203.f + dx, 251.f) };
		const FVector2D TL = Shape[0], TR = Shape[1], BR = Shape[3], BL = Shape[4];
		const int32 Tier = FPressureRules::Tier(Weapon);
		const int32 Max = FPressureArsenalRules::Spec(Weapon).MaxCharges;
		const int32 Left = Arsenal->GetCharges().Get(Weapon);
		const bool bCurrent = Arsenal->GetCurrent() == Weapon;
		const bool bLit = Combo.bTree && (Combo.Lit & FPressureRules::Bit(Weapon)) != 0;
		if (bCurrent)
		{
			// The held weapon: a green line under its name. Just picked: a flash across the slot and its frame pops outward once.
			// An angular bar in the HUD's own language: slanted ends like the slot edges, a soft glow, a hot core and a small tick to each side.
			auto Bar = [&](float X0, float X1, float Y0, float Y1, const FLinearColor& C, bool bAdd)
			{
				Quad(P(X0 + 5.f, Y0), P(X1, Y0), P(X1 - 5.f, Y1), P(X0, Y1), C, bAdd);
			};
			Bar(232.f + dx, 398.f + dx, 255.f, 270.f, HudWithAlpha(HudParryGreen, 0.12f), true);
			Bar(236.f + dx, 394.f + dx, 260.f, 266.f, HudParryGreen * 0.8f, false);
			Bar(244.f + dx, 386.f + dx, 262.f, 264.f, HudWithAlpha(FLinearColor(0.8f, 1.f, 0.85f), 0.9f), true);
			Bar(222.f + dx, 229.f + dx, 260.f, 266.f, HudWithAlpha(HudParryGreen, 0.55f), true);
			Bar(401.f + dx, 408.f + dx, 260.f, 266.f, HudWithAlpha(HudParryGreen, 0.55f), true);
			const float Age = Arsenal->GetSwitchAge() / FPressureArsenalRules::PulloutTime;
			if (Age >= 0.f && Age < 1.f)
			{
				const float Fade = FMath::Square(1.f - Age);
				const FLinearColor Flash(0.55f, 1.f, 0.65f);
				Poly(Shape, HudWithAlpha(Flash, 0.3f * Fade), true);
				FVector2D Centre = FVector2D::ZeroVector;
				for (const FVector2D& V : Shape) { Centre += V; }
				Centre /= Shape.Num();
				const float Grow = 1.f + 0.12f * FMath::Sqrt(Age);
				TArray<FVector2D> Pop;
				for (const FVector2D& V : Shape) { Pop.Add(Centre + (V - Centre) * Grow); }
				Outline(Pop, HudWithAlpha(Flash, Fade), FMath::Max(2.f, S(2.5f)));
				Outline(Shape, HudWithAlpha(FLinearColor(0.9f, 1.f, 0.9f), Fade), FMath::Max(2.f, S(2.f)));
			}
		}
		if (bLit)
		{
			Poly(Shape, HudWithAlpha(TierColor(Tier), 0.3f * Aura), true);
			Outline(Shape, TierColor(Tier), FMath::Max(2.f, S(2.f)));
			if (!bCalm) // a spark running along the top and bottom
			{
				const float Run = FMath::Frac(Time * 0.9f + i * 0.17f);
				DrawRect(HudWithAlpha(HudWhite, Aura), FMath::Lerp(TL.X, TR.X, Run), TL.Y - S(2.f), S(8.f), S(2.f));
				DrawRect(HudWithAlpha(HudWhite, Aura), FMath::Lerp(BR.X, BL.X, Run), BL.Y, S(8.f), S(2.f));
			}
		}
		const FLinearColor Ink = Max > 0 && Left <= 0 ? HudWithAlpha(HudLabel, 0.35f) : HudWhite; // dim only when out of charges
		const FVector2D Mid = P(336.f + dx, 215.f); // the slot's visual centre, not the box's
		Text(FPressureArsenalRules::Spec(Weapon).Short, Mid.X, CapTop(Mid.Y, S(14.f)), S(14.f), Ink, 1);
		for (int32 t = 0; t < (Tier >= 6 ? 3 : Tier); ++t) // tier as marks too, not just colour
		{
			// The number is baked into the art, so this is measured: 2 and 3 are wider digits. Boxes are separated by a screen-space gap.
			const float NumberWidth[] = { 0.f, 4.f, 8.f, 0.f, 0.f, 0.f, 0.f };
			const FVector2D Dot = P(306.f + dx + NumberWidth[i], 152.f);
			DrawRect(TierColor(Tier), Dot.X + t * S(8.f), Dot.Y, S(5.f), S(4.f));
		}
		// Charges: a small stack in the gap left of the name, bottom one first.
		const float PipW = 20.f, PipH = 7.f, PipGap = 4.f;
		for (int32 p = 0; p < Max; ++p)
		{
			const FVector2D A = P(258.f + dx, 215.f + Max * (PipH + PipGap) * 0.5f - (p + 1) * (PipH + PipGap) + PipGap * 0.5f);
			DrawRect(p < Left ? HudHeatOrange : HudDim, A.X, A.Y, PipW * K, PipH * K);
		}
		if ((FPressureRules::IsIntermediate(Weapon) || Weapon == EPressureWeapon::Greatsword) && Arsenal->GetCooldownLeft(Weapon) > 0.f)
		{
			const FVector2D A = P(215.f + dx, 296.f);
			DrawRect(HudRed, A.X, A.Y, 240.f * K * (1.f - Arsenal->GetCooldownLeft(Weapon)), S(3.f));
		}
	}

	// ---- health: the number in its cell, and the eight red blocks (each an eighth of the maximum): covers where spent, a pale trail, a green heal
	const float Pulse = bLow ? (bCalm ? 1.f : 0.5f + 0.5f * FMath::Sin(Time * 2.f * PI * 1.5f)) : 0.f;
	const FVector2D Big = P(452.f, 416.f) + HealthShake; // the number ends before the slash and the maximum, so they never touch
	Text(FString::FromInt(FMath::CeilToInt(Health)), Big.X, CapTop(Big.Y, 132.f * K), 132.f * K, bLow ? FMath::Lerp(HudRed, HudWhite, Pulse) : HudWhite, 2, true);
	const FVector2D Small = P(482.f, 447.f) + HealthShake;
	Text(FString::Printf(TEXT("/%d"), FMath::CeilToInt(MaxHealth)), Small.X, CapTop(Small.Y, 52.f * K), 52.f * K, HudWhite, 0);
	constexpr int32 Blocks = 8;
	const float BlockHealth = MaxHealth / Blocks;
	const bool bHealing = Time - HealTime < 0.7f;
	PartOffset = HealthShake;
	for (int32 i = 0; i < Blocks; ++i)
	{
		const float x0 = 728.f + 163.f * i, w = i == Blocks - 1 ? 176.f : 129.f;
		auto Frac = [&](float Amount) { return FMath::Clamp((Amount - i * BlockHealth) / BlockHealth, 0.f, 1.f); };
		const float f = Frac(Health), tf = Frac(HealthTrail), hf = Frac(HealFrom);
		const FLinearColor Dark = HudWithAlpha(FLinearColor(0.045f, 0.f, 0.f), 0.94f);
		if (f < 1.f) { Part(366.f, 438.f, x0, w, 42.f, f, 1.f, Dark); }
		if (tf > f) { Part(366.f, 438.f, x0, w, 42.f, f, tf, TrailColor); }
		if (bHealing && f > hf) { Part(366.f, 438.f, x0, w, 42.f, hf, f, FLinearColor(0.2f, 0.9f, 0.3f)); }
	}

	PartOffset = FVector2D::ZeroVector;

	// ---- the dash charges in the purple bars, then the grapple recharge on a thin bar under the panel
	if (!Move)
	{
		return;
	}
	const int32 MaxCharges = FMath::Max(1, Move->DashMaxCharges);
	const float Charges = Move->GetDashCharges();
	const float DashGap = 48.f, DashFrom = 1019.f, DashTo = 1832.f;
	const float DashW = (DashTo - DashFrom - DashGap * (MaxCharges - 1)) / MaxCharges;
	for (int32 i = 0; i < MaxCharges; ++i)
	{
		const float x0 = DashFrom + i * (DashW + DashGap);
		const float Fill = FMath::Clamp(Charges - i, 0.f, 1.f);
		const FLinearColor Spent = HudWithAlpha(FLinearColor(0.05f, 0.f, 0.1f), 0.95f);
		if (Fill < 1.f)
		{
			// A spent charge is a dark slot; the one recharging fills left to right in bright purple with a white front and a pulsing edge.
			Part(503.f, 554.f, x0, DashW, 37.f, 0.f, 1.f, Spent);
			if (Fill > 0.f)
			{
				Part(503.f, 554.f, x0, DashW, 37.f, 0.f, Fill, HudWithAlpha(FLinearColor(0.7f, 0.25f, 1.f), 0.95f));
				Part(503.f, 554.f, x0, DashW, 37.f, FMath::Max(0.f, Fill - 0.012f), Fill, FLinearColor(0.95f, 0.85f, 1.f));
			}
			if (i == FMath::FloorToInt(Charges))
			{
				const float Beat = bCalm ? 1.f : 0.55f + 0.45f * FMath::Sin(Time * 2.f * PI * 1.5f);
				Outline({ P(x0, 503.f), P(x0 + DashW, 503.f), P(x0 + DashW - 37.f, 554.f), P(x0 - 37.f, 554.f) }, HudWithAlpha(FLinearColor(0.8f, 0.45f, 1.f), Beat), FMath::Max(2.f, S(2.f)));
			}
		}
	}
	const float Remaining = Move->GetGrappleCooldownRemaining();
	const float Ready = Move->GrappleCooldown > 0.f ? 1.f - FMath::Clamp(Remaining / Move->GrappleCooldown, 0.f, 1.f) : 1.f;
	const FVector2D Lab = P(1020.f, 619.f);
	Text(TEXT("GRAPPLE"), Lab.X, CapTop(Lab.Y, 44.f * K), 44.f * K, HudLabel, 2);
	Part(612.f, 628.f, 1040.f, 340.f, 12.f, 0.f, 1.f, HudWithAlpha(FLinearColor::Black, 0.8f));
	Part(612.f, 628.f, 1040.f, 340.f, 12.f, 0.f, Ready, Ready >= 1.f ? HudWhite : HudWithAlpha(HudWhite, 0.35f));
	Outline({ P(1052.f, 612.f), P(1380.f, 612.f), P(1368.f, 628.f), P(1040.f, 628.f) }, HudWithAlpha(HudWhite, 0.8f), Thin);
}
