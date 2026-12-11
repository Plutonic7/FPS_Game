// PRESSURE - training targets (placed by Scripts/build_test_arena.py).

#include "PressureTarget.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

APressureTarget::APressureTarget()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	// Origin on the floor, like the stations.
	USceneComponent* Floor = CreateDefaultSubobject<USceneComponent>(TEXT("Floor"));
	RootComponent = Floor;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(35.f, 100.f);
	Capsule->SetCollisionProfileName(TEXT("Pawn")); // shots, saw and splash look for pawns
	Capsule->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	Capsule->SetupAttachment(Floor);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Bone(TEXT("/Game/Pressure/Arena/Materials/MI_AR_Bone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HitGlow(TEXT("/Game/Pressure/Arena/Materials/MI_AR_E_Red"));
	static ConstructorHelpers::FObjectFinder<UFont> Font(TEXT("/Game/Pressure/Fonts/F_PressureSolid"));
	Calm = Bone.Object;
	Flash = HitGlow.Object;

	auto Part = [&](const TCHAR* Name, UStaticMesh* Mesh, float Z, const FVector& Scale)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetStaticMesh(Mesh);
		Component->SetMaterial(0, Bone.Object);
		Component->SetCollisionProfileName(TEXT("NoCollision"));
		Component->SetRelativeLocation(FVector(0.f, 0.f, Z));
		Component->SetRelativeScale3D(Scale);
		Component->SetupAttachment(Floor);
		return Component;
	};
	Body = Part(TEXT("Body"), Cylinder.Object, 75.f, FVector(0.6f, 0.6f, 1.5f));
	Head = Part(TEXT("Head"), Cube.Object, 175.f, FVector(0.45f, 0.45f, 0.45f));

	Number = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Number"));
	Number->SetupAttachment(Floor);
	Number->SetRelativeLocation(FVector(0.f, 0.f, 235.f));
	Number->SetFont(Font.Object);
	Number->SetWorldSize(45.f);
	Number->SetHorizontalAlignment(EHTA_Center);
	Number->SetTextRenderColor(FColor(255, 150, 40));
	Number->SetText(FText::GetEmpty());
}

void APressureTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureTarget, LastDamage);
	DOREPLIFETIME(APressureTarget, Hits);
}

float APressureTarget::TakeDamage(float Amount, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
	const float Actual = Super::TakeDamage(Amount, Event, EventInstigator, Causer);
	if (HasAuthority() && Actual > 0.f)
	{
		LastDamage = Actual;
		++Hits;
		OnRep_Hits();
	}
	return Actual;
}

void APressureTarget::OnRep_Hits()
{
	SinceHit = 0.f;
	Number->SetText(FText::AsNumber(FMath::RoundToInt(LastDamage)));
	Body->SetMaterial(0, Flash);
	Head->SetMaterial(0, Flash);
}

void APressureTarget::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (SinceHit >= 3.f)
	{
		return;
	}
	SinceHit += DeltaSeconds;
	if (SinceHit >= 0.12f)
	{
		Body->SetMaterial(0, Calm);
		Head->SetMaterial(0, Calm);
	}
	if (SinceHit >= 3.f)
	{
		Number->SetText(FText::GetEmpty());
	}
	else if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		FVector Eye;
		FRotator Look;
		PC->GetPlayerViewPoint(Eye, Look);
		Number->SetWorldRotation(FRotator(0.f, (Eye - Number->GetComponentLocation()).Rotation().Yaw, 0.f));
	}
}
