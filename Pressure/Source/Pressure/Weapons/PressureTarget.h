// PRESSURE - a training target: a player's worth of health, shows the last number, gets up again, and throws
// slow blades at whoever stands near so the parry can be practised (console: pressure.DummyShoots 0).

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

	float GetHealth() const { return Health; }
	bool IsDown() const { return Health <= 0.f; }

	virtual float TakeDamage(float Amount, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Hits();
	UFUNCTION()
	void OnRep_Health();
	void ServerShoot();

	UPROPERTY(ReplicatedUsing=OnRep_Health) float Health = 350.f;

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
