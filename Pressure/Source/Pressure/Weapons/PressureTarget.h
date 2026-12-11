// PRESSURE - a training target: takes any damage, flashes, shows the last number, never dies.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureTarget.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class PRESSURE_API APressureTarget : public AActor
{
	GENERATED_BODY()

public:
	APressureTarget();

	virtual float TakeDamage(float Amount, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Hits();

	UPROPERTY(Replicated) float LastDamage = 0.f;
	UPROPERTY(ReplicatedUsing=OnRep_Hits) int32 Hits = 0;
	float SinceHit = 100.f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Number;
	UPROPERTY() TObjectPtr<UMaterialInterface> Calm;
	UPROPERTY() TObjectPtr<UMaterialInterface> Flash;
};
