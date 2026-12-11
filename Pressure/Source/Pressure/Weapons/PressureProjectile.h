// PRESSURE - nails and rockets. Spawned and judged by the server; clients just watch them fly.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureArsenal.h"
#include "PressureProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class PRESSURE_API APressureProjectile : public AActor
{
	GENERATED_BODY()

public:
	APressureProjectile();

	/** Server only, right after spawning. */
	void Init(EPressureWeapon InWeapon, AController* InShooter, bool bInStylish);

	virtual void PostNetReceiveVelocity(const FVector& NewVelocity) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnPawn(UPrimitiveComponent* Mine, AActor* Other, UPrimitiveComponent* Theirs, int32 Body, bool bFromSweep, const FHitResult& Hit);
	UFUNCTION()
	void OnWorld(const FHitResult& Hit);
	void Impact(AActor* Direct, const FHitResult& Hit);
	void Splash(const FVector& At);
	/** Damage on the shooter's behalf, so charges and hit markers count. */
	void Deal(AActor* Victim, float Amount, const FVector& Dir, const FHitResult& Hit);

	UFUNCTION()
	void OnRep_Weapon();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USphereComponent> Sphere;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UProjectileMovementComponent> Movement;
	UPROPERTY(ReplicatedUsing=OnRep_Weapon) EPressureWeapon Weapon = EPressureWeapon::Nailgun;
	TWeakObjectPtr<AController> Shooter;
	bool bStylish = false;
	bool bSpent = false;
};
