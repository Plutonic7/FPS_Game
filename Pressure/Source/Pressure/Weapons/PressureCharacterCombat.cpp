// PRESSURE - the combo, and what attacks do: server-side hits, healing, death.

#include "PressureCharacter.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PressureHUD.h"
#include "PressureMovementComponent.h"
#include "PressureShip.h"
#include "TimerManager.h"
#include "Weapons/PressureHitSpray.h"
#include "Weapons/PressureMelee.h"
#include "Weapons/PressureSparringDummy.h"

namespace
{
	constexpr float ChainJitterTolerance = 0.25f; // the server hears of punches slightly late or early
	constexpr float AttackRateSlack = 0.8f;       // share of the clip that must pass before the next attack

	/** Where the spray goes: on the near side of the target, not inside it. */
	FVector SprayPoint(const FVector& From, const FVector& Target)
	{
		return Target + (From - Target).GetSafeNormal() * 45.f + FVector(0.f, 0.f, 25.f);
	}
}

void APressureCharacter::AddStrike(int32 Punch, bool bFinisher)
{
	static const TCHAR* Names[] = { TEXT("RIGHT"), TEXT("LEFT"), TEXT("OVERHEAD") };
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bPunch = Punch >= 0 && Punch < 3;
	const EPressureMove Move = bPunch ? EPressureMove::Punch : EPressureMove::Yoyo;
	Combo.Add(Move, Now, bPunch ? Names[Punch] : nullptr);
	if (bFinisher)
	{
		Combo.AddLink(TEXT("THREE HIT"), 30, Move, Now);
	}
}

void APressureCharacter::TickCombo()
{
	const UPressureMovementComponent* Move = GetPressureMovement();
	if (!Move)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSliding = Move->IsSliding();
	const bool bWallRun = Move->IsWallRunning();
	const bool bGrapple = Move->IsGrappling();
	const bool bMantle = Move->IsMantling();
	const bool bBar = Move->IsOnMonkeyBar();
	const bool bDash = Move->IsDashing();
	const int32 Jumps = JumpCurrentCount;

	// Held moves first, so a link made on this frame still sees them.
	const TPair<bool, EPressureMove> Held[] = { { bSliding, EPressureMove::Slide }, { bWallRun, EPressureMove::WallRun },
		{ bGrapple, EPressureMove::Grapple }, { bMantle, EPressureMove::Mantle }, { bBar, EPressureMove::Bar } };
	for (const TPair<bool, EPressureMove>& Pair : Held)
	{
		if (Pair.Key)
		{
			Combo.Hold(Pair.Value, Now);
		}
	}
	// Leaving a wall upwards is a wall jump even though it spends no jump.
	const bool bWallJump = bPrevWallRun && !bWallRun && Move->Velocity.Z > 100.f;
	if (bWallJump || Jumps > PrevJumpCount) { Combo.Add(!bWallJump && Jumps >= 2 ? EPressureMove::DoubleJump : EPressureMove::Jump, Now); }
	if (bDash && !bPrevDash)       { Combo.Add(EPressureMove::Dash, Now); }
	if (bMantle && !bPrevMantle)   { Combo.Add(EPressureMove::Mantle, Now); }
	if (bSliding && !bPrevSliding) { Combo.Add(EPressureMove::Slide, Now); }
	if (bWallRun && !bPrevWallRun) { Combo.Add(EPressureMove::WallRun, Now); }
	if (bGrapple && !bPrevGrapple) { Combo.Add(EPressureMove::Grapple, Now); }
	if (bBar && !bPrevBar)         { Combo.Add(EPressureMove::Bar, Now); }

	bPrevDash = bDash; bPrevSliding = bSliding; bPrevWallRun = bWallRun; bPrevGrapple = bGrapple;
	bPrevMantle = bMantle; bPrevBar = bBar; PrevJumpCount = Jumps;
}

// ---------------------------------------------------------------- attacks (server)

