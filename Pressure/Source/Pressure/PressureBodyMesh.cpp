#include "PressureBodyMesh.h"
#include "Engine/SkinnedAsset.h"
#include "ReferenceSkeleton.h"
#include "PressureGripPose.h"

void UPressureBodyMesh::FinalizeBoneTransform()
{
	// Only over the normal Anim Blueprint: slide, mantle and draw clips keep their own arms.
	if (HoldHand != NoHold && GetSkinnedAsset() && GetAnimationMode() == EAnimationMode::AnimationBlueprint)
	{
		TArray<FTransform>& Space = GetEditableComponentSpaceTransforms();
		const TArray<FTransform> Local = GetBoneSpaceTransforms();
		const FReferenceSkeleton& Ref = GetSkinnedAsset()->GetRefSkeleton();
		if (Space.Num() == Local.Num() && Space.Num() == Ref.GetNum())
		{
			const FTransform ToActor = GetRelativeTransform();
			// A direction given in the character's frame (X forward, Y right, Z up), in this mesh's space.
			auto Dir = [&](float Fwd, float Right, float Up) { return ToActor.InverseTransformVectorNoScale(FVector(Fwd, Right, Up)).GetSafeNormal(); };
			// Turn one bone so it points at its child along Want, carrying everything below it.
			auto Point = [&](int32 Bone, int32 Child, const FVector& Want, float Alpha)
			{
				if (Bone == INDEX_NONE || Child == INDEX_NONE || Alpha <= 0.f) { return; }
				const FVector Now = (Space[Child].GetLocation() - Space[Bone].GetLocation()).GetSafeNormal();
				if (Now.IsNearlyZero()) { return; }
				const FQuat Turn = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Now, Want), FMath::Min(Alpha, 1.f));
				Space[Bone].SetRotation((Turn * Space[Bone].GetRotation()).GetNormalized());
				TBitArray<> Moved(false, Space.Num());
				Moved[Bone] = true;
				for (int32 i = Bone + 1; i < Space.Num(); ++i) // parents always come before their children
				{
					const int32 Parent = Ref.GetParentIndex(i);
					if (Parent != INDEX_NONE && Moved[Parent]) { Moved[i] = true; Space[i] = Local[i] * Space[Parent]; }
				}
			};
			// Forearm Angle degrees up from straight down, the upper arm ElbowBend less; Inward pulls the hand toward the middle.
			auto Arm = [&](bool bRight, float Angle, float Inward, float Alpha)
			{
				const float Side = bRight ? 1.f : -1.f;
				const int32 Upper = GetBoneIndex(bRight ? TEXT("upperarm_r") : TEXT("upperarm_l"));
				const int32 Lower = GetBoneIndex(bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
				const int32 Hand = GetBoneIndex(bRight ? TEXT("hand_r") : TEXT("hand_l"));
				const float A = FMath::DegreesToRadians(Angle), B = FMath::DegreesToRadians(Angle - ElbowBend);
				Point(Upper, Lower, Dir(FMath::Sin(B), 0.18f * Side, -FMath::Cos(B)), Alpha);
				Point(Lower, Hand, Dir(FMath::Sin(A), -Inward * Side, -FMath::Cos(A)), Alpha);
			};
			const float Held = 90.f + 0.7f * FMath::Clamp(AimPitch, -60.f, 60.f) + Lift;
			const float Angle = FMath::Lerp(12.f, Held, FMath::SmoothStep(0.25f, 1.f, Draw)); // down at the pocket, then up with the weapon
			const bool bRightHolds = HoldHand >= 0;
			Arm(bRightHolds, Angle, 0.2f, 1.f);
			if (HoldHand == 0)
			{
				Arm(false, Angle - 8.f, 0.85f, 1.f); // two hands: the left steadies it from the middle
			}
			else
			{
				Arm(!bRightHolds, Angle - 5.f, 0.8f, OffReach);
			}
		}
	}
	ApplyReach();
	ApplyGrip();
	Super::FinalizeBoneTransform();
}

