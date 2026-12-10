// PRESSURE - the ship hub HUD.

#include "PressureShipHUD.h"
#include "PressureShip.h"
#include "PressureShipIntro.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"

void APressureShipHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = GetOwningPlayerController();
	ACharacter* Character = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (bIntroDecided || !Character || !Character->HasActorBegunPlay())
	{
		return;
	}
	bIntroDecided = true;

	// Once per game session, and only for players who spawned in a bedroom.
	UPressureShipSession* Session = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPressureShipSession>() : nullptr;
	bool bInBedroom = false;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		bInBedroom |= It->PlayerStartTag.ToString().StartsWith(TEXT("Bedroom"))
			&& FVector::Dist2D(It->GetActorLocation(), Character->GetActorLocation()) < 100.f;
	}
	if (bInBedroom && Session && !Session->bIntroPlayed)
	{
		Session->bIntroPlayed = true;
		Intro = APressureShipIntro::Play(PC, Character);
	}
}

void APressureShipHUD::SkipIntro()
{
	if (IsIntroPlaying())
	{
		Intro->Finish();
	}
}

bool APressureShipHUD::IsIntroPlaying() const
{
	return IsValid(Intro) && !Intro->IsFinished();
}

void APressureShipHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	const float Scale = Canvas->ClipY / 1080.f;
	const float CX = Canvas->ClipX * 0.5f;

	auto Line = [&](const FString& InText, float Y, float Size, const FLinearColor& Color)
	{
		UFont* Font = GEngine->GetLargeFont();
		const float FontScale = Size * Scale / FMath::Max(1.f, Font->GetMaxCharHeight());
		float W = 0.f, H = 0.f;
		GetTextSize(InText, W, H, Font, FontScale);
		DrawText(InText, Color, CX - W * 0.5f, Y, Font, FontScale);
	};

	if (IsIntroPlaying())
	{
		Line(TEXT("SPACE  skip"), Canvas->ClipY - 80.f * Scale, 22.f, FLinearColor(0.6f, 0.65f, 0.7f));
		return;
	}

	DrawRect(FLinearColor(0.9f, 0.95f, 1.f, 0.8f), CX - 1.5f, Canvas->ClipY * 0.5f - 1.5f, 3.f, 3.f);

	const APlayerController* PC = GetOwningPlayerController();
	for (TActorIterator<APressureLaunchTable> It(GetWorld()); It; ++It)
	{
		if (It->IsCounting())
		{
			Line(FString::Printf(TEXT("DEPLOYING IN %d"), FMath::CeilToInt(It->GetSecondsLeft())), 180.f * Scale, 56.f, FLinearColor(0.35f, 0.9f, 1.f));
		}
		else if (PC && APressureLaunchTable::FindInReach(PC->GetPawn()) == *It)
		{
			const bool bHost = PC->HasAuthority();
			Line(bHost ? TEXT("[E]  START MATCH") : TEXT("WAITING FOR THE HOST TO START"), Canvas->ClipY * 0.62f, 30.f, FLinearColor(0.85f, 0.95f, 1.f));
		}
	}
}
