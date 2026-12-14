// PRESSURE - everything that flies.

#include "PressureProjectile.h"
#include "Combat/PressureComboComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "PressureCharacter.h"
#include "PressureTracer.h"
#include "Weapons/PressureArsenalComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RocketSelfKnockback = 900.f;
	constexpr float AxeOutTime = 0.4f;      // about 10 m before it turns back
	constexpr float AxeCatchRange = 150.f;
	constexpr float SmackSpeedScale = 2.2f;
	constexpr float RallySpeedStep = 1.35f;
	constexpr float RallySpeedCap = 2.5f;
	constexpr float HomingDegrees = 90.f;   // "homes gently": degrees it can turn per second
	constexpr float ProjectileLife = 5.f;
	constexpr float SlowRange = FPressureRules::ShotSlowRange;
	constexpr float SlowSpeed = FPressureRules::ShotSlowSpeed;
}

APressureProjectile::APressureProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	InitialLifeSpan = ProjectileLife;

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

	Trail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trail"));
	Trail->SetStaticMesh(Cube.Object);
	Trail->SetCollisionProfileName(TEXT("NoCollision"));
	Trail->SetCastShadow(false);
	Trail->SetupAttachment(Sphere);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
}

void APressureProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureProjectile, Weapon);
	DOREPLIFETIME(APressureProjectile, Source);
	DOREPLIFETIME(APressureProjectile, HomingTarget);
	DOREPLIFETIME(APressureProjectile, Rally);
	DOREPLIFETIME(APressureProjectile, bReturning);
	DOREPLIFETIME(APressureProjectile, bSmackUsed);
	DOREPLIFETIME(APressureProjectile, bShuriken);
}

void APressureProjectile::Init(EPressureWeapon InWeapon, AActor* InSource, float Speed, int32 InRank)
{
	Weapon = InWeapon;
	Source = InSource;
	SourceRank = InRank;
	OnRep_Look();
	Fly(GetActorForwardVector(), Speed);
	if (InSource)
	{
		Sphere->IgnoreActorWhenMoving(InSource, true);
	}
	Sphere->OnComponentBeginOverlap.AddDynamic(this, &APressureProjectile::OnPawn);
	Movement->OnProjectileStop.AddDynamic(this, &APressureProjectile::OnWorld);
}

void APressureProjectile::SetVolley(int32 Id, int32 InRank, float InDamageScale)
{
	VolleyId = Id;
	SourceRank = InRank;
	DamageScale = InDamageScale;
}

float APressureProjectile::GetSpeed() const
{
	return GetVelocity().Size();
}

void APressureProjectile::Fly(const FVector& Dir, float Speed)
{
	Movement->SetUpdatedComponent(Sphere); // a wall stop detaches it
	Movement->Velocity = Dir.GetSafeNormal() * Speed;
	Movement->UpdateComponentVelocity();
}

void APressureProjectile::OnRep_Look()
{
	FVector Size(0.2f, 0.02f, 0.02f);
	switch (Weapon)
	{
	case EPressureWeapon::RocketArm: Size = FVector(0.4f, 0.14f, 0.14f); break;
	case EPressureWeapon::Saw:       Size = FVector(0.24f, 0.24f, 0.02f); break;
	case EPressureWeapon::Axe:       Size = FVector(0.55f, 0.06f, 0.3f); break;
	case EPressureWeapon::Coin:      Size = FVector(0.1f, 0.1f, 0.03f); break;
	default: break;
	}
	if (bShuriken)
	{
		// Two thin flat squares crossed at 45 degrees: an eight-point star about 18 cm across, dark steel.
		Size = FVector(0.13f, 0.13f, 0.012f);
		UMaterialInterface* Steel = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pressure/Arena/Materials/MI_AR_Steel"));
		if (Steel) { Mesh->SetMaterial(0, Steel); }
		if (!StarB)
		{
			StarB = NewObject<UStaticMeshComponent>(this, TEXT("StarB"));
			StarB->SetStaticMesh(Mesh->GetStaticMesh());
			StarB->SetCollisionProfileName(TEXT("NoCollision"));
			StarB->SetupAttachment(Mesh);
			StarB->SetRelativeRotation(FRotator(0.f, 45.f, 0.f));
			if (Steel) { StarB->SetMaterial(0, Steel); }
			StarB->RegisterComponent();
		}
	}
	// Each rally return burns bigger.
	Mesh->SetRelativeScale3D(Size * (1.f + 0.35f * FMath::Min<int32>(Rally, 4)));
	if (Rally > 0)
	{
		if (UMaterialInterface* Hot = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pressure/Arena/Materials/MI_AR_E_Red")))
		{
			Mesh->SetMaterial(0, Hot);
		}
	}
	if (Trail && GetNetMode() != NM_DedicatedServer)
	{
		FLinearColor Colour(1.f, 0.7f, 0.25f); // nails and blades: amber
		switch (Weapon)
		{
		case EPressureWeapon::RocketArm: Colour = FLinearColor(1.f, 0.4f, 0.08f); break;
		case EPressureWeapon::Axe:       Colour = FLinearColor(0.75f, 0.85f, 1.f); break;
		case EPressureWeapon::Coin:      Colour = FLinearColor(1.f, 0.85f, 0.3f); break;
		case EPressureWeapon::Saw:       Colour = FLinearColor(0.7f, 0.95f, 1.f); break;
		default: break;
		}
		if (Rally > 0)
		{
			Colour = FLinearColor(1.f, 0.12f, 0.1f); // a rallied shot burns red
		}
		TrailPaint = APressureTracer::Paint(Trail, Colour);
	}
	// The returning axe passes through walls to get back to you.
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, bReturning ? ECR_Ignore : ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_WorldDynamic, bReturning ? ECR_Ignore : ECR_Block);
}

