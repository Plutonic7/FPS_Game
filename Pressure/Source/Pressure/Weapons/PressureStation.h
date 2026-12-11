// PRESSURE - things you walk up to: ship lockers, class bays and the storage locker.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureItems.h"
#include "Weapons/PressureLoadout.h"
#include "PressureStation.generated.h"

class APressureCharacter;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EPressureStationKind : uint8
{
	Locker,   // a single item: the grapple
	ClassBay, // swaps your whole kit to a class
	Storage   // shows the stored furniture and lighting (your screen only)
};

/** Placed by the map scripts (Scripts/build_test_arena.py). Never moves, so it needs no replication of its own. */
UCLASS()
class PRESSURE_API APressureStation : public AActor
{
	GENERATED_BODY()

public:
	APressureStation();

	/** The nearest station the pawn can reach, or null. */
	static APressureStation* FindInReach(const APawn* Pawn);
	virtual bool IsInReach(const APawn* Pawn) const;

	/** The "[E] ..." line for this player. */
	virtual FString Prompt(const APressureCharacter& Character) const;

	/** Server only. */
	virtual void Use(APressureCharacter& Character);

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	EPressureStationKind Kind = EPressureStationKind::Locker;

	/** Class bays only. */
	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	EPressureClass BayClass = EPressureClass::None;

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	float Reach = 220.f;
};
