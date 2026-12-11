// PRESSURE - the combo system's rules (design/gdd/combo-system.md). Pure, unit-tested (Tests/PressureRulesTest.cpp).

#pragma once

#include "CoreMinimal.h"
#include "Weapons/PressureArsenal.h"
#include "Weapons/PressureLoadout.h"

enum class EPressureTrick : uint8 { PerfectParry, Rocket, Greatsword, Parry, AxeSmack, Coin, Count };
enum class EPressureMoveKind : uint8 { WallRun, Slide, Grapple, Count };

struct FPressureRules
{
	static constexpr float MaxHealth = 350.f;
	static constexpr float ComboTime = 4.5f; // 3.3 -> 4.5 (Quinn 2026-12-11): decays slower
	/** Points for a hit with a lit (suggested) weapon, after the opening hit. Shoto and grapple never get it. */
	static constexpr float LitBonus = 1.5f;
	static constexpr float HitPenalty = 1.f;
	static constexpr float HeadStartTime = 10.f;
	static constexpr float MovePointsPerSecond = 15.f;
	static constexpr float LongRange = 2000.f;
	static constexpr float GrappleStepRange = 1500.f;
	static constexpr float GrappleAimDegrees = 15.f;
	static constexpr float PerfectParry = 0.1f;
	static constexpr float ParryPrompt = 0.8f;
	static constexpr int32 PicksEvery = 5; // S combos per intermediate pick
	// Sizes the design leaves open (proposals, tune in playtests).
	static constexpr float BigHeal = 150.f;
	static constexpr float WeakFinisherB = 25.f;
	static constexpr float WeakFinisherA = 60.f;
	static constexpr float UltimateWindUp = 0.8f;
	static constexpr float UltimateSplash = 150.f;
	static constexpr float UltimateSplashRadius = 500.f;

	static uint32 Bit(EPressureWeapon W) { return 1u << static_cast<int32>(W); }

