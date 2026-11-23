// PRESSURE - universal hero movement.
// Slide and wall-run approach adapted from delgoodie/Zippy (MIT License).

#include "PressureMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarPressureMovementDebug(
	TEXT("pressure.MovementDebug"),
	0,
	TEXT("1 = show horizontal speed, vertical speed, movement mode and jump count on screen."),
	ECVF_Cheat);

namespace
{
	/**
	 *  One client move as the CMC records it, plus Pressure's custom inputs.
	 *  The client sends these to the server and replays them after a server correction,
	 *  so every input that changes movement must be saved here.
	 */
	class FSavedMove_Pressure : public FSavedMove_Character
	{
	public:
		typedef FSavedMove_Character Super;

		// Our inputs ride in the spare bits of the flags byte the CMC already sends (0x10-0x80).
		static constexpr uint8 FLAG_WantsToHop   = FLAG_Custom_0;
		static constexpr uint8 FLAG_WantsToSlide = FLAG_Custom_1;
		static constexpr uint8 FLAG_WantsToDash  = FLAG_Custom_2;

		uint8 bSavedWantsToHop : 1;
		uint8 bSavedWantsToSlide : 1;
		uint8 bSavedWantsToDash : 1;

		// Not an input (never sent): local state the move started with, restored when replaying.
		float SavedDashTimeRemaining = 0.f;

		FSavedMove_Pressure() : bSavedWantsToHop(0), bSavedWantsToSlide(0), bSavedWantsToDash(0) {}

		virtual void Clear() override
		{
			Super::Clear();
			bSavedWantsToHop = 0;
			bSavedWantsToSlide = 0;
			bSavedWantsToDash = 0;
			SavedDashTimeRemaining = 0.f;
		}

		virtual uint8 GetCompressedFlags() const override
		{
			uint8 Flags = Super::GetCompressedFlags();
			if (bSavedWantsToHop)   { Flags |= FLAG_WantsToHop; }
			if (bSavedWantsToSlide) { Flags |= FLAG_WantsToSlide; }
			if (bSavedWantsToDash)  { Flags |= FLAG_WantsToDash; }
			return Flags;
		}

		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override
		{
			// Two moves may only be merged into one network packet if our inputs match.
			// A dash is a one-shot event, so a move carrying one is never merged.
			const FSavedMove_Pressure* Other = static_cast<const FSavedMove_Pressure*>(NewMove.Get());
			if (bSavedWantsToDash || Other->bSavedWantsToDash
				|| SavedDashTimeRemaining > 0.f || Other->SavedDashTimeRemaining > 0.f)
			{
				return false;
			}
			return bSavedWantsToHop == Other->bSavedWantsToHop
				&& bSavedWantsToSlide == Other->bSavedWantsToSlide
				&& Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
		}

		virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override
		{
			Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
			if (const UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(C->GetCharacterMovement()))
			{
				bSavedWantsToHop = Move->WantsToHop();
				bSavedWantsToSlide = Move->WantsToSlide();
				bSavedWantsToDash = Move->WantsToDash();
				SavedDashTimeRemaining = Move->GetDashTimeRemaining();
			}
		}

		virtual void PrepMoveFor(ACharacter* C) override
		{
			Super::PrepMoveFor(C);
			if (UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(C->GetCharacterMovement()))
			{
				Move->SetWantsToHop(bSavedWantsToHop);
				Move->SetWantsToSlide(bSavedWantsToSlide);
				Move->SetWantsToDash(bSavedWantsToDash);
				Move->SetDashTimeRemaining(SavedDashTimeRemaining);
			}
		}
	};

	class FNetworkPredictionData_Client_Pressure : public FNetworkPredictionData_Client_Character
	{
	public:
		typedef FNetworkPredictionData_Client_Character Super;

		explicit FNetworkPredictionData_Client_Pressure(const UCharacterMovementComponent& ClientMovement)
			: Super(ClientMovement)
		{
		}

		virtual FSavedMovePtr AllocateNewMove() override
		{
			return FSavedMovePtr(new FSavedMove_Pressure());
		}
	};

	/** Static and moving geometry only: you can't wall run on other players. */
	const FCollisionObjectQueryParams WorldGeometry(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic));

	/** Walls steeper than this count for wall running / wall jumping (|normal.Z| below it). */
	constexpr float MaxWallNormalZ = 0.3f;
}

