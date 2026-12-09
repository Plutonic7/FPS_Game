// PRESSURE - a bar you can grab in mid-air and launch yourself upward from.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureMonkeyBar.generated.h"

class UStaticMeshComponent;

/**
 *  A horizontal bar for the monkey-bar move. Fly into it with the top of your head (it should be at
 *  the top of your screen) and you grab it and hang; press jump to thrust yourself up and forward.
 *  The movement itself lives in UPressureMovementComponent so it is predicted in multiplayer.
 *
 *  The bar runs along the actor's local Y axis (yaw 0 = across a player running toward +X), centred
 *  on the actor. It has no blocking collision, so you can jump up through it; the movement component
 *  finds it with an overlap query on BarObjectType.
 */
UCLASS()
class PRESSURE_API APressureMonkeyBar : public AActor
{
	GENERATED_BODY()

public:
	APressureMonkeyBar();

	/** The collision object type bars use. Not one the walls/ledges traces look for, so bars never
	 *  count as a wall to run on, a ledge to mantle, or a grapple point. */
	static constexpr ECollisionChannel BarObjectType = ECC_PhysicsBody;

	/** Length of the bar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|MonkeyBar", meta=(ClampMin="20"))
	float Length = 400.f;

	/** Thickness of the bar (cm). Only affects how it looks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pressure|MonkeyBar", meta=(ClampMin="1"))
	float Thickness = 8.f;

	/** The bar's two ends in world space. */
	void GetBarSegment(FVector& OutStart, FVector& OutEnd) const;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BarMesh;

private:
	void ApplySize();
};
