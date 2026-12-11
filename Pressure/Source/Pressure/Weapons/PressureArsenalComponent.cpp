// PRESSURE - the arm arsenal: switching, firing (server side hits), charges, placeholder visuals.

#include "PressureArsenalComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Net/UnrealNetwork.h"
#include "PressureCharacter.h"
#include "PressureHUD.h"
#include "Weapons/PressureArsenalSockets.h"
#include "Weapons/PressureBlood.h"
#include "Weapons/PressureProjectile.h"

namespace
{
	constexpr int32 StylishRank = 4; // "S"
	constexpr float SawRadius = 45.f;
	constexpr float HeadHeight = 40.f; // cm below the top of the capsule that counts as a headshot
	// Placeholder block per weapon (cm: length, width, height), so you can tell them apart until the art exists.
	const FVector BlockSizes[] = { {26, 3, 18}, {34, 7, 7}, {30, 14, 9}, {38, 18, 10}, {30, 12, 16}, {48, 14, 14}, {60, 8, 6} };
	static_assert(UE_ARRAY_COUNT(BlockSizes) == static_cast<int32>(EPressureWeapon::Count), "one block per weapon");

	FString AssetPath(EPressureWeapon W, const TCHAR* Prefix, const TCHAR* Suffix)
	{
		const FString Name = StaticEnum<EPressureWeapon>()->GetNameStringByValue(static_cast<int64>(W));
		return FString::Printf(TEXT("/Game/Pressure/Arsenal/%s/%s%s%s"), *Name, Prefix, *Name, Suffix);
	}
}

UPressureArsenalComponent::UPressureArsenalComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

APressureCharacter* UPressureArsenalComponent::Character() const
{
	return Cast<APressureCharacter>(GetOwner());
}

void UPressureArsenalComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UPressureArsenalComponent, Current, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(UPressureArsenalComponent, RepCharges, COND_OwnerOnly);
}