UPressureMovementComponent::UPressureMovementComponent()
{
	// Starting numbers. Tune them in the gym map, then record the final values in docs/movement.md.
	MaxWalkSpeed = 650.f;
	JumpZVelocity = 520.f;
	GravityScale = 1.4f;              // heavier than default: snappier arcs for an arena game

	// Air: keep momentum. Air strafing needs AirControl > 0 because the engine scales the
	// input acceleration by it before CalcVelocity sees it; we only use its direction.
	AirControl = 1.f;
	AirControlBoostMultiplier = 1.f;
	BrakingDecelerationFalling = 0.f;
	FallingLateralFriction = 0.f;

	// Slide uses the crouched capsule.
	NavAgentProps.bCanCrouch = true;
	SetCrouchedHalfHeight(55.f);
	MaxWalkSpeedCrouched = 300.f;
	bCanWalkOffLedgesWhenCrouching = true;
}

// ---------------------------------------------------------------- networking

FNetworkPredictionData_Client* UPressureMovementComponent::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		UPressureMovementComponent* MutableThis = const_cast<UPressureMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Pressure(*this);
	}
	return ClientPredictionData;
}

void UPressureMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsToHop = (Flags & FSavedMove_Pressure::FLAG_WantsToHop) != 0;
	bWantsToSlide = (Flags & FSavedMove_Pressure::FLAG_WantsToSlide) != 0;
	bWantsToDash = (Flags & FSavedMove_Pressure::FLAG_WantsToDash) != 0;
}

// ---------------------------------------------------------------- state

bool UPressureMovementComponent::IsCustomMode(EPressureMovementMode Mode) const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == static_cast<uint8>(Mode);
}

bool UPressureMovementComponent::IsSliding() const
{
	return IsCustomMode(EPressureMovementMode::Slide);
}

bool UPressureMovementComponent::IsWallRunning() const
{
	return IsCustomMode(EPressureMovementMode::WallRun);
}

bool UPressureMovementComponent::IsMovingOnGround() const
{
	return Super::IsMovingOnGround() || IsSliding();
}

float UPressureMovementComponent::GetMaxSpeed() const
{
	if (IsSliding())     { return MaxWalkSpeedCrouched; } // steering input only; momentum is kept above it
	if (IsWallRunning()) { return MaxWallRunSpeed; }
	return Super::GetMaxSpeed();
}

float UPressureMovementComponent::GetMaxBrakingDeceleration() const
{
	if (IsSliding())     { return BrakingDecelerationSliding; }
	if (IsWallRunning()) { return 0.f; }
	return Super::GetMaxBrakingDeceleration();
}

FCollisionQueryParams UPressureMovementComponent::IgnoreOwnerParams() const
{
	return FCollisionQueryParams(SCENE_QUERY_STAT(PressureMovement), false, CharacterOwner);
}

float UPressureMovementComponent::CapsuleRadius() const
{
	return CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
}

float UPressureMovementComponent::CapsuleHalfHeight() const
{
	return CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
}

bool UPressureMovementComponent::IsNearFloor(float ExtraDistance) const
{
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const FVector End = Start - FVector(0.f, 0.f, CapsuleHalfHeight() + ExtraDistance);
	FHitResult Hit;
	return GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, WorldGeometry, IgnoreOwnerParams());
}

// ---------------------------------------------------------------- per-tick state changes

void UPressureMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	// The slide key always crouches (smaller capsule); sliding also needs speed.
	bWantsToCrouch = bWantsToSlide;

	if (MovementMode == MOVE_Walking && bWantsToSlide && Velocity.SizeSquared2D() >= FMath::Square(MinSlideEnterSpeed))
	{
		EnterSlide();
	}

	if (IsFalling())
	{
		TryWallRun();
	}

	DashTimeRemaining = FMath::Max(0.f, DashTimeRemaining - DeltaSeconds);

	if (bWantsToDash)
	{
		// The client enforces the cooldown when the key is pressed. The server re-checks it for
		// remote clients (with a little slack for network jitter) so a modified client can't spam dash.
		const bool bServerCheckingClient = CharacterOwner && CharacterOwner->HasAuthority() && !CharacterOwner->IsLocallyControlled();
		const bool bCooldownOk = !bServerCheckingClient || (GetWorld()->GetTimeSeconds() - DashStartTime) >= DashCooldown * 0.9f;
		if (bCooldownOk)
		{
			PerformDash();
		}
		bWantsToDash = false;
	}

	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}

