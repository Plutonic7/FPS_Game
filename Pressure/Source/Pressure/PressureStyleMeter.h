// PRESSURE - the style meter on the right of the HUD. Pure rules, unit-tested (Tests/PressureStyleMeterTest.cpp).

#pragma once

#include "CoreMinimal.h"

/**
 *  A bucket that keeps draining. Style points fill the current rank's bar; a full bar carries the
 *  overflow into the next rank. An empty bar drops ONE rank (landing at DropFill), so a long run
 *  decays instead of resetting. Higher ranks need more points and drain faster, and taking a hit
 *  knocks a chunk off.
 *
 *  Where the points come from: FPressureCombo (movement tricks, links, strikes, with its own
 *  repeat penalty) plus APressureHUD::AddStyleBonus for anything else (kills, airshots...).
 */
struct FPressureStyleMeter
{
	static constexpr int32 NumRanks = 8;
	/** Where the bar sits after dropping a rank. */
	static constexpr float DropFill = 0.7f;
	/** Fraction of the bar a hit takes away. */
	static constexpr float HitLoss = 0.45f;

	int32 Rank = 0;    // 0 = D ... 7 = OVERPRESSURE
	float Fill = 0.f;  // 0..1 through the current rank

	/** Hidden when nothing has happened yet (D with an empty bar). */
	bool IsActive() const { return Rank > 0 || Fill > 0.f; }

	static float PointsForRank(int32 R) { return 45.f + 30.f * R; }
	static float DrainPerSecond(int32 R) { return 0.09f + 0.03f * R; }

	static const TCHAR* Letter(int32 R)
	{
		static const TCHAR* Letters[NumRanks] = { TEXT("D"), TEXT("C"), TEXT("B"), TEXT("A"), TEXT("S"), TEXT("SS"), TEXT("SSS"), TEXT("") };
		return Letters[FMath::Clamp(R, 0, NumRanks - 1)];
	}

	/** A pressure vessel failing, one stage per rank. The top rank has no letter: the word is the rank. */
	static const TCHAR* Word(int32 R)
	{
		static const TCHAR* Words[NumRanks] = { TEXT("DENTED"), TEXT("CRACKING"), TEXT("BURSTING"), TEXT("ABLAZE"),
			TEXT("SUPERHEATED"), TEXT("SSCALDING"), TEXT("SSSUPERCRITICAL"), TEXT("OVERPRESSURE") };
		return Words[FMath::Clamp(R, 0, NumRanks - 1)];
	}

	/** Adds style points. Returns how many ranks were gained. */
	int32 Add(float Points)
	{
		if (Points <= 0.f)
		{
			return 0;
		}
		const int32 Before = Rank;
		Fill += Points / PointsForRank(Rank);
		while (Fill >= 1.f && Rank < NumRanks - 1)
		{
			// Carry the overflow as points, not as a fraction, so the next (bigger) bar isn't overfilled.
			Fill = (Fill - 1.f) * PointsForRank(Rank) / PointsForRank(Rank + 1);
			++Rank;
		}
		Fill = FMath::Min(Fill, 1.f);
		return Rank - Before;
	}

	/** Drains the bar. Returns -1 on the frame a rank is lost. */
	int32 Tick(float DeltaTime)
	{
		if (!IsActive() || DeltaTime <= 0.f)
		{
			return 0;
		}
		Fill -= DrainPerSecond(Rank) * DeltaTime;
		return Settle();
	}

	/** You took damage. Returns -1 if it cost a rank. */
	int32 Hit()
	{
		if (!IsActive())
		{
			return 0;
		}
		Fill -= HitLoss;
		return Settle();
	}

	void Reset() { Rank = 0; Fill = 0.f; }

private:
	int32 Settle()
	{
		if (Fill >= 0.f)
		{
			return 0;
		}
		if (Rank > 0)
		{
			--Rank;
			Fill = DropFill;
			return -1;
		}
		Fill = 0.f;
		return 0;
	}
};