void APressureProjectile::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	Movement->SetUpdatedComponent(Sphere);
	Movement->Velocity = NewVelocity;
}

void APressureProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// The streak behind it is as long as it travels in a twentieth of a second, so a fast rocket leaves a long one.
	if (bShuriken)
	{
		Mesh->AddLocalRotation(FRotator(0.f, 1260.f * DeltaSeconds, 0.f)); // spins flat, three and a half turns a second
	}
	if (Trail)
	{
		const float Length = FPressureTracerRules::TrailLength(GetVelocity().Size());
		const float Width = Weapon == EPressureWeapon::RocketArm ? 9.f : Weapon == EPressureWeapon::Axe ? 5.f : 2.f;
		Trail->SetRelativeLocation(FVector(-Length * 0.5f, 0.f, 0.f));
		Trail->SetRelativeScale3D(FVector(Length / 100.f, Width / 100.f, Width / 100.f));
	}
	if (!HasAuthority())
	{
		return;
	}
	SlowNearTargets(DeltaSeconds);
	if (CruiseSpeed <= 0.f)
	{
		Age += DeltaSeconds; // a slowed axe must not turn back before it arrives
	}
	if (Weapon == EPressureWeapon::Axe && !bParried)
	{
		if (!bReturning && !bSmacked && Age >= AxeOutTime)
		{
			StartReturn();
		}
		if (bReturning)
		{
			const FVector To = Source ? Source->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
			if (!Source || To.Size() <= AxeCatchRange)
			{
				Destroy(); // caught
				return;
			}
			Fly(To, FPressureArsenalRules::Spec(Weapon).ProjectileSpeed);
			return;
		}
	}
	if (HomingTarget && PressureCombat::IsAlive(HomingTarget))
	{
		const FVector Aim = HomingTarget->GetActorLocation() + FVector(0.f, 0.f, HomingTarget->IsA<APawn>() ? 0.f : 100.f);
		const FVector Now = GetVelocity().GetSafeNormal();
		const FVector Want = (Aim - GetActorLocation()).GetSafeNormal();
		const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Now, Want), -1.f, 1.f));
		if (Angle > KINDA_SMALL_NUMBER)
		{
			const float Step = FMath::Min(1.f, FMath::DegreesToRadians(HomingDegrees) * DeltaSeconds / Angle);
			Fly(FMath::Lerp(Now, Want, Step), GetSpeed());
		}
	}
}

void APressureProjectile::SlowNearTargets(float DeltaSeconds)
{
	bool bClosing = false;
	const float Reach = SlowRange + GetSpeed() * DeltaSeconds;
	for (TActorIterator<APressureCharacter> It(GetWorld()); It && !bReturning && !bClosing; ++It)
	{
		bClosing = *It != Source && !It->IsDead() && !AlreadyHit.Contains(*It) && PressureCombat::IsEnemy(Source, *It)
			&& FVector::Dist(GetActorLocation(), It->GetActorLocation()) <= Reach && SecondsToHit(*It) < 100.f;
	}
	if (bClosing && CruiseSpeed <= 0.f && GetSpeed() > SlowSpeed)
	{
		CruiseSpeed = GetSpeed();
		Fly(GetVelocity(), SlowSpeed);
	}
	else if (!bClosing && CruiseSpeed > 0.f)
	{
		Fly(GetVelocity(), CruiseSpeed);
		CruiseSpeed = 0.f;
	}
}

void APressureProjectile::StartReturn()
{
	CruiseSpeed = 0.f;
	bReturning = true;
	HomingTarget = nullptr;
	OnRep_Look();
	SetLifeSpan(ProjectileLife);
}

