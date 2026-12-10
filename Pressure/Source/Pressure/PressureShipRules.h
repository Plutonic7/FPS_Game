// PRESSURE - pure rules for the ship hub (unit tested in Tests/PressureShipTest.cpp).

#pragma once

#include "CoreMinimal.h"

struct FPressureShipRules
{
	static constexpr int32 NumBedrooms = 3;
	static constexpr float LaunchCountdown = 3.f;

	/** Lowest bedroom nobody has, or INDEX_NONE when all are taken. */
	static int32 FreeBedroom(const TArray<int32>& Taken)
	{
		for (int32 Index = 0; Index < NumBedrooms; ++Index)
		{
			if (!Taken.Contains(Index))
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Only the host may launch, and only once. */
	static bool CanForceStart(bool bIsHost, bool bAlreadyCounting)
	{
		return bIsHost && !bAlreadyCounting;
	}
};
