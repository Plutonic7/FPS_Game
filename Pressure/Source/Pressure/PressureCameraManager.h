// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "PressureCameraManager.generated.h"

/**
 *  First Person camera manager.
 *  Limits min/max look pitch, tilts the view while wall running (if enabled in settings), and shakes it (PressureShake.h).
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

	/** Screen shake: adds trauma (0..1), capped at Cap so a held weapon can't build it without limit. Local and cosmetic. */
	void AddTrauma(float Amount, float Cap = 1.f);
	float GetTrauma() const { return Trauma; }
	/** Shakes Who's view, if Who is a pawn controlled on this machine (does nothing for anyone else, or on a server). */
	static void ShakePawn(const AActor* Who, float Amount, float Cap = 1.f);
	/** A blast at At: every local player's view shakes by how close they are (FPressureShakeRules::ExplosionTrauma). */
	static void ShakeNear(const UWorld* World, const FVector& At, float Radius);

protected:
	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

private:
	float CurrentTilt = 0.f;
	float Trauma = 0.f;
	float NextRumble = 0.f; // controller rumble follows the trauma, refreshed this often
	uint64 RumbleHandle = 0; // one rumble, restarted at each refresh (not a new one piled on each time)
};
