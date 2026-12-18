// PRESSURE - your class loadout and six weapon slots, the shoto swing, keys, death and the harpoon plumbing.
//
// - On the ship you start with nothing; stations hand things out (Weapons/PressureStation.cpp).
// - Your own machine remembers what you wear on the ship and asks the server for it again in the match.
// - The swing animation is what you see only; hits are judged in PressureArsenalComponent.

#include "PressureCharacter.h"
#include "PressureHUD.h"
#include "Combat/PressureComboComponent.h"
#include "Combat/PressurePlayerState.h"
#include "Weapons/PressureWeaponPickup.h"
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
#include "PressureGameUserSettings.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float RespawnDelay = 3.f;
	constexpr float PickDelay = 10.f; // longer, to choose an earned weapon
	constexpr float ReelStopTimeout = 0.5f; // if the owner never answers, the server stops pulling anyway
	constexpr float LoadoutRequestWindow = 10.f; // seconds after spawn the server accepts a carried loadout
}

void APressureCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// One universal character (2026-12-11): everyone has the grapple, the standard dash and punch.
	if (GetItemLevel(EPressureItem::Grapple) < 1)
	{
		ApplyItemUpgrade(EPressureItem::Grapple, 1);
	}
	SetAdvanced(GetAdvanced()); // slots 1-4 from the loadout; the intermediates you earned come back with you
}

EPressureWeapon APressureCharacter::GetAdvanced() const
{
	return Arsenal->GetSlot(FPressureArsenalRules::NumSlots - 1);
}

void APressureCharacter::SetAdvanced(EPressureWeapon W)
{
	if (!HasAuthority())
	{
		return;
	}
	const APressurePlayerState* State = GetPlayerState<APressurePlayerState>();
	const EPressureWeapon Slots[FPressureArsenalRules::NumSlots] = { Loadout[0], Loadout[1], Loadout[2], Loadout[3],
		State ? State->Intermediate0 : EPressureWeapon::Count, State ? State->Intermediate1 : EPressureWeapon::Count, W };
	Arsenal->ServerSetSlots(Slots);
}

void APressureCharacter::ApplyLoadout(const EPressureWeapon (&NewLoadout)[FPressureLoadoutRules::LoadoutSize])
{
	if (!HasAuthority())
	{
		return;
	}
	for (int32 i = 0; i < FPressureLoadoutRules::LoadoutSize; ++i)
	{
		Loadout[i] = NewLoadout[i];
	}
	bPendingLoadout = false;
	SetAdvanced(GetAdvanced()); // a weapon you were holding that is gone: the arsenal switches to slot 1
}

void APressureCharacter::ServerSetLoadout_Implementation(const TArray<EPressureWeapon>& Weapons)
{
	EPressureWeapon Clean[FPressureLoadoutRules::LoadoutSize];
	FPressureLoadoutRules::FromArray(Weapons, Clean); // made-up or broken loadouts become the default
	const FPressureComboNet& State = Combo->Get();
	if (FPressureLoadoutRules::CanApplyNow(State.bTree, State.Rank))
	{
		ApplyLoadout(Clean);
		return;
	}
	for (int32 i = 0; i < FPressureLoadoutRules::LoadoutSize; ++i)
	{
		PendingLoadout[i] = Clean[i];
	}
	bPendingLoadout = true; // no swapping mid-fight: it waits until the combo ends (Tick) or your respawn
}

void APressureCharacter::SendSavedLoadout()
{
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!IsLocallyControlled() || !Settings)
	{
		return;
	}
	EPressureWeapon Saved[FPressureLoadoutRules::LoadoutSize];
	Settings->GetLoadout(Saved);
	ServerSetLoadout(TArray<EPressureWeapon>(Saved, FPressureLoadoutRules::LoadoutSize));
}

void APressureCharacter::ServerRestoreLoadout_Implementation(uint8 GrappleLevel)
{
	// Once, right after spawning, and only level 1: the ship hands out nothing better.
	if (bLoadoutRestored || GetGameTimeSinceCreation() > LoadoutRequestWindow || GetWorld()->GetAuthGameMode<APressureShipGameMode>())
	{
		return;
	}
	bLoadoutRestored = true;
	ApplyItemUpgrade(EPressureItem::Grapple, FMath::Min<int32>(GrappleLevel, 1));
}