void UPressureBodyMesh::ApplyReach()
{
	if ((bReach[0] || bReach[1]) && GetSkinnedAsset() && GetAnimationMode() == EAnimationMode::AnimationBlueprint)
	{
		TArray<FTransform>& Space = GetEditableComponentSpaceTransforms();
		const TArray<FTransform> Local = GetBoneSpaceTransforms();
		const FReferenceSkeleton& Ref = GetSkinnedAsset()->GetRefSkeleton();
		if (Space.Num() == Local.Num() && Space.Num() == Ref.GetNum())
		{
			// Turn one bone so it points at its child along Want, carrying everything below it.
			auto Point = [&](int32 Bone, int32 Child, const FVector& Want)
			{
				const FVector Now = (Space[Child].GetLocation() - Space[Bone].GetLocation()).GetSafeNormal();
				if (Now.IsNearlyZero() || Want.IsNearlyZero()) { return; }
				Space[Bone].SetRotation((FQuat::FindBetweenNormals(Now, Want) * Space[Bone].GetRotation()).GetNormalized());
				TBitArray<> Moved(false, Space.Num());
				Moved[Bone] = true;
				for (int32 i = Bone + 1; i < Space.Num(); ++i) // parents always come before their children
				{
					const int32 Parent = Ref.GetParentIndex(i);
					if (Parent != INDEX_NONE && Moved[Parent]) { Moved[i] = true; Space[i] = Local[i] * Space[Parent]; }
				}
			};
			const FTransform ToActor = GetRelativeTransform();
			const FTransform ToWorld = GetComponentTransform();
			// Move a bone and everything below it.
			auto Shift = [&](int32 Bone, const FVector& By)
			{
				TBitArray<> Below(false, Space.Num());
				Below[Bone] = true;
				Space[Bone].AddToTranslation(By);
				for (int32 i = Bone + 1; i < Space.Num(); ++i)
				{
					const int32 Parent = Ref.GetParentIndex(i);
					if (Parent != INDEX_NONE && Below[Parent]) { Below[i] = true; Space[i].AddToTranslation(By); }
				}
			};
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (!bReach[Side]) { continue; }
				const bool bRight = Side == 1;
				const TCHAR* Suffix = bRight ? TEXT("r") : TEXT("l");
				const int32 Upper = GetBoneIndex(bRight ? TEXT("upperarm_r") : TEXT("upperarm_l"));
				const int32 Lower = GetBoneIndex(bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
				const int32 Hand = GetBoneIndex(bRight ? TEXT("hand_r") : TEXT("hand_l"));
				if (Upper == INDEX_NONE || Lower == INDEX_NONE || Hand == INDEX_NONE) { continue; }
				// Your own arms: the shoulder keeps its place relative to the camera as you look up and down, so the weapon in view and
				// the shoulder move together and the arm never stretches or folds (the arms of a viewmodel are parented to the camera).
				if (bFollowCamera)
				{
					const FVector InCamera(ViewShoulder.X, bRight ? ViewShoulder.Y : -ViewShoulder.Y, ViewShoulder.Z);
					const FTransform Turned(CameraFrame.Rotator(), CameraFrame.GetLocation());
					Shift(Upper, ToWorld.InverseTransformPosition(Turned.TransformPosition(InCamera)) - Space[Upper].GetLocation());
				}
				const FVector U = Space[Upper].GetLocation();
				const double A = (Space[Lower].GetLocation() - U).Size() * ArmStretch;
				const double B = (Space[Hand].GetLocation() - Space[Lower].GetLocation()).Size() * ArmStretch;
				const FVector Fist = ToWorld.InverseTransformPosition(ReachTarget[Side]);
				FVector Wrist = Fist - (Fist - U).GetSafeNormal() * GripBack;
				// Turned to the handle: the hand's own frame (wrist to middle knuckle, index knuckle to little finger's) is matched to
				// the grip's, and the wrist goes wherever that puts the handle through the middle of the closed fist.
				FQuat HandTurned = FQuat::Identity;
				const int32 IndexK = GetBoneIndex(*FString::Printf(TEXT("index_01_%s"), Suffix));
				const int32 MiddleK = GetBoneIndex(*FString::Printf(TEXT("middle_01_%s"), Suffix));
				const int32 PinkyK = GetBoneIndex(*FString::Printf(TEXT("pinky_01_%s"), Suffix));
				const bool bTurnHand = bTurn[Side] && IndexK != INDEX_NONE && MiddleK != INDEX_NONE && PinkyK != INDEX_NONE;
				if (bTurnHand)
				{
					const FVector HandAt = Space[Hand].GetLocation();
					const FVector ToKnuckle = Space[MiddleK].GetLocation() - HandAt;
					const FVector Fwd0 = ToKnuckle.GetSafeNormal();
					const FVector Across0 = (Space[PinkyK].GetLocation() - Space[IndexK].GetLocation()).GetSafeNormal();
					const FVector Palm0 = (bRight ? FVector::CrossProduct(Across0, Fwd0) : FVector::CrossProduct(Fwd0, Across0)).GetSafeNormal();
					const FQuat Was = FRotationMatrix::MakeFromXY(Fwd0, Across0).ToQuat();
					const FQuat Want = FRotationMatrix::MakeFromXY(ToWorld.InverseTransformVectorNoScale(GripFwd[Side]), ToWorld.InverseTransformVectorNoScale(GripAcross[Side])).ToQuat();
					const FQuat Delta = Want * Was.Inverse();
					HandTurned = (Delta * Space[Hand].GetRotation()).GetNormalized();
					const FVector FistFromWrist = Delta.RotateVector(Fwd0 * (ToKnuckle.Size() * FistAlong) + Palm0 * FistPalm) * HandScale;
					Wrist = Fist - FistFromWrist;
				}
				const FVector Reach = Wrist - U;
				const double D = FMath::Clamp(Reach.Size(), FMath::Abs(A - B) + 0.5, A + B - 0.5);
				const FVector Dir = Reach.GetSafeNormal();
				// The elbow hangs below and out to the side of the line from the shoulder to the wrist: in the aim when it is given, so it
				// stays put as the player looks around.
				const FVector Down = ToActor.InverseTransformVectorNoScale(FVector(-0.2, bRight ? 0.7 : -0.7, -1.0));
				const FVector PoleDir = bPole[Side] ? ToWorld.InverseTransformVectorNoScale(Pole[Side]) : Down;
				FVector Bend = (PoleDir - Dir * FVector::DotProduct(PoleDir, Dir)).GetSafeNormal();
				if (Bend.IsNearlyZero()) { Bend = (Down - Dir * FVector::DotProduct(Down, Dir)).GetSafeNormal(); }
				const double Along = (A * A + D * D - B * B) / (2.0 * D);
				const double Out = FMath::Sqrt(FMath::Max(A * A - Along * Along, 0.0));
				const FVector Elbow = U + Dir * Along + Bend * Out;
				Point(Upper, Lower, (Elbow - U).GetSafeNormal());
				Shift(Lower, Elbow - Space[Lower].GetLocation()); // a stretched arm (ArmStretch) is longer than its bones
				Point(Lower, Hand, (U + Dir * D - Space[Lower].GetLocation()).GetSafeNormal());
				Shift(Hand, U + Dir * D - Space[Hand].GetLocation());
				// Out of reach: the hand carries on to the target and the forearm skin stretches to meet it. The hand is drawn a little small so it
				// does not fill the view.
				const FVector Gap = Dir * static_cast<float>(Reach.Size() - D);
				Space[Hand].AddToTranslation(Gap);
				if (bTurnHand) { Space[Hand].SetRotation(HandTurned); }
				Space[Hand].SetScale3D(Space[Hand].GetScale3D() * HandScale);
				TBitArray<> Below(false, Space.Num());
				Below[Hand] = true;
				for (int32 i = Hand + 1; i < Space.Num(); ++i)
				{
					const int32 Parent = Ref.GetParentIndex(i);
					if (Parent != INDEX_NONE && Below[Parent]) { Below[i] = true; Space[i] = Local[i] * Space[Parent]; }
				}
			}
		}
	}
}

