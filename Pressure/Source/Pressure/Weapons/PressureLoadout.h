// PRESSURE - the universal loadout (any 4 of the five light weapons) and the punch chain. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/PressureArsenal.h"

struct PRESSURE_API FPressureLoadoutRules
{
	// Punch chain: right, left, overhead. Pausing longer than this starts again from the right.
	static constexpr float PunchChainWindow = 0.6f;
	static int32 NextPunch(int32 LastPunch, float SecondsSinceItEnded)
	{
		return LastPunch == INDEX_NONE || SecondsSinceItEnded > PunchChainWindow ? 0 : (LastPunch + 1) % 3;
	}

	// ---- universal loadout (2026-12-11): any 4 of the five light weapons, no duplicates.
	static constexpr int32 LoadoutSize = 4;
	/** Saw, Shotgun, Knives, Chain Whip or Flame Arm. */
	static bool IsLight(EPressureWeapon W);
	/** Saw, Shotgun, Knives, Chain Whip. */
	static void DefaultLoadout(EPressureWeapon (&Out)[LoadoutSize]);
	/** All light, no duplicates. */
	static bool IsValidLoadout(const EPressureWeapon (&In)[LoadoutSize]);
	/** Anything invalid becomes the default. */
	static void Sanitize(EPressureWeapon (&InOut)[LoadoutSize]);
	/** For the RPC and the config: the wrong count becomes the default, then Sanitize. */
	static void FromArray(const TArray<EPressureWeapon>& In, EPressureWeapon (&Out)[LoadoutSize]);
	/** The next light weapon after Loadout[SlotIndex], wrapping, skipping those in the other slots. */
	static EPressureWeapon NextChoice(const EPressureWeapon (&Loadout)[LoadoutSize], int32 SlotIndex);
	/** A new loadout applies at once only outside a combo: no tree and rank D. Otherwise at respawn. */
	static bool CanApplyNow(bool bTree, int32 Rank) { return !bTree && Rank == 0; }
	/** A loadout picked mid-combo applies as soon as the combo is over (or at respawn, whichever comes first). */
	static bool ShouldApplyPending(bool bPending, bool bTree, int32 Rank) { return bPending && CanApplyNow(bTree, Rank); }
	/** True when slots 1-4 hold the pick; the earned and found slots don't count. */
	static bool IsEquipped(const EPressureWeapon (&Saved)[LoadoutSize], const EPressureWeapon (&Slots)[FPressureArsenalRules::NumSlots])
	{
		for (int32 i = 0; i < LoadoutSize; ++i)
		{
			if (Saved[i] != Slots[i]) { return false; }
		}
		return true;
	}
	/** Where Current sits in Slots, or slot 0 if the new slots dropped it. */
	static int32 KeepOrFirst(const EPressureWeapon (&Slots)[FPressureArsenalRules::NumSlots], EPressureWeapon Current);

};
