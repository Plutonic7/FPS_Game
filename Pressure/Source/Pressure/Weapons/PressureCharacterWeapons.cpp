// PRESSURE - your class loadout (carried from the ship into the match), punches, keys, death and the harpoon plumbing.
//
// - On the ship you start with nothing; stations hand things out (Weapons/PressureStation.cpp).
// - Your own machine remembers what you wear on the ship and asks the server for it again in the match.
// - Punches are what you see only (no damage); the guns live in PressureArsenalComponent.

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
#include "Weapons/PressureTarget.h"

namespace
{
	constexpr float RespawnDelay = 3.f;
	constexpr float ReelStopTimeout = 0.5f; // if the owner never answers, the server stops pulling anyway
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

void APressureCharacter::ServerRestoreLoadout_Implementation(EPressureClass Class, uint8 GrappleLevel)
{
	// Once, right after spawning, and only level 1: the ship hands out nothing better.
	if (bLoadoutRestored || GetGameTimeSinceCreation() > LoadoutRequestWindow || GetWorld()->GetAuthGameMode<APressureShipGameMode>())
	{
		return;
	}
	bLoadoutRestored = true;
	SetLoadoutClass(Class);
	ApplyItemUpgrade(EPressureItem::Grapple, FMath::Min<int32>(GrappleLevel, 1));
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
			ServerRestoreLoadout(Session->Class, Session->GrappleLevel);
		}
	}
	if (bOnShip)
	{
		Session->bHasLoadout = true;
		Session->Class = LoadoutClass;
		Session->GrappleLevel = static_cast<uint8>(GetItemLevel(EPressureItem::Grapple));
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
	GetWorldTimerManager().ClearTimer(ReelStopTimer);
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
	if (IsLocallyControlled() || !GetController())
	{
		GetPressureMovement()->StopReel();
		return;
	}
	// Owner first, like starting: stopping here at once would snap them back over the moves still in flight.
	ClientStopReel();
	GetWorldTimerManager().SetTimer(ReelStopTimer, FTimerDelegate::CreateWeakLambda(this,
		[this] { GetPressureMovement()->StopReel(); }), ReelStopTimeout, false);
}

void APressureCharacter::ClientStopReel_Implementation()
{
	GetPressureMovement()->StopReel();
	ServerReelStopped();
}

void APressureCharacter::ServerReelStopped_Implementation()
{
	GetWorldTimerManager().ClearTimer(ReelStopTimer);
	GetPressureMovement()->StopReel();
}

void APressureCharacter::ServerLaunch(const FVector& Velocity)
{
	if (IsLocallyControlled() || !GetController())
	{
		GetPressureMovement()->StopReel();
		LaunchCharacter(Velocity, true, true);
		return;
	}
	PendingLaunch = FVector(FVector_NetQuantize(Velocity));
	ClientLaunch(Velocity);
}

void APressureCharacter::ClientLaunch_Implementation(FVector_NetQuantize Velocity)
{
	GetPressureMovement()->StopReel();
	LaunchCharacter(Velocity, true, true);
	ServerLaunched();
}

void APressureCharacter::ServerLaunched_Implementation()
{
	if (PendingLaunch.IsSet())
	{
		GetPressureMovement()->StopReel(); // here, not earlier, so the reel ends on the same move as on their side
		LaunchCharacter(PendingLaunch.GetValue(), true, true);
		PendingLaunch.Reset();
	}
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
	for (TActorIterator<APressureTarget> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - GetActorLocation();
		if (To.Size2D() > Range || FMath::Abs(To.Z) > 200.f
			|| FVector::DotProduct(To.GetSafeNormal2D(), GetControlRotation().Vector().GetSafeNormal2D()) < 0.5f)
		{
			continue;
		}
		// Landing all three in order is the finisher.
		PunchesLanded = Punch == 0 ? 1 : (PunchesLanded == Punch ? Punch + 1 : 0);
		static const TCHAR* Names[] = { TEXT("RIGHT"), TEXT("LEFT"), TEXT("OVERHEAD") };
		HUD->NotifyStrike(EPressureMove::Punch, Names[Punch], PunchesLanded == 3);
		return;
	}
}

void APressureCharacter::TickWeapons()
{
	if (bPunchQueued && !bAttacking)
	{
		PlayPunch();
	}
}
