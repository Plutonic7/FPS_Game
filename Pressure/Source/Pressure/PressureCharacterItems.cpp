// PRESSURE - item models on the first-person arms, upgrades, and the one-time "inspect" animation.
// Design: docs/superpowers/specs/2026-12-09-upgrade-inspect-and-weapon-models-design.md
//
// - Arms (the first-person mesh) stay hidden except while an inspect plays or while you look down.
// - ApplyItemUpgrade is the hook the shop / Weapon Fusion will call. Levels replicate; the model swap,
//   arms and animation are cosmetic and owner-only.
// - The inspect clip plays on the first-person mesh only. The camera rides that mesh's head bone, so
//   for the clip's length the camera is held where it was (no jump when the clip's idle pose differs
//   from your running/jumping pose), then eases back onto the head.

#include "PressureCharacter.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "Pressure.h"
#include "PressureMovementComponent.h"

void APressureCharacter::InitItemComponents()
{
	ItemLevels.SetNum(static_cast<int32>(EPressureItem::Count));
	for (int32 i = 0; i < ItemLevels.Num(); ++i)
	{
		ItemLevels[i] = static_cast<uint8>(FPressureItemRules::StartLevel(static_cast<EPressureItem>(i)));
	}

	InspectLeftAnimation = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Pressure/Animations/A_Inspect_LeftHand.A_Inspect_LeftHand")));
	InspectRightAnimation = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Pressure/Animations/A_Inspect_RightHand.A_Inspect_RightHand")));

	auto MakeDevice = [this](const TCHAR* Name, FName Bone, const FTransform& Offset)
	{
		UStaticMeshComponent* Device = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Device->SetupAttachment(GetFirstPersonMesh(), Bone);
		Device->SetRelativeTransform(Offset);
		Device->SetOnlyOwnerSee(true);
		Device->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
		Device->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Device->SetCastShadow(false);
		Device->SetHiddenInGame(true);
		return Device;
	};
	GrappleDevice = MakeDevice(TEXT("Grapple Device"), GrappleBone, GrappleOffset);
	YoyoDevice = MakeDevice(TEXT("Yoyo Device"), YoyoBone, YoyoOffset);
}

void APressureCharacter::BeginPlayItems()
{
	auto LoadIfPresent = [](const TSoftObjectPtr<UAnimSequenceBase>& Soft) -> UAnimSequenceBase*
	{
		return FPackageName::DoesPackageExist(Soft.ToSoftObjectPath().GetLongPackageName()) ? Soft.LoadSynchronous() : nullptr;
	};
	LoadedInspectLeft = LoadIfPresent(InspectLeftAnimation);
	LoadedInspectRight = LoadIfPresent(InspectRightAnimation);

	// Re-apply placement (Blueprint/defaults may have changed the bones or offsets).
	GrappleDevice->AttachToComponent(GetFirstPersonMesh(), FAttachmentTransformRules::KeepRelativeTransform, GrappleBone);
	GrappleDevice->SetRelativeTransform(GrappleOffset);
	YoyoDevice->AttachToComponent(GetFirstPersonMesh(), FAttachmentTransformRules::KeepRelativeTransform, YoyoBone);
	YoyoDevice->SetRelativeTransform(YoyoOffset);

	// When the arms show, never draw your own face (the camera is inside it) or a second pair of legs
	// (the legs mesh already draws them).
	USkeletalMeshComponent* Arms = GetFirstPersonMesh();
	for (const TCHAR* Bone : { TEXT("head"), TEXT("thigh_l"), TEXT("thigh_r") })
	{
		if (Arms->GetBoneIndex(Bone) != INDEX_NONE)
		{
			Arms->HideBoneByName(Bone, EPhysBodyOp::PBO_None);
		}
	}

	CameraRestRelative = GetFirstPersonCameraComponent()->GetRelativeTransform();
	RefreshItemMeshes();
}

int32 APressureCharacter::GetItemLevel(EPressureItem Item) const
{
	const int32 Index = static_cast<int32>(Item);
	return ItemLevels.IsValidIndex(Index) ? ItemLevels[Index] : 0;
}

void APressureCharacter::ApplyItemUpgrade(EPressureItem Item, int32 NewLevel)
{
	if (!HasAuthority())
	{
		ServerApplyItemUpgrade(Item, NewLevel);
		return;
	}
	const int32 Index = static_cast<int32>(Item);
	if (!ItemLevels.IsValidIndex(Index))
	{
		return;
	}
	const int32 Old = ItemLevels[Index];
	const int32 New = FPressureItemRules::ClampLevel(NewLevel);
	ItemLevels[Index] = static_cast<uint8>(New);
	// OnRep doesn't run on the server, so a listen-server host handles its own change here.
	HandleItemLevelChanged(Item, Old, New);
}

void APressureCharacter::ServerApplyItemUpgrade_Implementation(EPressureItem Item, int32 NewLevel)
{
	ApplyItemUpgrade(Item, NewLevel);
}

void APressureCharacter::OnRep_ItemLevels(const TArray<uint8>& OldLevels)
{
	for (int32 i = 0; i < ItemLevels.Num(); ++i)
	{
		// The first replication has no old values: treat them as unchanged (no inspect on spawn).
		const int32 Old = OldLevels.IsValidIndex(i) ? OldLevels[i] : ItemLevels[i];
		if (Old != ItemLevels[i])
		{
			HandleItemLevelChanged(static_cast<EPressureItem>(i), Old, ItemLevels[i]);
		}
	}
	RefreshItemMeshes();
}

void APressureCharacter::HandleItemLevelChanged(EPressureItem Item, int32 OldLevel, int32 NewLevel)
{
	RefreshItemMeshes();
	if (IsLocallyControlled() && FPressureItemRules::ShouldInspect(OldLevel, NewLevel))
	{
		PlayInspect(FPressureItemRules::InspectHand(Item)); // restarts if one is already playing
	}
}