// Fingers closed round a handle: each finger flexes about the knuckle line towards the palm, the thumb turns to meet the middle finger
// (the same solver as build_grip_pose.py in ArtSource/Characters/Player, whose posed mannequin and GripPreview.png show the result).
void UPressureBodyMesh::ApplyGrip()
{
	if ((Curl[0] <= 0.f && Curl[1] <= 0.f) || !GetSkinnedAsset() || GetAnimationMode() != EAnimationMode::AnimationBlueprint) { return; }
	TArray<FTransform>& Space = GetEditableComponentSpaceTransforms();
	const TArray<FTransform> Local = GetBoneSpaceTransforms();
	const FReferenceSkeleton& Ref = GetSkinnedAsset()->GetRefSkeleton();
	if (Space.Num() != Local.Num() || Space.Num() != Ref.GetNum()) { return; }
	// Turn a bone about its own joint, carrying everything below it.
	auto Turn = [&](int32 Bone, const FVector& Axis, double Angle)
	{
		Space[Bone].SetRotation((FQuat(Axis, Angle) * Space[Bone].GetRotation()).GetNormalized());
		TBitArray<> Moved(false, Space.Num());
		Moved[Bone] = true;
		for (int32 i = Bone + 1; i < Space.Num(); ++i)
		{
			const int32 Parent = Ref.GetParentIndex(i);
			if (Parent != INDEX_NONE && Moved[Parent]) { Moved[i] = true; Space[i] = Local[i] * Space[Parent]; }
		}
	};
	static const TCHAR* const Fingers[] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Curl[Side] <= 0.f) { continue; }
		const TCHAR* Suffix = Side == 1 ? TEXT("r") : TEXT("l");
		auto Bone = [&](const FString& Name) { return GetBoneIndex(*(Name + TEXT("_") + Suffix)); };
		auto At = [&](int32 B) { return Space[B].GetLocation(); };
		const int32 Hand = Bone(TEXT("hand")), IndexK = Bone(TEXT("index_01")), PinkyK = Bone(TEXT("pinky_01")), MiddleK = Bone(TEXT("middle_01"));
		const int32 IndexTip = Bone(TEXT("index_03")), MiddleMid = Bone(TEXT("middle_02"));
		if (Hand == INDEX_NONE || IndexK == INDEX_NONE || PinkyK == INDEX_NONE || MiddleK == INDEX_NONE || IndexTip == INDEX_NONE || MiddleMid == INDEX_NONE) { continue; }
		const FVector Across = (At(PinkyK) - At(IndexK)).GetSafeNormal();     // the knuckle line: the fingers flex about it
		const FVector PalmPoint = (At(Hand) + At(MiddleK)) * 0.5;
		// The curl direction that brings the fingertip towards the palm.
		double Sign = 1.0, Best = TNumericLimits<double>::Max();
		for (const double S : { 1.0, -1.0 })
		{
			const FVector Moved = At(IndexK) + FQuat(Across, S * FMath::DegreesToRadians(60.0)).RotateVector(At(IndexTip) - At(IndexK));
			const double D = (Moved - PalmPoint).Size();
			if (D < Best) { Best = D; Sign = S; }
		}
		for (const TCHAR* Finger : Fingers)
		{
			static const TCHAR* const Joints[] = { TEXT("_01"), TEXT("_02"), TEXT("_03") };
			for (int32 J = 0; J < 3; ++J)
			{
				const int32 B = Bone(FString(Finger) + Joints[J]);
				if (B != INDEX_NONE) { Turn(B, Across, Sign * FMath::DegreesToRadians(PressureGripPose::FingerDeg[J]) * Curl[Side]); }
			}
		}
		// The thumb wraps over the middle finger, or for the coin flick tucks under the curled index finger.
		const int32 IndexMid = Bone(TEXT("index_02"));
		const FVector Target = bFlick[Side] && IndexMid != INDEX_NONE ? (At(IndexK) + At(IndexMid)) * 0.5 : At(MiddleMid);
		for (int32 J = 0; J < 3; ++J)
		{
			const int32 B = Bone(FString::Printf(TEXT("thumb_0%d"), J + 1));
			const int32 Next = J < 2 ? Bone(FString::Printf(TEXT("thumb_0%d"), J + 2)) : INDEX_NONE;
			if (B == INDEX_NONE) { continue; }
			// The last joint has no child bone; its direction is the previous segment's.
			const FVector Seg = J < 2 ? (At(Next) - At(B)).GetSafeNormal() : (At(B) - At(Bone(TEXT("thumb_02")))).GetSafeNormal();
			const FQuat Q = FQuat::FindBetweenNormals(Seg, (Target - At(B)).GetSafeNormal());
			FVector Axis; double Angle;
			Q.ToAxisAndAngle(Axis, Angle);
			if (!Axis.IsNearlyZero()) { Turn(B, Axis, Angle * PressureGripPose::ThumbShare[J] * Curl[Side]); }
		}
	}
}
