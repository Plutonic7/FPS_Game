// PRESSURE - the ship hub HUD: a dot crosshair, the launch table prompt and the wake-up intro.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PressureShipHUD.generated.h"

class APressureShipIntro;

UCLASS()
class PRESSURE_API APressureShipHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Ends the wake-up intro early (skip key). */
	void SkipIntro();
	bool IsIntroPlaying() const;

private:
	/** Banner, station waypoints, health and item panels. */
	void DrawHubPanels(float Scale);

	UPROPERTY(Transient) TObjectPtr<APressureShipIntro> Intro;
	bool bIntroDecided = false;
};
