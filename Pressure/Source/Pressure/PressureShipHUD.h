// PRESSURE - the ship hub HUD: the match HUD's own panels, plus the launch table.

#pragma once

#include "CoreMinimal.h"
#include "PressureHUD.h"
#include "PressureShipHUD.generated.h"

UCLASS()
class PRESSURE_API APressureShipHUD : public APressureHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	virtual bool IsMatchHUD() const override { return false; }

private:
	/** Station waypoints with distance, hidden once you're there. */
	void DrawStationMarkers();
};
