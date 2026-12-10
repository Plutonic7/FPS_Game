// PRESSURE - the ship hub: game mode, bedroom doors and the force-start launch table.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureGameMode.h"
#include "PressureShip.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

/** Game mode of Lvl_ShipHub: gives each player a bedroom and uses the hub HUD. */
UCLASS()
class PRESSURE_API APressureShipGameMode : public APressureGameMode
{
	GENERATED_BODY()

public:
	APressureShipGameMode();
	/** Puts a sparring dummy on every training dummy station. */
	virtual void BeginPlay() override;

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void Logout(AController* Exiting) override;

	bool IsBedroomTaken(int32 Index) const;

private:
	TMap<TWeakObjectPtr<AController>, int32> Bedrooms;
};

/** A sliding bedroom door. Unlocked while somebody has that bedroom; opens when anyone walks up. */
UCLASS()
class PRESSURE_API APressureShipDoor : public AActor
{
	GENERATED_BODY()

public:
	APressureShipDoor();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	int32 BedroomIndex = 0;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Panel;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> LockLight;
	UPROPERTY(Replicated) bool bUnlocked = false;
	float OpenAlpha = 0.f;
};

/** The table in the map room that force-starts a match (stands in for matchmaking). */
UCLASS()
class PRESSURE_API APressureLaunchTable : public AActor
{
	GENERATED_BODY()

public:
	APressureLaunchTable();
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** The nearest table the pawn can reach, or null. */
	static APressureLaunchTable* FindInReach(const APawn* Pawn);

	/** Server only. */
	void StartCountdown();
	bool IsCounting() const { return SecondsLeft >= 0.f; }
	float GetSecondsLeft() const { return SecondsLeft; }

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	FString MatchMap = TEXT("/Game/Maps/Lvl_VesperReactor");

	UPROPERTY(EditAnywhere, Category="Pressure|Ship")
	float Reach = 320.f;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY(Replicated) float SecondsLeft = -1.f;
	bool bTravelled = false;
};