	static int32 Tier(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::HandCannon: case EPressureWeapon::SuperShotgun: case EPressureWeapon::Nailgun:
		case EPressureWeapon::RocketArm: case EPressureWeapon::Axe: case EPressureWeapon::Coin: return 2;
		case EPressureWeapon::Railcannon: case EPressureWeapon::Greatsword: return 6;
		default: return 1;
		}
	}

	static float Damage(int32 Rank)
	{
		static const float ByRank[] = { 1.f, 2.f, 8.f, 30.f, 30.f };
		return ByRank[FMath::Clamp(Rank, 0, 4)];
	}

	/** Health after a hit. Below A you can't take anyone under 1, unless a kill trick at C or B. */
	static float Hurt(float Health, float Amount, int32 Rank, bool bKillTrick)
	{
		const float Left = Health - Amount;
		if (Rank >= 3 || (bKillTrick && Rank >= 1))
		{
			return FMath::Max(0.f, Left);
		}
		return FMath::Max(FMath::Min(Health, 1.f), Left);
	}

	static float BarSize(int32 Rank)
	{
		// C, B and A +20% (Quinn 2026-12-11): slightly harder to charge. D stays: D to C is movement.
		static const float Bars[] = { 45.f, 60.f, 72.f, 90.f };
		return Bars[FMath::Clamp(Rank, 0, 3)];
	}

	/** The rank the landed-hit guarantee promises after this many hits. */
	static int32 MarkRank(int32 OpeningTier, int32 Hits)
	{
		// Each threshold +2 hits (Quinn 2026-12-11), so the bigger bars still matter.
		const int32 S = OpeningTier >= 6 ? 15 : OpeningTier == 2 ? 16 : 17;
		const int32 A = OpeningTier >= 6 ? 10 : 11;
		return Hits >= S ? 4 : Hits >= A ? 3 : Hits >= 6 ? 2 : 0;
	}

	static float AttackRepeat(int32 TimesUsed) { return FMath::Max(0.5f, 1.f / (1 + TimesUsed)); }
	static float MoveRepeat(int32 TimesUsed) { return TimesUsed <= 0 ? 1.f : TimesUsed == 1 ? 0.5f : 0.25f; }
	static float TrickRepeat(int32 TimesUsed) { return FMath::Pow(0.5f, static_cast<float>(TimesUsed)); }

	/** Extra score for the share of a blast or burst that landed: +50% at C, +25% at B, +12.5% at A. */
	static float Volley(int32 Landed, int32 Fired, int32 Rank)
	{
		return Fired > 1 ? 1.f + static_cast<float>(Landed) / Fired * FMath::Pow(0.5f, static_cast<float>(FMath::Max(1, Rank))) : 1.f;
	}

	static bool KillTrick(EPressureTrick Trick) { return Trick == EPressureTrick::PerfectParry || Trick == EPressureTrick::Rocket; }

	static EPressureWeapon ClassBasic(EPressureClass Class)
	{
		return Class == EPressureClass::Loom ? EPressureWeapon::ChainWhip : Class == EPressureClass::Brace ? EPressureWeapon::FlameArm : EPressureWeapon::Knives;
	}

	static bool IsIntermediate(EPressureWeapon W) { return W != EPressureWeapon::Count && Tier(W) == 2; }

	/** Intermediate picks owed: one per 5 S combos. */
	static int32 PicksPending(int32 SCombos, int32 PicksTaken) { return FMath::Max(0, SCombos / PicksEvery - PicksTaken); }

	/** A pick fills an empty slot first, then replaces the older one. */
	static void TakePick(EPressureWeapon (&Slots)[2], EPressureWeapon Pick)
	{
		if (Slots[0] == EPressureWeapon::Count) { Slots[0] = Pick; }
		else if (Slots[1] == EPressureWeapon::Count) { Slots[1] = Pick; }
		else { Slots[0] = Slots[1]; Slots[1] = Pick; }
	}

	// ---- finisher words (placeholders: the design says they are not written yet, except the advanced and special ones)
	static const TCHAR* ElementWord(EPressureWeapon W)
	{
		static const TCHAR* Words[] = { TEXT("INFERNO"), TEXT("SHATTER"), TEXT("TEMPEST"), TEXT("THUNDER"), TEXT("STASIS"), TEXT("CINDER"),
			TEXT("VERDICT"), TEXT("VENOM"), TEXT("SHACKLE"), TEXT("PYRE"), TEXT("MAELSTROM"), TEXT("JACKPOT"), TEXT("REQUIEM"), TEXT("MERCY"), TEXT("SNARE") };
		static_assert(UE_ARRAY_COUNT(Words) == static_cast<int32>(EPressureWeapon::Count), "one word per attack");
		return W < EPressureWeapon::Count ? Words[static_cast<int32>(W)] : TEXT("RUPTURE");
	}

	static FString UltimateWord(EPressureWeapon Element, EPressureWeapon Shape)
	{
		if (Shape == EPressureWeapon::Railcannon) { return TEXT("LANCE"); }
		if (Shape == EPressureWeapon::Greatsword) { return TEXT("CLEAVE"); }
		return ElementWord(Element);
	}

	/** What the S hit names the finisher. bCyclone: a smacked axe made it. */
	static FString FinisherWord(EPressureWeapon Element, EPressureWeapon Shape, EPressureWeapon Payoff, bool bCyclone)
	{
		if (bCyclone) { return TEXT("CYCLONE"); }
		switch (Payoff)
		{
		case EPressureWeapon::Shoto: return TEXT("RENEWAL");
		case EPressureWeapon::Grapple: return TEXT("SURGE");
		case EPressureWeapon::Railcannon: return TEXT("SMITE");
		case EPressureWeapon::Greatsword: return TEXT("GUILLOTINE");
		default: return UltimateWord(Element, Shape);
		}
	}

	/** The short path description under the title as it builds. */
	static FString PathLine(EPressureWeapon Element, EPressureWeapon Shape)
	{
		if (Element >= EPressureWeapon::Count) { return FString(); }
		static const TCHAR* Elements[] = { TEXT("BLEED"), TEXT("ARMOUR BREAK"), TEXT("KNOCKBACK"), TEXT("STUN"), TEXT("SLOW"), TEXT("BURN"), TEXT("VERDICT"),
			TEXT("POISON"), TEXT("CHAIN"), TEXT("FLAME"), TEXT("AXE"), TEXT("COIN"), TEXT("REQUIEM"), TEXT("HEAL"), TEXT("HOOK") };
		FString Line = Elements[static_cast<int32>(Element)];
		if (Shape < EPressureWeapon::Count)
		{
			Line += TEXT(" / ");
			Line += Shape == EPressureWeapon::Railcannon ? TEXT("LANCE") : Shape == EPressureWeapon::Greatsword ? TEXT("CLEAVE") : FPressureArsenalRules::Spec(Shape).Name;
		}
		return Line;
	}
};

