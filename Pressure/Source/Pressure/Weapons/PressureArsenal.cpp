// PRESSURE - the weapon table and charge rules.

#include "PressureArsenal.h"

const FPressureWeaponSpec& FPressureArsenalRules::Spec(EPressureWeapon W)
{
	using M = EPressureFireMode;
	// Starting numbers from the plan; all tuning.
	static const FPressureWeaponSpec Specs[] = {
		// name                  mode           dmg  pel spread  every  range    pierce charges up    cd    splash  radius  speed
		{ TEXT("SAW-ARM"),       M::Melee,        6.f,  1,  0.f,  0.1f,   250.f, false, 0, 0.f,  0.f,   0.f,   0.f,     0.f },
		{ TEXT("HAND CANNON"),   M::Hitscan,     35.f,  1,  0.f,  0.4f, 10000.f, true,  0, 0.f,  0.f,   0.f,   0.f,     0.f },
		{ TEXT("SHOTGUN"),       M::Hitscan,      7.f, 10,  6.f,  0.9f,  3000.f, false, 0, 0.f,  0.f,   0.f,   0.f,     0.f },
		{ TEXT("SUPER SHOTGUN"), M::Hitscan,      7.f, 20, 10.f,  1.4f,  3000.f, false, 2, 0.f,  0.f,   0.f,   0.f,     0.f },
		{ TEXT("NAILGUN"),       M::Projectile,   8.f,  1, 1.5f, 0.07f, 10000.f, false, 0, 0.f,  0.f,   0.f,   0.f,  6000.f },
		{ TEXT("ROCKET ARM"),    M::Projectile,  80.f,  1,  0.f,  1.f,  10000.f, false, 3, 0.f,  0.f,  60.f, 350.f,  3000.f },
		{ TEXT("RAILCANNON"),    M::Hitscan,    100.f,  1,  0.f,  6.f,  20000.f, true,  1, 0.6f, 6.f,   0.f,   0.f,     0.f },
	};
	static_assert(UE_ARRAY_COUNT(Specs) == static_cast<int32>(EPressureWeapon::Count), "one spec per weapon");
	return Specs[FMath::Min(static_cast<int32>(W), static_cast<int32>(EPressureWeapon::Count) - 1)];
}

bool FPressureCharges::TrySpend(EPressureWeapon W)
{
	if (FPressureArsenalRules::Spec(W).MaxCharges == 0)
	{
		return true;
	}
	int32& N = Left[static_cast<int32>(W)];
	if (N <= 0)
	{
		return false;
	}
	--N;
	return true;
}

void FPressureCharges::AddToAll()
{
	for (int32 i = 0; i < static_cast<int32>(EPressureWeapon::Count); ++i)
	{
		Left[i] = FMath::Min(Left[i] + 1, FPressureArsenalRules::Spec(static_cast<EPressureWeapon>(i)).MaxCharges);
	}
}

void FPressureCharges::AddDamage(float Dealt)
{
	for (DamageBank += FMath::Max(0.f, Dealt); DamageBank >= FPressureArsenalRules::DamagePerCharge; DamageBank -= FPressureArsenalRules::DamagePerCharge)
	{
		AddToAll();
	}
}

void FPressureCharges::OnKill(bool bStyleRankSOrHigher, bool bSawKill)
{
	if (bSawKill)
	{
		RefillAll();
	}
	else if (bStyleRankSOrHigher)
	{
		AddToAll();
	}
}

void FPressureCharges::RefillAll()
{
	for (int32 i = 0; i < static_cast<int32>(EPressureWeapon::Count); ++i)
	{
		Left[i] = FPressureArsenalRules::Spec(static_cast<EPressureWeapon>(i)).MaxCharges;
	}
}
