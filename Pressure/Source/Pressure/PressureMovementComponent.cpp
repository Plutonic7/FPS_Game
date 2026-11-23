// PRESSURE - universal hero movement.

#include "PressureMovementComponent.h"
#include "Engine/Engine.h"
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
		static constexpr uint8 FLAG_WantsToHop = FLAG_Custom_0;

		uint8 bSavedWantsToHop : 1;

		FSavedMove_Pressure() : bSavedWantsToHop(0) {}

		virtual void Clear() override
		{
			Super::Clear();
			bSavedWantsToHop = 0;
		}

		virtual uint8 GetCompressedFlags() const override
		{
			uint8 Flags = Super::GetCompressedFlags();
			if (bSavedWantsToHop)
			{
				Flags |= FLAG_WantsToHop;
			}
			return Flags;
		}

		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override
		{
			// Two moves may only be merged into one network packet if our inputs match.
			const FSavedMove_Pressure* Other = static_cast<const FSavedMove_Pressure*>(NewMove.Get());
			return bSavedWantsToHop == Other->bSavedWantsToHop && Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
		}

		virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override
		{
			Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
			if (const UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(C->GetCharacterMovement()))
			{
				bSavedWantsToHop = Move->WantsToHop();
			}
		}

		virtual void PrepMoveFor(ACharacter* C) override
		{
			Super::PrepMoveFor(C);
			if (UPressureMovementComponent* Move = Cast<UPressureMovementComponent>(C->GetCharacterMovement()))
			{
				Move->SetWantsToHop(bSavedWantsToHop);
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
}

void UPressureMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	const bool bUseEngineMovement = !IsFalling()
		|| HasAnimRootMotion()
		|| CurrentRootMotion.HasOverrideVelocity()
		|| !HasValidData()
		|| DeltaTime < MIN_TICK_TIME;

	if (bUseEngineMovement)
	{
		Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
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

void UPressureMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

#if !UE_BUILD_SHIPPING
	if (CVarPressureMovementDebug.GetValueOnGameThread() > 0 && GEngine && CharacterOwner && CharacterOwner->IsLocallyControlled())
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Cyan, FString::Printf(
			TEXT("%s  speed %.0f  vZ %.0f  mode %s  jumps %d"),
			*GetNameSafe(CharacterOwner), Velocity.Size2D(), Velocity.Z, *GetMovementName(), CharacterOwner->JumpCurrentCount));
	}
#endif
}
