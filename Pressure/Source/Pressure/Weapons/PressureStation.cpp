// PRESSURE - ship stations and dropped weapons.

#include "Weapons/PressureStation.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "PressureCharacter.h"
#include "Weapons/PressureSparringDummy.h"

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
	case EPressureStationKind::Workshop:
		return Character.GetItemLevel(EPressureItem::Yoyo) > 0 ? TEXT("TWIN ORBIT EQUIPPED") : TEXT("[E]  BUILD TWIN ORBIT YOYO");
	case EPressureStationKind::Dummy:
		for (TActorIterator<APressureSparringDummy> It(GetWorld()); It; ++It)
		{
			return It->GetHealth() > 0.f ? FString::Printf(TEXT("TRAINING DUMMY  ·  %d HP  ·  IT SWINGS BACK"), FMath::CeilToInt(It->GetHealth()))
				: FString(TEXT("TRAINING DUMMY  ·  DOWN"));
		}
		return TEXT("TRAINING DUMMY");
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
	else if (Kind == EPressureStationKind::Locker || Kind == EPressureStationKind::Workshop)
	{
		const EPressureItem Item = Kind == EPressureStationKind::Locker ? EPressureItem::Grapple : EPressureItem::Yoyo;
		if (Character.GetItemLevel(Item) == 0)
		{
			Character.ApplyItemUpgrade(Item, 1);
		}
	}
}

// ---------------------------------------------------------------- dropped weapon

APressurePickup::APressurePickup()
{
	Kind = EPressureStationKind::Pickup;
	Reach = 200.f;
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
	Mesh->SetRelativeScale3D(FVector(3.f)); // hand-sized model; bigger so it can be seen on the floor
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APressurePickup::SetItem(EPressureItem InItem, int32 InLevel)
{
	if (HasAuthority())
	{
		Item = InItem;
		Level = static_cast<uint8>(FPressureItemRules::ClampLevel(InLevel));
		OnRep_Item();
	}
}

void APressurePickup::OnRep_Item()
{
	const FString Path = FPressureItemRules::MeshPath(Item, Level);
	Mesh->SetStaticMesh(Path.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *Path));
}

FString APressurePickup::Prompt(const APressureCharacter& Character) const
{
	return Character.GetItemLevel(Item) > 0 ? TEXT("ALREADY CARRYING ONE") : TEXT("[E]  PICK UP TWIN ORBIT");
}

void APressurePickup::Use(APressureCharacter& Character)
{
	if (Character.HasAuthority() && Level > 0 && Character.GetItemLevel(Item) == 0)
	{
		Character.ApplyItemUpgrade(Item, Level);
		Destroy();
	}
}

void APressurePickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APressurePickup, Item);
	DOREPLIFETIME(APressurePickup, Level);
}
