#include "PressureAirPuff.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APressureAirPuff::APressureAirPuff()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Puffs"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Mesh->SetStaticMesh(Sphere.Object);
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetCastShadow(false);
	RootComponent = Mesh;
}

void APressureAirPuff::Spawn(UWorld* World, const FVector& Feet, bool bInCalm, float Scale, float Seconds)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	APressureAirPuff* Cloud = World->SpawnActor<APressureAirPuff>(Feet, FRotator::ZeroRotator);
	if (!Cloud)
	{
		return;
	}
	Cloud->bCalm = bInCalm;
	Cloud->Size = Scale;
	Cloud->Lifetime = Seconds;
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pressure/Effects/M_AirPuff.M_AirPuff")))
	{
		Cloud->Mesh->SetMaterial(0, Material);
	}
	const float Phase = FMath::FRandRange(0.f, UE_TWO_PI);
	for (int32 i = 0; i < Puffs; ++i)
	{
		const float Angle = Phase + UE_TWO_PI * i / Puffs;
		Cloud->Directions.Add(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f));
		Cloud->Mesh->AddInstance(FTransform(FQuat::Identity, Feet, FVector(APressureAirPuff::PuffScale(0.f) * Scale)), true);
	}
}

void APressureAirPuff::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = Age / Lifetime;
	if (T >= 1.f)
	{
		Destroy();
		return;
	}
	const FVector Origin = GetActorLocation();
	for (int32 i = 0; i < Directions.Num(); ++i)
	{
		// Spread out and a little down, quickly at first and then settling.
		const float Out = bCalm ? 0.f : 45.f * Size * (1.f - FMath::Square(1.f - T));
		const FVector At = Origin + Directions[i] * Out + FVector(0.f, 0.f, (Size > 1.f ? 25.f : -10.f) * T);
		Mesh->UpdateInstanceTransform(i, FTransform(FQuat::Identity, At, FVector(PuffScale(T) * Size)), true, true);
	}
}
