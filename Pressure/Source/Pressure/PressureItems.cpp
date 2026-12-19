#include "PressureItems.h"

int32 FPressureItemRules::StartLevel(EPressureItem Item)
{
	return Item == EPressureItem::Grapple ? 1 : 0;
}

int32 FPressureItemRules::ClampLevel(int32 Level)
{
	return FMath::Clamp(Level, 0, MaxLevel);
}

int32 FPressureItemRules::NextDebugLevel(int32 Current)
{
	const int32 Level = ClampLevel(Current);
	return Level >= MaxLevel ? 1 : Level + 1;
}

bool FPressureItemRules::ShouldShowArms(bool bInspecting, float PitchDegrees, float ThresholdDegrees)
{
	// Controller pitch can arrive as 0..360 (e.g. 290 = 70 degrees down).
	return bInspecting || FRotator::NormalizeAxis(PitchDegrees) < ThresholdDegrees;
}

bool FPressureItemRules::ShouldStopArmClip(bool bMantleClip, bool bAttacking, bool bMantling, bool bGrappling, bool bDashing, bool bTimeUp)
{
	if (bTimeUp)
	{
		return true;
	}
	if (bMantleClip)
	{
		return bGrappling || bDashing;
	}
	// Attacks only give way to a mantle (both hands busy): you can punch mid-dash or mid-grapple.
	return bMantling || (!bAttacking && (bGrappling || bDashing));
}

float FPressureItemRules::MantleArmRate(float ClipSeconds, float ClimbSeconds, float RecoverySeconds)
{
	return ClipSeconds / FMath::Max(0.1f, ClimbSeconds + RecoverySeconds);
}

EPressureHand FPressureItemRules::InspectHand(EPressureItem Item)
{
	return Item == EPressureItem::Grapple ? EPressureHand::Left : EPressureHand::Right;
}

bool FPressureItemRules::ShouldInspect(int32 OldLevel, int32 NewLevel, bool bReady)
{
	return bReady && NewLevel > 0 && NewLevel != OldLevel;
}

FString FPressureItemRules::MeshPath(EPressureItem Item, int32 Level)
{
	if (ClampLevel(Level) == 0)
	{
		return FString();
	}
	const TCHAR* Name = TEXT("Grapple"); // the only item with its own model today
	return FString::Printf(TEXT("/Game/Pressure/Weapons/%s/SM_%s_L%d.SM_%s_L%d"), Name, Name, ClampLevel(Level), Name, ClampLevel(Level));
}
