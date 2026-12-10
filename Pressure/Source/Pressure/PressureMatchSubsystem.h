// PRESSURE - match phase state and the Reactor transformation.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PressureMatchSubsystem.generated.h"

/**
 *  Holds the current match phase (1 = upper floor / reactor, 2 = ground floor / payload) and plays the
 *  arena transformation between them.
 *
 *  Map actors opt in with actor tags:
 *    "Phase1Only"  - exists in Phase 1, retracts (sinks and disappears) when Phase 2 starts.
 *                    Used for the canyon deck plates, the atrium iris and the hatch covers.
 *    "Phase2Only"  - hidden with no collision in Phase 1, appears when Phase 2 starts.
 *                    Used for the payload-phase jump pads, railings and hard-light bridges.
 *
 *  There is no real match flow yet. The phase starts at 1 and the console command
 *  "PressurePhase 2" (on the player controller) previews the transformation. It is local only:
 *  in a networked game each machine has to run it.
 */
UCLASS()
class PRESSURE_API UPressureMatchSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UPressureMatchSubsystem* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return TransformRemaining > 0.f; }

	/** Switches phase. Going 1 -> 2 plays the retraction; anything else snaps. */
	void SetPhase(int32 NewPhase);

	int32 GetPhase() const { return Phase; }
	/** Seconds since the current phase began. */
	float GetPhaseElapsed() const;
	/** Phase length used by the HUD timer (placeholder values from Plan.md: 9 min upper, 15 min ground). */
	float GetPhaseDuration() const { return Phase == 1 ? 540.f : 900.f; }
	bool IsTransforming() const { return TransformRemaining > 0.f; }
	/** 0..1 progress of the current transformation. */
	float GetTransformAlpha() const { return TransformDuration > 0.f ? 1.f - TransformRemaining / TransformDuration : 1.f; }

	/** Placeholder objective state for the HUD until the real systems exist. */
	int32 ComponentsWest = 0;
	int32 ComponentsEast = 0;
	int32 CheckpointsCleared = 0;
	/** +1: West attacks east in Phase 2. -1: East attacks west. */
	int32 AttackingSide = 1;

	static const FName Phase1Tag;
	static const FName Phase2Tag;

private:
	void ApplyPhaseInstant();
	void GatherTaggedActors();

	int32 Phase = 1;
	double PhaseStartTime = 0.0;

	struct FRetractingActor
	{
		TWeakObjectPtr<AActor> Actor;
		FVector StartLocation;
		float Delay = 0.f;
	};
	TArray<FRetractingActor> Retracting;
	TArray<TWeakObjectPtr<AActor>> Phase1Actors;
	TArray<TWeakObjectPtr<AActor>> Phase2Actors;

	static constexpr float TransformDuration = 4.f;
	float TransformRemaining = 0.f;
};
