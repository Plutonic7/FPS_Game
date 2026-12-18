#if WITH_DEV_AUTOMATION_TESTS

#include "PressureMapGate.h"
#include "PressurePlayerController.h"
#include "Pressure.h"
#include "Components/Button.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectIterator.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPressureGateReach, "Pressure.Hub.MapGateReach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPressureGateReach::RunTest(const FString&)
{
	TestTrue(TEXT("Standing on the approach"), APressureMapGate::InFront({170, 0, 96}));
	TestTrue(TEXT("Sliding within the arch"), APressureMapGate::InFront({63, -112, 34}));
	TestFalse(TEXT("Behind the doorway"), APressureMapGate::InFront({-30, 0, 95}));
	TestFalse(TEXT("Between gates"), APressureMapGate::InFront({120, 250, 95}));
	TestFalse(TEXT("Far side of aisle"), APressureMapGate::InFront({400, 0, 95}));
	TestFalse(TEXT("On a high ledge"), APressureMapGate::InFront({150, 0, 310}));
	return true;
}

namespace
{
	// Headless integration probe. Only the initial positioning is synthetic.
	// Use the controller interaction and the menu's actual button delegate.
	bool ClickReturn(APressurePlayerController* PC)
	{
		PC->ToggleMenu();
		for (TObjectIterator<UButton> It; It; ++It)
		{
			if (It->GetWorld() == PC->GetWorld() && It->OnClicked.IsAlreadyBound(PC, &APressurePlayerController::ReturnToShip))
			{
				It->OnClicked.Broadcast();
				return true;
			}
		}
		return false;
	}

	void TestGallery()
	{
		if (!FApp::IsUnattended() || !FApp::IsGame())
		{
			return;
		}
		// The core ticker survives non-seamless travel. Retain no world references.
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[Step = 0](float) mutable
			{
				static const TCHAR* const Maps[] = {
					TEXT("Lvl_Tidewake"), TEXT("Lvl_PuppetmakersHill"), TEXT("Lvl_TestArena"), TEXT("Lvl_StartArea")
				};
				for (const FWorldContext& Context : GEngine->GetWorldContexts())
				{
					UWorld* World = Context.World();
					if (Context.WorldType != EWorldType::Game || !World || World->GetTimeSeconds() < 1.f)
					{
						continue;
					}
					auto* PC = Cast<APressurePlayerController>(World->GetFirstPlayerController());
					if (!PC || !PC->HasAuthority() || !PC->GetPawn())
					{
						continue;
					}
					const FString Here = UGameplayStatics::GetCurrentLevelName(World, true);
					if (Step % 2)
					{
						if (Here != Maps[Step / 2])
						{
							return true;
						}
						if (PC->IsOnShipHub() || !ClickReturn(PC))
						{
							UE_LOG(LogPressure, Error, TEXT("GalleryTest: no return button on %s"), *Here);
							return false;
						}
						UE_LOG(LogPressure, Display, TEXT("GalleryTest: loaded %s and clicked Return"), *Here);
					}
					else
					{
						if (!PC->IsOnShipHub())
						{
							return true;
						}
						UE_LOG(LogPressure, Display, TEXT("GalleryTest: home %s after %d trips, NetMode %d"), *Here, Step / 2, int32(World->GetNetMode()));
						if (Step / 2 == UE_ARRAY_COUNT(Maps))
						{
							return false;
						}
						APressureMapGate* Gate = nullptr;
						for (TActorIterator<APressureMapGate> It(World); It; ++It)
						{
							if (It->Destination.GetAssetName() == Maps[Step / 2])
							{
								Gate = *It;
								break;
							}
						}
						if (!Gate || !PC->GetPawn()->TeleportTo(Gate->GetActorTransform().TransformPosition({155, 0, 102}),
							(-Gate->GetActorForwardVector()).Rotation()) || APressureMapGate::FindInReach(PC->GetPawn()) != Gate)
						{
							UE_LOG(LogPressure, Error, TEXT("GalleryTest: unreachable gate %s"), Maps[Step / 2]);
							return false;
						}
						PC->Interact();
					}
					++Step;
					break;
				}
				return true;
			}), .25f);
	}

	FAutoConsoleCommand GalleryTestCommand(TEXT("Pressure.TestGallery"),
		TEXT("Unattended game test, use each gate and return through the pause menu."),
		FConsoleCommandDelegate::CreateStatic(&TestGallery));
}
#endif
