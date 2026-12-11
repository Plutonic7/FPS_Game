// PRESSURE - the arm arsenal on a character: which weapon is out, firing, charges, placeholder visuals.
// The owner predicts switching and fire timing; the server decides every hit.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PressureArsenal.h"
#include "PressureArsenalComponent.generated.h"

class APressureCharacter;
class USkeletalMeshComponent;
class UStaticMeshComponent;

UCLASS()
class PRESSURE_API UPressureArsenalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPressureArsenalComponent();

	EPressureWeapon GetCurrent() const { return Switch.Weapon; }
	/** 0..1 through the arm transformation. */
	float GetSwitchAlpha() const;
	const FPressureCharges& GetCharges() const { return Charges; }

	void RequestSlot(EPressureWeapon W);
	void RequestCycle(int32 Dir) { RequestSlot(FPressureArsenalRules::Cycle(Switch.Weapon, Dir)); }
	void FirePressed() { bTriggerHeld = true; }
	void FireReleased() { bTriggerHeld = false; }

	/** Server: hurt something as this character. Handles charges, hit markers and style. */
	void ServerDamage(AActor* Victim, float Amount, const FVector& Dir, const FHitResult& Hit, bool bHeadshot, EPressureWeapon W, bool bStylish);

	/** Server: this character dealt damage (any source), for charges, hit markers and style. */
	void ServerReportHit(AActor* Victim, float Damage, bool bKill, bool bHeadshot, EPressureWeapon W, bool bStylish);

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(Server, Reliable)
	void ServerSetSlot(EPressureWeapon W);
	UFUNCTION(Server, Reliable)
	void ServerFire(FVector_NetQuantizeNormal Dir, EPressureWeapon W, int32 Seed, bool bStylish);

private:
	APressureCharacter* Character() const;
	void Shoot();
	void ServerHitscan(const FVector& Origin, const FVector& Dir, EPressureWeapon W, int32 Seed, bool bStylish);
	void ServerSaw(const FVector& Origin, const FVector& Dir, bool bStylish);
	void ShowWeapon();
	void SendCharges();

	UFUNCTION()
	void OnRep_Current();
	UFUNCTION()
	void OnRep_Charges();
	UFUNCTION(Client, Reliable)
	void ClientHit(bool bKill, bool bHeadshot, bool bAirborne, EPressureWeapon W);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFired(EPressureWeapon W);
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBlood(FVector_NetQuantize Point, FVector_NetQuantizeNormal Normal, float Damage, bool bKill);

	UPROPERTY(ReplicatedUsing=OnRep_Current) EPressureWeapon Current = EPressureWeapon::HandCannon;
	UPROPERTY(ReplicatedUsing=OnRep_Charges) TArray<uint8> RepCharges;

	FPressureSwitchState Switch;
	FPressureCharges Charges;   // the server's is the truth; the owner mirrors it
	float NextShot[static_cast<int32>(EPressureWeapon::Count)] = {};       // owner
	float ServerNextShot[static_cast<int32>(EPressureWeapon::Count)] = {}; // server
	float ChargeUpEnd = 0.f;
	bool bTriggerHeld = false;

	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> ViewBlock;   // first person placeholder
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> BodyBlock;   // what opponents see
	UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> BodyModule; // the art plan's module, once it exists
};
