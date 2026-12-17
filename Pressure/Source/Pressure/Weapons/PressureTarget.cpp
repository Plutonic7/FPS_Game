// PRESSURE - training targets (placed by Scripts/build_test_arena.py).

#include "PressureTarget.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Combat/PressureComboComponent.h"
#include "EngineUtils.h"
#include "PressureAirPuff.h"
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
	constexpr float ThrowTime = 0.45f;  // the arm swing
	constexpr float ReleaseAt = 0.2f;   // the star leaves the hand here, at the top of the forward swing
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Dark(TEXT("/Game/Pressure/Arena/Materials/MI_AR_Dark"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeltOrange(TEXT("/Game/Pressure/Arena/Materials/MI_AR_E_Orange"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RedHead(TEXT("/Game/Pressure/Arena/Materials/MI_AR_Red"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> HitGlow(TEXT("/Game/Pressure/Arena/Materials/MI_AR_E_White"));
	static ConstructorHelpers::FObjectFinder<UFont> Font(TEXT("/Game/Pressure/Fonts/F_PressureSolid"));
	Calm = Dark.Object;
	Orange = BeltOrange.Object;
	Armed = RedHead.Object;
	Flash = HitGlow.Object;

	// A black training figure with an orange belt (Quinn 2026-12-12), about 1.85 m.
	Figure = CreateDefaultSubobject<USceneComponent>(TEXT("Figure"));
	Figure->SetupAttachment(Floor);
	auto Part = [&](const TCHAR* Name, UStaticMesh* Mesh, USceneComponent* Parent, const FVector& At, const FVector& Scale)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetStaticMesh(Mesh);
		Component->SetMaterial(0, Dark.Object);
		Component->SetCollisionProfileName(TEXT("NoCollision"));
		Component->SetRelativeLocation(At);
		Component->SetRelativeScale3D(Scale);
		Component->SetupAttachment(Parent);
		return Component;
	};
	auto Shoulder = [&](const TCHAR* Name, float Side)
	{
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(Name);
		Pivot->SetupAttachment(Figure);
		Pivot->SetRelativeLocation(FVector(0.f, 27.f * Side, 144.f));
		Pivot->SetRelativeRotation(FRotator(0.f, 0.f, 8.f * Side)); // arms hang a little away from the body
		return Pivot;
	};
	// New names: dummies saved in the level still carry the old Body/Head attachment to the floor.
	Body = Part(TEXT("Torso"), Cylinder.Object, Figure, FVector(0.f, 0.f, 118.f), FVector(0.42f, 0.32f, 0.62f));
	Belt = Part(TEXT("Belt"), Cylinder.Object, Figure, FVector(0.f, 0.f, 96.f), FVector(0.57f, 0.47f, 0.08f));
	Belt->SetMaterial(0, BeltOrange.Object);
	Head = Part(TEXT("HeadBall"), Ball.Object, Figure, FVector(0.f, 0.f, 168.f), FVector(0.33f));
	// A robe and a hood like the Emperor's (Quinn 2026-12-13), no face or hands: a long robe with a flared hem and the belt over it,
	// a mantle over the shoulders, a deep cowl with a brow that sags over the face, and a small peak.
	Limbs.Add(Part(TEXT("Robe"), Cylinder.Object, Figure, FVector(0.f, 0.f, 76.f), FVector(0.52f, 0.42f, 1.38f)));
	Limbs.Add(Part(TEXT("RobeHem"), Cylinder.Object, Figure, FVector(0.f, 0.f, 14.f), FVector(0.76f, 0.62f, 0.28f)));
	Limbs.Add(Part(TEXT("RobeSkirt"), Cylinder.Object, Figure, FVector(0.f, 0.f, 48.f), FVector(0.62f, 0.5f, 0.42f)));
	Limbs.Add(Part(TEXT("Mantle"), Ball.Object, Figure, FVector(0.f, 0.f, 143.f), FVector(0.62f, 0.5f, 0.22f)));
	Limbs.Add(Part(TEXT("HoodBack"), Ball.Object, Figure, FVector(-6.f, 0.f, 167.f), FVector(0.42f, 0.4f, 0.46f)));
	Limbs.Add(Part(TEXT("HoodBrow"), Ball.Object, Figure, FVector(5.f, 0.f, 171.f), FVector(0.42f, 0.4f, 0.26f)));
	Limbs.Add(Part(TEXT("HoodPeak"), Cone.Object, Figure, FVector(-9.f, 0.f, 188.f), FVector(0.3f, 0.3f, 0.26f)));
	Limbs.Add(Part(TEXT("LegL"), Cylinder.Object, Figure, FVector(0.f, -11.f, 44.f), FVector(0.15f, 0.15f, 0.88f)));
	Limbs.Add(Part(TEXT("LegR"), Cylinder.Object, Figure, FVector(0.f, 11.f, 44.f), FVector(0.15f, 0.15f, 0.88f)));
	USceneComponent* LeftShoulder = Shoulder(TEXT("LeftShoulder"), -1.f);
	RightShoulder = Shoulder(TEXT("RightShoulder"), 1.f);
	Limbs.Add(Part(TEXT("ArmL"), Cylinder.Object, LeftShoulder, FVector(0.f, 0.f, -30.f), FVector(0.2f, 0.2f, 0.62f)));
	Limbs.Add(Part(TEXT("ArmR"), Cylinder.Object, RightShoulder, FVector(0.f, 0.f, -30.f), FVector(0.2f, 0.2f, 0.62f)));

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
	DOREPLIFETIME(APressureTarget, Throws);
	DOREPLIFETIME(APressureTarget, ThrowYaw);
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
		SinceDamaged = 0.f;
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
	Figure->SetVisibility(!IsDown(), true);
	if (IsDown() && !bWasDown)
	{
		// Gone in a puff of smoke: three big clouds stacked up the body.
		for (const float Z : { 40.f, 100.f, 160.f })
		{
			APressureAirPuff::Spawn(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, Z), false, 1.7f, 0.8f);
		}
	}
	bWasDown = IsDown();
}

void APressureTarget::Paint(bool bFlash)
{
	for (UStaticMeshComponent* Limb : Limbs)
	{
		Limb->SetMaterial(0, bFlash ? Flash : Calm);
	}
	Body->SetMaterial(0, bFlash ? Flash : Calm);
	Belt->SetMaterial(0, bFlash ? Flash : Orange);
	Head->SetMaterial(0, bFlash ? Flash : bShooting ? Armed : Calm);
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
		// Turn to them and swing the arm; the star leaves the hand partway through.
		ThrowYaw = (It->GetActorLocation() - GetActorLocation()).Rotation().Yaw;
		++Throws;
		OnRep_Throws();
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &APressureTarget::Release, TWeakObjectPtr<AActor>(*It)), ReleaseAt, false);
		return;
	}
}

