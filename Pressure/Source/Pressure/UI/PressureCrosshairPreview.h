// PRESSURE - a live crosshair in the settings menu: drawn from the same settings and geometry as the HUD, every frame.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "PressureCrosshairPreview.generated.h"

UCLASS()
class PRESSURE_API UPressureCrosshairPreview : public UWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
