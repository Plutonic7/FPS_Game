// PRESSURE - lightweight map data actors read by the HUD.

#include "PressureMapMarkers.h"
#include "Components/SceneComponent.h"

APressureMapZone::APressureMapZone()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetHidden(true);
}

bool APressureMapZone::Contains(const FVector& Point) const
{
	const FVector D = (Point - GetActorLocation()).GetAbs();
	return D.X <= Extent.X && D.Y <= Extent.Y && D.Z <= Extent.Z;
}

APressureObjectiveMarker::APressureObjectiveMarker()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetHidden(true);
}

FString APressureObjectiveMarker::GetCodeFor(int32 AttackingSide) const
{
	if (AttackSide != 0 && AttackSide != AttackingSide)
	{
		return FString();
	}
	return (AttackingSide < 0 && !CodeEastAttack.IsEmpty()) ? CodeEastAttack : Code;
}
