// PRESSURE - the training dummy that fights back.

#include "Weapons/PressureSparringDummy.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PressureCharacter.h"
#include "UObject/ConstructorHelpers.h"

APressureSparringDummy::APressureSparringDummy()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Shoulder = CreateDefaultSubobject<USceneComponent>(TEXT("Shoulder"));
	Shoulder->SetupAttachment(RootComponent);
	Shoulder->SetRelativeLocation(FVector(0.f, 42.f, 40.f));
	Arm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Arm"));
	Arm->SetupAttachment(Shoulder);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	Arm->SetStaticMesh(Cylinder.Object);
	Arm->SetRelativeScale3D(FVector(0.14f, 0.14f, 0.85f));
	Arm->SetRelativeLocation(FVector(0.f, 0.f, -42.f)); // hangs from the shoulder
	Arm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Metal(TEXT("/Game/Pressure/Ship/M_SH_Trim"));
	Arm->SetMaterial(0, Metal.Object);
	Warning = CreateDefaultSubobject<UPointLightComponent>(TEXT("Warning"));
	Warning->SetupAttachment(RootComponent);
	Warning->SetRelativeLocation(FVector(60.f, 0.f, 70.f));
	Warning->SetLightColor(FLinearColor(1.f, 0.03f, 0.02f));
	Warning->SetIntensityUnits(ELightUnits::Candelas);
	Warning->SetIntensity(60.f);
	Warning->SetAttenuationRadius(450.f);
	Warning->SetCastShadows(false);
	Warning->SetVisibility(false);
}

void APressureSparringDummy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Who's close, and who to face.
	TArray<APressureCharacter*> Near;
	const APressureCharacter* Closest = nullptr;
	float ClosestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - GetActorLocation();
		if (It->IsDead() || FMath::Abs(To.Z) > FPressureMeleeRules::MaxHeight)
		{
			continue;
		}
		if (To.Size2D() <= FPressureSparring::Reach)
		{
			Near.Add(*It);
		}
		if (To.Size2D() < ClosestDistance)
		{
			Closest = *It;
			ClosestDistance = To.Size2D();
		}
	}

	if (HasAuthority())
	{
		if (Cycle.Tick(DeltaSeconds, Near.Num() > 0))
		{
			for (APressureCharacter* Player : Near)
			{
				UGameplayStatics::ApplyDamage(Player, FPressureSparring::SwingDamage, nullptr, this, UDamageType::StaticClass());
				UE_LOG(LogTemp, Log, TEXT("Dummy hit %s, health %.1f"), *Player->GetName(), Player->GetHealth());
			}
		}
		Health = Cycle.Health;
		State = static_cast<uint8>(Cycle.State);
	}

	// What everyone sees.
	const bool bWindUp = State == static_cast<uint8>(EPressureDummyState::WindUp);
	const bool bDown = State == static_cast<uint8>(EPressureDummyState::Down);
	if (ShownState == static_cast<uint8>(EPressureDummyState::WindUp) && State == static_cast<uint8>(EPressureDummyState::Idle))
	{
		SwingShown = 0.25f;
	}
	ShownState = State;
	SwingShown = FMath::Max(0.f, SwingShown - DeltaSeconds);
	if (Closest && !bDown)
	{
		SetActorRotation(FRotator(0.f, (Closest->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.f));
	}
	// Angle of the arm about the side axis (positive = behind): rears up, then snaps out in front.
	const float Target = bWindUp ? 140.f : SwingShown > 0.f ? -100.f : bDown ? 0.f : -15.f;
	const FQuat Wanted(FVector::RightVector, FMath::DegreesToRadians(Target));
	Shoulder->SetRelativeRotation(FQuat::Slerp(Shoulder->GetRelativeRotation().Quaternion(), Wanted,
		FMath::Min(1.f, DeltaSeconds * (SwingShown > 0.f ? 30.f : 10.f))));
	Warning->SetVisibility(bWindUp);
}

float APressureSparringDummy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority())
	{
		return 0.f;
	}
	const float Taken = Cycle.Hurt(Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser));
	Health = Cycle.Health;
	State = static_cast<uint8>(Cycle.State);
	return Taken;
}

void APressureSparringDummy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureSparringDummy, Health);
	DOREPLIFETIME(APressureSparringDummy, State);
}
