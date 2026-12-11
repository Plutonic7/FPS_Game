// PRESSURE - the built-in arsenal: weapon table and power-weapon charges. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"
#include "PressureArsenal.generated.h"

/**
 *  Every attack in the game. The first seven keep their old values; Shoto (V) and Grapple (Q) use no slot
 *  but are attacks for the combo.
 */
UENUM(BlueprintType)
enum class EPressureWeapon : uint8
{
	Saw, HandCannon, Shotgun, SuperShotgun, Nailgun, RocketArm, Railcannon,
	Knives, ChainWhip, FlameArm, Axe, Coin, Greatsword, Shoto, Grapple,
	Count UMETA(Hidden)
};

enum class EPressureFireMode : uint8 { Melee, Hitscan, Projectile, Burst, Axe, Coin, Harpoon, None };

struct FPressureWeaponSpec
{
	const TCHAR* Name;
	const TCHAR* Short;
	EPressureFireMode Mode;
	int32 Pellets;         // pellets per blast, or nails per burst
	float SpreadDeg;       // cone half angle
	float Interval;        // seconds between shots
	float Range;           // cm
	bool bPierces;
	bool bPerPress;        // one shot per click
	int32 MaxCharges;      // 0 = unlimited
	float ChargeUpTime;    // seconds held before the shot leaves
	float SelfSplash;      // damage your own blast does to you (before the 1/4 scale)
	float SplashRadius;
	float ProjectileSpeed; // cm/s
};

struct PRESSURE_API FPressureArsenalRules
{
	static constexpr float SwitchTime = 0.2f;
	/**
	 * The pullout: each weapon has its own draw motion, like a knife flick or a heavy drop, easing out with a small overshoot.
	 * It plays over PulloutTime (longer than SwitchTime, so the flourish reads); firing is allowed from FireAllowedAfter as before.
	 */
	static constexpr float PulloutTime = 0.45f;
	/** Where the weapon starts relative to rest (From, cm), how it is turned (Tilt, degrees), how many extra turns it spins on
	 *  its long axis (Roll) and end over end (Flip), and how springy it settles (Overshoot, ~0.8 slow to ~2.2 snappy). */
	struct FPulloutStyle { FVector From; FRotator Tilt; float RollTurns; float FlipTurns; float Overshoot; };
	struct FPulloutPose { FVector Offset; FRotator Rotation; };
	static FPulloutStyle PulloutStyle(EPressureWeapon W)
	{
		static const FPulloutStyle Styles[] = {
			{ {-10, 10, -60}, {0, 0, 0}, 0.f, 1.f, 1.2f },       // Saw: spins end over end like a thrown disc
			{ {-20, 20, -45}, {-60, 0, 15}, 0.f, 1.f, 1.5f },    // HandCannon: a gunslinger twirl
			{ {-25, 15, -55}, {-80, 0, 0}, 0.f, 0.f, 2.2f },     // Shotgun: cocked up with a kick
			{ {-30, 25, -60}, {-90, 10, 0}, 0.f, 0.f, 2.2f },    // SuperShotgun: heavier cock and kick
			{ {-15, 30, -40}, {-30, -40, 30}, 0.f, 0.f, 1.5f },  // Nailgun: swung in from the right
			{ {-10, 0, 60}, {60, 0, 0}, 0.f, 0.f, 2.2f },        // RocketArm: dropped from above, bounces
			{ {-40, 0, -20}, {0, -50, 0}, 0.f, 0.f, 0.8f },      // Railcannon: a slow, smooth slide in
			{ {-10, 15, -55}, {-30, 0, 0}, 2.f, 0.f, 1.5f },     // Knives: two quick flicks
			{ {-10, 60, -20}, {0, -90, 0}, 0.f, 0.f, 2.0f },     // ChainWhip: whipped in from the side
			{ {-10, 10, 50}, {50, 0, -30}, 0.f, 0.f, 1.5f },     // FlameArm: swung down from above
			{ {-20, 30, -30}, {0, 0, 0}, 0.f, 0.5f, 1.8f },      // Axe: half flip up into the hand
			{ {0, 10, -60}, {0, 0, 0}, 0.f, 2.f, 1.0f },         // Coin: tossed up, spinning
			{ {-40, 50, -50}, {-20, -70, 40}, 0.25f, 0.f, 1.5f },// Greatsword: a wide sweep
			{ {-10, 15, -50}, {0, -30, 0}, 1.f, 0.f, 1.5f },     // Shoto: a quick flick
			{ {0, 40, -30}, {0, -60, 0}, 0.5f, 0.f, 1.8f },      // Grapple: thrown in with a half turn
		};
		static_assert(UE_ARRAY_COUNT(Styles) == static_cast<int32>(EPressureWeapon::Count), "one style per attack");
		return Styles[FMath::Min<int32>(static_cast<int32>(W), static_cast<int32>(EPressureWeapon::Count) - 1)];
	}
	/** 0 at the start of the draw, 1 once settled; overshoots a little past 1 on the way. Alpha 0..1. */
	static float PulloutEase(float Alpha, float Overshoot)
	{
		const float T = FMath::Clamp(Alpha, 0.f, 1.f) - 1.f;
		return 1.f + (Overshoot + 1.f) * T * T * T + Overshoot * T * T;
	}
	/** The weapon's offset and rotation (relative to its rest pose) Alpha of the way through its pullout. Zero at Alpha 1. */
	static FPulloutPose PulloutPose(EPressureWeapon W, float Alpha)
	{
		const FPulloutStyle S = PulloutStyle(W);
		const float Left = 1.f - PulloutEase(Alpha, S.Overshoot);
		return { S.From * Left, FRotator(S.Tilt.Pitch * Left - 360.f * S.FlipTurns * Left, S.Tilt.Yaw * Left, S.Tilt.Roll * Left + 360.f * S.RollTurns * Left) };
	}
	static constexpr float FireAllowedAfter = 0.12f;
	static constexpr float DamagePerCharge = 100.f;
	/** A charge comes back this often, so empty weapons recover even without landing damage. */
	static constexpr float ChargeRegenTime = 8.f;