void APressureCharacter::ServerAttack_Implementation(int8 Punch)
{
	const bool bYoyo = Punch == -1;
	if (bDead || (bYoyo ? GetItemLevel(EPressureItem::Yoyo) <= 0 : !LoadedPunches.IsValidIndex(Punch)))
	{
		return;
	}
	const UAnimSequenceBase* Clip = bYoyo ? LoadedYoyoThrow.Get() : LoadedPunches[Punch].Get();
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Clip || Now < ServerNextAttack)
	{
		return;
	}
	const float Rate = bYoyo ? 1.f : FPressureLoadoutRules::Kit(LoadoutClass).PunchRate;
	const float Duration = Clip->GetPlayLength() / Rate;
	if (!bYoyo)
	{
		const bool bChainOver = Now - ServerPunchEnd > FPressureLoadoutRules::PunchChainWindow + ChainJitterTolerance;
		if (!FPressureMeleeRules::AcceptsPunch(Punch, bChainOver ? INDEX_NONE : ServerLastPunch))
		{
			return;
		}
		ServerLastPunch = Punch;
		ServerPunchEnd = Now + Duration;
	}
	// shortcut: yoyo ammo is only counted by its owner; check it here when cheating matters.
	ServerNextAttack = Now + Duration * AttackRateSlack;
	MulticastAttackAnim(Punch);

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &APressureCharacter::ResolveHit, static_cast<int32>(Punch)), ImpactDelay(Punch), false);
}

float APressureCharacter::ImpactDelay(int32 Punch) const
{
	if (Punch == INDEX_NONE)
	{
		return FPressureLoadoutRules::YoyoRelease + FPressureLoadoutRules::YoyoOut;
	}
	const UAnimSequenceBase* Clip = LoadedPunches.IsValidIndex(Punch) ? LoadedPunches[Punch].Get() : nullptr;
	return Clip ? Clip->GetPlayLength() / FPressureLoadoutRules::Kit(LoadoutClass).PunchRate * FPressureMeleeRules::PunchImpactFraction : 0.1f;
}

// ---------------------------------------------------------------- how a hit feels

void APressureCharacter::PredictHit(int32 Punch)
{
	const AActor* Target = bDead ? nullptr : FindMeleeTarget(Punch);
	if (!Target)
	{
		return;
	}
	APressureHitSpray::Burst(GetWorld(), SprayPoint(GetActorLocation(), Target->GetActorLocation()));
	PlaySfx(ESfx::Hit, 1.f, FMath::FRandRange(0.93f, 1.07f));
	// Freeze your own arms and aim for a beat. Never the world clock: that would stop everyone.
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC && !bHitFrozen)
	{
		bHitFrozen = true;
		GetFirstPersonMesh()->GlobalAnimRateScale = 0.f;
		PC->SetIgnoreLookInput(true);
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &APressureCharacter::EndHitFreeze, FPressureMeleeRules::HitFreeze, false);
	}
}

void APressureCharacter::EndHitFreeze()
{
	if (!bHitFrozen)
	{
		return;
	}
	bHitFrozen = false;
	GetFirstPersonMesh()->GlobalAnimRateScale = 1.f;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetIgnoreLookInput(false);
	}
}

void APressureCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	EndHitFreeze(); // or the controller would keep ignoring your mouse
	Super::EndPlay(Reason);
}

void APressureCharacter::MulticastHit_Implementation(FVector_NetQuantize At)
{
	if (!IsLocallyControlled()) // the attacker already drew their own
	{
		APressureHitSpray::Burst(GetWorld(), At);
	}
}

void APressureCharacter::MulticastAttackAnim_Implementation(int8 Punch)
{
	if (IsLocallyControlled() || bDead || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	UAnimSequenceBase* Clip = Punch == -1 ? LoadedYoyoThrow.Get() : (LoadedPunches.IsValidIndex(Punch) ? LoadedPunches[Punch].Get() : nullptr);
	if (Clip)
	{
		const float Rate = Punch == -1 ? 1.f : FPressureLoadoutRules::Kit(LoadoutClass).PunchRate;
		GetMesh()->PlayAnimation(Clip, false);
		GetMesh()->SetPlayRate(Rate);
		BodyAttackEndTime = GetWorld()->GetTimeSeconds() + Clip->GetPlayLength() / Rate;
	}
}

AActor* APressureCharacter::FindMeleeTarget(int32 Punch) const
{
	const float Reach = Punch == INDEX_NONE ? FPressureMeleeRules::YoyoReach : FPressureMeleeRules::PunchReach;
	const FVector Facing = GetControlRotation().Vector().GetSafeNormal2D();
	AActor* Best = nullptr;
	float BestDistance = Reach;
	auto Consider = [&](AActor* Target)
	{
		const FVector To = Target->GetActorLocation() - GetActorLocation();
		const float Distance = To.Size2D();
		if (Distance > BestDistance || FMath::Abs(To.Z) > FPressureMeleeRules::MaxHeight
			|| FVector::DotProduct(To.GetSafeNormal2D(), Facing) < FPressureMeleeRules::ConeDot)
		{
			return;
		}
		// Blocked only by something well short of the target: the dummy stands inside its own scenery.
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(PressureMelee), false, this);
		Params.AddIgnoredActor(Target);
		if (GetWorld()->LineTraceSingleByChannel(Hit, GetPawnViewLocation(), Target->GetActorLocation(), ECC_Visibility, Params)
			&& FVector::Dist(Hit.ImpactPoint, Target->GetActorLocation()) > 80.f)
		{
			return;
		}
		Best = Target;
		BestDistance = Distance;
	};
	// No fighting between players aboard the ship (the game mode's class is known on clients too).
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState || !GameState->GameModeClass || !GameState->GameModeClass->IsChildOf(APressureShipGameMode::StaticClass()))
	{
		for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It)
		{
			if (*It != this && !It->IsDead())
			{
				Consider(*It);
			}
		}
	}
	for (TActorIterator<APressureSparringDummy> It(GetWorld()); It; ++It)
	{
		if (It->GetHealth() > 0.f)
		{
			Consider(*It);
		}
	}
	return Best;
}

