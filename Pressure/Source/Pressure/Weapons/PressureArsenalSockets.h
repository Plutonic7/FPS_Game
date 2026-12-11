// PRESSURE - where arsenal parts mount on the mannequin. The art plan adds these sockets; until then the bones.

#pragma once

#include "Components/SkeletalMeshComponent.h"

namespace PressureSockets
{
	inline const FName ArmModule(TEXT("arm_module_r"));
	inline const FName BackBlade(TEXT("back_blade"));
	inline const FName SpineSpool(TEXT("spine_spool"));

	inline FName OrBone(const USkeletalMeshComponent* Mesh, FName Socket, const TCHAR* Bone)
	{
		return Mesh && Mesh->DoesSocketExist(Socket) ? Socket : FName(Bone);
	}
}
