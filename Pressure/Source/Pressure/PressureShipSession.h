// PRESSURE - what the ship remembers for this run of the game: your loadout.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Weapons/PressureLoadout.h"
#include "PressureShipSession.generated.h"

/** Remembers, for this run of the game, your loadout. */
UCLASS()
class PRESSURE_API UPressureShipSession : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** The grapple level you had when you last stood on the ship (kept across the trip to the match). */
	bool bHasLoadout = false;
	uint8 GrappleLevel = 0;
};
