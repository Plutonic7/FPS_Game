// PRESSURE - the spray of red shards where a blow lands.

#include "Weapons/PressureHitSpray.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 SprayShards = 20;
	constexpr float SprayLife = 0.35f;
}

APressureHitSpray::APressureHitSpray()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = SprayLife;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Plain(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	ShardMesh = Cube.Object;
	ShardMaterial = Plain.Object;
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(RootComponent);
	Flash->SetLightColor(FLinearColor(1.f, 0.05f, 0.02f));
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(40.f);
	Flash->SetAttenuationRadius(300.f);
	Flash->SetCastShadows(false);
}

void APressureHitSpray::Burst(UWorld* World, const FVector& At)
{
	if (World && World->GetNetMode() != NM_DedicatedServer)
	{
		World->SpawnActor<APressureHitSpray>(At, FRotator::ZeroRotator);
	}
}

void APressureHitSpray::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInstanceDynamic* Red = UMaterialInstanceDynamic::Create(ShardMaterial, this);
	Red->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.015f, 0.01f));
	for (int32 i = 0; i < SprayShards; ++i)
	{
		UStaticMeshComponent* Shard = NewObject<UStaticMeshComponent>(this);
		Shard->SetStaticMesh(ShardMesh);
		Shard->SetMaterial(0, Red);
		Shard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shard->SetCastShadow(false);
		Shard->SetupAttachment(RootComponent);
		Shard->RegisterComponent();
		Shard->SetRelativeScale3D(FVector(0.12f, 0.025f, 0.025f)); // long thin slivers
		const FVector Velocity = FMath::VRand() * FMath::FRandRange(180.f, 520.f);
		Shard->SetRelativeRotation(Velocity.Rotation());
		Shards.Add(Shard);
		Velocities.Add(Velocity);
	}
}

void APressureHitSpray::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	for (int32 i = 0; i < Shards.Num(); ++i)
	{
		Velocities[i].Z -= 900.f * DeltaSeconds;
		Shards[i]->AddRelativeLocation(Velocities[i] * DeltaSeconds);
	}
	Flash->SetIntensity(40.f * FMath::Max(0.f, GetLifeSpan() / SprayLife));
}
