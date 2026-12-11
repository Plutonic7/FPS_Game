// PRESSURE - your class loadout (carried from the ship into the match), punches and the yoyo throw.
//
// - On the ship you start with nothing; stations hand things out (Weapons/PressureStation.cpp).
// - Your own machine remembers what you wear on the ship and asks the server for it again in the match.
// - Attacks are what you see only: no damage yet (STAGGER combat isn't built), and other players
//   don't see items (no third-person sockets).

#include "PressureCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "Weapons/PressureArsenalComponent.h"
#include "Weapons/PressureHarpoonComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Misc/PackageName.h"
#include "PressureMovementComponent.h"
#include "PressureShip.h"
#include "PressureShipSession.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "PressureHUD.h"
#include "Weapons/PressureStation.h"

namespace
{
	constexpr float RespawnDelay = 3.f;
	constexpr float YoyoReachDistance = 450.f; // cm of string
	constexpr float YoyoFlightScale = 2.f;     // the model is hand-sized; bigger in flight so it reads
	constexpr float YoyoSpinDegPerSec = 2200.f;
	constexpr float YoyoStringThickness = 0.5f;
	constexpr float LoadoutRequestWindow = 10.f; // seconds after spawn the server accepts a carried loadout
}

void APressureCharacter::BeginPlayWeapons()
{
	auto LoadIfPresent = [](const TCHAR* Package) -> UAnimSequenceBase*
	{
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UAnimSequenceBase>(nullptr, Package) : nullptr;
	};
	LoadedPunches = {
		LoadIfPresent(TEXT("/Game/Pressure/Animations/A_Punch")),
		LoadIfPresent(TEXT("/Game/Pressure/Animations/A_PunchLeft")),
		LoadIfPresent(TEXT("/Game/Pressure/Animations/A_PunchOverhead")) };
	LoadedYoyoThrow = LoadIfPresent(TEXT("/Game/Pressure/Animations/A_YoyoThrow"));
}

void APressureCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// Everyone wakes up on the ship with their fists and nothing else.
	if (GetWorld()->GetAuthGameMode<APressureShipGameMode>())
	{
		SetLoadoutClass(EPressureClass::None);
	}
}

void APressureCharacter::SetLoadoutClass(EPressureClass NewClass)
{
	if (!HasAuthority() || NewClass >= EPressureClass::Count)
	{
		return;
	}
	LoadoutClass = NewClass;
	OnRep_LoadoutClass();
	const FPressureClassKit& Kit = FPressureLoadoutRules::Kit(NewClass);
	ApplyItemUpgrade(EPressureItem::Grapple, Kit.GrappleLevel);
	ApplyItemUpgrade(EPressureItem::Yoyo, Kit.YoyoLevel);
}

void APressureCharacter::OnRep_LoadoutClass()
{
	// Runs on the server and the owner, so predicted dashes match.
	UPressureMovementComponent* Move = GetPressureMovement();
	if (!Move)
	{
		return;
	}
	const UPressureMovementComponent* Standard = CastChecked<UPressureMovementComponent>(Move->GetArchetype());
	const FPressureClassKit& Kit = FPressureLoadoutRules::Kit(LoadoutClass);
	Move->DashMaxCharges = Kit.DashCharges;
	Move->DashSpeed = Standard->DashSpeed * Kit.DashSpeedScale;
	Move->DashDuration = Kit.DashDuration;
	ApplyClassLook();
}

void APressureCharacter::ApplyClassLook()
{
	// The same suit materials the class bay mannequins wear (Scripts/build_ship_hub.py).
	static const TCHAR* Suits[] = { nullptr, TEXT("M_SH_SuitVesper"), TEXT("M_SH_SuitLoom"), TEXT("M_SH_SuitBrace") };
	static_assert(UE_ARRAY_COUNT(Suits) == static_cast<int32>(EPressureClass::Count), "one suit per class");
	const TCHAR* Suit = LoadoutClass < EPressureClass::Count ? Suits[static_cast<int32>(LoadoutClass)] : nullptr;
	UMaterialInterface* Material = nullptr;
	if (Suit)
	{
		Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Pressure/Ship/%s.%s"), Suit, Suit));
	}

	const APressureCharacter* Defaults = GetClass()->GetDefaultObject<APressureCharacter>();
	auto Dress = [Material](USkeletalMeshComponent* Target, const USkeletalMeshComponent* Default)
	{
		for (int32 i = 0; Target && i < Target->GetNumMaterials(); ++i)
		{
			// No class: back to whatever the character Blueprint gave this mesh (null = the asset's own).
			Target->SetMaterial(i, Material ? Material
				: (Default && Default->OverrideMaterials.IsValidIndex(i) ? Default->OverrideMaterials[i].Get() : nullptr));
		}
	};
	Dress(GetMesh(), Defaults->GetMesh());
	Dress(GetFirstPersonMesh(), Defaults->GetFirstPersonMesh());
	if (bLegsSetUp)
	{
		Dress(LegsMesh, Defaults->GetMesh());
	}
}

