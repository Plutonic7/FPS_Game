// PRESSURE - your own first-person arms. The mannequin's real arms and hands are reached out to wherever the held weapon,
// the kusarigama's coil, or the inspect / Shoto hand is (two-bone IK on the arm bones after the Anim Blueprint runs),
// so nothing floats in the air and no hand is invented. Only the arms draw unless the whole body is shown (looking down, inspect).

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "PressureViewArms.generated.h"

UCLASS()
class PRESSURE_API UPressureViewArms : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	/** Reach the left (0) or right (1) hand so the fist closes around World; cleared with Release. */
	void Reach(int32 Side, const FVector& World) { ReachTarget[Side] = World; bReach[Side] = true; }
	void Release() { bReach[0] = bReach[1] = false; }
	/** The whole body is shown (look-down, inspect) rather than just the arms. */
	void SetFullBody(bool bFull) { if (bFullBody != bFull) { bFullBody = bFull; Refresh(); } }
	/** A weapon is held in view, so the arms draw. */
	void SetHolding(bool bHold) { if (bHolding != bHold) { bHolding = bHold; Refresh(); } }

	/** Centimetres from the wrist to the middle of the fist. */
	float GripBack = 7.f;
	/** The hand bone is drawn at this size (the mannequin's hands are big next to the weapon models). */
	float HandScale = 0.8f;

protected:
	virtual void FinalizeBoneTransform() override;

private:
	void Refresh();

	FVector ReachTarget[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bReach[2] = { false, false };
	bool bFullBody = false;
	bool bHolding = false;
};
