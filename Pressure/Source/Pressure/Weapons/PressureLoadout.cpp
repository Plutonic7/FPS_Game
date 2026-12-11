// PRESSURE - classes.

#include "Weapons/PressureLoadout.h"

const FPressureClassKit& FPressureLoadoutRules::Kit(EPressureClass Class)
{
	// Placeholder numbers until there are more weapons (agreed 2026-12-09). Order = EPressureClass.
	static const FPressureClassKit Kits[] = {
		//  name            grapple charges speed  time  punch  pulls
		{ TEXT("NO CLASS"),       1,       2,  1.f,  0.2f,  1.f,  false },
		{ TEXT("VESPER"),         1,       3,  0.85f, 0.15f, 1.5f, false },
		{ TEXT("LOOM"),           1,       2,  1.f,  0.2f,  1.f,  true },
		{ TEXT("BRACE"),          1,       1,  1.3f, 0.3f,  0.65f, false } };
	static_assert(UE_ARRAY_COUNT(Kits) == static_cast<int32>(EPressureClass::Count), "one kit per class");
	return Kits[Class < EPressureClass::Count ? static_cast<int32>(Class) : 0];
}

namespace
{
	// The pick order of the LOADOUT tab.
	constexpr EPressureWeapon LightWeapons[] = { EPressureWeapon::Saw, EPressureWeapon::Shotgun, EPressureWeapon::Knives,
		EPressureWeapon::ChainWhip, EPressureWeapon::FlameArm };
}

bool FPressureLoadoutRules::IsLight(EPressureWeapon W)
{
	for (const EPressureWeapon L : LightWeapons)
	{
		if (W == L) { return true; }
	}
	return false;
}

void FPressureLoadoutRules::DefaultLoadout(EPressureWeapon (&Out)[LoadoutSize])
{
	for (int32 i = 0; i < LoadoutSize; ++i) { Out[i] = LightWeapons[i]; }
}

bool FPressureLoadoutRules::IsValidLoadout(const EPressureWeapon (&In)[LoadoutSize])
{
	for (int32 i = 0; i < LoadoutSize; ++i)
	{
		if (!IsLight(In[i])) { return false; }
		for (int32 j = 0; j < i; ++j)
		{
			if (In[j] == In[i]) { return false; }
		}
	}
	return true;
}

void FPressureLoadoutRules::Sanitize(EPressureWeapon (&InOut)[LoadoutSize])
{
	if (!IsValidLoadout(InOut)) { DefaultLoadout(InOut); }
}

void FPressureLoadoutRules::FromArray(const TArray<EPressureWeapon>& In, EPressureWeapon (&Out)[LoadoutSize])
{
	if (In.Num() != LoadoutSize)
	{
		DefaultLoadout(Out);
		return;
	}
	for (int32 i = 0; i < LoadoutSize; ++i) { Out[i] = In[i]; }
	Sanitize(Out);
}

EPressureWeapon FPressureLoadoutRules::NextChoice(const EPressureWeapon (&Loadout)[LoadoutSize], int32 SlotIndex)
{
	constexpr int32 NumLight = UE_ARRAY_COUNT(LightWeapons);
	const EPressureWeapon Current = Loadout[FMath::Clamp(SlotIndex, 0, LoadoutSize - 1)];
	int32 From = 0;
	for (int32 i = 0; i < NumLight; ++i) { if (LightWeapons[i] == Current) { From = i; } }
	for (int32 Step = 1; Step <= NumLight; ++Step)
	{
		const EPressureWeapon Candidate = LightWeapons[(From + Step) % NumLight];
		bool bHeldElsewhere = false;
		for (int32 i = 0; i < LoadoutSize; ++i) { bHeldElsewhere |= i != SlotIndex && Loadout[i] == Candidate; }
		if (!bHeldElsewhere) { return Candidate; }
	}
	return Current;
}

int32 FPressureLoadoutRules::KeepOrFirst(const EPressureWeapon (&Slots)[FPressureArsenalRules::NumSlots], EPressureWeapon Current)
{
	for (int32 i = 0; i < FPressureArsenalRules::NumSlots; ++i)
	{
		if (Current != EPressureWeapon::Count && Slots[i] == Current) { return i; }
	}
	return 0;
}