bool APressureProjectile::CanBeParriedBy(const APressureCharacter* Who) const
{
	// Everything that flies can be parried.
	return !bReturning && Who && Source != Who && PressureCombat::IsEnemy(Who, Source);
}

float APressureProjectile::SecondsToHit(const AActor* Who) const
{
	const FVector Velocity = GetVelocity();
	const float Speed = Velocity.Size();
	const FVector To = Who->GetActorLocation() - GetActorLocation();
	const float Along = Speed > 1.f ? FVector::DotProduct(To, Velocity / Speed) : -1.f;
	if (Along <= 0.f || (To - Velocity / Speed * Along).Size() > 160.f) // passing wide
	{
		return 100.f;
	}
	return FPressureRules::SecondsToReach(To.Size(), Speed);
}

bool APressureProjectile::CanBeSmackedBy(const APressureCharacter* Who) const
{
	return Weapon == EPressureWeapon::Axe && bReturning && !bSmackUsed && Who && Source == Who;
}

void APressureProjectile::Reflect(APressureCharacter* By, bool bIsPerfect, int32 InRank)
{
	AActor* Sender = Source;
	if (Source)
	{
		Sphere->IgnoreActorWhenMoving(Source, false);
	}
	Source = By;
	Sphere->IgnoreActorWhenMoving(By, true);
	HomingTarget = Sender;
	Rally = static_cast<uint8>(FMath::Min(Rally + 1, 250));
	bParried = true;
	bPerfect = bIsPerfect;
	bSmacked = false;
	bTrickShot = false;
	SourceRank = InRank;
	VolleyId = 0;
	DamageScale = 1.f;
	AlreadyHit.Reset();
	const float Base = FMath::Max(FPressureArsenalRules::Spec(Weapon).ProjectileSpeed, 1500.f);
	const float Speed = FMath::Min((CruiseSpeed > 0.f ? CruiseSpeed : GetSpeed()) * RallySpeedStep, Base * RallySpeedCap);
	CruiseSpeed = 0.f;
	const FVector Back = Sender ? Sender->GetActorLocation() + FVector(0.f, 0.f, Sender->IsA<APawn>() ? 0.f : 100.f) - GetActorLocation()
		: -GetVelocity();
	SetLifeSpan(ProjectileLife);
	OnRep_Look();
	Fly(Back, Speed);
}

void APressureProjectile::Smack(const FVector& Dir, AActor* Target, int32 InRank)
{
	bSmackUsed = true; // one smack per throw
	bSmacked = true;
	bReturning = false;
	CruiseSpeed = 0.f;
	HomingTarget = Target;
	SourceRank = InRank;
	AlreadyHit.Reset();
	SetLifeSpan(ProjectileLife);
	OnRep_Look();
	Fly(Dir, FPressureArsenalRules::Spec(Weapon).ProjectileSpeed * SmackSpeedScale);
}

void APressureProjectile::TryTrickShot(APressureCharacter* By, const FVector& Origin, const FVector& Dir, float Range)
{
	if (Weapon != EPressureWeapon::RocketArm || Source != By || bTrickShot || bParried
		|| FMath::PointDistToSegment(GetActorLocation(), Origin, Origin + Dir * Range) > 70.f)
	{
		return;
	}
	bTrickShot = true;
	SourceRank = -1; // judged at your rank when it lands
	LitAtFire = -1;
	AActor* Target = PressureCombat::AimedEnemy(By, Origin, Dir, 20.f, 6000.f);
	HomingTarget = Target;
	Rally = 1; // burns bright
	OnRep_Look();
	const FVector Out = Target ? Target->GetActorLocation() - GetActorLocation() : Dir;
	Fly(Out, GetSpeed() * 1.5f);
}

void APressureProjectile::OnPawn(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool bFromSweep, const FHitResult& Hit)
{
	if (!HasAuthority() || bSpent || bReturning || !Other || Other == Source || AlreadyHit.Contains(Other)
		|| !PressureCombat::IsAlive(Other) || !PressureCombat::IsEnemy(Source, Other))
	{
		return;
	}
	FHitResult At = Hit;
	if (!bFromSweep)
	{
		At.ImpactPoint = GetActorLocation();
	}
	Impact(Other, At);
}

void APressureProjectile::OnWorld(const FHitResult& Hit)
{
	if (!HasAuthority())
	{
		return;
	}
	if (Weapon == EPressureWeapon::Axe && !bParried)
	{
		StartReturn();
		return;
	}
	Impact(nullptr, Hit);
}