	static const FPressureWeaponSpec& Spec(EPressureWeapon W);
	static constexpr int32 NumSlots = 7;
	/** The next slot (0..6) holding a usable weapon. UsableMask has one bit per EPressureWeapon. */
	static int32 CycleSlot(const EPressureWeapon (&Slots)[NumSlots], int32 From, int32 Dir, uint32 UsableMask)
	{
		for (int32 i = 1; i <= NumSlots; ++i)
		{
			const int32 S = ((From + Dir * i) % NumSlots + NumSlots) % NumSlots;
			if (Slots[S] != EPressureWeapon::Count && (UsableMask & (1u << static_cast<int32>(Slots[S]))))
			{
				return S;
			}
		}
		return From;
	}

	/** Your own rocket: a quarter damage, and it never takes you below 15 health if you had more. */
	static float SelfDamage(float Raw, float CurrentHealth)
	{
		const float Hurt = Raw * 0.25f;
		return CurrentHealth > 15.f ? FMath::Min(Hurt, CurrentHealth - 15.f) : Hurt;
	}

	/** Server rate limit. A shot may arrive half an interval early (network jitter), but early shots don't add up. */
	static bool TakeShot(float& NextShot, float Now, float Interval)
	{
		if (Now < NextShot - Interval * 0.5f)
		{
			return false;
		}
		NextShot = FMath::Max(NextShot, Now) + Interval;
		return true;
	}
};

/** What is on the arm and since when. Switching drops anything that was about to fire. */
struct FPressureSwitchState
{
	EPressureWeapon Weapon = EPressureWeapon::Saw;
	float StartTime = -100.f;
	bool bChargeUpPending = false;

	void Start(EPressureWeapon W, float Now)
	{
		Weapon = W;
		StartTime = Now;
		bChargeUpPending = false;
	}
	bool CanFire(float Now) const { return Now - StartTime >= FPressureArsenalRules::FireAllowedAfter - KINDA_SMALL_NUMBER; }
};

/** Charges for the power weapons. Starts full; damage dealt and kills refill. */
struct PRESSURE_API FPressureCharges
{
	FPressureCharges() { RefillAll(); }
	int32 Get(EPressureWeapon W) const { return Left[static_cast<int32>(W)]; }
	/** False when a power weapon is empty. Unlimited weapons always succeed. */
	bool TrySpend(EPressureWeapon W);
	void AddDamage(float Dealt);
	void OnKill(bool bStyleRankSOrHigher, bool bSawKill);
	void RefillAll();
	/** One more of every power weapon. */
	void AddToAll();
	/** The replicated copy (server -> owner). */
	void Set(EPressureWeapon W, int32 Value) { Left[static_cast<int32>(W)] = Value; }

private:
	int32 Left[static_cast<int32>(EPressureWeapon::Count)] = {};
	float DamageBank = 0.f;
};