void APressureCharacter::SyncLoadout()
{
	if (!bLoadoutSent)
	{
		bLoadoutSent = true;
		SendSavedLoadout(); // your saved weapons, every spawn
	}
	UPressureShipSession* Session = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPressureShipSession>() : nullptr;
	if (!Session)
	{
		return;
	}
	if (!bLoadoutSyncStarted)
	{
		bLoadoutSyncStarted = true;
		bOnShip = static_cast<bool>(TActorIterator<APressureLaunchTable>(GetWorld()));
		// A map opened directly has nothing saved and keeps the default grapple.
		if (!bOnShip && Session->bHasLoadout)
		{
			ServerRestoreLoadout(Session->GrappleLevel);
		}
	}
	if (bOnShip)
	{
		Session->bHasLoadout = true;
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
	Arsenal->RequestSlot(Slot);
}

void APressureCharacter::WeaponNext() { Arsenal->RequestCycle(1); }
void APressureCharacter::WeaponPrev() { Arsenal->RequestCycle(-1); }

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

void APressureCharacter::BeginPassThrough(float Seconds)
{
	if (Seconds <= 0.f) { return; }
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetWorldTimerManager().SetTimer(PassTimer, FTimerDelegate::CreateWeakLambda(this,
		[this] { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }), Seconds, false);
}

void APressureCharacter::ServerLaunch(const FVector& Velocity, float PassThroughSeconds)
{
	if (IsLocallyControlled() || !GetController())
	{
		BeginPassThrough(PassThroughSeconds);
		GetPressureMovement()->StopReel();
		{
			TGuardValue<bool> Own(bOwnLaunch, true); // ours, not a jump pad's
			LaunchCharacter(Velocity, true, true);
		}
		return;
	}
	PendingLaunch = FVector(FVector_NetQuantize(Velocity));
	PendingPass = PassThroughSeconds;
	ClientLaunch(Velocity, PassThroughSeconds);
}

void APressureCharacter::ClientLaunch_Implementation(FVector_NetQuantize Velocity, float PassThroughSeconds)
{
	BeginPassThrough(PassThroughSeconds);
	GetPressureMovement()->StopReel();
	{
		TGuardValue<bool> Own(bOwnLaunch, true); // ours, not a jump pad's
		LaunchCharacter(Velocity, true, true);
	}
	ServerLaunched();
}

void APressureCharacter::ServerLaunched_Implementation()
{
	if (PendingLaunch.IsSet())
	{
		BeginPassThrough(PendingPass);
		GetPressureMovement()->StopReel(); // here, not earlier, so the reel ends on the same move as on their side
		{
			TGuardValue<bool> Own(bOwnLaunch, true); // ours, not a jump pad's
			LaunchCharacter(PendingLaunch.GetValue(), true, true);
		}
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
	Combo->ServerDied();
	if (GetAdvanced() < EPressureWeapon::Count)
	{
		// Dropped where you die, on the floor, for anyone to take.
		FHitResult Floor;
		const FVector From = GetActorLocation();
		const bool bFloor = GetWorld()->LineTraceSingleByChannel(Floor, From, From - FVector(0.f, 0.f, 2000.f), ECC_Visibility,
			FCollisionQueryParams(SCENE_QUERY_STAT(PressureDrop), false, this));
		APressureWeaponPickup::Drop(GetWorld(), bFloor ? FVector(Floor.ImpactPoint) : From, GetAdvanced());
		SetAdvanced(EPressureWeapon::Count);
	}
	const APressurePlayerState* State = GetPlayerState<APressurePlayerState>();
	const bool bPick = State && FPressureRules::PicksPending(State->SCombos, State->PicksTaken) > 0;
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &APressureCharacter::Respawn, bPick ? PickDelay : RespawnDelay, false);
}

void APressureCharacter::ServerChoosePick_Implementation(EPressureWeapon W)
{
	APressurePlayerState* State = GetPlayerState<APressurePlayerState>();
	if (!bDead || !State || !FPressureRules::IsIntermediate(W) || FPressureRules::PicksPending(State->SCombos, State->PicksTaken) <= 0
		|| State->Intermediate0 == W || State->Intermediate1 == W)
	{
		return;
	}
	EPressureWeapon Slots[2] = { State->Intermediate0, State->Intermediate1 };
	FPressureRules::TakePick(Slots, W);
	State->Intermediate0 = Slots[0];
	State->Intermediate1 = Slots[1];
	++State->PicksTaken;
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &APressureCharacter::Respawn, 0.5f, false);
}