/** One landed hit, as the server saw it. */
struct FPressureHitInfo
{
	EPressureWeapon Attack = EPressureWeapon::Saw;
	bool bMoving = false;       // you were wall running, sliding or grappling
	bool bTargetAirborne = false;
	bool bLongRange = false;
	float Volley = 1.f;
	/** The attack was lit (suggested) when it was used. Worth FPressureRules::LitBonus after the opening hit. */
	bool bLit = false;
	/** Smacked axe or coin: trick bonus and trick repeat halving. */
	EPressureTrick Bonus = EPressureTrick::Count;
	/** A midair trick that landed: rank jump once per combo. */
	EPressureTrick Trick = EPressureTrick::Count;
};

/** One player's combo. The server owns it. */
struct FPressureComboState
{
	int32 Rank = 0;           // 0 D, 1 C, 2 B, 3 A, 4 S
	float Bar = 0.f;          // points into the current rank
	bool bTree = false;       // from the opening hit
	int32 Hits = 0;
	int32 OpeningTier = 1;
	float TimeLeft = 0.f;
	float HeadStartLeft = 0.f;
	EPressureWeapon Element = EPressureWeapon::Count;
	EPressureWeapon Shape = EPressureWeapon::Count;
	EPressureWeapon Payoff = EPressureWeapon::Count;
	EPressureWeapon Last = EPressureWeapon::Count;
	bool bNextHeavy = false;
	/** Every attack used in this combo, for custom per-branch finishers later. */
	TArray<EPressureWeapon> Used;

	void Reset() { *this = FPressureComboState(); }

	float BarFraction() const { return Rank >= 4 ? 1.f : FMath::Clamp(Bar / FPressureRules::BarSize(Rank), 0.f, 1.f); }

	/** Points a hit would be worth right now (before it is counted). */
	float Score(const FPressureHitInfo& Info) const
	{
		float Bonus = 0.f;
		Bonus += Info.bMoving ? 0.5f : 0.f;
		Bonus += Info.bTargetAirborne ? 0.5f : 0.f;
		Bonus += Info.bLongRange ? 0.5f : 0.f;
		Bonus += Info.Attack != Last ? 0.5f : 0.f; // the opening hit counts as a different attack
		const bool bTrickHit = Info.Bonus != EPressureTrick::Count;
		Bonus += bTrickHit ? 1.f : 0.f;
		const float Repeat = bTrickHit ? FPressureRules::TrickRepeat(TrickUses[static_cast<int32>(Info.Bonus)])
			: FPressureRules::AttackRepeat(AttackUses[static_cast<int32>(Info.Attack)]);
		const bool bLitBonus = Info.bLit && bTree && Info.Attack != EPressureWeapon::Shoto && Info.Attack != EPressureWeapon::Grapple;
		return 10.f * FPressureRules::Tier(Info.Attack) * FMath::Min(3.f, 1.f + Bonus) * Repeat * Info.Volley * (bLitBonus ? FPressureRules::LitBonus : 1.f);
	}

