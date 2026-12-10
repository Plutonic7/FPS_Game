// PRESSURE - the ship hub HUD: the match HUD's own panels, plus the launch table and the wake-up intro.

#pragma once

#include "CoreMinimal.h"
#include "PressureHUD.h"
#include "PressureShipHUD.generated.h"

class APressureShipIntro;

UCLASS()
class PRESSURE_API APressureShipHUD : public APressureHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Ends the wake-up intro early (skip key). */
	void SkipIntro();
	bool IsIntroPlaying() const;

protected:
	virtual bool IsMatchHUD() const override { return false; }

private:
	/** Station waypoints with distance, hidden once you're there. */
	void DrawStationMarkers();

	UPROPERTY(Transient) TObjectPtr<APressureShipIntro> Intro;
	bool bIntroDecided = false;
};