void APressureCharacter::ServerRestoreLoadout_Implementation(EPressureClass Class, uint8 GrappleLevel, uint8 YoyoLevel)
{
	// Once, right after spawning, and only level 1: the ship hands out nothing better.
	if (bLoadoutRestored || GetGameTimeSinceCreation() > LoadoutRequestWindow || GetWorld()->GetAuthGameMode<APressureShipGameMode>())
	{
		return;
	}
	bLoadoutRestored = true;
	SetLoadoutClass(Class);
	ApplyItemUpgrade(EPressureItem::Grapple, FMath::Min<int32>(GrappleLevel, 1));
	ApplyItemUpgrade(EPressureItem::Yoyo, FMath::Min<int32>(YoyoLevel, 1));
}

void APressureCharacter::SyncLoadout()
{
	UPressureShipSession* Session = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPressureShipSession>() : nullptr;
	if (!Session)
	{
		return;
	}
	if (!bLoadoutSyncStarted)
	{
		bLoadoutSyncStarted = true;
		bOnShip = static_cast<bool>(TActorIterator<APressureLaunchTable>(GetWorld()));
		// A map opened directly (gym, reactor) has nothing saved and keeps the default grapple.
		if (!bOnShip && Session->bHasLoadout)
		{
			ServerRestoreLoadout(Session->Class, Session->GrappleLevel, Session->YoyoLevel);
		}
	}
	if (bOnShip)
	{
		Session->bHasLoadout = true;
		Session->Class = LoadoutClass;
		Session->GrappleLevel = static_cast<uint8>(GetItemLevel(EPressureItem::Grapple));
		Session->YoyoLevel = static_cast<uint8>(GetItemLevel(EPressureItem::Yoyo));
	}
}

// ---------------------------------------------------------------- attacks

void APressureCharacter::AttackPressed()
{
	Arsenal->FirePressed();
}

void APressureCharacter::AttackReleased()
{
	Arsenal->FireReleased();
}

void APressureCharacter::SelectWeapon(int32 Slot)
{
	Arsenal->RequestSlot(static_cast<EPressureWeapon>(Slot));
}

void APressureCharacter::WeaponNext() { Arsenal->RequestCycle(1); }
void APressureCharacter::WeaponPrev() { Arsenal->RequestCycle(-1); }

void APressureCharacter::HarpoonPressed() { Harpoon->Throw(); }

// ---------------------------------------------------------------- harpoon reel and stagger

void APressureCharacter::ServerStartReel(APressureCharacter* Towards, float Speed)
{
	if (IsLocallyControlled())
	{
		GetPressureMovement()->StartReel(Towards, Speed);
		return;
	}
	PendingReel = Towards;
	PendingReelSpeed = Speed;
	ClientStartReel(Towards, Speed);
}

void APressureCharacter::ClientStartReel_Implementation(APressureCharacter* Towards, float Speed)
{
	if (Towards)
	{
		GetPressureMovement()->StartReel(Towards, Speed);
		ServerReelStarted();
	}
}

void APressureCharacter::ServerReelStarted_Implementation()
{
	if (PendingReel)
	{
		GetPressureMovement()->StartReel(PendingReel, PendingReelSpeed);
		PendingReel = nullptr;
	}
}

void APressureCharacter::ServerStopReel()
{
	PendingReel = nullptr;
	GetPressureMovement()->StopReel();
	if (!IsLocallyControlled())
	{
		ClientStopReel();
	}
}

