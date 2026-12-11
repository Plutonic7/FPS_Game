// PRESSURE - the built-in arsenal: weapon table and power-weapon charges. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"
#include "PressureArsenal.generated.h"

/** The seven arm weapons. Number key = value + 1. */
UENUM(BlueprintType)
enum class EPressureWeapon : uint8 { Saw, HandCannon, Shotgun, SuperShotgun, Nailgun, RocketArm, Railcannon, Count UMETA(Hidden) };

enum class EPressureFireMode : uint8 { Melee, Hitscan, Projectile };

struct FPressureWeaponSpec
{
	const TCHAR* Name;
	EPressureFireMode Mode;
	float Damage;          // per hit (per pellet, per saw tick)
	int32 Pellets;
	float SpreadDeg;       // cone half angle
	float Interval;        // seconds between shots
	float Range;           // cm
	bool bPierces;
	int32 MaxCharges;      // 0 = unlimited
	float ChargeUpTime;    // seconds held before the shot leaves
	float Cooldown;
	float SplashDamage;
	float SplashRadius;
	float ProjectileSpeed; // cm/s
};

struct PRESSURE_API FPressureArsenalRules
{
	static constexpr float SwitchTime = 0.2f;
	static constexpr float FireAllowedAfter = 0.12f;
	static constexpr float DamagePerCharge = 100.f;
	static constexpr float HeadshotScale = 2.f; // Hand Cannon

	static const FPressureWeaponSpec& Spec(EPressureWeapon W);
	static EPressureWeapon Cycle(EPressureWeapon From, int32 Dir)
	{
		constexpr int32 N = static_cast<int32>(EPressureWeapon::Count);
		return static_cast<EPressureWeapon>(((static_cast<int32>(From) + Dir) % N + N) % N);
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
	EPressureWeapon Weapon = EPressureWeapon::HandCannon;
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
	/** The replicated copy (server -> owner). */
	void Set(EPressureWeapon W, int32 Value) { Left[static_cast<int32>(W)] = Value; }

private:
	void AddToAll();
	int32 Left[static_cast<int32>(EPressureWeapon::Count)] = {};
	float DamageBank = 0.f;
};
