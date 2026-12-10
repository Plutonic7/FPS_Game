// PRESSURE - a ship station you use with E: a locker, a class bay or the workshop table.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Weapons/PressureLoadout.h"
#include "PressureStation.generated.h"

class APressureCharacter;

UENUM(BlueprintType)
enum class EPressureStationKind : uint8
{
	Locker,   // a single item: the grapple
	ClassBay, // swaps your whole kit to a class
	Workshop  // builds the complex weapons: the yoyo
};

/** Placed by Scripts/build_ship_hub.py. Never moves, so it needs no replication of its own. */
UCLASS()
class PRESSURE_API APressureStation : public AActor
{
	GENERATED_BODY()

public:
	APressureStation();

	/** The nearest station the pawn can reach, or null. */
	static APressureStation* FindInReach(const APawn* Pawn);
	bool IsInReach(const APawn* Pawn) const;

	/** The "[E] ..." line for this player. */
	FString Prompt(const APressureCharacter& Character) const;

	/** Server only. */
	void Use(APressureCharacter& Character) const;

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	EPressureStationKind Kind = EPressureStationKind::Locker;

	/** Class bays only. */
	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	EPressureClass BayClass = EPressureClass::None;

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	float Reach = 220.f;
};
