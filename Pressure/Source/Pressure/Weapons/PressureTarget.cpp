// PRESSURE - training targets (placed by Scripts/build_test_arena.py).

#include "PressureTarget.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Combat/PressureComboComponent.h"
#include "EngineUtils.h"
#include "PressureCharacter.h"
#include "PressureProjectile.h"
#include "TimerManager.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float DownTime = 3.f;
	constexpr float ShootEvery = 3.5f;
	constexpr float ShootRange = 2000.f;
	constexpr float BladeSpeed = 1500.f;
	TAutoConsoleVariable<int32> CVarShoots(TEXT("pressure.DummyShoots"), 1, TEXT("Training targets throw blades at nearby players."));
}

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

	StateLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StateLabel"));
	StateLabel->SetupAttachment(Floor);
	StateLabel->SetRelativeLocation(FVector(0.f, 0.f, 285.f));
	StateLabel->SetFont(Font.Object);
	StateLabel->SetWorldSize(18.f);
	StateLabel->SetHorizontalAlignment(EHTA_Center);
	StateLabel->SetTextRenderColor(FColor(190, 190, 190));
	StateLabel->SetText(FText::FromString(TEXT("BLADES OFF  [E]")));
}

void APressureTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureTarget, LastDamage);
	DOREPLIFETIME(APressureTarget, bShooting);
	DOREPLIFETIME(APressureTarget, Hits);
	DOREPLIFETIME(APressureTarget, Health);
}

float APressureTarget::TakeDamage(float Amount, FDamageEvent const& Event, AController* EventInstigator, AActor* Causer)
{
	if (IsDown())
	{
		return 0.f;
	}
	const float Actual = Super::TakeDamage(Amount, Event, EventInstigator, Causer);
	if (HasAuthority() && Actual > 0.f)
	{
		LastDamage = Actual;
		++Hits;
		OnRep_Hits();
		Health = FMath::Max(0.f, Health - Actual);
		OnRep_Health();
		if (IsDown())
		{
			FTimerHandle Handle;
			GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this] { Health = 350.f; OnRep_Health(); }), DownTime, false);
		}
	}
	return Actual;
}

void APressureTarget::OnRep_Health()
{
	Body->SetVisibility(!IsDown());
	Head->SetVisibility(!IsDown());
}

void APressureTarget::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Shooting();
	if (HasAuthority())
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &APressureTarget::ServerShoot, ShootEvery, true);
	}
}

void APressureTarget::ServerShoot()
{
	if (IsDown() || !bShooting || !CVarShoots.GetValueOnGameThread())
	{
		return;
	}
	const FVector Eye = GetActorLocation() + FVector(0.f, 0.f, 150.f);
	for (TActorIterator<APressureCharacter> It(GetWorld()); It; ++It)
	{
		const float Distance = FVector::Dist(It->GetActorLocation(), GetActorLocation());
		if (It->IsDead() || Distance > ShootRange || !PressureCombat::CanSee(GetWorld(), Eye, *It))
		{
			continue;
		}
		// Only the target nearest to a player throws, so a row of them is not a firing squad.
		bool bNearest = true;
		for (TActorIterator<APressureTarget> Other(GetWorld()); Other; ++Other)
		{
			bNearest &= *Other == this || Other->IsDown() || FVector::Dist(It->GetActorLocation(), Other->GetActorLocation()) >= Distance;
		}
		if (!bNearest)
		{
			continue;
		}
		const FVector Dir = (It->GetActorLocation() - Eye).GetSafeNormal();
		if (APressureProjectile* Blade = GetWorld()->SpawnActor<APressureProjectile>(Eye + Dir * 60.f, Dir.Rotation()))
		{
			Blade->Init(EPressureWeapon::Saw, this, BladeSpeed, 2);
		}
		return;
	}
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

void APressureTarget::OnRep_Shooting()
{
	StateLabel->SetText(FText::FromString(bShooting ? TEXT("BLADES ON  [E]") : TEXT("BLADES OFF  [E]")));
	StateLabel->SetTextRenderColor(bShooting ? FColor(255, 150, 40) : FColor(190, 190, 190));
}

void APressureTarget::ServerToggleShooting()
{
	bShooting = !bShooting;
	OnRep_Shooting();
}

APressureTarget* APressureTarget::FindInReach(const APawn* Pawn)
{
	constexpr float Reach = 350.f;
	constexpr float MinAim = 0.7f; // within about 45 degrees of where you look
	APressureTarget* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	if (!Pawn || !Pawn->GetWorld())
	{
		return nullptr;
	}
	const FVector Aim = Pawn->GetBaseAimRotation().Vector();
	for (TActorIterator<APressureTarget> It(Pawn->GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() + FVector(0.f, 0.f, 100.f) - Pawn->GetPawnViewLocation();
		const float Distance = To.Size();
		if (Distance <= Reach && FVector::DotProduct(Aim, To / FMath::Max(Distance, 1.f)) >= MinAim && Distance < BestDistance)
		{
			Best = *It;
			BestDistance = Distance;
		}
	}
	return Best;
}
