// PRESSURE - ship stations and dropped weapons.

#include "Weapons/PressureStation.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "PressureCharacter.h"

APressureStation::APressureStation()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool APressureStation::IsInReach(const APawn* Pawn) const
{
	if (!Pawn)
	{
		return false;
	}
	const FVector Offset = Pawn->GetActorLocation() - GetActorLocation();
	// The height check keeps the lower deck's stations from answering the deck above.
	return Offset.Size2D() <= Reach && FMath::Abs(Offset.Z) <= 220.f;
}

APressureStation* APressureStation::FindInReach(const APawn* Pawn)
{
	APressureStation* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	if (Pawn)
	{
		for (TActorIterator<APressureStation> It(Pawn->GetWorld()); It; ++It)
		{
			const float Distance = FVector::Dist2D(Pawn->GetActorLocation(), It->GetActorLocation());
			if (It->IsInReach(Pawn) && Distance < BestDistance)
			{
				Best = *It;
				BestDistance = Distance;
			}
		}
	}
	return Best;
}

FString APressureStation::Prompt(const APressureCharacter& Character) const
{
	switch (Kind)
	{
	case EPressureStationKind::Locker:
		return Character.GetItemLevel(EPressureItem::Grapple) > 0 ? TEXT("GRAPPLE EQUIPPED") : TEXT("[E]  TAKE GRAPPLE");
	case EPressureStationKind::Storage:
		return TEXT("[E]  STORAGE LOCKER");
	default:
		return FString::Printf(TEXT("%s%s"), Character.GetLoadoutClass() == BayClass ? TEXT("CLASS: ") : TEXT("[E]  BECOME "),
			FPressureLoadoutRules::Kit(BayClass).Name);
	}
}

void APressureStation::Use(APressureCharacter& Character)
{
	if (!Character.HasAuthority())
	{
		return;
	}
	if (Kind == EPressureStationKind::ClassBay)
	{
		Character.SetLoadoutClass(BayClass);
	}
	else if (Kind == EPressureStationKind::Locker)
	{
		const EPressureItem Item = EPressureItem::Grapple;
		if (Character.GetItemLevel(Item) == 0)
		{
			Character.ApplyItemUpgrade(Item, 1);
		}
	}
}

// ---------------------------------------------------------------- dropped weapon
