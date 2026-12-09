// Copyright Epic Games, Inc. All Rights Reserved.


#include "PressureCameraManager.h"
#include "GameFramework/Character.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"

APressureCameraManager::APressureCameraManager()
{
	// set the min/max pitch (you can look almost straight down, to see your legs)
	ViewPitchMin = -85.0f;
	ViewPitchMax = 80.0f;
}

void APressureCameraManager::UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime)
{
	Super::UpdateViewTarget(OutVT, DeltaTime);

	float TargetTilt = 0.f;
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!Settings || Settings->bCameraTilt)
	{
		if (const ACharacter* Character = Cast<ACharacter>(OutVT.Target))
		{
			if (const UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(Character->GetCharacterMovement()))
			{
				if (Move->IsWallRunning())
				{
					// Lean away from the wall: wall on the right rolls the view left.
					TargetTilt = Move->IsWallOnRight() ? -WallRunTilt : WallRunTilt;
				}
			}
		}
	}

	CurrentTilt = FMath::FInterpTo(CurrentTilt, TargetTilt, DeltaTime, TiltInterpSpeed);
	OutVT.POV.Rotation.Roll += CurrentTilt;
}
