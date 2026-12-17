#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureMapGate.generated.h"

class UTextRenderComponent;

/** The gate faces local +X. The stone surround is part of the level. */
UCLASS()
class PRESSURE_API APressureMapGate : public AActor
{
	GENERATED_BODY()

public:
	APressureMapGate();
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, Category="Gallery", meta=(AllowedClasses="/Script/Engine.World"))
	FSoftObjectPath Destination;

	UPROPERTY(EditAnywhere, Category="Gallery")
	FText Inscription;

	/** Local centimetres, measured from the threshold at floor height. */
	static bool InFront(const FVector& Offset);
	static APressureMapGate* FindInReach(const APawn* Pawn);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> Nameplate;
};