void UPressureMovementComponent::PhysCustom(float deltaTime, int32 Iterations)
{
	switch (static_cast<EPressureMovementMode>(CustomMovementMode))
	{
	case EPressureMovementMode::Slide:
		PhysSlide(deltaTime, Iterations);
		break;
	case EPressureMovementMode::WallRun:
		PhysWallRun(deltaTime, Iterations);
		break;
	default:
		Super::PhysCustom(deltaTime, Iterations);
		break;
	}
}

// ---------------------------------------------------------------- velocity

void UPressureMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity() || !HasValidData() || DeltaTime < MIN_TICK_TIME)
	{
		Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
		return;
	}

	if (IsSliding())
	{
		// Downhill pull: the horizontal part of the floor normal points downhill (zero on flat ground).
		FVector SlopePull = CurrentFloor.HitResult.ImpactNormal;
		SlopePull.Z = 0.f;
		Velocity += SlopePull * SlideGravityForce * DeltaTime;

		// Only left/right input counts while sliding (steering, not accelerating).
		Acceleration = Acceleration.ProjectOnTo(UpdatedComponent->GetRightVector().GetSafeNormal2D());

		Super::CalcVelocity(DeltaTime, SlideFriction, false, BrakingDecelerationSliding);
		Velocity = Velocity.GetClampedToMaxSize(MaxSlideSpeed);
		return;
	}

	if (!IsFalling())
	{
		// During a dash's short window, no ground friction or braking: the burst carries along the
		// ground instead of being eaten in a few frames. Input can still steer it.
		const bool bDashCarries = IsDashing() && MovementMode == MOVE_Walking;
		Super::CalcVelocity(DeltaTime, bDashCarries ? 0.f : Friction, bFluid, bDashCarries ? 0.f : BrakingDeceleration);
		return;
	}

	// Falling. PhysFalling has set Velocity.Z to 0 for this call and put the (air-control scaled)
	// horizontal input in Acceleration. No friction or braking here: momentum is preserved.
	const FVector WishDir = Acceleration.GetSafeNormal2D();
	if (!WishDir.IsNearlyZero())
	{
		ApplyAirAcceleration(WishDir, DeltaTime);
	}

	if (MaxAirHorizontalSpeed > 0.f)
	{
		Velocity = Velocity.GetClampedToMaxSize2D(MaxAirHorizontalSpeed);
	}
}

void UPressureMovementComponent::ApplyAirAcceleration(const FVector& WishDir, float DeltaTime)
{
	// Quake's SV_AirAccelerate. Only the speed *along* WishDir is capped (AirWishSpeedCap), so
	// steering input slightly away from your velocity keeps adding speed: that's air strafing.
	const float CurrentSpeedAlongWish = FVector::DotProduct(Velocity, WishDir);
	const float AddSpeed = AirWishSpeedCap - CurrentSpeedAlongWish;
	if (AddSpeed <= 0.f)
	{
		return;
	}

	// Quake scales by the uncapped wish speed (full max speed), which makes air turns feel sharp.
	const float AccelSpeed = FMath::Min(AirAccelerate * GetMaxSpeed() * DeltaTime, AddSpeed);
	Velocity += AccelSpeed * WishDir;
}

// ---------------------------------------------------------------- jumping

bool UPressureMovementComponent::CanAttemptJump() const
{
	// Unlike the engine's version, jumping while crouched is allowed (jumping out of a slide).
	return IsJumpAllowed() && (IsMovingOnGround() || IsFalling() || IsWallRunning());
}

