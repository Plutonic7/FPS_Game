// PRESSURE - classes (what a class bay gives you) and the yoyo's flight path. Pure rules, unit-tested.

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
	int32 YoyoLevel;
	int32 DashCharges;
	float DashSpeedScale; // times the standard dash speed
	float DashDuration;   // seconds
	float PunchRate;      // punch animation speed: higher = quicker jabs
	bool bHarpoonPulls;   // LOOM: the harpoon drags them to you
};

struct PRESSURE_API FPressureLoadoutRules
{
	static const FPressureClassKit& Kit(EPressureClass Class);

	// Forward pass: the arm swings through, lets go, the yoyo runs out level, hangs, and is tugged back.
	static constexpr float YoyoRelease = 0.3f; // seconds into the arm clip (frame 9 of A_YoyoThrow)
	static constexpr float YoyoOut = 0.22f;
	static constexpr float YoyoHang = 0.18f;
	static constexpr float YoyoBack = 0.28f;
	static constexpr float YoyoCatch = YoyoRelease + YoyoOut + YoyoHang + YoyoBack;

	// Yoyo ammo: one per throw, reserves never run out.
	static constexpr int32 YoyoClip = 8;
	static constexpr float YoyoReload = 1.2f;

	// Punch chain: right, left, overhead. Pausing longer than this starts again from the right.
	static constexpr float PunchChainWindow = 0.6f;
	static int32 NextPunch(int32 LastPunch, float SecondsSinceItEnded)
	{
		return LastPunch == INDEX_NONE || SecondsSinceItEnded > PunchChainWindow ? 0 : (LastPunch + 1) % 3;
	}

	/** How far along the string the yoyo is: 0 = in your hand, 1 = full reach. */
	static float YoyoReachAlpha(float SecondsSinceThrow);
};
