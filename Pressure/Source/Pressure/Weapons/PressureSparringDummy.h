// PRESSURE - the training dummy that fights back. Its post and torso are ship scenery
// (Scripts/build_ship_hub.py); this adds the health, the swinging arm and the warning light.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Weapons/PressureMelee.h"
#include "PressureSparringDummy.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class PRESSURE_API APressureSparringDummy : public AActor
{
	GENERATED_BODY()

public:
	APressureSparringDummy();

	float GetHealth() const { return Health; }

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	FPressureSparring Cycle; // server only

	UPROPERTY(Replicated) float Health = FPressureSparring::MaxHealth;
	UPROPERTY(Replicated) uint8 State = 0; // EPressureDummyState
	uint8 ShownState = 0;
	float SwingShown = 0.f; // seconds of follow-through left to draw

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Shoulder;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Arm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Warning;
};