UStaticMeshComponent* APressureCharacter::DeviceFor(EPressureItem Item) const
{
	switch (Item)
	{
	case EPressureItem::Grapple: return GrappleDevice;
	case EPressureItem::Yoyo:    return YoyoDevice;
	default:                     return nullptr;
	}
}

void APressureCharacter::RefreshItemMeshes()
{
	for (int32 i = 0; i < static_cast<int32>(EPressureItem::Count); ++i)
	{
		const EPressureItem Item = static_cast<EPressureItem>(i);
		UStaticMeshComponent* Device = DeviceFor(Item);
		if (!Device)
		{
			continue;
		}
		const FString Path = FPressureItemRules::MeshPath(Item, GetItemLevel(Item));
		UStaticMesh* ItemMesh = nullptr;
		if (!Path.IsEmpty() && FPackageName::DoesPackageExist(FSoftObjectPath(Path).GetLongPackageName()))
		{
			ItemMesh = LoadObject<UStaticMesh>(nullptr, *Path);
		}
		Device->SetStaticMesh(ItemMesh);
		Device->SetHiddenInGame(!bArmsShown || ItemMesh == nullptr);
	}
}

void APressureCharacter::PlayInspect(EPressureHand Hand)
{
	UAnimSequenceBase* Clip = Hand == EPressureHand::Left ? LoadedInspectLeft.Get() : LoadedInspectRight.Get();
	UWorld* World = GetWorld();
	if (!Clip || !World)
	{
		UE_LOG(LogPressure, Warning, TEXT("Inspect: clip for the %s hand is missing"), Hand == EPressureHand::Left ? TEXT("left") : TEXT("right"));
		return;
	}
	// Hold the camera where it is for the whole clip (keeps world placement, stops following the head bone).
	UCameraComponent* Camera = GetFirstPersonCameraComponent();
	if (!IsInspecting())
	{
		Camera->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::KeepWorldTransform);
	}
	GetFirstPersonMesh()->PlayAnimation(Clip, false);
	InspectEndTime = World->GetTimeSeconds() + Clip->GetPlayLength();
	CameraReturnAlpha = 1.f;
}

void APressureCharacter::StopInspect()
{
	if (!IsInspecting())
	{
		return;
	}
	InspectEndTime = -1.f;
	GetFirstPersonMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);

	// Back onto the head bone, easing from where the camera was held.
	UCameraComponent* Camera = GetFirstPersonCameraComponent();
	const FVector HeldWorld = Camera->GetComponentLocation();
	Camera->AttachToComponent(GetFirstPersonMesh(), FAttachmentTransformRules::KeepRelativeTransform, TEXT("head"));
	Camera->SetRelativeTransform(CameraRestRelative);
	CameraReturnFrom = Camera->GetComponentTransform().InverseTransformPosition(HeldWorld); // offset in camera space
	CameraReturnAlpha = 0.f;
	Camera->AddLocalOffset(CameraReturnFrom);
}

void APressureCharacter::TickItems(float DeltaSeconds)
{
	if (!IsLocallyControlled())
	{
		return;
	}
	const UWorld* World = GetWorld();
	if (IsInspecting())
	{
		// Firing the grapple, dashing or mantling cancels the inspect; you're never locked out.
		const UPressureMovementComponent* Move = GetPressureMovement();
		const bool bAction = Move && (Move->IsGrappling() || Move->IsDashing() || Move->IsMantling());
		if (bAction || (World && World->GetTimeSeconds() >= InspectEndTime))
		{
			StopInspect();
		}
	}

	// Ease the camera back onto the head bone after an inspect.
	if (CameraReturnAlpha < 1.f)
	{
		const float Step = InspectCameraReturnTime > 0.f ? DeltaSeconds / InspectCameraReturnTime : 1.f;
		const float NewAlpha = FMath::Min(1.f, CameraReturnAlpha + Step);
		UCameraComponent* Camera = GetFirstPersonCameraComponent();
		const FVector Remaining = CameraReturnFrom * (1.f - NewAlpha);
		Camera->SetRelativeTransform(CameraRestRelative);
		Camera->AddLocalOffset(Remaining);
		CameraReturnAlpha = NewAlpha;
	}

	const float Pitch = GetControlRotation().Pitch;
	const bool bShow = FPressureItemRules::ShouldShowArms(IsInspecting(), Pitch, ArmsLookDownPitch);
	if (bShow != bArmsShown)
	{
		bArmsShown = bShow;
		GetFirstPersonMesh()->SetHiddenInGame(!bShow);
		RefreshItemMeshes();
	}
}

void APressureCharacter::BindDebugItemKeys(UInputComponent* PlayerInputComponent)
{
#if !UE_BUILD_SHIPPING
	// Test keys until the shop / Weapon Fusion exist: F6 upgrades the grapple, F7 the yoyo (3 wraps to 1).
	PlayerInputComponent->BindKey(EKeys::F6, IE_Pressed, this, &APressureCharacter::DebugUpgradeGrapple);
	PlayerInputComponent->BindKey(EKeys::F7, IE_Pressed, this, &APressureCharacter::DebugUpgradeYoyo);
#endif
}

void APressureCharacter::DebugUpgradeGrapple()
{
	ApplyItemUpgrade(EPressureItem::Grapple, FPressureItemRules::NextDebugLevel(GetItemLevel(EPressureItem::Grapple)));
}

void APressureCharacter::DebugUpgradeYoyo()
{
	ApplyItemUpgrade(EPressureItem::Yoyo, FPressureItemRules::NextDebugLevel(GetItemLevel(EPressureItem::Yoyo)));
}
