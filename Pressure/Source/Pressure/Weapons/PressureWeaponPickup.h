// PRESSURE - a weapon in the map. E takes it. An advanced one drops the one you carried; an intermediate one
// (the test arena's rack) fills slot 4 or 5 and stays where it is.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/PressureArsenal.h"
#include "Weapons/PressureStation.h"
#include "PressureWeaponPickup.generated.h"

class UTextRenderComponent;

UCLASS()
class PRESSURE_API APressureWeaponPickup : public APressureStation
{
	GENERATED_BODY()

public:
	APressureWeaponPickup();

	/** Server: puts one on the floor. A map spot refills after being emptied; a dropped one is gone once taken. */
	static void Drop(UWorld* World, const FVector& At, EPressureWeapon Weapon, bool bMapSpot = false);

	/** Turns the name to face you. */
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	virtual bool IsInReach(const APawn* Pawn) const override;
	virtual FString Prompt(const APressureCharacter& Character) const override;
	virtual void Use(APressureCharacter& Character) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_State();

	UPROPERTY(EditAnywhere, ReplicatedUsing=OnRep_State, Category="Pressure") EPressureWeapon Weapon = EPressureWeapon::Count;
	UPROPERTY(ReplicatedUsing=OnRep_State) bool bTaken = false;
	bool bSpot = false;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Block;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
};
