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
	/** The pullout (2026-12-11): the weapon swings up from low and to the right, easing out, over SwitchTime. Alpha 0..1. */
	static float PulloutEase(float Alpha) { return 1.f - FMath::Square(1.f - FMath::Clamp(Alpha, 0.f, 1.f)); }
	static FVector PulloutOffset(float Alpha) { return FVector(-18.f, 28.f, -70.f) * (1.f - PulloutEase(Alpha)); }
	static float PulloutPitch(float Alpha) { return -75.f * (1.f - PulloutEase(Alpha)); }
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
