// PRESSURE - blood: a short spray of dark drops from a hit, and splats where they land.
// Cosmetic, one actor per hit, local to each machine.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureBlood.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class PRESSURE_API APressureBlood : public AActor
{
	GENERATED_BODY()

public:
	APressureBlood();

	/** Normal: the way the spray goes (the shot's direction: out the back of the victim). Bigger hits and kills spray more. */
	static void Spray(UWorld* World, const FVector& Point, const FVector& Normal, float Damage, bool bKill);

	virtual void Tick(float DeltaSeconds) override;

private:
	struct FDrop
	{
		FVector Location;
		FVector Velocity;
		float Scale;
		float Life;
	};
	void Splat(const FHitResult& Hit);

	TArray<FDrop> Drops;
	float DecalSize = 30.f;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Mesh;
};
