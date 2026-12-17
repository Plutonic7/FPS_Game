#include "PressureMapGate.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

APressureMapGate::APressureMapGate()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Threshold"));
	static ConstructorHelpers::FObjectFinder<UFont> Font(TEXT("/Game/Pressure/Fonts/F_PressureSolid.F_PressureSolid"));
	auto MakeSign = [&](const TCHAR* Name, float Height, float Size)
	{
		UTextRenderComponent* Sign = CreateDefaultSubobject<UTextRenderComponent>(Name);
		Sign->SetupAttachment(RootComponent);
		Sign->SetRelativeLocation(FVector(7, 0, Height));
		Sign->SetHorizontalAlignment(EHTA_Center);
		Sign->SetVerticalAlignment(EVRTA_TextCenter);
		Sign->SetWorldSize(Size);
		Sign->SetTextRenderColor(FColor(252, 219, 156));
		Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Font.Succeeded())
		{
			Sign->SetFont(Font.Object);
		}
		return Sign;
	};
	Nameplate = MakeSign(TEXT("Nameplate"), 212, 31);
	MakeSign(TEXT("Key"), 149, 20)->SetText(NSLOCTEXT("Pressure", "MapGateKey", "E  /  ENTER"));
}

void APressureMapGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Nameplate->SetText(Inscription);
}

bool APressureMapGate::InFront(const FVector& Offset)
{
	return Offset.X >= 0 && Offset.X <= 275 && FMath::Abs(Offset.Y) <= 177
		&& Offset.Z >= 0 && Offset.Z <= 216;
}

APressureMapGate* APressureMapGate::FindInReach(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	APressureMapGate* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<APressureMapGate> It(Pawn->GetWorld()); It; ++It)
	{
		const FVector Offset = It->GetActorTransform().InverseTransformPositionNoScale(Pawn->GetActorLocation());
		if (!It->Destination.IsNull() && InFront(Offset) && Offset.SizeSquared() < BestDistance)
		{
			Best = *It;
			BestDistance = Offset.SizeSquared();
		}
	}
	return Best;
}
