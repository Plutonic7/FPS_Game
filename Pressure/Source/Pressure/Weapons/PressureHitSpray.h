// PRESSURE - the spray of red shards where a blow lands. Cosmetic: each machine makes its own.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureHitSpray.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class PRESSURE_API APressureHitSpray : public AActor
{
	GENERATED_BODY()

public:
	APressureHitSpray();

	static void Burst(UWorld* World, const FVector& At);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<UStaticMesh> ShardMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> ShardMaterial;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Shards;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
	TArray<FVector> Velocities;
};
