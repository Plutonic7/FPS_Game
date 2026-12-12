// PRESSURE - the combat HUD: combo meter, weapon slots and health, enemy bar, parry prompt, homing brackets,
// finisher warning and the earned-weapon choice. Every word goes through Text/BigText (PressureTech).

#include "PressureHUD.h"
#include "PressureHUDStyle.h"
#include "CanvasTypes.h"
#include "Camera/CameraComponent.h"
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

	DrawBladeTrail(Center);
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

	// The look: dark glass panels in glowing gold frames; a row of seven weapon slots over a health panel (big number, red blocks) and a dash strip.
	const FLinearColor Gold(1.f, 0.62f, 0.12f, 1.f);
	const FLinearColor Purple(0.62f, 0.2f, 1.f, 1.f);
	const FLinearColor Glass = HudWithAlpha(FLinearColor(0.03f, 0.015f, 0.01f), 0.82f);
	auto CapTop = [](float CapCentre, float Size) { return CapCentre - 0.76f * Size; };
	auto Frame2 = [&](const TArray<FVector2D>& Points, const FLinearColor& Edge, float Thick)
	{
		Outline(Points, HudWithAlpha(Edge, 0.16f), Thick * 4.f); // the glow
		Outline(Points, HudWithAlpha(Edge, 0.35f), Thick * 2.f);
		Outline(Points, Edge, Thick);
	};
	const float Margin = S(32.f);
	const float W = S(600.f);
	const float SlotH = S(46.f);
	const float H1 = S(72.f);   // the health row
	const float H2 = S(34.f);   // the dash row
	const float RowGap = S(12.f);
	const float Total = SlotH + RowGap + H1 + H2 - S(4.f);
	const float X = MinimapTarget ? Margin + MinimapScreenSize * UIScale + S(20.f) : Margin;
	const float Y = Canvas->ClipY - Margin - Total;
	const float Slant = S(10.f);
	const float Thin = FMath::Max(1.f, S(1.6f));

	// ---- seven slots, each its own slanted frame with its number at the top left. Lit ones glow in their tier colour and fade with the combo timer.
	const float Pad = S(20.f);
	const float SlotW = (W - 2.f * Pad) / FPressureArsenalRules::NumSlots;
	const float Aura = Combo.bTree ? FMath::Clamp(Combo.TimeLeft / FPressureRules::ComboTime, 0.15f, 1.f) : 0.f;
	for (int32 i = 0; i < FPressureArsenalRules::NumSlots; ++i)
	{
		const EPressureWeapon Weapon = Arsenal->GetSlot(i);
		const float SX = X + Pad + i * SlotW + S(3.f);
		const float SW = SlotW - S(6.f) - Slant;
		const float SY = Y;
		const float CX = SX + Slant * 0.5f + SW * 0.5f;
		const TArray<FVector2D> Shape = { FVector2D(SX + Slant, SY), FVector2D(SX + SW + Slant, SY), FVector2D(SX + SW, SY + SlotH), FVector2D(SX, SY + SlotH) };
		if (Weapon >= EPressureWeapon::Count)
		{
			Poly(Shape, Glass);
			Frame2(Shape, HudWithAlpha(Gold, 0.55f), Thin);
			Text(FString::FromInt(i + 1), SX + Slant + S(8.f), SY + S(4.f), S(14.f), HudWhite, 0);
			continue;
		}
		const int32 Tier = FPressureRules::Tier(Weapon);
		const int32 Max = FPressureArsenalRules::Spec(Weapon).MaxCharges;
		const int32 Left = Arsenal->GetCharges().Get(Weapon);
		const bool bCurrent = Arsenal->GetCurrent() == Weapon;
		const bool bLit = Combo.bTree && (Combo.Lit & FPressureRules::Bit(Weapon)) != 0;
		if (bLit)
		{
			Glow(SX, SY, SW, SlotH, HudWithAlpha(TierColor(Tier), 0.6f * Aura), S(7.f));
		}
		Poly(Shape, bCurrent ? HudWithAlpha(FLinearColor(0.5f, 0.07f, 0.04f), 0.85f) : Glass);
		Frame2(Shape, bLit ? TierColor(Tier) : bCurrent ? FLinearColor(1.f, 0.85f, 0.5f) : HudWithAlpha(Gold, 0.75f), bLit ? FMath::Max(2.f, S(2.f)) : Thin);
		if (bLit)
		{
			Tri(FVector2D(CX - S(6.f), SY - S(3.f)), FVector2D(CX + S(6.f), SY - S(3.f)), FVector2D(CX, SY - S(10.f)), HudWhite);
			if (!bCalm) // little sparks running round the frame
			{
				const float Run = FMath::Frac(Time * 0.9f + i * 0.17f);
				DrawRect(HudWithAlpha(HudWhite, Aura), SX + Slant + Run * SW, SY - S(2.f), S(7.f), S(2.f));
				DrawRect(HudWithAlpha(HudWhite, Aura), SX + (1.f - Run) * SW - S(7.f), SY + SlotH, S(7.f), S(2.f));
			}
		}
		const FLinearColor Ink = Max > 0 && Left <= 0 ? HudWithAlpha(HudLabel, 0.35f) : HudWhite; // dim only when out of charges
		Text(FString::FromInt(i + 1), SX + Slant + S(8.f), SY + S(4.f), S(14.f), Ink, 0);
		Text(FPressureArsenalRules::Spec(Weapon).Short, CX + S(4.f), CapTop(SY + S(25.f), S(13.f)), S(13.f), Ink, 1);
		for (int32 t = 0; t < (Tier >= 6 ? 3 : Tier); ++t) // tier as marks too, not just colour
		{
			DrawRect(TierColor(Tier), SX + SW - S(8.f) - t * S(6.f), SY + S(6.f), S(4.f), S(4.f));
		}
		const float Pip = S(6.f);
		const float PipsX = CX - Max * (Pip + S(2.f)) * 0.5f;
		for (int32 p = 0; p < Max; ++p)
		{
			DrawRect(p < Left ? HudHeatOrange : HudDim, PipsX + p * (Pip + S(2.f)), SY + SlotH - S(9.f), Pip, S(4.f));
		}
		if ((FPressureRules::IsIntermediate(Weapon) || Weapon == EPressureWeapon::Greatsword) && Arsenal->GetCooldownLeft(Weapon) > 0.f)
		{
			DrawRect(HudRed, SX, SY + SlotH + S(2.f), SW * (1.f - Arsenal->GetCooldownLeft(Weapon)), S(3.f));
		}
	}

	// ---- the health panel: a notched cell with the big number, then the red blocks (50 each), a pale damage trail, a green heal fill
	const float PY = Y + SlotH + RowGap;
	const float Tip = S(20.f);
	const float LW = S(200.f);
	const TArray<FVector2D> Panel = { FVector2D(X + Tip, PY), FVector2D(X + W, PY), FVector2D(X + W - Slant, PY + H1), FVector2D(X + Tip, PY + H1), FVector2D(X, PY + H1 * 0.5f) };
	Poly(Panel, Glass);
	Frame2(Panel, Gold, FMath::Max(1.5f, S(2.f)));
	const float BarX = X + LW + S(14.f);
	const float BarY = PY + S(14.f);
	const float BarH = H1 - S(28.f);
	const float BarW = X + W - S(20.f) - BarX;
	const float Pulse = bLow ? (bCalm ? 1.f : 0.5f + 0.5f * FMath::Sin(Time * 2.f * PI * 1.5f)) : 0.f;
	// The number cell: a darker inset, the number big and white, the maximum small beside it after a slash.
	const TArray<FVector2D> Cell = { FVector2D(X + Tip + S(8.f), PY + S(8.f)), FVector2D(X + LW, PY + S(8.f)), FVector2D(X + LW - S(10.f), PY + H1 - S(8.f)), FVector2D(X + Tip + S(2.f), PY + H1 - S(8.f)), FVector2D(X + S(10.f), PY + H1 * 0.5f) };
	Poly(Cell, HudWithAlpha(FLinearColor::Black, 0.55f));
	Frame2(Cell, HudWithAlpha(Gold, 0.8f), Thin);
	Text(FString::FromInt(FMath::CeilToInt(Health)), X + LW - S(62.f), CapTop(PY + H1 * 0.5f, S(46.f)), S(46.f),
		bLow ? FMath::Lerp(HudRed, HudWhite, Pulse) : HudWhite, 2, true);
	Text(FString::Printf(TEXT("/ %d"), FMath::CeilToInt(MaxHealth)), X + LW - S(14.f), CapTop(PY + H1 * 0.5f + S(12.f), S(15.f)), S(15.f), HudWhite, 2);
	constexpr int32 Blocks = 7;
	const float Gap = S(5.f);
	const float BlockW = (BarW - Gap * (Blocks - 1) - Slant) / Blocks;
	const float BlockHealth = MaxHealth / Blocks;
	const bool bHealing = Time - HealTime < 0.7f;
	const FLinearColor Ember(1.f, 0.25f, 0.12f, 1.f);
	for (int32 i = 0; i < Blocks; ++i)
	{
		const float BX = BarX + i * (BlockW + Gap);
		auto Part = [&](float Amount) { return BlockW * FMath::Clamp((Amount - i * BlockHealth) / BlockHealth, 0.f, 1.f); };
		Slanted(BX, BarY, BlockW, BarH, Slant, HudWithAlpha(FLinearColor(0.12f, 0.f, 0.f), 0.9f));
		Slanted(BX, BarY, Part(HealthTrail), BarH, Slant, TrailColor);
		Slanted(BX, BarY, Part(Health), BarH, Slant, bHealing ? FLinearColor(0.2f, 0.9f, 0.3f) : FLinearColor(0.85f, 0.06f, 0.02f));
		if (bHealing)
		{
			Slanted(BX, BarY, Part(HealFrom), BarH, Slant, HudRed);
		}
		if (Part(Health) > 0.f) // a lighter band across the top of a filled block
		{
			Slanted(BX, BarY, Part(Health), BarH * 0.35f, Slant, HudWithAlpha(FLinearColor(1.f, 0.4f, 0.25f), 0.45f));
		}
		Frame2({ FVector2D(BX + Slant, BarY), FVector2D(BX + BlockW + Slant, BarY), FVector2D(BX + BlockW, BarY + BarH), FVector2D(BX, BarY + BarH) },
			bLow ? FMath::Lerp(Ember, HudWhite, Pulse) : Ember, Thin);
	}

	// ---- the dash strip, tucked under the bar: a chevron label, the purple charges, then the grapple recharge
	if (!Move)
	{
		return;
	}
	const float SY = PY + H1 - S(4.f);
	const float SH = H2 - S(6.f);
	const float SX0 = BarX - S(6.f);
	const TArray<FVector2D> Strip = { FVector2D(SX0 + Slant, SY), FVector2D(X + W - S(10.f) + Slant, SY), FVector2D(X + W - S(10.f), SY + H2), FVector2D(SX0 - S(8.f), SY + H2) };
	Poly(Strip, Glass);
	Frame2(Strip, HudWithAlpha(Gold, 0.9f), Thin);
	const float LabelW = S(92.f);
	const TArray<FVector2D> Label = { FVector2D(SX0 + Slant + S(4.f), SY + S(4.f)), FVector2D(SX0 + LabelW + Slant, SY + S(4.f)), FVector2D(SX0 + LabelW, SY + H2 - S(4.f)), FVector2D(SX0 - S(2.f), SY + H2 - S(4.f)) };
	Poly(Label, HudWithAlpha(FLinearColor::Black, 0.5f));
	for (int32 c = 0; c < 2; ++c) // the double chevron
	{
		const float CX0 = SX0 + S(12.f) + c * S(11.f), CY0 = SY + H2 * 0.5f, R = S(8.f);
		Quad(FVector2D(CX0, CY0 - R), FVector2D(CX0 + S(5.f), CY0 - R), FVector2D(CX0 + S(5.f) + R * 0.7f, CY0), FVector2D(CX0 + R * 0.7f, CY0), HudWhite);
		Quad(FVector2D(CX0 + R * 0.7f, CY0), FVector2D(CX0 + S(5.f) + R * 0.7f, CY0), FVector2D(CX0 + S(5.f), CY0 + R), FVector2D(CX0, CY0 + R), HudWhite);
	}
	Text(TEXT("DASH"), SX0 + S(40.f), CapTop(SY + H2 * 0.5f, S(15.f)), S(15.f), HudWhite, 0);
	const float GrappleW = S(70.f);
	const float GX = X + W - S(20.f) - GrappleW - Slant;
	const float DashX = SX0 + LabelW + S(14.f);
	const float DashW = GX - S(70.f) - DashX;
	const int32 MaxCharges = FMath::Max(1, Move->DashMaxCharges);
	const float Charges = Move->GetDashCharges();
	const float SegGap = S(8.f);
	const float SegW = (DashW - SegGap * (MaxCharges - 1)) / MaxCharges;
	const float SegY = SY + S(6.f), SegH = H2 - S(12.f);
	for (int32 i = 0; i < MaxCharges; ++i)
	{
		const float SX = DashX + i * (SegW + SegGap);
		Slanted(SX, SegY, SegW, SegH, Slant, HudWithAlpha(FLinearColor(0.06f, 0.f, 0.12f), 0.9f));
		const float Fill = FMath::Clamp(Charges - i, 0.f, 1.f);
		if (Fill > 0.f)
		{
			Slanted(SX, SegY, SegW * Fill, SegH, Slant, Fill >= 1.f ? Purple : HudWithAlpha(Purple, 0.45f));
		}
		Frame2({ FVector2D(SX + Slant, SegY), FVector2D(SX + SegW + Slant, SegY), FVector2D(SX + SegW, SegY + SegH), FVector2D(SX, SegY + SegH) }, Purple, Thin);
	}
	const float Remaining = Move->GetGrappleCooldownRemaining();
	const float Ready = Move->GrappleCooldown > 0.f ? 1.f - FMath::Clamp(Remaining / Move->GrappleCooldown, 0.f, 1.f) : 1.f;
	Text(TEXT("GRAPPLE"), GX - S(8.f), CapTop(SY + H2 * 0.5f, S(11.f)), S(11.f), HudLabel, 2);
	Slanted(GX, SegY, GrappleW, SegH, Slant, HudWithAlpha(FLinearColor::Black, 0.8f));
	Slanted(GX, SegY, GrappleW * Ready, SegH, Slant, Ready >= 1.f ? HudWhite : HudWithAlpha(HudWhite, 0.3f));
	Frame2({ FVector2D(GX + Slant, SegY), FVector2D(GX + GrappleW + Slant, SegY), FVector2D(GX + GrappleW, SegY + SegH), FVector2D(GX, SegY + SegH) }, HudWithAlpha(HudWhite, 0.8f), Thin);
}
