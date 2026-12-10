// PRESSURE - lightweight map data actors read by the HUD.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureMapMarkers.generated.h"

/**
 *  A named area of the map (a box). The HUD shows the zone you're standing in under the minimap and
 *  flashes a banner when you enter a new one. Where zones overlap, the smallest one wins.
 */
UCLASS()
class PRESSURE_API APressureMapZone : public AActor
{
	GENERATED_BODY()

public:
	APressureMapZone();

	/** Half size of the zone box (cm), centred on the actor. */
	UPROPERTY(EditAnywhere, Category="Pressure|Zone")
	FVector Extent = FVector(500.f);

	/** e.g. "PAYLOAD CANYON". */
	UPROPERTY(EditAnywhere, Category="Pressure|Zone")
	FString ZoneName;

	/** e.g. "SECTOR 07". */
	UPROPERTY(EditAnywhere, Category="Pressure|Zone")
	FString SectorCode;

	/** "UPPER FLOOR" / "GROUND FLOOR". */
	UPROPERTY(EditAnywhere, Category="Pressure|Zone")
	FString Level;

	UPROPERTY(EditAnywhere, Category="Pressure|Zone")
	FLinearColor ThemeColor = FLinearColor(0.25f, 0.85f, 1.f);

	bool Contains(const FVector& Point) const;
	float GetVolume() const { return Extent.X * Extent.Y * Extent.Z; }
};

/**
 *  An objective point (reactor component, the reactor itself, a payload checkpoint, a team core).
 *  The HUD draws it as a diamond waypoint with a distance, on screen and on the minimap.
 */
UCLASS()
class PRESSURE_API APressureObjectiveMarker : public AActor
{
	GENERATED_BODY()

public:
	APressureObjectiveMarker();

	/** Short code in the diamond, e.g. "C1", "CP3". When West attacks in Phase 2. Empty = hidden. */
	UPROPERTY(EditAnywhere, Category="Pressure|Objective")
	FString Code;

	/** Code when East attacks (payload checkpoints count from the other end). Empty = same as Code. */
	UPROPERTY(EditAnywhere, Category="Pressure|Objective")
	FString CodeEastAttack;

	/** Long label, e.g. "REACTOR COMPONENT". */
	UPROPERTY(EditAnywhere, Category="Pressure|Objective")
	FString Label;

	/** 0 = both phases, 1 = upper floor phase only, 2 = payload phase only. */
	UPROPERTY(EditAnywhere, Category="Pressure|Objective")
	int32 Phase = 0;

	/** Only shown when the payload runs this way (+1 West attacks, -1 East attacks, 0 either). */
	UPROPERTY(EditAnywhere, Category="Pressure|Objective")
	int32 AttackSide = 0;

	UPROPERTY(EditAnywhere, Category="Pressure|Objective")
	FLinearColor Color = FLinearColor(0.3f, 0.7f, 1.f);

	/** The code to show for the current attack direction ("" = don't show). */
	FString GetCodeFor(int32 AttackingSide) const;
};