void UPressureArsenalComponent::BeginPlay()
{
	Super::BeginPlay();
	APressureCharacter* Owner = Character();
	if (!Owner)
	{
		return;
	}
	if (Owner->HasAuthority())
	{
		SendCharges();
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto MakeBlock = [&](USceneComponent* Parent, FName Socket)
	{
		UStaticMeshComponent* Block = NewObject<UStaticMeshComponent>(Owner);
		Block->SetStaticMesh(Cube);
		Block->SetCollisionProfileName(TEXT("NoCollision"));
		Block->SetCastShadow(false);
		Block->SetupAttachment(Parent, Socket);
		Block->RegisterComponent();
		return Block;
	};
	USkeletalMeshComponent* Body = Owner->GetMesh();
	const FName Arm = PressureSockets::OrBone(Body, PressureSockets::ArmModule, TEXT("lowerarm_r"));
	// The first-person arms are hidden except during inspects, so your own placeholder rides the camera.
	ViewBlock = MakeBlock(Owner->GetFirstPersonCameraComponent(), NAME_None);
	ViewBlock->SetOnlyOwnerSee(true);
	ViewBlock->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	BodyBlock = MakeBlock(Body, Arm);
	BodyBlock->SetOwnerNoSee(true);
	BodyModule = NewObject<USkeletalMeshComponent>(Owner);
	BodyModule->SetCollisionProfileName(TEXT("NoCollision"));
	BodyModule->SetOwnerNoSee(true);
	BodyModule->SetupAttachment(Body, Arm);
	BodyModule->RegisterComponent();
	ShowWeapon();
}

void UPressureArsenalComponent::ShowWeapon()
{
	if (!BodyModule)
	{
		return;
	}
	const FString MeshPath = AssetPath(Switch.Weapon, TEXT("SK_"), TEXT(""));
	USkeletalMesh* Module = FPackageName::DoesPackageExist(MeshPath) ? LoadObject<USkeletalMesh>(nullptr, *MeshPath) : nullptr;
	BodyModule->SetSkeletalMesh(Module);
	BodyBlock->SetVisibility(!Module);
	const FString Deploy = AssetPath(Switch.Weapon, TEXT("A_"), TEXT("_Deploy"));
	if (UAnimSequenceBase* Clip = Module && FPackageName::DoesPackageExist(Deploy) ? LoadObject<UAnimSequenceBase>(nullptr, *Deploy) : nullptr)
	{
		BodyModule->PlayAnimation(Clip, false);
		BodyModule->SetPlayRate(Clip->GetPlayLength() / FPressureArsenalRules::SwitchTime);
	}
}

void UPressureArsenalComponent::MulticastFired_Implementation(EPressureWeapon W)
{
	const FString Path = AssetPath(W, TEXT("A_"), TEXT("_Fire"));
	if (BodyModule && BodyModule->GetSkeletalMeshAsset() && FPackageName::DoesPackageExist(Path))
	{
		if (UAnimSequenceBase* Clip = LoadObject<UAnimSequenceBase>(nullptr, *Path))
		{
			BodyModule->PlayAnimation(Clip, false);
		}
	}
}

float UPressureArsenalComponent::GetSwitchAlpha() const
{
	return GetWorld() ? FMath::Clamp((GetWorld()->GetTimeSeconds() - Switch.StartTime) / FPressureArsenalRules::SwitchTime, 0.f, 1.f) : 1.f;
}

void UPressureArsenalComponent::RequestSlot(EPressureWeapon W)
{
	if (W >= EPressureWeapon::Count || W == Switch.Weapon)
	{
		return;
	}
	Switch.Start(W, GetWorld()->GetTimeSeconds());
	ShowWeapon();
	if (GetOwner()->HasAuthority())
	{
		Current = W;
	}
	else
	{
		ServerSetSlot(W);
	}
}

void UPressureArsenalComponent::ServerSetSlot_Implementation(EPressureWeapon W)
{
	if (W < EPressureWeapon::Count)
	{
		Current = W;
		OnRep_Current();
	}
}

void UPressureArsenalComponent::OnRep_Current()
{
	if (Current != Switch.Weapon)
	{
		Switch.Start(Current, GetWorld()->GetTimeSeconds());
		ShowWeapon();
	}
}

void UPressureArsenalComponent::SendCharges()
{
	RepCharges.SetNum(static_cast<int32>(EPressureWeapon::Count));
	for (int32 i = 0; i < RepCharges.Num(); ++i)
	{
		RepCharges[i] = static_cast<uint8>(Charges.Get(static_cast<EPressureWeapon>(i)));
	}
}

void UPressureArsenalComponent::OnRep_Charges()
{
	for (int32 i = 0; i < RepCharges.Num() && i < static_cast<int32>(EPressureWeapon::Count); ++i)
	{
		Charges.Set(static_cast<EPressureWeapon>(i), RepCharges[i]);
	}
}

void UPressureArsenalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APressureCharacter* Owner = Character();
	if (!Owner)
	{
		return;
	}
	if (ViewBlock)
	{
		const FVector Scale = BlockSizes[static_cast<int32>(Switch.Weapon)] / 100.f * GetSwitchAlpha();
		ViewBlock->SetRelativeLocation(FVector(55.f, 24.f, -22.f));
		ViewBlock->SetRelativeScale3D(Scale);
		BodyBlock->SetWorldScale3D(Scale);
		ViewBlock->SetHiddenInGame(Owner->IsDead() || !Owner->IsLocallyControlled());
	}
	if (!Owner->IsLocallyControlled() || Owner->IsDead())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(Switch.Weapon);
	if (Switch.bChargeUpPending)
	{
		if (Now >= ChargeUpEnd)
		{
			Switch.bChargeUpPending = false;
			Shoot();
		}
		return;
	}
	if (!bTriggerHeld || !Switch.CanFire(Now) || Now < NextShot[static_cast<int32>(Switch.Weapon)]
		|| (Spec.MaxCharges > 0 && Charges.Get(Switch.Weapon) <= 0))
	{
		return;
	}
	if (Spec.ChargeUpTime > 0.f)
	{
		Switch.bChargeUpPending = true;
		ChargeUpEnd = Now + Spec.ChargeUpTime;
		return;
	}
	Shoot();
}

