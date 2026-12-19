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
	/** The single-node clip playing (crouch, slide) only moves the body, so the hold, reach and grip still pose the arms over it.
	 *  Off for clips that animate their own arms (mantle, Shoto draw). Set by APressureCharacter::ApplyBodyAnim. */
	bool bHoldOverClip = false;

	/** Reach the left (0) or right (1) hand so the fist closes around World (two-bone IK after the pose); cleared with Release. */
	void Reach(int32 Side, const FVector& World) { ReachTarget[Side] = World; bReach[Side] = true; bTurn[Side] = false; }
	/** Reach and also turn the hand to the handle (2026-12-18): World is where the handle passes through the closed fist, Fwd the
	 *  direction from the wrist to the knuckles and Across from the index knuckle to the little finger's (world space). The hand is
	 *  locked to the weapon whatever the arm does, as shooters lock the hands to grip sockets with IK. */
	void ReachGrip(int32 Side, const FVector& World, const FVector& Fwd, const FVector& Across)
	{
		Reach(Side, World);
		GripFwd[Side] = Fwd.GetSafeNormal();
		GripAcross[Side] = Across.GetSafeNormal();
		bTurn[Side] = !GripFwd[Side].IsNearlyZero() && !GripAcross[Side].IsNearlyZero();
	}
	/** Which way the elbow bends (world direction), set from the aim so it does not flip as the player looks around. */
	void SetPole(int32 Side, const FVector& WorldDir) { Pole[Side] = WorldDir.GetSafeNormal(); bPole[Side] = !Pole[Side].IsNearlyZero(); }
	/** Your own arms: the shoulders turn with the camera as it pitches, as a viewmodel's arms do, so the reach to the weapon in
	 *  view stays the same length whether you look up or down. Cleared with Release. */
	void FollowCamera(const FTransform& Camera) { CameraFrame = Camera; bFollowCamera = true; }
	void Release() { bReach[0] = bReach[1] = false; bFlick[0] = bFlick[1] = false; bTurn[0] = bTurn[1] = false; bPole[0] = bPole[1] = false; bFollowCamera = false; }
	/** How closed the fingers are round a handle (0 open .. 1 the full grip), left (0) and right (1). */
	void SetCurl(int32 Side, float Amount) { Curl[Side] = Amount; }
	/** The coin-flick grip: the thumb tucked under the curled index finger (not wrapped over the fingers); cleared with Release. */
	void SetFlick(int32 Side, bool bOn) { bFlick[Side] = bOn; }
	/** Centimetres from the wrist to the middle of the fist, and the size the hand bone is drawn at. */
	float GripBack = 7.f;
	float HandScale = 1.f;
	/** Where the handle runs through a closed fist: this share of the way from the wrist to the middle knuckle, and this many cm in
	 *  front of the palm. */
	float FistAlong = 0.78f;
	float FistPalm = 2.6f;
	/** Reached arms are this much longer than their bones (your own view arms: the weapon in view sits further out than a real arm
	 *  reaches, as with any viewmodel). */
	float ArmStretch = 1.f;
	/** With FollowCamera: the right shoulder's place in the camera's frame (cm; the left mirrors it). Your own body is not drawn
	 *  there, so the shoulders sit forward of the real ones, below the view, where the arms reach the weapon with a bent elbow. */
	FVector ViewShoulder = FVector(22.f, 16.f, -17.f);

protected:
	/** The arms may be posed after the animation: over the normal Anim Blueprint, or over a body-only clip (bHoldOverClip). */
	bool CanPoseArms() const
	{
		const EAnimationMode::Type Mode = GetAnimationMode();
		return Mode == EAnimationMode::AnimationBlueprint || (bHoldOverClip && Mode == EAnimationMode::AnimationSingleNode);
	}
	void ApplyReach();
	void ApplyGrip();
	float Curl[2] = { 0.f, 0.f };
	FVector ReachTarget[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bReach[2] = { false, false };
	bool bFlick[2] = { false, false };
	FVector GripFwd[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector GripAcross[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bTurn[2] = { false, false };
	FVector Pole[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bPole[2] = { false, false };
	FTransform CameraFrame;
	bool bFollowCamera = false;
	virtual void FinalizeBoneTransform() override;
};