void APressureCharacter::ServerHeal(float Amount)
{
	if (HasAuthority() && !bDead && Amount > 0.f)
	{
		Health = FMath::Min(Health + Amount, MaxHealth);
	}
}

void APressureCharacter::ClearGrappleCooldown()
{
	ClearGrappleCooldownLocal();
	if (!IsLocallyControlled())
	{
		ClientClearGrappleCooldown();
	}
}

void APressureCharacter::ClientClearGrappleCooldown_Implementation()
{
	ClearGrappleCooldownLocal();
}

void APressureCharacter::ClearGrappleCooldownLocal()
{
	GetPressureMovement()->ClearGrappleCooldown();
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
	EPressureWeapon Keep[FPressureLoadoutRules::LoadoutSize]; // a change you made mid-combo applies now
	for (int32 i = 0; i < FPressureLoadoutRules::LoadoutSize; ++i)
	{
		Keep[i] = bPendingLoadout ? PendingLoadout[i] : Loadout[i];
	}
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
		Fresh->ApplyLoadout(Keep);
		Fresh->ApplyItemUpgrade(EPressureItem::Grapple, Grapple);
		Fresh->bLoadoutRestored = true; // or the loadout saved on the ship would overwrite this one
	}
}

void APressureCharacter::MeleePressed()
{
	Arsenal->ShotoPressed();
}

void APressureCharacter::AltFirePressed()
{
	Arsenal->AltFirePressed();
}


void APressureCharacter::PressureShotoShots()
{
	// A look at the Shoto sequence without needing a person at the keys: V now, then a screenshot at four moments of it.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	PC->SetControlRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f)); // look level, like a player
	// Whip twice, then the Shoto twice; each swing is photographed a moment after it starts, so the trail has had time to grow.
	Arsenal->RequestSlot(0);
	const float Delays[] = { 0.1f, 0.18f, 0.26f, 0.34f };
	for (int32 i = 0; i < 4; ++i)
	{
		FTimerHandle Fire, Shoot;
		const float At = i < 2 ? 2.f : 6.f;
		GetWorldTimerManager().SetTimer(Fire, FTimerDelegate::CreateWeakLambda(this, [this, i] { Arsenal->FirePressed(); Arsenal->FireReleased(); }), At, false);
		GetWorldTimerManager().SetTimer(Shoot, FTimerDelegate::CreateWeakLambda(this, [PC, i] { PC->ConsoleCommand(FString::Printf(TEXT("HighResShot 1280x720 filename=shoto_%d"), i)); }), At + Delays[i], false);
	}
}