bool UPressureMovementComponent::FindWallJumpWall(FVector& OutWallNormal) const
{
	if (!UpdatedComponent || !CharacterOwner || !(IsFalling() || IsWallRunning()))
	{
		return false;
	}
	if (!IsWallRunning() && IsNearFloor(20.f))
	{
		return false; // just above the floor a normal jump is what you want
	}

	const FVector Start = UpdatedComponent->GetComponentLocation();
	const FVector Forward = UpdatedComponent->GetForwardVector().GetSafeNormal2D();
	const FVector Right = UpdatedComponent->GetRightVector().GetSafeNormal2D();
	const float Reach = CapsuleRadius() + WallJumpReach;
	const FCollisionQueryParams Params = IgnoreOwnerParams();

	float BestTime = 2.f;
	for (const FVector& Dir : {Right, -Right, Forward, -Forward})
	{
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, Start + Dir * Reach, WorldGeometry, Params)
			&& FMath::Abs(Hit.ImpactNormal.Z) < MaxWallNormalZ && Hit.Time < BestTime)
		{
			BestTime = Hit.Time;
			OutWallNormal = Hit.ImpactNormal.GetSafeNormal2D();
		}
	}
	return BestTime <= 1.f;
}

bool UPressureMovementComponent::DoJump(bool bReplayingMoves, float DeltaTime)
{
	FVector WallNormal = FVector::ZeroVector;
	const bool bWallJump = FindWallJumpWall(WallNormal);

	if (!Super::DoJump(bReplayingMoves, DeltaTime))
	{
		return false;
	}

	if (bWallJump)
	{
		// Drop any velocity into the wall, then kick away from it and up.
		FVector Horizontal(Velocity.X, Velocity.Y, 0.f);
		const float IntoWall = FVector::DotProduct(Horizontal, WallNormal);
		if (IntoWall < 0.f)
		{
			Horizontal -= IntoWall * WallNormal;
		}
		Velocity = Horizontal + WallNormal * WallJumpOffSpeed;
		Velocity.Z = WallJumpUpSpeed;

		// A wall jump doesn't use up the double jump: CheckJumpInput adds 1 after we return.
		CharacterOwner->JumpCurrentCount = 0;
	}
	return true;
}

void UPressureMovementComponent::ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations)
{
	if (!bHoldToBunnyHop || !bWantsToHop || !CharacterOwner || !IsFalling())
	{
		Super::ProcessLanded(Hit, remainingTime, Iterations);
		return;
	}

	// Bunny hop: touch down and leave on the same tick. We never enter Walking, so ground
	// friction and over-max-speed braking never run and horizontal speed carries over exactly.
	if (CharacterOwner->ShouldNotifyLanded(Hit))
	{
		CharacterOwner->Landed(Hit); // keep landing events (sounds, effects, fall damage) working
	}

	// The hop counts as the first jump, so the double jump is available again in the air.
	CharacterOwner->JumpCurrentCountPreJump = 0;
	CharacterOwner->JumpCurrentCount = 1;

	Velocity.Z = JumpZVelocity;
	CharacterOwner->OnJumped();

	// Spend the rest of this tick in the air, as the engine's version does after landing.
	StartNewPhysics(remainingTime, Iterations);
}

// ---------------------------------------------------------------- slide

void UPressureMovementComponent::EnterSlide()
{
	const float Speed = Velocity.Size2D();
	if (Speed < SlideBoostSpeedCap)
	{
		const float Boosted = FMath::Min(Speed + SlideEnterBoost, SlideBoostSpeedCap);
		Velocity = Velocity.GetSafeNormal2D() * Boosted + FVector(0.f, 0.f, Velocity.Z);
	}
	SetMovementMode(MOVE_Custom, static_cast<uint8>(EPressureMovementMode::Slide));
}

void UPressureMovementComponent::PhysSlide(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	if (!bWantsToSlide || Velocity.SizeSquared2D() < FMath::Square(MinSlideSpeed))
	{
		SetMovementMode(MOVE_Walking); // still crouched while the key is held
		StartNewPhysics(deltaTime, Iterations);
		return;
	}

	// Epic's walking physics (floor following, step-ups, ledges) is built to run inside custom
	// modes; slide friction and the downhill pull happen in our CalcVelocity.
	PhysWalking(deltaTime, Iterations);
}

// ---------------------------------------------------------------- wall run

bool UPressureMovementComponent::FindRunnableWall(FHitResult& OutHit, bool& bOutIsRight) const
{
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const FVector Right = UpdatedComponent->GetRightVector().GetSafeNormal2D();
	const float Reach = CapsuleRadius() * 2.f;
	const FCollisionQueryParams Params = IgnoreOwnerParams();

	// Check the side we're already running on first, so we don't flip walls in a corridor.
	const bool bSides[2] = { bWallRunIsRight, !bWallRunIsRight };
	for (const bool bRight : bSides)
	{
		const FVector End = Start + (bRight ? Right : -Right) * Reach;
		if (GetWorld()->LineTraceSingleByObjectType(OutHit, Start, End, WorldGeometry, Params)
			&& FMath::Abs(OutHit.ImpactNormal.Z) < MaxWallNormalZ)
		{
			bOutIsRight = bRight;
			return true;
		}
	}
	return false;
}

