// PRESSURE - a bar you can grab in mid-air and launch yourself upward from.

#include "PressureMonkeyBar.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APressureMonkeyBar::APressureMonkeyBar()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// The engine's basic cylinder: 100 cm tall along Z, 100 cm across, centred. Rolled 90 degrees it
	// lies along Y; ApplySize stretches it to Length and Thickness.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Metal(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bar"));
	BarMesh->SetupAttachment(RootComponent);
	BarMesh->SetStaticMesh(Cylinder.Object);
	if (Metal.Succeeded())
	{
		BarMesh->SetMaterial(0, Metal.Object);
	}
	BarMesh->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));

	// Query only, never blocks: you can jump up through a bar, and only the monkey-bar check sees it.
	BarMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BarMesh->SetCollisionObjectType(BarObjectType);
	BarMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	BarMesh->SetGenerateOverlapEvents(false);
	BarMesh->SetCanEverAffectNavigation(false);

	ApplySize();
}

void APressureMonkeyBar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySize();
}

void APressureMonkeyBar::ApplySize()
{
	if (BarMesh)
	{
		BarMesh->SetRelativeScale3D(FVector(Thickness / 100.f, Thickness / 100.f, Length / 100.f));
	}
}

void APressureMonkeyBar::GetBarSegment(FVector& OutStart, FVector& OutEnd) const
{
	const FVector Centre = GetActorLocation();
	const FVector Along = GetActorRightVector() * (Length * 0.5f * GetActorScale3D().Y);
	OutStart = Centre - Along;
	OutEnd = Centre + Along;
}