void APressureCharacter::PressureWeaponShots()
{
	// Dev harness: each weapon switched in, at rest, firing, in inspect and in a close third person, 7 s apart.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	PC->SetControlRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	auto At = [this](float When, TFunction<void()> Do)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Do] { Do(); }), When, false);
	};
	auto Shot = [PC](const FString& File) { PC->ConsoleCommand(FString::Printf(TEXT("HighResShot 1280x720 filename=%s"), *File)); };
	const int32 N = static_cast<int32>(EPressureWeapon::Count);
	Arsenal->DebugEquip(static_cast<EPressureWeapon>(N - 1)); // so the first weapon really switches in
	for (int32 i = 0; i < N; ++i)
	{
		const EPressureWeapon W = static_cast<EPressureWeapon>(i);
		const FString Name = StaticEnum<EPressureWeapon>()->GetNameStringByValue(i);
		const float T = 1.5f + i * 7.f;
		At(T, [this, W] { Arsenal->DebugEquip(W); });
		At(T + 0.12f, [Shot, Name] { Shot(TEXT("switch_a_") + Name); });  // early in the pullout
		At(T + 0.28f, [Shot, Name] { Shot(TEXT("switch_b_") + Name); });  // late in the pullout
		At(T + 1.2f, [Shot, Name] { Shot(TEXT("rest_") + Name); });
		At(T + 1.6f, [this] { Arsenal->FirePressed(); });
		At(T + 1.7f, [Shot, Name] { Shot(TEXT("fire_a_") + Name); });
		At(T + 1.85f, [Shot, Name] { Shot(TEXT("fire_b_") + Name); });
		At(T + 2.3f, [this] { Arsenal->FireReleased(); });
		At(T + 3.f, [this] { Arsenal->InspectPressed(); });
		At(T + 3.6f, [Shot, Name] { Shot(TEXT("inspect_a_") + Name); });
		At(T + 4.4f, [Shot, Name] { Shot(TEXT("inspect_b_") + Name); });
		At(T + 5.6f, [this] { PressureThirdPerson(); OrbitOffset = FRotator(-5.f, -95.f, 0.f); PressureZoom(90.f); });
		At(T + 6.2f, [Shot, Name] { Shot(TEXT("tp_") + Name); });
		At(T + 6.6f, [this] { PressureThirdPerson(); });
	}
	At(2.5f + N * 7.f, [this, PC] { PressureZoom(260.f); PC->ConsoleCommand(TEXT("quit")); });
}

void APressureCharacter::PressureAimShots()
{
	// Dev harness: the coin flick in first and third person, then every weapon in third person from behind and from the side
	// with the camera orbited, to check the held weapon points where you aim and not where the camera looks.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	PC->SetControlRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	auto At = [this](float When, TFunction<void()> Do)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Do] { Do(); }), When, false);
	};
	auto Shot = [PC](const FString& File) { PC->ConsoleCommand(FString::Printf(TEXT("HighResShot 1280x720 filename=%s"), *File)); };
	At(0.5f, [this] { Arsenal->DebugEquip(EPressureWeapon::Coin); });
	At(2.f, [Shot] { Shot(TEXT("coin_fp_rest")); });
	At(2.5f, [this] { Arsenal->FirePressed(); });
	At(2.75f, [this] { Arsenal->FireReleased(); });
	for (const float D : { 0.1f, 0.3f, 0.5f, 0.7f, 0.9f, 1.3f })
	{
		At(2.5f + D, [Shot, D] { Shot(FString::Printf(TEXT("coin_fp_%03d"), FMath::RoundToInt(D * 100.f))); });
	}
	At(5.f, [this] { PressureThirdPerson(); OrbitOffset = FRotator(-10.f, -60.f, 0.f); PressureZoom(70.f); });
	At(5.6f, [Shot] { Shot(TEXT("coin_tp_rest")); });
	At(6.f, [this] { Arsenal->FirePressed(); });
	At(6.25f, [this] { Arsenal->FireReleased(); });
	for (const float D : { 0.1f, 0.3f, 0.5f, 0.7f, 0.9f, 1.3f })
	{
		At(6.f + D, [Shot, D] { Shot(FString::Printf(TEXT("coin_tp_%03d"), FMath::RoundToInt(D * 100.f))); });
	}
	// Close on the coin hand from three sides, to see the coin on the finger and the thumb under it.
	At(7.5f, [this] { PressureZoom(50.f); OrbitOffset = FRotator(-30.f, -150.f, 0.f); });
	At(7.8f, [Shot] { Shot(TEXT("coin_close_a")); });
	At(7.9f, [this] { OrbitOffset = FRotator(-35.f, 150.f, 0.f); });
	At(8.1f, [Shot] { Shot(TEXT("coin_close_b")); });
	At(8.2f, [this] { OrbitOffset = FRotator(-50.f, 80.f, 0.f); });
	At(8.4f, [Shot] { Shot(TEXT("coin_close_c")); });
	At(8.5f, [this] { PressureThirdPerson(); });
	// Shot out of the air: gone, then a fresh coin on the finger.
	At(9.f, [this] { Arsenal->FirePressed(); });
	At(9.25f, [this] { Arsenal->FireReleased(); });
	At(9.4f, [this] { Arsenal->FirePressed(); });
	At(9.5f, [this] { Arsenal->FireReleased(); });
	At(9.6f, [Shot] { Shot(TEXT("coin_fp_shotgone")); });
	At(10.6f, [Shot] { Shot(TEXT("coin_fp_back")); });
	// Every weapon from behind and from the side, the camera orbited round with the middle mouse.
	const int32 N = static_cast<int32>(EPressureWeapon::Count);
	At(11.f, [this] { PressureThirdPerson(); PressureZoom(150.f); });
	for (int32 i = 0; i < N; ++i)
	{
		const EPressureWeapon W = static_cast<EPressureWeapon>(i);
		const FString Name = StaticEnum<EPressureWeapon>()->GetNameStringByValue(i);
		const float T = 11.5f + i * 2.f;
		At(T, [this, W] { Arsenal->DebugEquip(W); OrbitOffset = FRotator(-10.f, 0.f, 0.f); });
		At(T + 1.f, [Shot, Name] { Shot(TEXT("aim_back_") + Name); });
		At(T + 1.2f, [this] { OrbitOffset = FRotator(-5.f, -90.f, 0.f); });
		At(T + 1.7f, [Shot, Name] { Shot(TEXT("aim_side_") + Name); });
	}
	At(12.f + N * 2.f, [this, PC] { PressureThirdPerson(); PressureZoom(260.f); PC->ConsoleCommand(TEXT("quit")); });
}

