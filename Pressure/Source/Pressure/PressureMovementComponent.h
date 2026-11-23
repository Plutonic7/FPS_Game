// PRESSURE - universal hero movement.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PressureMovementComponent.generated.h"

/** PRESSURE's custom movement modes (used with MOVE_Custom). */
UENUM(BlueprintType)
enum class EPressureMovementMode : uint8
{
	None     UMETA(Hidden),
	Slide    UMETA(DisplayName="Slide"),
	WallRun  UMETA(DisplayName="Wall Run"),
};

/**
 *  Movement shared by every PRESSURE hero.
 *
 *  All universal mechanics live here, inside the Character Movement Component, so they run in
 *  the CMC's client prediction and server replay. Mechanics bolted on from outside
 *  (e.g. LaunchCharacter from Blueprint) rubber-band in multiplayer.
 *
 *  - Air: no air friction, Quake-style air strafing, horizontal air speed cap.
 *  - Jump: double jump; hold jump to bunny hop (re-jump on the landing tick).
 *  - Slide: custom mode that reuses Epic's PhysWalking with slide friction and slope gravity.
 *  - Wall run: custom mode along vertical walls, reduced gravity while pushing along the wall.
 *  - Wall jump: jumping while wall running or next to a wall kicks off it (keeps the double jump).
 *  - Dash: short burst in the input direction with a cooldown.
 *
 *  Inputs that change movement (hop held, slide held, dash pressed) travel to the server as
 *  custom saved-move flags; see FSavedMove_Pressure in the .cpp.
 *  Slide and wall-run approach adapted from delgoodie/Zippy (MIT).
 */
