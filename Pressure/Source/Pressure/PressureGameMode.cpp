// Copyright Epic Games, Inc. All Rights Reserved.

#include "PressureGameMode.h"
#include "PressureHUD.h"

APressureGameMode::APressureGameMode()
{
	// Crosshair, speedometer, dash cooldown and FPS counter.
	HUDClass = APressureHUD::StaticClass();
}
