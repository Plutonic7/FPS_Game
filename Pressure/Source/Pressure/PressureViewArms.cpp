#include "PressureViewArms.h"
#include "Engine/SkinnedAsset.h"
#include "ReferenceSkeleton.h"

void UPressureViewArms::Refresh()
{
	SetHiddenInGame(!bFullBody && !bHolding);
	// Arms only: hide the head and legs. Hiding a bone hides everything below it, so the torso stays (it is below the view).
	for (const TCHAR* Bone : { TEXT("head"), TEXT("neck_01"), TEXT("thigh_l"), TEXT("thigh_r") })
	{
		if (bFullBody) { UnHideBoneByName(Bone); } else { HideBoneByName(Bone, PBO_None); }
	}
}

void UPressureViewArms::FinalizeBoneTransform()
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
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (!bReach[Side]) { continue; }
				const bool bRight = Side == 1;
				const int32 Upper = GetBoneIndex(bRight ? TEXT("upperarm_r") : TEXT("upperarm_l"));
				const int32 Lower = GetBoneIndex(bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
				const int32 Hand = GetBoneIndex(bRight ? TEXT("hand_r") : TEXT("hand_l"));
				if (Upper == INDEX_NONE || Lower == INDEX_NONE || Hand == INDEX_NONE) { continue; }
				const FVector U = Space[Upper].GetLocation();
				const double A = (Space[Lower].GetLocation() - U).Size();
				const double B = (Space[Hand].GetLocation() - Space[Lower].GetLocation()).Size();
				const FVector Fist = GetComponentTransform().InverseTransformPosition(ReachTarget[Side]);
				const FVector Toward = (Fist - U).GetSafeNormal();
				const FVector Wrist = Fist - Toward * GripBack;
				const FVector Reach = Wrist - U;
				const double D = FMath::Clamp(Reach.Size(), FMath::Abs(A - B) + 0.5, A + B - 0.5);
				const FVector Dir = Reach.GetSafeNormal();
				// The elbow hangs below and out to the side of the line from the shoulder to the wrist.
				const FVector Pole = ToActor.InverseTransformVectorNoScale(FVector(-0.2, bRight ? 0.7 : -0.7, -1.0));
				const FVector Bend = (Pole - Dir * FVector::DotProduct(Pole, Dir)).GetSafeNormal();
				const double Along = (A * A + D * D - B * B) / (2.0 * D);
				const double Out = FMath::Sqrt(FMath::Max(A * A - Along * Along, 0.0));
				const FVector Elbow = U + Dir * Along + Bend * Out;
				Point(Upper, Lower, (Elbow - U).GetSafeNormal());
				Point(Lower, Hand, (U + Dir * D - Space[Lower].GetLocation()).GetSafeNormal());
				// Out of reach: the hand carries on to the target and the forearm skin stretches to meet it. The hand is drawn a little small so it
				// does not fill the view.
				const FVector Gap = Dir * static_cast<float>(Reach.Size() - D);
				Space[Hand].AddToTranslation(Gap);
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
	Super::FinalizeBoneTransform();
}
