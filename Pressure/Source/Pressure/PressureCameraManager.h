// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "PressureCameraManager.generated.h"

/**
 *  First Person camera manager.
 *  Limits min/max look pitch, and tilts the view while wall running (if enabled in settings).
 */
UCLASS()
class APressureCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:

	/** Constructor */
	APressureCameraManager();

	/** Camera roll while wall running (degrees, away from the wall). */
	UPROPERTY(EditAnywhere, Category="Pressure")
	float WallRunTilt = 12.f;

	/** How fast the tilt eases in and out. */
	UPROPERTY(EditAnywhere, Category="Pressure")
	float TiltInterpSpeed = 10.f;

protected:
	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

private:
	float CurrentTilt = 0.f;
};