void APressureCharacter::ResolveHit(int32 Punch)
{
	if (!HasAuthority() || bDead)
	{
		return;
	}
	AActor* Target = FindMeleeTarget(Punch);
	if (!Target)
	{
		return;
	}
	const APressureCharacter* Player = Cast<APressureCharacter>(Target);
	const APressureSparringDummy* Dummy = Cast<APressureSparringDummy>(Target);
	auto TargetHealth = [Player, Dummy]() { return Player ? Player->GetHealth() : Dummy->GetHealth(); };
	const double Now = GetWorld()->GetTimeSeconds();
	// Both read before this hit is added to the chain.
	const float Percent = Combo.Percent(Now);
	const int32 Rank = Combo.IsLive(Now) ? Combo.Rank() : 0;
	const float Rate = FPressureLoadoutRules::Kit(LoadoutClass).PunchRate;
	const float Dealt = FPressureMeleeRules::Dealt(FPressureMeleeRules::Damage(Punch, Percent, Rate), TargetHealth());
	if (Dealt <= 0.f)
	{
		return;
	}
	UGameplayStatics::ApplyDamage(Target, Dealt, GetController(), this, UDamageType::StaticClass());
	MulticastHit(SprayPoint(GetActorLocation(), Target->GetActorLocation()));

	// Landing all three in order is the finisher.
	if (Punch != INDEX_NONE)
	{
		ServerPunchesLanded = Punch == 0 ? 1 : (ServerPunchesLanded == Punch ? Punch + 1 : 0);
	}
	const bool bFinisher = Punch == 2 && ServerPunchesLanded == 3;
	AddStrike(Punch, bFinisher);
	Health = FMath::Min(MaxHealth, Health + Dealt * FPressureMeleeRules::HealShare(Rank));
	UE_LOG(LogTemp, Log, TEXT("Hit %s for %.1f (combo %.0f%%, rank %d), target health %.1f"),
		*Target->GetName(), Dealt, Percent * 100.f, Rank, TargetHealth());
	ClientHitConfirmed(static_cast<int8>(Punch), bFinisher, TargetHealth() <= 0.f);
}

void APressureCharacter::ClientHitConfirmed_Implementation(int8 Punch, bool bFinisher, bool bKill)
{
	if (!HasAuthority()) // the host already counted it
	{
		AddStrike(Punch, bFinisher);
	}
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (APressureHUD* HUD = PC ? PC->GetHUD<APressureHUD>() : nullptr)
	{
		HUD->ShowHitMarker(bKill);
	}
	if (bKill)
	{
		PlaySfx(ESfx::Kill);
	}
}

// ---------------------------------------------------------------- death

void APressureCharacter::Die()
{
	bDead = true;
	OnRep_Dead();
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, this, &APressureCharacter::Respawn, FPressureMeleeRules::RespawnDelay, false);
}

void APressureCharacter::OnRep_Dead()
{
	if (!bDead)
	{
		return;
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (IsLocallyControlled())
	{
		EndHitFreeze();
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
	const int32 Yoyo = GetItemLevel(EPressureItem::Yoyo);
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
		Fresh->ApplyItemUpgrade(EPressureItem::Yoyo, Yoyo);
		Fresh->bLoadoutRestored = true; // or the loadout saved on the ship would overwrite this one
	}
}
