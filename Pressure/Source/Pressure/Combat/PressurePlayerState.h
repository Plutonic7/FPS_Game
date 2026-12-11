// PRESSURE - what a player keeps across respawns: team, S combos and earned weapons.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Combat/PressureRules.h"
#include "Weapons/PressureArsenal.h"
#include "PressurePlayerState.generated.h"

UCLASS()
class PRESSURE_API APressurePlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	UPROPERTY(Replicated) uint8 Team = 0;
	UPROPERTY(Replicated) int32 SCombos = 0;
	UPROPERTY(Replicated) int32 PicksTaken = 0;
	UPROPERTY(Replicated) EPressureWeapon Intermediate0 = EPressureWeapon::Count;
	UPROPERTY(Replicated) EPressureWeapon Intermediate1 = EPressureWeapon::Count;

	/** The intermediates you don't carry yet, in the order the number keys choose them. */
	TArray<EPressureWeapon> PickOptions() const
	{
		TArray<EPressureWeapon> Options;
		for (int32 i = 0; i < static_cast<int32>(EPressureWeapon::Count); ++i)
		{
			const EPressureWeapon W = static_cast<EPressureWeapon>(i);
			if (FPressureRules::IsIntermediate(W) && W != Intermediate0 && W != Intermediate1)
			{
				Options.Add(W);
			}
		}
		return Options;
	}

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override
	{
		Super::GetLifetimeReplicatedProps(OutLifetimeProps);
		DOREPLIFETIME(APressurePlayerState, Team);
		DOREPLIFETIME(APressurePlayerState, SCombos);
		DOREPLIFETIME(APressurePlayerState, PicksTaken);
		DOREPLIFETIME(APressurePlayerState, Intermediate0);
		DOREPLIFETIME(APressurePlayerState, Intermediate1);
	}
};
