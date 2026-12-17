// Copyright Epic Games, Inc. All Rights Reserved.


#include "PressureCameraManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"
#include "PressureShake.h"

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

	// Screen shake moves only the view; aim reads the control rotation, so shots go where the crosshair was.
	Trauma = FPressureShakeRules::Decay(Trauma, DeltaTime);
	const FPressureShakeRules::FOffset Shake = FPressureShakeRules::Offset(Trauma, GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.f, Settings ? Settings->GetShakeScale() : 1.f);
	OutVT.POV.Location += OutVT.POV.Rotation.RotateVector(Shake.Location);
	OutVT.POV.Rotation += Shake.Rotation;

	// The controller rumbles with the shake (2026-12-17): short pulses, renewed while the trauma lasts.
	const float Now = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.f;
	if (PCOwner && PCOwner->IsLocalController() && (!Settings || Settings->bRumble) && Now >= NextRumble)
	{
		const float Strength = FPressureShakeRules::RumbleFor(Trauma) * (Settings ? FMath::Clamp(Settings->ScreenShake, 0.f, 1.f) : 1.f);
		if (Strength > 0.f)
		{
			RumbleHandle = PCOwner->PlayDynamicForceFeedback(Strength, FPressureShakeRules::RumbleEvery * 1.5f, true, true, true, true, EDynamicForceFeedbackAction::Start, RumbleHandle);
			NextRumble = Now + FPressureShakeRules::RumbleEvery;
		}
	}
}

void APressureCameraManager::AddTrauma(float Amount, float Cap)
{
	Trauma = FPressureShakeRules::Add(Trauma, Amount, Cap);
}

void APressureCameraManager::ShakePawn(const AActor* Who, float Amount, float Cap)
{
	const APawn* Pawn = Cast<APawn>(Who);
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC && PC->IsLocalController() && Amount > 0.f)
	{
		if (APressureCameraManager* Camera = Cast<APressureCameraManager>(PC->PlayerCameraManager))
		{
			Camera->AddTrauma(Amount, Cap);
		}
	}
}

void APressureCameraManager::ShakeNear(const UWorld* World, const FVector& At, float Radius)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APressureCameraManager* Camera = PC && PC->IsLocalController() ? Cast<APressureCameraManager>(PC->PlayerCameraManager) : nullptr;
		if (Camera)
		{
			Camera->AddTrauma(FPressureShakeRules::ExplosionTrauma(FVector::Dist(Camera->GetCameraLocation(), At), Radius));
		}
	}
}
