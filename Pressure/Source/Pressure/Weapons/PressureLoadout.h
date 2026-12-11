// PRESSURE - classes (what a class bay gives you) and the punch chain. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"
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

};
