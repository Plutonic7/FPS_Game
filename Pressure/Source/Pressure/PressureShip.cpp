// PRESSURE - the ship hub: game mode, bedroom doors and the force-start launch table.

#include "PressureShip.h"
#include "Weapons/PressureSparringDummy.h"
#include "Weapons/PressureStation.h"
#include "PressureShipHUD.h"
#include "PressureShipRules.h"
#include "Pressure.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FVector ShipDoorSize(170.f, 24.f, 300.f);
	constexpr float ShipDoorTrigger = 230.f;
	constexpr float ShipDoorSpeed = 3.f; // full travels per second
}

// ---------------------------------------------------------------- game mode

APressureShipGameMode::APressureShipGameMode()
{
	// Same character and controller as the match maps.
	static ConstructorHelpers::FClassFinder<APawn> PawnFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	static ConstructorHelpers::FClassFinder<APlayerController> ControllerFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonPlayerController"));
	if (PawnFinder.Succeeded()) { DefaultPawnClass = PawnFinder.Class; }
	if (ControllerFinder.Succeeded()) { PlayerControllerClass = ControllerFinder.Class; }
	HUDClass = APressureShipHUD::StaticClass();
}

void APressureShipGameMode::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<APressureStation> It(GetWorld()); It; ++It)
	{
		if (It->Kind == EPressureStationKind::Dummy)
		{
			// The station sits on the deck; the dummy's origin is at a player's middle height.
			GetWorld()->SpawnActor<APressureSparringDummy>(It->GetActorLocation() + FVector(0.f, 0.f, 96.f), It->GetActorRotation());
		}
	}
}

AActor* APressureShipGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	int32 Bedroom = INDEX_NONE;
	if (const int32* Existing = Bedrooms.Find(Player))
	{
		Bedroom = *Existing;
	}
	else
	{
		TArray<int32> Taken;
		Bedrooms.GenerateValueArray(Taken);
		Bedroom = FPressureShipRules::FreeBedroom(Taken);
		if (Bedroom != INDEX_NONE)
		{
			Bedrooms.Add(Player, Bedroom);
		}
	}

	const FName Wanted = Bedroom == INDEX_NONE ? FName(TEXT("Bridge")) : FName(*FString::Printf(TEXT("Bedroom%d"), Bedroom));
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == Wanted)
		{
			return *It;
		}
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

void APressureShipGameMode::Logout(AController* Exiting)
{
	Bedrooms.Remove(Exiting);
	Super::Logout(Exiting);
}

bool APressureShipGameMode::IsBedroomTaken(int32 Index) const
{
	for (const TPair<TWeakObjectPtr<AController>, int32>& Pair : Bedrooms)
	{
		if (Pair.Key.IsValid() && Pair.Value == Index)
		{
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------- door

APressureShipDoor::APressureShipDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	// The actor sits at the centre of the doorway on the floor; the panel runs along local X.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	Panel->SetStaticMesh(Cube.Object);
	Panel->SetRelativeScale3D(ShipDoorSize / 100.f);
	Panel->SetRelativeLocation(FVector(0.f, 0.f, ShipDoorSize.Z * 0.5f));
	Panel->SetMobility(EComponentMobility::Movable);
	Panel->SetCollisionProfileName(TEXT("BlockAll"));

	LockLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LockLight"));
	LockLight->SetupAttachment(RootComponent);
	LockLight->SetRelativeLocation(FVector(0.f, 0.f, ShipDoorSize.Z + 25.f));
	LockLight->SetIntensityUnits(ELightUnits::Candelas);
	LockLight->SetIntensity(4.f);
	LockLight->SetAttenuationRadius(220.f);
	LockLight->SetCastShadows(false);
}

void APressureShipDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		if (const APressureShipGameMode* Mode = GetWorld()->GetAuthGameMode<APressureShipGameMode>())
		{
			bUnlocked = Mode->IsBedroomTaken(BedroomIndex);
		}
		else
		{
			bUnlocked = true; // the ship docked in a match: nothing is locked
		}
	}

	bool bSomeoneNear = false;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < ShipDoorTrigger
			&& FMath::Abs(It->GetActorLocation().Z - GetActorLocation().Z) < 220.f)
		{
			bSomeoneNear = true;
			break;
		}
	}

	OpenAlpha = FMath::FInterpConstantTo(OpenAlpha, bUnlocked && bSomeoneNear ? 1.f : 0.f, DeltaSeconds, ShipDoorSpeed);
	// Slides up into the frame.
	Panel->SetRelativeLocation(FVector(0.f, 0.f, ShipDoorSize.Z * (0.5f + 0.97f * OpenAlpha)));
	LockLight->SetLightColor(bUnlocked ? FLinearColor(0.1f, 0.9f, 0.7f) : FLinearColor(1.f, 0.05f, 0.03f));
}

void APressureShipDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureShipDoor, bUnlocked);
}

// ---------------------------------------------------------------- launch table

APressureLaunchTable::APressureLaunchTable()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UFont> TitleFont(TEXT("/Game/Pressure/Fonts/F_PressureTitle.F_PressureTitle"));
	Label->SetFont(TitleFont.Object);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 235.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(34.f);
	Label->SetTextRenderColor(FColor(90, 230, 255));
	Label->SetText(FText::FromString(TEXT("DEPLOY")));
}

APressureLaunchTable* APressureLaunchTable::FindInReach(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	for (TActorIterator<APressureLaunchTable> It(Pawn->GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(Pawn->GetActorLocation(), It->GetActorLocation()) <= It->Reach
			&& FMath::Abs(Pawn->GetActorLocation().Z - It->GetActorLocation().Z) <= 220.f)
		{
			return *It;
		}
	}
	return nullptr;
}

void APressureLaunchTable::StartCountdown()
{
	if (HasAuthority() && !IsCounting())
	{
		SecondsLeft = FPressureShipRules::LaunchCountdown;
		UE_LOG(LogPressure, Log, TEXT("Ship: launch countdown started"));
	}
}

void APressureLaunchTable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority() && IsCounting() && !bTravelled)
	{
		SecondsLeft = FMath::Max(0.f, SecondsLeft - DeltaSeconds);
		if (SecondsLeft <= 0.f)
		{
			bTravelled = true;
			// Keep listening if we're hosting, so guests come along; never open a port when solo.
			const FString URL = GetNetMode() == NM_Standalone ? MatchMap : MatchMap + TEXT("?listen");
			UE_LOG(LogPressure, Log, TEXT("Ship: travelling to %s"), *URL);
			GetWorld()->ServerTravel(URL);
		}
	}

	Label->SetText(FText::FromString(IsCounting()
		? FString::Printf(TEXT("DEPLOYING  %d"), FMath::CeilToInt(SecondsLeft))
		: FString(TEXT("DEPLOY"))));

	// The label turns to face whoever is looking.
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector To = ViewLocation - Label->GetComponentLocation();
		Label->SetWorldRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
	}
}

void APressureLaunchTable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressureLaunchTable, SecondsLeft);
}