void APressureTarget::Release(TWeakObjectPtr<AActor> At)
{
	if (IsDown() || !At.IsValid())
	{
		return;
	}
	const FVector Hand = GetActorLocation() + FVector(0.f, 0.f, 150.f);
	const FVector Dir = (At->GetActorLocation() - Hand).GetSafeNormal();
	if (APressureProjectile* Star = GetWorld()->SpawnActor<APressureProjectile>(Hand + Dir * 60.f, Dir.Rotation()))
	{
		Star->Init(EPressureWeapon::Saw, this, BladeSpeed, 2);
		Star->SetShuriken();
	}
}

void APressureTarget::OnRep_Throws()
{
	ThrowAge = 0.f;
	Figure->SetWorldRotation(FRotator(0.f, ThrowYaw, 0.f));
}

void APressureTarget::OnRep_Hits()
{
	SinceHit = 0.f;
	Number->SetText(FText::AsNumber(FMath::RoundToInt(LastDamage)));
	Paint(true);
}

void APressureTarget::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && !IsDown() && Health < 350.f && (SinceDamaged += DeltaSeconds) >= 7.f)
	{
		Health = 350.f;
		OnRep_Health();
	}
	if (ThrowAge < ThrowTime)
	{
		// Overarm: wind back, whip forward past straight down at the release, settle back to hanging.
		ThrowAge += DeltaSeconds;
		const float T = FMath::Min(ThrowAge, ThrowTime);
		const float Pitch = T < ReleaseAt ? FMath::InterpEaseOut(0.f, -150.f, T / ReleaseAt, 2.f)
			: T < 0.3f ? FMath::Lerp(-150.f, 40.f, (T - ReleaseAt) / (0.3f - ReleaseAt))
			: FMath::InterpEaseInOut(40.f, 0.f, (T - 0.3f) / (ThrowTime - 0.3f), 2.f);
		RightShoulder->SetRelativeRotation(FRotator(Pitch, 0.f, 8.f));
	}
	if (SinceHit >= 3.f)
	{
		return;
	}
	const bool bWasFlashing = SinceHit < 0.12f;
	SinceHit += DeltaSeconds;
	if (bWasFlashing && SinceHit >= 0.12f)
	{
		Paint(false);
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
	Paint(SinceHit < 0.12f);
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