UCLASS()
class PRESSURE_API UPressureMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UPressureMovementComponent();

	// ---------------------------------------------------------------- tuning

	/** Air strafing: the most speed air acceleration may add along the wish direction (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Air", meta=(ClampMin="0", Units="CentimetersPerSecond"))
	float AirWishSpeedCap = 60.f;

	/** Air strafing: how quickly air acceleration reaches the cap (like Source's sv_airaccelerate). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Air", meta=(ClampMin="0"))
	float AirAccelerate = 12.f;

	/** Hard limit on horizontal speed in the air, so chained hops can't stack forever. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Air", meta=(ClampMin="0", Units="CentimetersPerSecond"))
	float MaxAirHorizontalSpeed = 1800.f;

	/** Landing while jump is held re-jumps on the same tick (no ground friction). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Jump")
	bool bHoldToBunnyHop = true;

	/** Minimum ground speed to start a slide (below it, the slide key just crouches). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide", meta=(Units="CentimetersPerSecond"))
	float MinSlideEnterSpeed = 450.f;

	/** The slide ends below this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide", meta=(Units="CentimetersPerSecond"))
	float MinSlideSpeed = 300.f;

	/** Speed added when a slide starts... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide", meta=(Units="CentimetersPerSecond"))
	float SlideEnterBoost = 300.f;

	/** ...but the boost never takes you above this, so spamming slide can't stack speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide", meta=(Units="CentimetersPerSecond"))
	float SlideBoostSpeedCap = 1100.f;

	/** How strongly slopes pull you downhill while sliding (cm/s^2 at a vertical slope). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide")
	float SlideGravityForce = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide")
	float SlideFriction = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide")
	float BrakingDecelerationSliding = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Slide", meta=(Units="CentimetersPerSecond"))
	float MaxSlideSpeed = 2000.f;

	/** Below this horizontal speed you can't start or keep a wall run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun", meta=(Units="CentimetersPerSecond"))
	float MinWallRunSpeed = 450.f;

	/** Input acceleration cap while wall running (momentum above it is kept). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun", meta=(Units="CentimetersPerSecond"))
	float MaxWallRunSpeed = 900.f;

	/** Vertical speed is clamped to this on entry, and falling faster than it ends the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun", meta=(Units="CentimetersPerSecond"))
	float MaxVerticalWallRunSpeed = 250.f;

	/** Must be at least this high above the floor to start a wall run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun")
	float MinWallRunHeight = 60.f;

	/** Gravity multiplier while moving up the wall, along it with input, and along it without input. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun")
	float WallRunGravityScaleRising = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun")
	float WallRunGravityScaleHolding = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun")
	float WallRunGravityScaleIdle = 0.6f;

	/** Pushing away from the wall by more than this angle ends the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun", meta=(Units="Degrees"))
	float WallRunPullAwayAngle = 75.f;

	/** Small pull toward the wall so you stick to it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallRun")
	float WallAttractionForce = 200.f;

	/** How far past the capsule a wall can be and still count for wall jumps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallJump")
	float WallJumpReach = 35.f;

	/** Speed added away from the wall by a wall jump. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallJump", meta=(Units="CentimetersPerSecond"))
	float WallJumpOffSpeed = 450.f;

	/** Vertical speed of a wall jump. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|WallJump", meta=(Units="CentimetersPerSecond"))
	float WallJumpUpSpeed = 560.f;

	/** Dash burst speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Dash", meta=(Units="CentimetersPerSecond"))
	float DashSpeed = 1500.f;

	/** For this long after a dash, ground friction and braking are off so the burst carries.
	 *  Dash never changes vertical speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Dash", meta=(Units="Seconds"))
	float DashDuration = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Dash", meta=(Units="Seconds"))
	float DashCooldown = 1.f;

	// ---------------------------------------------------------------- input (set by the character)

	void SetWantsToHop(bool bIn) { bWantsToHop = bIn; }
	bool WantsToHop() const { return bWantsToHop; }
	void SetWantsToSlide(bool bIn) { bWantsToSlide = bIn; }
	bool WantsToSlide() const { return bWantsToSlide; }
	/** Requests a dash; ignored while on cooldown. */
	void RequestDash();
	bool WantsToDash() const { return bWantsToDash; }
	void SetWantsToDash(bool bIn) { bWantsToDash = bIn; }
	/** Time left in the current dash's no-friction window (saved and replayed with each move). */
	float GetDashTimeRemaining() const { return DashTimeRemaining; }
	void SetDashTimeRemaining(float InTime) { DashTimeRemaining = InTime; }

	// ---------------------------------------------------------------- state queries

	UFUNCTION(BlueprintPure, Category="Pressure") bool IsSliding() const;
	UFUNCTION(BlueprintPure, Category="Pressure") bool IsWallRunning() const;
	/** True while wall running on a wall to the right (for camera tilt). */
	UFUNCTION(BlueprintPure, Category="Pressure") bool IsWallOnRight() const { return bWallRunIsRight; }
	/** Seconds until the dash is ready (0 = ready). */
	UFUNCTION(BlueprintPure, Category="Pressure") float GetDashCooldownRemaining() const;
	/** True during a dash's no-friction window. */
	UFUNCTION(BlueprintPure, Category="Pressure") bool IsDashing() const { return DashTimeRemaining > 0.f; }
	/** True if a jump now would be a wall jump; OutWallNormal points away from the wall. */
	bool FindWallJumpWall(FVector& OutWallNormal) const;

	// ---------------------------------------------------------------- CMC overrides

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual bool IsMovingOnGround() const override;
	virtual float GetMaxSpeed() const override;
	virtual float GetMaxBrakingDeceleration() const override;
	virtual bool CanAttemptJump() const override;
	virtual bool DoJump(bool bReplayingMoves, float DeltaTime) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;

protected:
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual void ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations) override;
	virtual void PhysCustom(float deltaTime, int32 Iterations) override;

private:
	bool IsCustomMode(EPressureMovementMode Mode) const;
	void ApplyAirAcceleration(const FVector& WishDir, float DeltaTime);

	void EnterSlide();
	void PhysSlide(float deltaTime, int32 Iterations);

	bool TryWallRun();
	void PhysWallRun(float deltaTime, int32 Iterations);
	/** Traces left and right for a runnable wall. */
	bool FindRunnableWall(FHitResult& OutHit, bool& bOutIsRight) const;
	bool IsNearFloor(float ExtraDistance) const;

	bool CanDashNow() const;
	void PerformDash();
	/** The dash's new horizontal velocity, given the dash direction (unit, horizontal). */
	FVector ComputeDashHorizontalVelocity(const FVector& DashDir) const;

	FCollisionQueryParams IgnoreOwnerParams() const;
	float CapsuleRadius() const;
	float CapsuleHalfHeight() const;

	// Input state: travels to the server in every saved move (custom compressed flags).
	bool bWantsToHop = false;
	bool bWantsToSlide = false;
	bool bWantsToDash = false;

	// Derived state (not sent; recomputed every tick on both client and server).
	bool bWallRunIsRight = false;
	float DashStartTime = -1000.f;

	// Timed movement state: saved in each move and restored on replay (see FSavedMove_Pressure).
	float DashTimeRemaining = 0.f;
};
