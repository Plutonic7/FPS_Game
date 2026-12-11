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
