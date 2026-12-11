// PRESSURE - nails and rockets.

#include "PressureProjectile.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PressureCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/PressureArsenalComponent.h"

namespace
{
	constexpr float RocketSelfKnockback = 900.f;
}

APressureProjectile::APressureProjectile()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	InitialLifeSpan = 5.f;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(6.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RootComponent = Sphere;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh->SetStaticMesh(Cube.Object);
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetupAttachment(Sphere);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
}

void APressureProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureProjectile, Weapon);
}

void APressureProjectile::Init(EPressureWeapon InWeapon, AController* InShooter, bool bInStylish)
{
	Weapon = InWeapon;
	Shooter = InShooter;
	bStylish = bInStylish;
	OnRep_Weapon();
	Movement->Velocity = GetActorForwardVector() * FPressureArsenalRules::Spec(Weapon).ProjectileSpeed;
	Movement->UpdateComponentVelocity();
	if (APawn* Pawn = InShooter ? InShooter->GetPawn() : nullptr)
	{
		Sphere->IgnoreActorWhenMoving(Pawn, true);
	}
	Sphere->OnComponentBeginOverlap.AddDynamic(this, &APressureProjectile::OnPawn);
	Movement->OnProjectileStop.AddDynamic(this, &APressureProjectile::OnWorld);
}

void APressureProjectile::OnRep_Weapon()
{
	Mesh->SetRelativeScale3D(Weapon == EPressureWeapon::RocketArm ? FVector(0.4f, 0.14f, 0.14f) : FVector(0.2f, 0.02f, 0.02f));
}

void APressureProjectile::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	Movement->Velocity = NewVelocity;
}

void APressureProjectile::OnPawn(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool bFromSweep, const FHitResult& Hit)
{
	const APawn* ShooterPawn = Shooter.IsValid() ? Shooter->GetPawn() : nullptr;
	const APressureCharacter* Fighter = Cast<APressureCharacter>(Other);
	if (Other && Other != ShooterPawn && !(Fighter && Fighter->IsDead()))
	{
		FHitResult At = Hit;
		if (!bFromSweep)
		{
			At.ImpactPoint = GetActorLocation();
		}
		Impact(Other, At);
	}
}

void APressureProjectile::OnWorld(const FHitResult& Hit)
{
	Impact(nullptr, Hit);
}

void APressureProjectile::Impact(AActor* Direct, const FHitResult& Hit)
{
	if (bSpent || !HasAuthority())
	{
		return;
	}
	bSpent = true;
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(Weapon);
	if (Direct)
	{
		Deal(Direct, Spec.Damage, GetActorForwardVector(), Hit);
	}
	if (Spec.SplashRadius > 0.f)
	{
		Splash(Direct ? GetActorLocation() : FVector(Hit.ImpactPoint) + Hit.ImpactNormal * 10.f);
	}
	Destroy();
}

void APressureProjectile::Splash(const FVector& At)
{
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(Weapon);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, At, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Spec.SplashRadius), FCollisionQueryParams(SCENE_QUERY_STAT(PressureSplash), false, this));
	TArray<AActor*, TInlineAllocator<8>> Seen;
	const APawn* ShooterPawn = Shooter.IsValid() ? Shooter->GetPawn() : nullptr;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Victim = Overlap.GetActor();
		if (!Victim || Seen.Contains(Victim))
		{
			continue;
		}
		Seen.Add(Victim);
		FCollisionQueryParams Sight(SCENE_QUERY_STAT(PressureSplashSight), false, Victim);
		const FVector Away = Victim->GetActorLocation() - At;
		if (GetWorld()->LineTraceTestByChannel(At, Victim->GetActorLocation(), ECC_Visibility, Sight))
		{
			continue;
		}
		const float Falloff = FMath::Clamp(1.f - Away.Size() / Spec.SplashRadius, 0.f, 1.f);
		if (Victim == ShooterPawn)
		{
			// Your own blast: a quarter of the damage, never finishing you off from above 15, and a push (rocket jump).
			APressureCharacter* Self = Cast<APressureCharacter>(Victim);
			if (Self && !Self->IsDead())
			{
				Self->ServerLaunch(Self->GetVelocity() + Away.GetSafeNormal() * RocketSelfKnockback * Falloff); // keeps your momentum
				const float Hurt = FPressureArsenalRules::SelfDamage(Spec.SplashDamage * Falloff, Self->GetHealth());
				UGameplayStatics::ApplyDamage(Self, Hurt, Shooter.Get(), this, UDamageType::StaticClass());
			}
			continue;
		}
		FHitResult Hit;
		Hit.ImpactPoint = Victim->GetActorLocation() - Away.GetSafeNormal() * 30.f;
		Hit.ImpactNormal = -Away.GetSafeNormal();
		Deal(Victim, Spec.SplashDamage * Falloff, Away.GetSafeNormal(), Hit);
	}
}

void APressureProjectile::Deal(AActor* Victim, float Amount, const FVector& Dir, const FHitResult& Hit)
{
	APressureCharacter* Pawn = Shooter.IsValid() ? Cast<APressureCharacter>(Shooter->GetPawn()) : nullptr;
	if (Pawn)
	{
		Pawn->GetArsenal()->ServerDamage(Victim, Amount, Dir, Hit, false, Weapon, bStylish);
	}
	else
	{
		UGameplayStatics::ApplyPointDamage(Victim, Amount, Dir, Hit, Shooter.Get(), this, UDamageType::StaticClass());
	}
}
