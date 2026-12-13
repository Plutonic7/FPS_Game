// PRESSURE - a health pack in the map: walk over it for +50 HP, then it is gone for 10 s with a clock over it.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureHealthPack.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UTextRenderComponent;

UCLASS()
class PRESSURE_API APressureHealthPack : public AActor
{
	GENERATED_BODY()

public:
	APressureHealthPack();

	static constexpr float HealAmount = 50.f;
	static constexpr float CooldownTime = 10.f;

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Taken();

	UPROPERTY(ReplicatedUsing=OnRep_Taken) bool bTaken = false;
	float Remaining = 0.f; // counted down on every machine from the moment it is taken

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Trigger;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Bar;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Cross;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
};