void UPressureArsenalComponent::Shoot()
{
	APressureCharacter* Owner = Character();
	NextShot[static_cast<int32>(Switch.Weapon)] = GetWorld()->GetTimeSeconds() + FPressureArsenalRules::Spec(Switch.Weapon).Interval;
	const APlayerController* PC = Cast<APlayerController>(Owner->GetController());
	const APressureHUD* HUD = PC ? PC->GetHUD<APressureHUD>() : nullptr;
	ServerFire(Owner->GetControlRotation().Vector(), Switch.Weapon, FMath::Rand(), HUD && HUD->GetStyleRank() >= StylishRank);
}

void UPressureArsenalComponent::ServerFire_Implementation(FVector_NetQuantizeNormal Dir, EPressureWeapon W, int32 Seed, bool bStylish)
{
	APressureCharacter* Owner = Character();
	if (!Owner || Owner->IsDead() || W >= EPressureWeapon::Count || W != Current)
	{
		return;
	}
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(W);
	if (!FPressureArsenalRules::TakeShot(ServerNextShot[static_cast<int32>(W)], GetWorld()->GetTimeSeconds(), Spec.Interval)
		|| !Charges.TrySpend(W))
	{
		return;
	}
	SendCharges();
	MulticastFired(W);
	const FVector Origin = Owner->GetPawnViewLocation();
	const FVector Aim = FVector(Dir).GetSafeNormal();
	if (Spec.Mode == EPressureFireMode::Hitscan)
	{
		ServerHitscan(Origin, Aim, W, Seed, bStylish);
	}
	else if (Spec.Mode == EPressureFireMode::Projectile)
	{
		const FVector Out = Spec.SpreadDeg > 0.f ? FRandomStream(Seed).VRandCone(Aim, FMath::DegreesToRadians(Spec.SpreadDeg)) : Aim;
		if (APressureProjectile* Shot = GetWorld()->SpawnActor<APressureProjectile>(Origin, Out.Rotation()))
		{
			Shot->Init(W, Owner->GetController(), bStylish);
		}
	}
	else if (Spec.Mode == EPressureFireMode::Melee)
	{
		ServerSaw(Origin, Aim, bStylish);
	}
}

void UPressureArsenalComponent::ServerHitscan(const FVector& Origin, const FVector& Dir, EPressureWeapon W, int32 Seed, bool bStylish)
{
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(W);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PressureShot), false, GetOwner());
	FRandomStream Random(Seed);

	// Pellets are added up per victim, so one trigger pull is one hit.
	struct FTally { AActor* Victim; float Damage; bool bHead; FHitResult Hit; FVector Dir; };
	TArray<FTally, TInlineAllocator<4>> Tallies;
	for (int32 Pellet = 0; Pellet < Spec.Pellets; ++Pellet)
	{
		const FVector Aim = Spec.SpreadDeg > 0.f ? Random.VRandCone(Dir, FMath::DegreesToRadians(Spec.SpreadDeg)) : Dir;
		FVector End = Origin + Aim * Spec.Range;
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByChannel(Wall, Origin, End, ECC_Visibility, Params))
		{
			End = Wall.ImpactPoint;
		}
		TArray<FHitResult> Hits; // object query: every pawn along the line, nearest first
		GetWorld()->LineTraceMultiByObjectType(Hits, Origin, End, FCollisionObjectQueryParams(ECC_Pawn), Params);
		TArray<AActor*, TInlineAllocator<4>> Seen;
		for (const FHitResult& Hit : Hits)
		{
			AActor* Victim = Hit.GetActor();
			if (!Victim || Seen.Contains(Victim))
			{
				continue;
			}
			Seen.Add(Victim);
			// shortcut: head = the top of the capsule (server meshes may not be posed); trace the head bone once bodies exist.
			const ACharacter* Body = Cast<ACharacter>(Victim);
			const bool bHead = W == EPressureWeapon::HandCannon && Body
				&& Hit.ImpactPoint.Z > Body->GetActorLocation().Z + Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - HeadHeight;
			FTally* Tally = Tallies.FindByPredicate([Victim](const FTally& T) { return T.Victim == Victim; });
			if (!Tally)
			{
				Tally = &Tallies.Add_GetRef({ Victim, 0.f, false, Hit, Aim });
			}
			Tally->Damage += Spec.Damage * (bHead ? FPressureArsenalRules::HeadshotScale : 1.f);
			Tally->bHead |= bHead;
			if (!Spec.bPierces)
			{
				break;
			}
		}
	}
	for (const FTally& Tally : Tallies)
	{
		ServerDamage(Tally.Victim, Tally.Damage, Tally.Dir, Tally.Hit, Tally.bHead, W, bStylish);
	}
}