void APressureCharacter::ClientStopReel_Implementation()
{
	GetPressureMovement()->StopReel();
}

void APressureCharacter::ApplyStagger(float Seconds)
{
	SetStaggeredFor(Seconds);
	if (!IsLocallyControlled())
	{
		ClientStagger(Seconds);
	}
}

void APressureCharacter::ClientStagger_Implementation(float Seconds)
{
	SetStaggeredFor(Seconds);
}

void APressureCharacter::SetStaggeredFor(float Seconds)
{
	GetPressureMovement()->SetStaggered(true);
	GetWorldTimerManager().SetTimer(StaggerTimer, FTimerDelegate::CreateWeakLambda(this,
		[this] { GetPressureMovement()->SetStaggered(false); }), Seconds, false);
}

bool APressureCharacter::IsStaggered() const
{
	return GetPressureMovement()->IsStaggered();
}

// ---------------------------------------------------------------- death

void APressureCharacter::Die()
{
	bDead = true;
	OnRep_Dead();
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, this, &APressureCharacter::Respawn, RespawnDelay, false);
}

void APressureCharacter::OnRep_Dead()
{
	if (!bDead)
	{
		return;
	}
	Arsenal->FireReleased();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (IsLocallyControlled())
	{
		bPunchQueued = false;
		EndYoyoThrow();
		DisableInput(Cast<APlayerController>(GetController()));
	}
	else
	{
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
		GetMesh()->SetSimulatePhysics(true);
	}
}

void APressureCharacter::Respawn()
{
	AController* MyController = GetController();
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	const EPressureClass Class = LoadoutClass;
	const int32 Grapple = GetItemLevel(EPressureItem::Grapple);
	if (!MyController || !GameMode)
	{
		Destroy();
		return;
	}
	MyController->UnPossess();
	Destroy();
	GameMode->RestartPlayer(MyController);
	if (APressureCharacter* Fresh = Cast<APressureCharacter>(MyController->GetPawn()))
	{
		Fresh->SetLoadoutClass(Class);
		Fresh->ApplyItemUpgrade(EPressureItem::Grapple, Grapple);
		Fresh->bLoadoutRestored = true; // or the loadout saved on the ship would overwrite this one
	}
}

void APressureCharacter::MeleePressed()
{
	if (bAttacking)
	{
		bPunchQueued = true; // pressing during a punch chains the next one
		return;
	}
	PlayPunch();
}

void APressureCharacter::PlayPunch()
{
	bPunchQueued = false;
	const float Now = GetWorld()->GetTimeSeconds();
	const int32 Punch = FPressureLoadoutRules::NextPunch(LastPunch, Now - PunchEndTime);
	if (!LoadedPunches.IsValidIndex(Punch) || !LoadedPunches[Punch])
	{
		return;
	}
	const float Rate = FPressureLoadoutRules::Kit(LoadoutClass).PunchRate;
	if (PlayArmClip(LoadedPunches[Punch], Rate, true))
	{
		LastPunch = Punch;
		PunchEndTime = Now + LoadedPunches[Punch]->GetPlayLength() / Rate;
		StrikeDummy(260.f, Punch);
	}
}

void APressureCharacter::StrikeDummy(float Range, int32 Punch)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	APressureHUD* HUD = PC ? PC->GetHUD<APressureHUD>() : nullptr;
	if (!HUD)
	{
		return;
	}
	for (TActorIterator<APressureStation> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - GetActorLocation();
		if (It->Kind != EPressureStationKind::Dummy || To.Size2D() > Range || FMath::Abs(To.Z) > 200.f
			|| FVector::DotProduct(To.GetSafeNormal2D(), GetControlRotation().Vector().GetSafeNormal2D()) < 0.5f)
		{
			continue;
		}
		if (Punch == INDEX_NONE)
		{
			HUD->NotifyStrike(EPressureMove::Yoyo, TEXT("YOYO"), false);
			return;
		}
		// Landing all three in order is the finisher.
		PunchesLanded = Punch == 0 ? 1 : (PunchesLanded == Punch ? Punch + 1 : 0);
		static const TCHAR* Names[] = { TEXT("RIGHT"), TEXT("LEFT"), TEXT("OVERHEAD") };
		HUD->NotifyStrike(EPressureMove::Punch, Names[Punch], PunchesLanded == 3);
		return;
	}
}

