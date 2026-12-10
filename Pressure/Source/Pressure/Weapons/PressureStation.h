// PRESSURE - things you walk up to: ship lockers, class bays, the workshop, the training dummy,
// the storage locker, and a weapon lying on the floor.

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
	Workshop, // builds the complex weapons: the yoyo
	Dummy,    // the training dummy: strike it to build a combo
	Storage,  // shows the stored furniture and lighting (your screen only)
	Pickup    // a dropped weapon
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
	bool IsInReach(const APawn* Pawn) const;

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

/** A dropped weapon: E picks it back up at the level it had. */
UCLASS()
class PRESSURE_API APressurePickup : public APressureStation
{
	GENERATED_BODY()

public:
	APressurePickup();

	/** Server only. */
	void SetItem(EPressureItem InItem, int32 InLevel);

	virtual FString Prompt(const APressureCharacter& Character) const override;
	virtual void Use(APressureCharacter& Character) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(ReplicatedUsing=OnRep_Item) EPressureItem Item = EPressureItem::Yoyo;
	UPROPERTY(ReplicatedUsing=OnRep_Item) uint8 Level = 0;
	UFUNCTION() void OnRep_Item();
};
