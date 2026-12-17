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
