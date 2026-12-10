// PRESSURE - the wake-up shot: your character gets out of bed, then you take over.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PressureShipIntro.generated.h"

class ACharacter;
class APlayerController;
class UCameraComponent;
class USkeletalMeshComponent;

/** Remembers, for this run of the game, that the intro has played. */
UCLASS()
class PRESSURE_API UPressureShipSession : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	bool bIntroPlayed = false;
};

/** Local-only actor: a stand-in body plays A_WakeUp where your pawn stands, filmed by its own camera. */
UCLASS()
class PRESSURE_API APressureShipIntro : public AActor
{
	GENERATED_BODY()

public:
	APressureShipIntro();
	virtual void Tick(float DeltaSeconds) override;

	/** Starts the shot, or returns null when the animation asset is missing. */
	static APressureShipIntro* Play(APlayerController* Controller, ACharacter* Character);
	void Finish();
	bool IsFinished() const { return bFinished; }

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<ACharacter> Character;
	float Remaining = 0.f;
	bool bFinished = false;
};