void APressureProjectile::Impact(AActor* Direct, const FHitResult& Hit)
{
	if (bSpent || !HasAuthority())
	{
		return;
	}
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(Weapon);
	const FVector Point = Direct ? FVector(Hit.ImpactPoint) : FVector(Hit.ImpactPoint) + Hit.ImpactNormal * 10.f;
	if (Direct)
	{
		AlreadyHit.Add(Direct);
		Deal(Direct, GetActorForwardVector(), Point, true);
	}
	if (!Direct && Weapon == EPressureWeapon::Nailgun) // a nail that sticks in the level leaves a hole
	{
		if (const APressureCharacter* Shooter = Cast<APressureCharacter>(Source)) { if (UPressureArsenalComponent* Arsenal = Shooter->GetArsenal()) { Arsenal->ShowBulletHoles({ FVector_NetQuantize(Hit.ImpactPoint) }, { FVector_NetQuantizeNormal(Hit.ImpactNormal) }); } }
	}
	if (Weapon == EPressureWeapon::Axe && !bParried)
	{
		if (bSmacked)
		{
			StartReturn(); // it comes home to be caught
		}
		return; // thrown out: flies on and returns
	}
	bSpent = true;
	if (Spec.SplashRadius > 0.f)
	{
		Splash(Direct ? GetActorLocation() : Point, Direct);
	}
	Destroy();
}

void APressureProjectile::Splash(const FVector& At, AActor* Direct)
{
	const FPressureWeaponSpec& Spec = FPressureArsenalRules::Spec(Weapon);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, At, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Spec.SplashRadius), FCollisionQueryParams(SCENE_QUERY_STAT(PressureSplash), false, this));
	TArray<AActor*, TInlineAllocator<8>> Seen;
	bool bCounted = Direct != nullptr;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Victim = Overlap.GetActor();
		if (!Victim || Victim == Direct || Seen.Contains(Victim))
		{
			continue;
		}
		Seen.Add(Victim);
		if (!PressureCombat::CanSee(GetWorld(), At, Victim))
		{
			continue;
		}
		const FVector Away = Victim->GetActorLocation() - At;
		if (Victim == Source)
		{
			// Your own blast: a quarter of the damage, never finishing you off from above 15, and a push (rocket jump).
			APressureCharacter* Self = Cast<APressureCharacter>(Victim);
			if (Self && !Self->IsDead())
			{
				const float Falloff = FMath::Clamp(1.f - Away.Size() / Spec.SplashRadius, 0.f, 1.f);
				Self->ServerLaunch(Self->GetVelocity() + Away.GetSafeNormal() * RocketSelfKnockback * Falloff); // keeps your momentum
				const float Hurt = FPressureArsenalRules::SelfDamage(Spec.SelfSplash * Falloff, Self->GetHealth());
				UGameplayStatics::ApplyDamage(Self, Hurt, Self->GetController(), Self, UDamageType::StaticClass());
			}
			continue;
		}
		if (PressureCombat::IsEnemy(Source, Victim) && PressureCombat::IsAlive(Victim))
		{
			Deal(Victim, Away.GetSafeNormal(), Victim->GetActorLocation() - Away.GetSafeNormal() * 30.f, !bCounted);
			bCounted = true;
		}
	}
}

void APressureProjectile::Deal(AActor* Victim, const FVector& Dir, const FVector& Point, bool bCountHit)
{
	APressureCharacter* Fighter = Cast<APressureCharacter>(Source);
	if (!Fighter)
	{
		// A training dummy's shot: stings, but never kills.
		const float Health = PressureCombat::Health(Victim);
		UGameplayStatics::ApplyDamage(Victim, Health - FPressureRules::Hurt(Health, FPressureRules::Damage(2), 2, false), nullptr, Source, UDamageType::StaticClass());
		return;
	}
	if (Fighter->IsDead())
	{
		return;
	}
	FPressureStrike Strike;
	Strike.Victim = Victim;
	Strike.Attack = Weapon;
	Strike.SourceRank = SourceRank;
	Strike.LitAtFire = LitAtFire;
	Strike.Point = Point;
	Strike.Dir = Dir;
	Strike.bCountHit = bCountHit;
	Strike.DamageScale = DamageScale;
	Strike.bReturn = bParried;
	if (bParried && bPerfect)
	{
		Strike.Trick = EPressureTrick::PerfectParry;
	}
	else if (bTrickShot)
	{
		Strike.Trick = EPressureTrick::Rocket;
	}
	if (bSmacked)
	{
		Strike.bSmacked = true;
		Strike.Bonus = EPressureTrick::AxeSmack;
	}
	if (Weapon == EPressureWeapon::Coin)
	{
		Strike.Bonus = EPressureTrick::Coin;
	}
	if (VolleyId != 0)
	{
		Fighter->GetCombo()->ServerVolleyHit(VolleyId, Strike);
	}
	else
	{
		Fighter->GetCombo()->ServerStrike(Strike);
	}
}
