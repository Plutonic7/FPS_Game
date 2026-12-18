// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PressureGameMode.generated.h"

/**
 *  Simple GameMode for a first person game
 */
UCLASS(abstract)
class APressureGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APressureGameMode();

	/** Each player gets their own team index as they join (free-for-all). */
	virtual void PostLogin(APlayerController* NewPlayer) override;
	/** Puts the advanced weapons in the map. */
	virtual void BeginPlay() override;

private:
	int32 Joined = 0;
};



