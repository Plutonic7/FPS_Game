// PRESSURE - blood spray and splats. Materials come from Scripts/import_blood_assets.py.

#include "PressureBlood.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 MaxDrops = 40;
	constexpr int32 MaxDecals = 64;
	constexpr float DecalLife = 20.f;
	TArray<TWeakObjectPtr<UDecalComponent>> Decals; // oldest first
}

APressureBlood::APressureBlood()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Drops"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh->SetStaticMesh(Cube.Object);
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetCastShadow(false);
	RootComponent = Mesh;
}

void APressureBlood::Spray(UWorld* World, const FVector& Point, const FVector& Normal, float Damage, bool bKill)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	APressureBlood* Burst = World->SpawnActor<APressureBlood>(Point, FRotator::ZeroRotator);
	if (!Burst)
	{
		return;
	}
	Burst->Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pressure/Blood/M_Blood.M_Blood")));
	Burst->DecalSize = FMath::Clamp(30.f + Damage * 0.6f, 30.f, 90.f);
	const int32 Count = FMath::Clamp(FMath::RoundToInt(Damage / 5.f) * (bKill ? 2 : 1), 1, MaxDrops);
	for (int32 i = 0; i < Count; ++i)
	{
		FDrop Drop;
		Drop.Location = Point;
		Drop.Velocity = FMath::VRandCone(Normal.GetSafeNormal(), FMath::DegreesToRadians(30.f)) * FMath::FRandRange(350.f, 950.f); // a tight exit cone behind the victim
		Drop.Scale = FMath::FRandRange(0.02f, 0.04f);
		Drop.Life = FMath::FRandRange(0.6f, 1.f);
		Burst->Drops.Add(Drop);
		Burst->Mesh->AddInstance(FTransform(FQuat::Identity, Point, FVector(Drop.Scale)), true);
	}
}

void APressureBlood::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bool bAny = false;
	for (int32 i = 0; i < Drops.Num(); ++i)
	{
		FDrop& Drop = Drops[i];
		if (Drop.Life <= 0.f)
		{
			continue;
		}
		Drop.Life -= DeltaSeconds;
		Drop.Velocity.Z -= 980.f * DeltaSeconds;
		const FVector Next = Drop.Location + Drop.Velocity * DeltaSeconds;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Drop.Location, Next, ECC_Visibility))
		{
			Splat(Hit);
			Drop.Life = 0.f;
		}
		Drop.Location = Next;
		bAny |= Drop.Life > 0.f;
		Mesh->UpdateInstanceTransform(i, FTransform(FQuat::Identity, Next, FVector(Drop.Life > 0.f ? Drop.Scale : 0.f)), true, true);
	}
	if (!bAny)
	{
		Destroy();
	}
}

void APressureBlood::Splat(const FHitResult& Hit)
{
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pressure/Blood/M_BloodDecal.M_BloodDecal"));
	if (!Material)
	{
		return;
	}
	FRotator Facing = (-Hit.ImpactNormal).Rotation();
	Facing.Roll = FMath::FRandRange(0.f, 360.f);
	UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(this, Material,
		FVector(8.f, DecalSize * 0.5f, DecalSize * 0.5f), Hit.ImpactPoint, Facing, DecalLife);
	if (!Decal)
	{
		return;
	}
	Decal->SetFadeScreenSize(0.f);
	Decals.RemoveAll([](const TWeakObjectPtr<UDecalComponent>& D) { return !D.IsValid(); });
	Decals.Add(Decal);
	while (Decals.Num() > MaxDecals)
	{
		Decals[0]->DestroyComponent();
		Decals.RemoveAt(0);
	}
}