void APressureCharacter::PressureBladeShots()
{
	// Dev harness: each blade and the kusarigama, at rest and mid-swing, in first person and in a close third person from
	// the side, the front and behind.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	PC->SetControlRotation(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	auto At = [this](float When, TFunction<void()> Do)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Do] { Do(); }), When, false);
	};
	auto Shot = [PC](const FString& File) { PC->ConsoleCommand(FString::Printf(TEXT("HighResShot 1280x720 filename=%s"), *File)); };
	const EPressureWeapon Blades[] = { EPressureWeapon::Greatsword, EPressureWeapon::TrickCleaver,
		EPressureWeapon::Axe, EPressureWeapon::ChainWhip, EPressureWeapon::Knives };
	Arsenal->DebugEquip(EPressureWeapon::AssaultRifle);
	for (int32 i = 0; i < UE_ARRAY_COUNT(Blades); ++i)
	{
		const EPressureWeapon W = Blades[i];
		const FString Name = StaticEnum<EPressureWeapon>()->GetNameStringByValue(static_cast<int64>(W));
		const float T = 1.f + i * 9.f;
		At(T, [this, W] { Arsenal->DebugEquip(W); });
		At(T + 1.f, [Shot, Name] { Shot(TEXT("b_fp_") + Name); });
		At(T + 1.2f, [this] { PressureThirdPerson(); PressureZoom(130.f); OrbitOffset = FRotator(-5.f, -90.f, 0.f); });
		At(T + 1.7f, [Shot, Name] { Shot(TEXT("b_side_") + Name); });
		At(T + 1.8f, [this] { OrbitOffset = FRotator(-10.f, -150.f, 0.f); });
		At(T + 2.2f, [Shot, Name] { Shot(TEXT("b_front_") + Name); });
		At(T + 2.3f, [this] { OrbitOffset = FRotator(-15.f, 60.f, 0.f); });
		At(T + 2.7f, [Shot, Name] { Shot(TEXT("b_right_") + Name); });
		At(T + 2.8f, [this] { OrbitOffset = FRotator(-5.f, -90.f, 0.f); });
		At(T + 3.3f, [this] { Arsenal->FirePressed(); });
		At(T + 3.45f, [Shot, Name] { Shot(TEXT("b_swing_tp_") + Name); });
		At(T + 3.6f, [this] { Arsenal->FireReleased(); });
		At(T + 5.f, [this] { PressureThirdPerson(); });
		At(T + 6.f, [this] { Arsenal->FirePressed(); });
		At(T + 6.15f, [Shot, Name] { Shot(TEXT("b_swing_fp_") + Name); });
		At(T + 6.3f, [this] { Arsenal->FireReleased(); });
	}
	At(2.f + UE_ARRAY_COUNT(Blades) * 9.f, [this, PC] { PressureZoom(260.f); PC->ConsoleCommand(TEXT("quit")); });
}