	/** A hit on an enemy. At D it fills the bar like movement does; the combo tree begins with your first hit at C. */
	bool Hit(const FPressureHitInfo& Info)
	{
		const bool bJump = Info.Trick != EPressureTrick::Count && !Jumped(Info.Trick);
		if (Rank < 1 && !bJump)
		{
			Add(Score(Info), Info.Attack);
			if (Rank < 1 && AttackUses[static_cast<int32>(Info.Attack)] < 255) { ++AttackUses[static_cast<int32>(Info.Attack)]; }
			if (Info.Bonus != EPressureTrick::Count) { ++TrickUses[static_cast<int32>(Info.Bonus)]; }
			Last = Info.Attack;
			return true;
		}
		const float Points = Score(Info);
		if (!bTree)
		{
			bTree = true;
			Element = Info.Attack;
			OpeningTier = FPressureRules::Tier(Info.Attack);
			HeadStartLeft = 0.f;
		}
		// What lights next follows what you actually used (2026-12-11, no more lock): after a light
		// weapon the heavy ones light; after a heavy weapon, shoto or grapple the light ones do.
		bNextHeavy = FPressureRules::Tier(Info.Attack) == 1 && Info.Attack != EPressureWeapon::Shoto && Info.Attack != EPressureWeapon::Grapple;
		++Hits;
		Used.Add(Info.Attack);
		TimeLeft = FPressureRules::ComboTime;
		if (Info.Trick != EPressureTrick::Count)
		{
			Reward(Info.Trick, Info.Attack); // replaces the hit's ordinary points
		}
		else
		{
			Add(Points, Info.Attack);
		}
		// Counted after scoring; a rank up clears the attack counts, and this hit then belongs to the old rank.
		if (AttackUses[static_cast<int32>(Info.Attack)] < 255) { ++AttackUses[static_cast<int32>(Info.Attack)]; }
		if (Info.Bonus != EPressureTrick::Count)
		{
			++TrickUses[static_cast<int32>(Info.Bonus)];
		}
		Last = Info.Attack;
		const int32 Mark = FPressureRules::MarkRank(OpeningTier, Hits); // a minimum, never on top of points
		while (Rank < Mark)
		{
			RankUp(Info.Attack);
		}
		return true;
	}

	/** Extra pellets or nails of a hit already counted: score only. */
	void Extra(float Points, EPressureWeapon With)
	{
		if (bTree)
		{
			Add(Points, With);
		}
	}

	/** A trick that isn't a sequence step (a perfect-parry return landing). */
	void Trick(EPressureTrick Which, EPressureWeapon With)
	{
		const int32 Before = Rank;
		Reward(Which, With);
		if (bTree)
		{
			TimeLeft = FPressureRules::ComboTime;
		}
		else if (Rank > Before)
		{
			HeadStartLeft = FPressureRules::HeadStartTime;
		}
	}

	/** A normal parry: a quarter of the bar and a full timer. */
	void Parry()
	{
		const int32 I = static_cast<int32>(EPressureTrick::Parry);
		const int32 Before = Rank;
		Add(0.25f * FPressureRules::BarSize(Rank) * FPressureRules::TrickRepeat(TrickUses[I]), EPressureWeapon::Shoto);
		++TrickUses[I];
		if (bTree)
		{
			TimeLeft = FPressureRules::ComboTime;
		}
		else if (Rank > Before)
		{
			HeadStartLeft = FPressureRules::HeadStartTime;
		}
	}

	/** Movement only fills D to C. bNewUse: you just started this slide, wall run or grapple. */
	void Move(EPressureMoveKind Kind, float Seconds, bool bNewUse)
	{
		const int32 I = static_cast<int32>(Kind);
		if (bNewUse && MoveUses[I] < 255)
		{
			++MoveUses[I];
		}
		if (Rank > 0 || bTree)
		{
			return;
		}
		Bar += FPressureRules::MovePointsPerSecond * Seconds * FPressureRules::MoveRepeat(MoveUses[I] - 1);
		if (Bar >= FPressureRules::BarSize(0) - 0.01f)
		{
			RankUp(EPressureWeapon::Count);
		}
	}

