// PRESSURE - the little air cloud under your feet on a double jump (2026-12-11).
// Cosmetic, one actor per jump, local to each machine. Same style as the blood spray: instanced meshes, no particle system.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureAirPuff.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class PRESSURE_API APressureAirPuff : public AActor
{
	GENERATED_BODY()

public:
	APressureAirPuff();

	static constexpr int32 Puffs = 7;
	static constexpr float Life = 0.35f;
	/** Size of one puff (1 = the 100 cm sphere) at Age 0..1 of its life: swells a little, then shrinks away. */
	static float PuffScale(float Age01)
	{
		const float Swell = 0.3f + 0.25f * FMath::Clamp(Age01 / 0.4f, 0.f, 1.f);
		return Age01 < 0.6f ? Swell : Swell * FMath::Clamp((1.f - Age01) / 0.4f, 0.f, 1.f);
	}

	/** At the feet. bCalm (Reduce motion): the puffs stay put and only shrink away. */
	static void Spawn(UWorld* World, const FVector& Feet, bool bCalm, float Scale = 1.f, float Seconds = Life);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Mesh;
	TArray<FVector> Directions;
	float Age = 0.f;
	float Size = 1.f;
	float Lifetime = Life;
	bool bCalm = false;
};