void APressureCharacter::PressureHandShots()
{
	// Dev harness: every weapon (or -HandOnly=Name+Name), first person looking level, up and down, then the hands close up in
	// third person from the right, the front and the left, at level, up and down aim.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	const float Yaw = GetControlRotation().Yaw;
	auto At = [this](float When, TFunction<void()> Do)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Do] { Do(); }), When, false);
	};
	auto Shot = [PC](const FString& File) { PC->ConsoleCommand(FString::Printf(TEXT("HighResShot 1280x720 filename=%s"), *File)); };
	auto Look = [PC, Yaw](float Pitch) { PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f)); };
	FString Only;
	FParse::Value(FCommandLine::Get(), TEXT("HandOnly="), Only);
	TArray<EPressureWeapon> List;
	for (int32 i = 0; i < static_cast<int32>(EPressureWeapon::Count); ++i)
	{
		const FString Name = StaticEnum<EPressureWeapon>()->GetNameStringByValue(i);
		if (Only.IsEmpty() || Only.Contains(Name)) { List.Add(static_cast<EPressureWeapon>(i)); }
	}
	const float Zoom = FParse::Param(FCommandLine::Get(), TEXT("HandFar")) ? 120.f : 75.f;
	Arsenal->DebugEquip(List[0] == EPressureWeapon::AssaultRifle ? EPressureWeapon::Shotgun : EPressureWeapon::AssaultRifle);
	const float Step = 6.4f;
	for (int32 i = 0; i < List.Num(); ++i)
	{
		const EPressureWeapon W = List[i];
		const FString Name = StaticEnum<EPressureWeapon>()->GetNameStringByValue(static_cast<int64>(W));
		const float T = 1.f + i * Step;
		At(T, [this, W, Look] { Arsenal->DebugEquip(W); Look(0.f); });
		At(T + 1.1f, [Shot, Name] { Shot(TEXT("h_fp_0_") + Name); });
		At(T + 1.2f, [Look] { Look(40.f); });
		At(T + 1.5f, [Shot, Name] { Shot(TEXT("h_fp_up_") + Name); });
		At(T + 1.6f, [Look] { Look(-45.f); });
		At(T + 1.9f, [Shot, Name] { Shot(TEXT("h_fp_dn_") + Name); });
		At(T + 2.0f, [this, Look, Zoom] { Look(0.f); PressureThirdPerson(); PressureZoom(60.f); OrbitOffset = FRotator(-20.f, 160.f, 0.f); });
		At(T + 2.5f, [Shot, Name] { Shot(TEXT("h_tp_r_") + Name); });
		At(T + 2.6f, [this] { OrbitOffset = FRotator(-12.f, 125.f, 0.f); });
		At(T + 3.0f, [Shot, Name] { Shot(TEXT("h_tp_f_") + Name); });
		At(T + 3.1f, [this, Zoom] { PressureZoom(Zoom); OrbitOffset = FRotator(-12.f, -110.f, 0.f); });
		At(T + 3.5f, [Shot, Name] { Shot(TEXT("h_tp_l_") + Name); });
		At(T + 3.6f, [this, Look] { Look(40.f); OrbitOffset = FRotator(-15.f, 140.f, 0.f); });
		At(T + 4.1f, [Shot, Name] { Shot(TEXT("h_tp_up_") + Name); });
		At(T + 4.2f, [this, Look] { Look(-45.f); OrbitOffset = FRotator(-15.f, 140.f, 0.f); });
		At(T + 4.7f, [Shot, Name] { Shot(TEXT("h_tp_dn_") + Name); });
		At(T + 4.8f, [this, Look] { Look(0.f); PressureThirdPerson(); });
	}
	At(2.f + List.Num() * Step, [this, PC] { PressureZoom(260.f); PC->ConsoleCommand(TEXT("quit")); });
}
