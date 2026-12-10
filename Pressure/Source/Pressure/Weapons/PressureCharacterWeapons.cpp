// PRESSURE - your class loadout (carried from the ship into the match), punches and the yoyo throw.
//
// - On the ship you start with nothing; stations hand things out (Weapons/PressureStation.cpp).
// - Your own machine remembers what you wear on the ship and asks the server for it again in the match.
// - Attacks are what you see only: no damage yet (STAGGER combat isn't built), and other players
//   don't see items (no third-person sockets).

#include "PressureCharacter.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Misc/PackageName.h"
#include "PressureMovementComponent.h"
#include "PressureShip.h"
#include "PressureShipIntro.h"

namespace
{
	constexpr float YoyoReachDistance = 450.f; // cm of string
	constexpr float YoyoFlightScale = 2.f;     // the model is hand-sized; bigger in flight so it reads
	constexpr float YoyoSpinDegPerSec = 2200.f;
	constexpr float YoyoStringThickness = 0.5f;
	constexpr float LoadoutRequestWindow = 10.f; // seconds after spawn the server accepts a carried loadout
}

void APressureCharacter::BeginPlayWeapons()
{
	auto LoadIfPresent = [](const TCHAR* Package) -> UAnimSequenceBase*
	{
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UAnimSequenceBase>(nullptr, Package) : nullptr;
	};
	LoadedPunch = LoadIfPresent(TEXT("/Game/Pressure/Animations/A_Punch"));
	LoadedYoyoThrow = LoadIfPresent(TEXT("/Game/Pressure/Animations/A_YoyoThrow"));
}

void APressureCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// Everyone wakes up on the ship with their fists and nothing else.
	if (GetWorld()->GetAuthGameMode<APressureShipGameMode>())
	{
		SetLoadoutClass(EPressureClass::None);
	}
}

void APressureCharacter::SetLoadoutClass(EPressureClass NewClass)
{
	if (!HasAuthority() || NewClass >= EPressureClass::Count)
	{
		return;
	}
	LoadoutClass = NewClass;
	OnRep_LoadoutClass();
	const FPressureClassKit& Kit = FPressureLoadoutRules::Kit(NewClass);
	ApplyItemUpgrade(EPressureItem::Grapple, Kit.GrappleLevel);
	ApplyItemUpgrade(EPressureItem::Yoyo, Kit.YoyoLevel);
}

void APressureCharacter::OnRep_LoadoutClass()
{
	// Runs on the server and the owner, so predicted dashes match.
	UPressureMovementComponent* Move = GetPressureMovement();
	if (!Move)
	{
		return;
	}
	const UPressureMovementComponent* Standard = CastChecked<UPressureMovementComponent>(Move->GetArchetype());
	const FPressureClassKit& Kit = FPressureLoadoutRules::Kit(LoadoutClass);
	Move->DashMaxCharges = Kit.DashCharges;
	Move->DashSpeed = Standard->DashSpeed * Kit.DashSpeedScale;
	Move->DashDuration = Kit.DashDuration;
}

void APressureCharacter::ServerRestoreLoadout_Implementation(EPressureClass Class, uint8 GrappleLevel, uint8 YoyoLevel)
{
	// Once, right after spawning, and only level 1: the ship hands out nothing better.
	if (bLoadoutRestored || GetGameTimeSinceCreation() > LoadoutRequestWindow || GetWorld()->GetAuthGameMode<APressureShipGameMode>())
	{
		return;
	}
	bLoadoutRestored = true;
	SetLoadoutClass(Class);
	ApplyItemUpgrade(EPressureItem::Grapple, FMath::Min<int32>(GrappleLevel, 1));
	ApplyItemUpgrade(EPressureItem::Yoyo, FMath::Min<int32>(YoyoLevel, 1));
}

