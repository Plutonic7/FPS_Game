// Player model (2026-12-19 Fordkeeper import): the body and first-person meshes must be skinned to the
// mannequin skeleton, or no animation reaches them (the first import came in as a rigid one-bone mesh).
// Run: UnrealEditor-Cmd Pressure.uproject -ExecCmds="Automation RunTests Pressure.Character.Model;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "PressureCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ModelFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* MannequinSkeleton = TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin");

	/** The mesh a soft-pointer setting on the character's defaults points at (read by name, so it can stay protected). */
	FSoftObjectPath CharacterSetting(const TCHAR* Name)
	{
		const FSoftObjectProperty* Prop = FindFProperty<FSoftObjectProperty>(APressureCharacter::StaticClass(), Name);
		return Prop ? Prop->GetPropertyValue_InContainer(GetDefault<APressureCharacter>()).ToSoftObjectPath() : FSoftObjectPath();
	}

	/** A player model has to load, use SK_Mannequin and carry its bones (hands included) so every clip plays on it. */
	void CheckPlayerModel(FAutomationTestBase& Test, const FString& What, const FSoftObjectPath& Path)
	{
		USkeletalMesh* Mesh = Cast<USkeletalMesh>(Path.TryLoad());
		if (!Test.TestNotNull(What + TEXT(" loads (") + Path.ToString() + TEXT(")"), Mesh))
		{
			return;
		}
		const USkeleton* Skeleton = Mesh->GetSkeleton();
		Test.TestTrue(What + TEXT(" uses SK_Mannequin"), Skeleton && Skeleton->GetPathName() == MannequinSkeleton);
		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		Test.TestTrue(What + TEXT(" has the mannequin's bones (got ") + FString::FromInt(Ref.GetNum()) + TEXT(")"), Ref.GetNum() >= 88);
		for (const TCHAR* Bone : { TEXT("pelvis"), TEXT("head"), TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l") })
		{
			Test.TestTrue(What + TEXT(" has bone ") + Bone, Ref.FindBoneIndex(Bone) != INDEX_NONE);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterModelSkinnedToMannequinTest, "Pressure.Character.Model.SkinnedToMannequin", ModelFlags)
bool FCharacterModelSkinnedToMannequinTest::RunTest(const FString&)
{
	CheckPlayerModel(*this, TEXT("BodyMesh"), CharacterSetting(TEXT("BodyMesh")));
	CheckPlayerModel(*this, TEXT("FirstPersonBodyMesh"), CharacterSetting(TEXT("FirstPersonBodyMesh")));
	return true;
}

#endif