	/** You took a hit: the timer loses a second, at most once a second. */
	void TookHit()
	{
		if (bTree && SincePenalty >= 1.f)
		{
			TimeLeft -= FPressureRules::HitPenalty;
			SincePenalty = 0.f;
		}
	}

	enum class EEnd : uint8 { None, TimedOut, HeadStartExpired };
	/** Runs the timers. The caller resets after acting on an end. */
	EEnd Tick(float DeltaTime)
	{
		SincePenalty += DeltaTime;
		if (bTree)
		{
			TimeLeft -= DeltaTime;
			return TimeLeft <= 0.f ? EEnd::TimedOut : EEnd::None;
		}
		if (HeadStartLeft > 0.f)
		{
			HeadStartLeft -= DeltaTime;
			return HeadStartLeft <= 0.f ? EEnd::HeadStartExpired : EEnd::None;
		}
		return EEnd::None;
	}

	bool Jumped(EPressureTrick Which) const { return (JumpedMask & (1u << static_cast<int32>(Which))) != 0; }

	/**
	 *  Which attacks may be used, one bit per EPressureWeapon. Ready = carried weapons that have a charge and
	 *  no cooldown. Before the opening hit nothing is locked.
	 */
	uint32 Lit(const EPressureWeapon (&Slots)[FPressureArsenalRules::NumSlots], uint32 Ready) const
	{
		const uint32 Always = FPressureRules::Bit(EPressureWeapon::Shoto) | FPressureRules::Bit(EPressureWeapon::Grapple);
		uint32 Basic = 0, Heavy = 0;
		for (int32 i = 0; i < FPressureArsenalRules::NumSlots; ++i)
		{
			if (Slots[i] != EPressureWeapon::Count && (Ready & FPressureRules::Bit(Slots[i])))
			{
				(FPressureRules::Tier(Slots[i]) == 1 ? Basic : Heavy) |= FPressureRules::Bit(Slots[i]);
			}
		}
		const uint32 All = Always | Basic | Heavy;
		if (!bTree)
		{
			return All;
		}
		uint32 Mask = bNextHeavy ? (Heavy ? Heavy : Always) : Basic;
		if (Rank == 3) // the S step: every payoff has to be selectable
		{
			Mask |= Always | (Heavy ? 0u : Basic);
		}
		return Mask ? Mask : All;
	}

private:
	float SincePenalty = 100.f;
	uint8 AttackUses[static_cast<int32>(EPressureWeapon::Count)] = {}; // since the last rank up
	uint8 MoveUses[static_cast<int32>(EPressureMoveKind::Count)] = {};
	uint8 TrickUses[static_cast<int32>(EPressureTrick::Count)] = {};   // never reset within a combo
	uint32 JumpedMask = 0;

	void RankUp(EPressureWeapon With)
	{
		if (Rank >= 4)
		{
			return;
		}
		++Rank;
		Bar = 0.f; // overflow does not carry
		FMemory::Memzero(AttackUses);
		if (bTree && Rank == 3) { Shape = With; }
		if (bTree && Rank == 4) { Payoff = With; }
	}

	void Add(float Points, EPressureWeapon With)
	{
		if (Rank >= 4)
		{
			return;
		}
		Bar += Points;
		if (Bar >= FPressureRules::BarSize(Rank) - 0.01f)
		{
			RankUp(With);
		}
	}

	void Reward(EPressureTrick Which, EPressureWeapon With)
	{
		const int32 I = static_cast<int32>(Which);
		if (!Jumped(Which))
		{
			JumpedMask |= 1u << I;
			RankUp(With);
		}
		if (Rank < 4)
		{
			Add(0.5f * FPressureRules::BarSize(Rank) * FPressureRules::TrickRepeat(TrickUses[I]), With);
		}
		++TrickUses[I];
	}
};
