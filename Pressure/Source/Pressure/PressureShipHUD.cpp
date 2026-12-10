// PRESSURE - the ship hub HUD.

#include "PressureShipHUD.h"
#include "PressureCharacter.h"
#include "PressureMapMarkers.h"
#include "PressureShip.h"
#include "Weapons/PressureStation.h"
#include "CanvasItem.h"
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
	DrawHubPanels(Scale);

	if (const APlayerController* ShipOwner = GetOwningPlayerController())
	{
		const APressureCharacter* Wearer = Cast<APressureCharacter>(ShipOwner->GetPawn());
		const APressureStation* Station = APressureStation::FindInReach(ShipOwner->GetPawn());
		if (Wearer && Station && !APressureLaunchTable::FindInReach(Wearer))
		{
			Line(Station->Prompt(*Wearer), Canvas->ClipY * 0.62f, 30.f, FLinearColor(0.85f, 0.95f, 1.f));
		}
	}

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

void APressureShipHUD::DrawHubPanels(float Scale)
{
	const APlayerController* PC = GetOwningPlayerController();
	const APressureCharacter* Character = PC ? Cast<APressureCharacter>(PC->GetPawn()) : nullptr;
	if (!Character)
	{
		return;
	}
	const FLinearColor Red(0.75f, 0.05f, 0.07f), White(0.92f, 0.94f, 0.96f), Back(0.01f, 0.01f, 0.015f, 0.65f);
	auto Text = [&](const FString& InText, float X, float Y, float Size, const FLinearColor& Color)
	{
		UFont* Font = GEngine->GetLargeFont();
		DrawText(InText, Color, X, Y, Font, Size * Scale / FMath::Max(1.f, Font->GetMaxCharHeight()));
	};
	auto Frame = [&](float X, float Y, float W, float H)
	{
		DrawRect(Back, X, Y, W, H);
		DrawLine(X, Y, X + W, Y, Red, 2.f);
		DrawLine(X, Y + H, X + W, Y + H, Red, 2.f);
		DrawLine(X, Y, X, Y + H, Red, 2.f);
		DrawLine(X + W, Y, X + W, Y + H, Red, 2.f);
	};
	auto Diamond = [&](float X, float Y, float R, const FLinearColor& Color)
	{
		FCanvasTriangleItem Top(FVector2D(X - R, Y), FVector2D(X, Y - R), FVector2D(X + R, Y), GWhiteTexture);
		FCanvasTriangleItem Bottom(FVector2D(X - R, Y), FVector2D(X, Y + R), FVector2D(X + R, Y), GWhiteTexture);
		Top.SetColor(Color);
		Bottom.SetColor(Color);
		Canvas->DrawItem(Top);
		Canvas->DrawItem(Bottom);
	};

	// Activity banner with hazard stripes, top left.
	const float BannerY = 70.f * Scale;
	DrawRect(FLinearColor(0.08f, 0.005f, 0.008f, 0.75f), 0.f, BannerY, 440.f * Scale, 108.f * Scale);
	for (float X = 0.f; X < 440.f * Scale; X += 30.f * Scale)
	{
		DrawLine(X, BannerY + 12.f * Scale, X + 14.f * Scale, BannerY, Red, 6.f * Scale);
		DrawLine(X, BannerY + 108.f * Scale, X + 14.f * Scale, BannerY + 96.f * Scale, Red, 6.f * Scale);
	}
	Diamond(72.f * Scale, BannerY + 54.f * Scale, 32.f * Scale, White);
	Diamond(72.f * Scale, BannerY + 54.f * Scale, 27.f * Scale, FLinearColor(0.08f, 0.005f, 0.008f));
	Diamond(72.f * Scale, BannerY + 54.f * Scale, 10.f * Scale, White);
	Text(TEXT("SHIP"), 122.f * Scale, BannerY + 22.f * Scale, 28.f, FLinearColor(0.1f, 1.f, 0.25f));
	Text(TEXT("IN ORBIT"), 122.f * Scale, BannerY + 48.f * Scale, 42.f, White);
	Text(FPressureLoadoutRules::Kit(Character->GetLoadoutClass()).Name, 76.f * Scale, Canvas->ClipY - 164.f * Scale, 26.f, White);

	// Station waypoints with distance, hidden once you're there.
	for (TActorIterator<APressureObjectiveMarker> It(GetWorld()); It; ++It)
	{
		const float Metres = FVector::Dist(Character->GetActorLocation(), It->GetActorLocation()) / 100.f;
		const FVector Screen = Project(It->GetActorLocation());
		if (Metres < 4.f || Screen.Z <= 0.f)
		{
			continue;
		}
		Diamond(Screen.X, Screen.Y, 19.f * Scale, White);
		Diamond(Screen.X, Screen.Y, 16.f * Scale, It->Color);
		Text(It->Code, Screen.X - 20.f * Scale, Screen.Y + 22.f * Scale, 18.f, White);
		Text(FString::Printf(TEXT("%.0fm"), Metres), Screen.X - 12.f * Scale, Screen.Y + 40.f * Scale, 18.f, White);
	}

	// Health, bottom left.
	const float Bottom = Canvas->ClipY - 130.f * Scale;
	Frame(60.f * Scale, Bottom, 420.f * Scale, 66.f * Scale);
	Text(FString::Printf(TEXT("+ %.0f"), Character->GetHealth()), 76.f * Scale, Bottom + 20.f * Scale, 26.f, White);
	const int32 Filled = FMath::CeilToInt(12.f * Character->GetHealth() / FMath::Max(1.f, Character->GetMaxHealth()));
	for (int32 i = 0; i < 12; ++i)
	{
		DrawRect(i < Filled ? White : FLinearColor(0.2f, 0.2f, 0.22f), (176.f + i * 24.f) * Scale, Bottom + 22.f * Scale, 20.f * Scale, 22.f * Scale);
	}

	// Your items, bottom right.
	float X = Canvas->ClipX - 440.f * Scale;
	const TPair<EPressureItem, const TCHAR*> Items[] = { { EPressureItem::Grapple, TEXT("GRAPPLE") }, { EPressureItem::Yoyo, TEXT("TWIN ORBIT") } };
	for (const TPair<EPressureItem, const TCHAR*>& Item : Items)
	{
		const int32 Level = Character->GetItemLevel(Item.Key);
		Frame(X, Bottom, 180.f * Scale, 66.f * Scale);
		Text(Item.Value, X + 14.f * Scale, Bottom + 8.f * Scale, 22.f, Level > 0 ? White : FLinearColor(0.4f, 0.4f, 0.42f));
		Text(Level > 0 ? FString::Printf(TEXT("Lv. %d"), Level) : FString(TEXT("LOCKED")), X + 14.f * Scale, Bottom + 36.f * Scale, 20.f, Red * 1.4f);
		X += 195.f * Scale;
	}
}