bool UPressureMovementComponent::TryWallRun()
{
	if (!IsFalling() || Acceleration.IsNearlyZero())
	{
		return false; // must be airborne and holding a direction
	}
	if (Velocity.SizeSquared2D() < FMath::Square(MinWallRunSpeed) || Velocity.Z < -MaxVerticalWallRunSpeed)
	{
		return false;
	}
	if (IsNearFloor(MinWallRunHeight))
	{
		return false;
	}

	FHitResult WallHit;
	bool bRight = false;
	if (!FindRunnableWall(WallHit, bRight))
	{
		return false;
	}

	// Moving or pushing into the wall (not away from it).
	const FVector WallNormal = WallHit.ImpactNormal;
	if (FVector::DotProduct(Velocity, WallNormal) >= 0.f && FVector::DotProduct(Acceleration, WallNormal) >= 0.f)
	{
		return false;
	}

	const FVector AlongWall = FVector::VectorPlaneProject(Velocity, WallNormal);
	if (AlongWall.SizeSquared2D() < FMath::Square(MinWallRunSpeed))
	{
		return false;
	}

	Velocity = AlongWall;
	Velocity.Z = FMath::Clamp(Velocity.Z, 0.f, MaxVerticalWallRunSpeed);
	bWallRunIsRight = bRight;
	SetMovementMode(MOVE_Custom, static_cast<uint8>(EPressureMovementMode::WallRun));

	// Touching a wall refreshes the double jump.
	CharacterOwner->JumpCurrentCount = FMath::Min(CharacterOwner->JumpCurrentCount, 1);
	return true;
}

void UPressureMovementComponent::PhysWallRun(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}
	if (!CharacterOwner || (!CharacterOwner->GetController() && !bRunPhysicsWithNoController && !HasAnimRootMotion()
		&& !CurrentRootMotion.HasOverrideVelocity() && CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy))
	{
		Acceleration = FVector::ZeroVector;
		Velocity = FVector::ZeroVector;
		return;
	}

	bJustTeleported = false;
	float RemainingTime = deltaTime;
	const float PullAwayDot = FMath::Sin(FMath::DegreesToRadians(WallRunPullAwayAngle));

	while (RemainingTime >= MIN_TICK_TIME && Iterations < MaxSimulationIterations && CharacterOwner
		&& (CharacterOwner->GetController() || bRunPhysicsWithNoController || CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy))
	{
		Iterations++;
		bJustTeleported = false;
		const float TimeTick = GetSimulationTimeStep(RemainingTime, Iterations);
		RemainingTime -= TimeTick;
		const FVector OldLocation = UpdatedComponent->GetComponentLocation();

		FHitResult WallHit;
		bool bRight = false;
		const bool bHasWall = FindRunnableWall(WallHit, bRight);
		const bool bPullingAway = bHasWall && !Acceleration.IsNearlyZero()
			&& FVector::DotProduct(Acceleration.GetSafeNormal(), WallHit.ImpactNormal) > PullAwayDot;
		if (!bHasWall || bPullingAway)
		{
			SetMovementMode(MOVE_Falling);
			StartNewPhysics(RemainingTime + TimeTick, Iterations);
			return;
		}
		bWallRunIsRight = bRight;
		const FVector WallNormal = WallHit.ImpactNormal;

		// Input only acts along the wall.
		Acceleration = FVector::VectorPlaneProject(Acceleration, WallNormal);
		Acceleration.Z = 0.f;
		CalcVelocity(TimeTick, 0.f, false, GetMaxBrakingDeceleration());
		Velocity = FVector::VectorPlaneProject(Velocity, WallNormal);

		// Gravity: full while still rising, light while pushing along the wall, medium otherwise.
		const bool bHoldingAlongWall = !Acceleration.IsNearlyZero()
			&& FVector::DotProduct(Acceleration.GetSafeNormal(), Velocity.GetSafeNormal2D()) > 0.5f;
		const float WallGravityScale = Velocity.Z > 0.f ? WallRunGravityScaleRising
			: (bHoldingAlongWall ? WallRunGravityScaleHolding : WallRunGravityScaleIdle);
		Velocity.Z += GetGravityZ() * WallGravityScale * TimeTick;

		if (Velocity.SizeSquared2D() < FMath::Square(MinWallRunSpeed) || Velocity.Z < -MaxVerticalWallRunSpeed)
		{
			SetMovementMode(MOVE_Falling);
			StartNewPhysics(RemainingTime + TimeTick, Iterations);
			return;
		}

		const FVector Delta = Velocity * TimeTick;
		if (Delta.IsNearlyZero())
		{
			RemainingTime = 0.f;
		}
		else
		{
			FHitResult Hit;
			SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
			if (Hit.IsValidBlockingHit())
			{
				SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
			}
			FHitResult AttractHit;
			SafeMoveUpdatedComponent(-WallNormal * WallAttractionForce * TimeTick, UpdatedComponent->GetComponentQuat(), true, AttractHit);
		}

		if (UpdatedComponent->GetComponentLocation() == OldLocation)
		{
			RemainingTime = 0.f;
			break;
		}
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / TimeTick;
	}

	// Close to the floor: drop out so PhysFalling lands us normally.
	if (IsWallRunning() && IsNearFloor(MinWallRunHeight * 0.5f))
	{
		SetMovementMode(MOVE_Falling);
	}
}

