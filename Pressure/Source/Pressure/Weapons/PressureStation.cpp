// PRESSURE - ship stations.

#include "Weapons/PressureStation.h"
#include "EngineUtils.h"
#include "PressureCharacter.h"

APressureStation::APressureStation()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool APressureStation::IsInReach(const APawn* Pawn) const
{
	return Pawn && FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) <= Reach;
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
	case EPressureStationKind::Workshop:
		return Character.GetItemLevel(EPressureItem::Yoyo) > 0 ? TEXT("TWIN ORBIT EQUIPPED") : TEXT("[E]  BUILD TWIN ORBIT YOYO");
	default:
		return FString::Printf(TEXT("%s%s"), Character.GetLoadoutClass() == BayClass ? TEXT("CLASS: ") : TEXT("[E]  BECOME "),
			FPressureLoadoutRules::Kit(BayClass).Name);
	}
}

void APressureStation::Use(APressureCharacter& Character) const
{
	if (!Character.HasAuthority())
	{
		return;
	}
	if (Kind == EPressureStationKind::ClassBay)
	{
		Character.SetLoadoutClass(BayClass);
		return;
	}
	const EPressureItem Item = Kind == EPressureStationKind::Locker ? EPressureItem::Grapple : EPressureItem::Yoyo;
	if (Character.GetItemLevel(Item) == 0)
	{
		Character.ApplyItemUpgrade(Item, 1);
	}
}
