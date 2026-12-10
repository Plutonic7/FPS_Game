// PRESSURE - a ladder. Placed at the foot, facing away from the wall the rungs are on; the climbing
// itself is a movement mode (PressureMovementComponent), so it is predicted like every other move.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureLadder.generated.h"

UCLASS()
class PRESSURE_API APressureLadder : public AActor
{
	GENERATED_BODY()

public:
	APressureLadder()
	{
		RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	}

	/** From the lower floor to the upper floor (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Ladder")
	float Height = 400.f;

	/** How far from the rungs the climber is walked at the top, to clear the hatch. */
	static constexpr float StepOff = 190.f;

	/** True while a pawn whose feet are here belongs on the ladder. OutAlong: how far from the actor
	 *  toward the open side (negative = toward the rungs). MaxAlong: widened while stepping off. */
	bool Contains(const FVector& Feet, float& OutAlong, float MaxAlong = 80.f) const
	{
		const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Feet);
		OutAlong = Local.X;
		return Local.X > -80.f && Local.X < MaxAlong && FMath::Abs(Local.Y) < 80.f && Local.Z > -30.f && Local.Z < Height + 30.f;
	}
};