// ---------------------------------------------------------------- dash

bool UPressureMovementComponent::CanDashNow() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() - DashStartTime >= DashCooldown;
}

float UPressureMovementComponent::GetDashCooldownRemaining() const
{
	return GetWorld() ? FMath::Max(0.f, DashCooldown - (GetWorld()->GetTimeSeconds() - DashStartTime)) : 0.f;
}

void UPressureMovementComponent::RequestDash()
{
	if (CanDashNow())
	{
		bWantsToDash = true;
	}
}

FVector UPressureMovementComponent::ComputeDashHorizontalVelocity(const FVector& DashDir) const
{
	// Keep the faster speed: the dash redirects your momentum toward DashDir and guarantees at
	// least DashSpeed, but never slows you down and never stacks on top of bhop speed.
	const float Speed = FMath::Max(Velocity.Size2D(), DashSpeed);
	return DashDir * Speed;
}

void UPressureMovementComponent::PerformDash()
{
	// Replays after a server correction re-run the dash but mustn't restart the cooldown.
	if (!CharacterOwner->bClientUpdating)
	{
		DashStartTime = GetWorld()->GetTimeSeconds();
	}

	// Dash where you're steering; with no input, dash where you're facing.
	const FVector Input = Acceleration.GetSafeNormal2D();
	const FVector DashDir = Input.IsNearlyZero() ? UpdatedComponent->GetForwardVector().GetSafeNormal2D() : Input;

	// Horizontal only: vertical speed is left exactly as it was (no hop on the ground, no
	// change to your arc in the air).
	const FVector Horizontal = ComputeDashHorizontalVelocity(DashDir);
	Velocity.X = Horizontal.X;
	Velocity.Y = Horizontal.Y;
	DashTimeRemaining = DashDuration;

	// Dashing off a wall leaves the wall run (the wall run would otherwise flatten the dash
	// onto the wall's surface).
	if (IsWallRunning())
	{
		SetMovementMode(MOVE_Falling);
	}
}

// ---------------------------------------------------------------- debug

void UPressureMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

#if !UE_BUILD_SHIPPING
	if (CVarPressureMovementDebug.GetValueOnGameThread() > 0 && GEngine && CharacterOwner && CharacterOwner->IsLocallyControlled())
	{
		const TCHAR* Mode = IsSliding() ? TEXT("Slide") : IsWallRunning() ? TEXT("WallRun") : nullptr;
		GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Cyan, FString::Printf(
			TEXT("%s  speed %.0f  vZ %.0f  mode %s  jumps %d  dash %.1fs"),
			*GetNameSafe(CharacterOwner), Velocity.Size2D(), Velocity.Z, Mode ? Mode : *GetMovementName(),
			CharacterOwner->JumpCurrentCount, GetDashCooldownRemaining()));
	}
#endif
}
