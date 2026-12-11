#include "PressureTracer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

APressureTracer::APressureTracer()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Streak"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh->SetStaticMesh(Cube.Object);
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetCastShadow(false);
	RootComponent = Mesh;
}

UMaterialInstanceDynamic* APressureTracer::Paint(UStaticMeshComponent* Mesh, const FLinearColor& Colour)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pressure/Effects/M_Tracer"));
	if (!Mesh || !Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, Mesh);
	Instance->SetVectorParameterValue(TEXT("Colour"), Colour);
	Mesh->SetMaterial(0, Instance);
	return Instance;
}

void APressureTracer::Spawn(UWorld* World, const FVector& Start, const FVector& End, const FLinearColor& Colour, float Thickness, float InLife)
{
	const FVector Along = End - Start;
	const float Length = Along.Size();
	if (!World || World->GetNetMode() == NM_DedicatedServer || Length < 20.f)
	{
		return;
	}
	APressureTracer* Streak = World->SpawnActor<APressureTracer>(Start + Along * 0.5f, Along.Rotation());
	if (!Streak)
	{
		return;
	}
	Streak->Life = InLife;
	Streak->Width = Thickness;
	Streak->Mesh->SetWorldScale3D(FVector(Length / 100.f, Thickness / 100.f, Thickness / 100.f));
	Streak->Paint_ = Paint(Streak->Mesh, Colour);
}

void APressureTracer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = Age / Life;
	if (T >= 1.f)
	{
		Destroy();
		return;
	}
	const float Fade = FPressureTracerRules::Fade(T);
	if (Paint_)
	{
		Paint_->SetScalarParameterValue(TEXT("Opacity"), Fade);
	}
	const FVector Scale = Mesh->GetComponentScale();
	Mesh->SetWorldScale3D(FVector(Scale.X, Width / 100.f * (0.4f + 0.6f * Fade), Width / 100.f * (0.4f + 0.6f * Fade)));
}
