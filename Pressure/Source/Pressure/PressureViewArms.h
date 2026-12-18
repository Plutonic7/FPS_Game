// PRESSURE - your own first-person arms. The mannequin's real arms and hands are reached out (UPressureBodyMesh::Reach) to wherever the held weapon,
// the kusarigama's coil, or the inspect / Shoto hand is, so nothing floats and no hand is invented. Only the arms draw unless the whole body is
// shown (looking down, inspect).

#pragma once

#include "CoreMinimal.h"
#include "PressureBodyMesh.h"
#include "PressureViewArms.generated.h"

UCLASS()
class PRESSURE_API UPressureViewArms : public UPressureBodyMesh
{
	GENERATED_BODY()

public:
	UPressureViewArms() { HandScale = 0.8f; ArmStretch = 1.15f; } // the mannequin's hands are big next to the weapon models
	/** The whole body is shown (look-down, inspect) rather than just the arms. */
	void SetFullBody(bool bFull) { if (bFullBody != bFull) { bFullBody = bFull; Refresh(); } }
	/** A weapon is held in view, so the arms draw. */
	void SetHolding(bool bHold) { if (bHolding != bHold) { bHolding = bHold; Refresh(); } }

private:
	void Refresh();

	bool bFullBody = false;
	bool bHolding = false;
};
