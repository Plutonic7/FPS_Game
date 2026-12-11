// PRESSURE - classes (what a class bay gives you) and the punch chain. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/PressureArsenal.h"
#include "PressureLoadout.generated.h"

/** The suits in the ship's class bays. None = fresh from bed: fists and the standard dash. */
UENUM(BlueprintType)
enum class EPressureClass : uint8 { None, Vesper, Loom, Brace, Count UMETA(Hidden) };

/** What choosing a class gives you. */
struct FPressureClassKit
{
	const TCHAR* Name;
	int32 GrappleLevel;
	int32 DashCharges;
	float DashSpeedScale; // times the standard dash speed
	float DashDuration;   // seconds
	float PunchRate;      // punch animation speed: higher = quicker jabs
	bool bHarpoonPulls;   // LOOM: the harpoon drags them to you
};

struct PRESSURE_API FPressureLoadoutRules
{
	static const FPressureClassKit& Kit(EPressureClass Class);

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
	/** Where Current sits in Slots, or slot 0 if the new slots dropped it. */
	static int32 KeepOrFirst(const EPressureWeapon (&Slots)[FPressureArsenalRules::NumSlots], EPressureWeapon Current);

};
