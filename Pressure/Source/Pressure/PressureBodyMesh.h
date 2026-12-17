// PRESSURE - the full body other players see. After the Anim Blueprint runs, the arm holding the weapon is posed
// forward with a 70 degree elbow, aimed where the player looks; during an inspect the other arm reaches in.
// Cosmetic, worked out on every machine from replicated state (held weapon, aim pitch, inspect start).

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "PressureBodyMesh.generated.h"

UCLASS()
class PRESSURE_API UPressureBodyMesh : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 NoHold = 2;
	static constexpr float ElbowBend = 70.f; // user, 2026-12-12
	/** -1 left, 1 right, 0 both hands, NoHold = arms left to the animation. */
	int32 HoldHand = NoHold;
	float AimPitch = 0.f;  // degrees, up is positive
	float Lift = 0.f;      // extra forearm raise in degrees (inspect: bring the weapon up to look at it)
	float Draw = 1.f;      // 0..1 through the weapon pullout: the hand starts at the hip pocket and brings the weapon up (1 = held)
	float OffReach = 0.f;  // 0..1: the free hand reaching in to the weapon (inspect)

	/** Reach the left (0) or right (1) hand so the fist closes around World (two-bone IK after the pose); cleared with Release. */
	void Reach(int32 Side, const FVector& World) { ReachTarget[Side] = World; bReach[Side] = true; }
	void Release() { bReach[0] = bReach[1] = false; bFlick[0] = bFlick[1] = false; }
	/** How closed the fingers are round a handle (0 open .. 1 the full grip), left (0) and right (1). */
	void SetCurl(int32 Side, float Amount) { Curl[Side] = Amount; }
	/** The coin-flick grip: the thumb tucked under the curled index finger (not wrapped over the fingers); cleared with Release. */
	void SetFlick(int32 Side, bool bOn) { bFlick[Side] = bOn; }
	/** Centimetres from the wrist to the middle of the fist, and the size the hand bone is drawn at. */
	float GripBack = 7.f;
	float HandScale = 1.f;

protected:
	void ApplyReach();
	void ApplyGrip();
	float Curl[2] = { 0.f, 0.f };
	FVector ReachTarget[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bReach[2] = { false, false };
	bool bFlick[2] = { false, false };
	virtual void FinalizeBoneTransform() override;
};