void UPressureArsenalComponent::ServerSaw(const FVector& Origin, const FVector& Dir, bool bStylish)
{
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(EPressureWeapon::Saw);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PressureSaw), false, GetOwner());
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Origin, Origin + Dir * Spec.Range, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(SawRadius), Params);
	TArray<AActor*, TInlineAllocator<4>> Seen;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Victim = Hit.GetActor();
		if (Victim && !Seen.Contains(Victim)
			&& !GetWorld()->LineTraceTestByChannel(Origin, Victim->GetActorLocation(), ECC_Visibility, Params))
		{
			Seen.Add(Victim);
			ServerDamage(Victim, Spec.Damage, Dir, Hit, false, EPressureWeapon::Saw, bStylish);
		}
	}
}

void UPressureArsenalComponent::ServerDamage(AActor* Victim, float Amount, const FVector& Dir, const FHitResult& Hit,
	bool bHeadshot, EPressureWeapon W, bool bStylish)
{
	APressureCharacter* Owner = Character();
	const APressureCharacter* Fighter = Cast<APressureCharacter>(Victim);
	if (Fighter && Fighter->IsDead())
	{
		return;
	}
	const float Before = Fighter ? Fighter->GetHealth() : Amount;
	const float Done = UGameplayStatics::ApplyPointDamage(Victim, Amount, Dir, Hit, Owner->GetController(), Owner, UDamageType::StaticClass());
	if (Done > 0.f)
	{
		MulticastBlood(Hit.ImpactPoint, -Dir, Done, Fighter && Fighter->IsDead());
		ServerReportHit(Victim, FMath::Min(Done, Before), Fighter && Fighter->IsDead(), bHeadshot, W, bStylish);
	}
}

void UPressureArsenalComponent::MulticastBlood_Implementation(FVector_NetQuantize Point, FVector_NetQuantizeNormal Normal, float Damage, bool bKill)
{
	APressureBlood::Spray(GetWorld(), Point, Normal, Damage, bKill);
}

void UPressureArsenalComponent::ServerReportHit(AActor* Victim, float Amount, bool bKill, bool bHeadshot, EPressureWeapon W, bool bStylish)
{
	Charges.AddDamage(Amount);
	if (bKill)
	{
		Charges.OnKill(bStylish, W == EPressureWeapon::Saw);
	}
	SendCharges();
	const ACharacter* Body = Cast<ACharacter>(Victim);
	ClientHit(bKill, bHeadshot, Body && Body->GetCharacterMovement()->IsFalling(), W);
}

void UPressureArsenalComponent::ClientHit_Implementation(bool bKill, bool bHeadshot, bool bAirborne, EPressureWeapon W)
{
	const APressureCharacter* Owner = Character();
	const APlayerController* PC = Owner ? Cast<APlayerController>(Owner->GetController()) : nullptr;
	APressureHUD* HUD = PC ? PC->GetHUD<APressureHUD>() : nullptr;
	if (!HUD)
	{
		return;
	}
	HUD->ShowHitMarker(bKill);
	if (bHeadshot) { HUD->AddStyleBonus(TEXT("HEADSHOT"), 40, false); }
	if (bAirborne && W != EPressureWeapon::Saw) { HUD->AddStyleBonus(TEXT("AIRSHOT"), 60, true); }
	if (W == EPressureWeapon::Railcannon) { HUD->AddStyleBonus(TEXT("RAILSHOT"), 30, false); }
	if (bKill) { HUD->AddStyleBonus(W == EPressureWeapon::Saw ? TEXT("SAW KILL") : TEXT("KILL"), 50, W == EPressureWeapon::Saw); }
}
