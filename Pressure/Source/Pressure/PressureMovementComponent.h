// PRESSURE - universal hero movement.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PressureMovementComponent.generated.h"

/**
 *  Movement shared by every PRESSURE hero.
 *
 *  All universal mechanics (double jump, air strafe, bunny hop, and later slide, dash
 *  and wall climb) live here, inside the Character Movement Component, so they run in
 *  the CMC's client prediction and server replay. Mechanics bolted on from outside
 *  (e.g. LaunchCharacter from Blueprint) rubber-band in multiplayer.
 *
 *  Milestone 1: momentum-preserving air movement with Quake/Source-style air strafing.
 */
UCLASS()
class PRESSURE_API UPressureMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UPressureMovementComponent();

	/** Air strafing: the most speed air acceleration may add along the wish direction (cm/s).
	 *  Kept low on purpose, like Quake's 30-unit cap: you gain speed by turning, not by holding W. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Air", meta=(ClampMin="0", Units="CentimetersPerSecond"))
	float AirWishSpeedCap = 60.f;

	/** Air strafing: how quickly air acceleration reaches the cap (like Source's sv_airaccelerate). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Air", meta=(ClampMin="0"))
	float AirAccelerate = 12.f;

	/** Hard limit on horizontal speed in the air, so chained hops can't stack forever. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Air", meta=(ClampMin="0", Units="CentimetersPerSecond"))
	float MaxAirHorizontalSpeed = 1800.f;

	/** Bunny hop by holding jump: landing while jump is held jumps again on the same tick,
	 *  so ground friction never runs and momentum carries. Turn off to require timed presses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|Jump")
	bool bHoldToBunnyHop = true;

	/** Set by the character's jump input (pressed = true, released = false). */
	void SetWantsToHop(bool bInWantsToHop) { bWantsToHop = bInWantsToHop; }
	bool WantsToHop() const { return bWantsToHop; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Swaps in Pressure's saved-move class, which carries our custom input flags to the server. */
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

protected:
	/** Server side: unpacks our custom input flags from each client move. */
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;

	/** Landing. While jump is held, hops straight back up instead of switching to walking. */
	virtual void ProcessLanded(const FHitResult& Hit, float remainingTime, int32 Iterations) override;

	/** Replaces Epic's air physics (no air friction or braking, plus air strafing). Ground, swimming,
	 *  flying and root motion keep the engine's behavior. */
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;

private:
	/** Adds air-strafe acceleration to Velocity. WishDir is the normalized horizontal input direction. */
	void ApplyAirAcceleration(const FVector& WishDir, float DeltaTime);

	/** True while jump is held. Input state, so it travels to the server in every saved move
	 *  (custom compressed flag) and is restored when the client replays moves after a correction. */
	bool bWantsToHop = false;
};
