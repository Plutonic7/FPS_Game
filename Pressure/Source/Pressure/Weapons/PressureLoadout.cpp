// PRESSURE - classes and the yoyo's flight path.

#include "Weapons/PressureLoadout.h"

const FPressureClassKit& FPressureLoadoutRules::Kit(EPressureClass Class)
{
	// Placeholder numbers until there are more weapons (agreed 2026-12-09). Order = EPressureClass.
	static const FPressureClassKit Kits[] = {
		//  name            grapple yoyo  charges speed  time  punch  pulls
		{ TEXT("NO CLASS"),       0,    0,       2,  1.f,  0.2f,  1.f,  false },
		{ TEXT("VESPER"),         1,    0,       3,  0.85f, 0.15f, 1.5f, false },
		{ TEXT("LOOM"),           0,    1,       2,  1.f,  0.2f,  1.f,  true },
		{ TEXT("BRACE"),          0,    0,       1,  1.3f, 0.3f,  0.65f, false } };
	static_assert(UE_ARRAY_COUNT(Kits) == static_cast<int32>(EPressureClass::Count), "one kit per class");
	return Kits[Class < EPressureClass::Count ? static_cast<int32>(Class) : 0];
}

float FPressureLoadoutRules::YoyoReachAlpha(float SecondsSinceThrow)
{
	const float T = SecondsSinceThrow - YoyoRelease;
	if (T <= 0.f || SecondsSinceThrow >= YoyoCatch)
	{
		return 0.f;
	}
	if (T < YoyoOut)
	{
		return FMath::Sin(T / YoyoOut * UE_HALF_PI); // fast out, slowing as the string runs out
	}
	if (T < YoyoOut + YoyoHang)
	{
		return 1.f;
	}
	return 1.f - FMath::Square((T - YoyoOut - YoyoHang) / YoyoBack); // tugged: speeds up on the way home
}
