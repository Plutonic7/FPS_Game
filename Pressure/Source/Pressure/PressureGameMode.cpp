// Copyright Epic Games, Inc. All Rights Reserved.

#include "PressureGameMode.h"
#include "PressureHUD.h"
#include "Combat/PressurePlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "PressureShip.h"
#include "Weapons/PressureWeaponPickup.h"

APressureGameMode::APressureGameMode()
{
	// Crosshair, speedometer, dash cooldown and FPS counter.
	HUDClass = APressureHUD::StaticClass();
	PlayerStateClass = APressurePlayerState::StaticClass();
}

void APressureGameMode::PostLogin(APlayerController* NewPlayer)
{
	if (APressurePlayerState* State = NewPlayer->GetPlayerState<APressurePlayerState>())
	{
		State->Team = static_cast<uint8>(Joined++ % 2); // before the pawn spawns
	}
	Super::PostLogin(NewPlayer);
}

void APressureGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (IsA(APressureShipGameMode::StaticClass()))
	{
		return;
	}
	// shortcut: placed beside a player start from code; give the maps real pickup spots when they are designed.
	if (TActorIterator<APlayerStart> Start{ GetWorld() }; Start)
	{
		const EPressureWeapon Weapons[] = { EPressureWeapon::Railcannon, EPressureWeapon::Greatsword };
		for (int32 i = 0; i < UE_ARRAY_COUNT(Weapons); ++i)
		{
			const FVector At = Start->GetActorLocation() + Start->GetActorForwardVector() * 300.f
				+ Start->GetActorRightVector() * (i == 0 ? -250.f : 250.f);
			FHitResult Floor;
			const bool bFloor = GetWorld()->LineTraceSingleByChannel(Floor, At, At - FVector(0.f, 0.f, 1000.f), ECC_Visibility);
			APressureWeaponPickup::Drop(GetWorld(), bFloor ? FVector(Floor.ImpactPoint) : At, Weapons[i], true);
		}
	}
}