void APressureCharacter::ReloadPressed()
{
	if (!IsReloading() && YoyoAmmo < FPressureLoadoutRules::YoyoClip && GetItemLevel(EPressureItem::Yoyo) > 0)
	{
		ReloadEndTime = GetWorld()->GetTimeSeconds() + FPressureLoadoutRules::YoyoReload;
	}
}

void APressureCharacter::TickWeapons()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (IsReloading() && Now >= ReloadEndTime)
	{
		ReloadEndTime = -1.f;
		YoyoAmmo = FPressureLoadoutRules::YoyoClip;
	}
	if (YoyoAmmo <= 0 && !bAttacking)
	{
		ReloadPressed(); // empty: reload by itself once the last throw is back
	}
	if (bPunchQueued && !bAttacking)
	{
		PlayPunch();
	}
}

void APressureCharacter::DropPressed()
{
	if (GetItemLevel(EPressureItem::Yoyo) > 0)
	{
		ServerDropWeapon();
	}
}

void APressureCharacter::ServerDropWeapon_Implementation()
{
	const int32 Level = GetItemLevel(EPressureItem::Yoyo);
	if (Level <= 0)
	{
		return;
	}
	// A step ahead of you (short of any wall), then down to the floor.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PressureDrop), false, this);
	const FVector From = GetActorLocation();
	FVector Spot = From + GetActorForwardVector() * 130.f;
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, From, Spot, ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint - GetActorForwardVector() * 25.f;
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, Spot, Spot - FVector(0.f, 0.f, 2000.f), ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint;
	}
	if (APressurePickup* Pickup = GetWorld()->SpawnActor<APressurePickup>(Spot, GetActorRotation()))
	{
		Pickup->SetItem(EPressureItem::Yoyo, Level);
		ApplyItemUpgrade(EPressureItem::Yoyo, 0);
	}
}

void APressureCharacter::TickYoyoThrow(float DeltaSeconds)
{
	if (YoyoThrowStart < 0.f)
	{
		return;
	}
	const float Elapsed = GetWorld()->GetTimeSeconds() - YoyoThrowStart;
	const float Alpha = FPressureLoadoutRules::YoyoReachAlpha(Elapsed);
	if (Alpha <= 0.f)
	{
		if (Elapsed >= FPressureLoadoutRules::YoyoCatch)
		{
			EndYoyoThrow();
		}
		return;
	}
	const FVector Hand = GetFirstPersonMesh()->GetSocketTransform(YoyoBone).TransformPosition(YoyoOffset.GetLocation());
	const FRotator View = GetControlRotation();
	// The end point sits on your crosshair line, so the yoyo drifts from your hand to where you aim.
	const FVector Aim = GetFirstPersonCameraComponent()->GetComponentLocation() + View.Vector() * YoyoReachDistance;
	const FVector End = FMath::Lerp(Hand, Aim, Alpha);

	// shortcut: no wall check and drawn as first-person (over walls); trace and draw in world space once it can hit things.
	if (!YoyoDevice->IsUsingAbsoluteLocation())
	{
		YoyoDevice->SetAbsolute(true, true, true);
		YoyoDevice->SetWorldScale3D(FVector(YoyoFlightScale));
	}
	YoyoSpin += YoyoSpinDegPerSec * DeltaSeconds;
	YoyoDevice->SetWorldLocationAndRotation(End, FQuat(View) * FQuat(FVector::RightVector, FMath::DegreesToRadians(YoyoSpin)));

	const FVector Line = End - Hand;
	YoyoString->SetHiddenInGame(false);
	YoyoString->SetWorldLocationAndRotation(Hand + Line * 0.5f, FRotationMatrix::MakeFromZ(Line.GetSafeNormal()).ToQuat());
	YoyoString->SetWorldScale3D(FVector(YoyoStringThickness / 100.f, YoyoStringThickness / 100.f, Line.Size() / 100.f));
}

void APressureCharacter::EndYoyoThrow()
{
	if (YoyoThrowStart < 0.f)
	{
		return;
	}
	YoyoThrowStart = -1.f;
	YoyoString->SetHiddenInGame(true);
	YoyoDevice->SetAbsolute(false, false, false);
	YoyoDevice->SetRelativeTransform(YoyoOffset);
}