void APressureCharacter::SyncLoadout()
{
	UPressureShipSession* Session = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPressureShipSession>() : nullptr;
	if (!Session)
	{
		return;
	}
	if (!bLoadoutSyncStarted)
	{
		bLoadoutSyncStarted = true;
		bOnShip = static_cast<bool>(TActorIterator<APressureLaunchTable>(GetWorld()));
		// A map opened directly (gym, reactor) has nothing saved and keeps the default grapple.
		if (!bOnShip && Session->bHasLoadout)
		{
			ServerRestoreLoadout(Session->Class, Session->GrappleLevel, Session->YoyoLevel);
		}
	}
	if (bOnShip)
	{
		Session->bHasLoadout = true;
		Session->Class = LoadoutClass;
		Session->GrappleLevel = static_cast<uint8>(GetItemLevel(EPressureItem::Grapple));
		Session->YoyoLevel = static_cast<uint8>(GetItemLevel(EPressureItem::Yoyo));
	}
}

// ---------------------------------------------------------------- attacks

void APressureCharacter::AttackPressed()
{
	if (GetItemLevel(EPressureItem::Yoyo) == 0)
	{
		MeleePressed();
		return;
	}
	if (!bAttacking && LoadedYoyoThrow && PlayArmClip(LoadedYoyoThrow, 1.f, true))
	{
		YoyoThrowStart = GetWorld()->GetTimeSeconds();
	}
}

void APressureCharacter::MeleePressed()
{
	if (!bAttacking && LoadedPunch)
	{
		PlayArmClip(LoadedPunch, FPressureLoadoutRules::Kit(LoadoutClass).PunchRate, true);
	}
}

void APressureCharacter::TickYoyoThrow(float DeltaSeconds)
{
	if (YoyoThrowStart < 0.f)
	{
		return;
	}
	const float Elapsed = GetWorld()->GetTimeSeconds() - YoyoThrowStart;
	const float Alpha = FPressureLoadoutRules::YoyoReachAlpha(Elapsed);
	if (Alpha <= 0.f)
	{
		if (Elapsed >= FPressureLoadoutRules::YoyoCatch)
		{
			EndYoyoThrow();
		}
		return;
	}
	const FVector Hand = GetFirstPersonMesh()->GetSocketTransform(YoyoBone).TransformPosition(YoyoOffset.GetLocation());
	const FRotator View = GetControlRotation();
	// The end point sits on your crosshair line, so the yoyo drifts from your hand to where you aim.
	const FVector Aim = GetFirstPersonCameraComponent()->GetComponentLocation() + View.Vector() * YoyoReachDistance;
	const FVector End = FMath::Lerp(Hand, Aim, Alpha);

	// shortcut: no wall check and drawn as first-person (over walls); trace and draw in world space once it can hit things.
	if (!YoyoDevice->IsUsingAbsoluteLocation())
	{
		YoyoDevice->SetAbsolute(true, true, true);
		YoyoDevice->SetWorldScale3D(FVector(YoyoFlightScale));
	}
	YoyoSpin += YoyoSpinDegPerSec * DeltaSeconds;
	YoyoDevice->SetWorldLocationAndRotation(End, FQuat(View) * FQuat(FVector::RightVector, FMath::DegreesToRadians(YoyoSpin)));

	const FVector Line = End - Hand;
	YoyoString->SetHiddenInGame(false);
	YoyoString->SetWorldLocationAndRotation(Hand + Line * 0.5f, FRotationMatrix::MakeFromZ(Line.GetSafeNormal()).ToQuat());
	YoyoString->SetWorldScale3D(FVector(YoyoStringThickness / 100.f, YoyoStringThickness / 100.f, Line.Size() / 100.f));
}

void APressureCharacter::EndYoyoThrow()
{
	if (YoyoThrowStart < 0.f)
	{
		return;
	}
	YoyoThrowStart = -1.f;
	YoyoString->SetHiddenInGame(true);
	YoyoDevice->SetAbsolute(false, false, false);
	YoyoDevice->SetRelativeTransform(YoyoOffset);
}
