// PRESSURE - the wake-up shot.

#include "PressureShipIntro.h"
#include "Pressure.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// Camera, relative to the standing spot (X = the way you face when you're up, so the bed is at -X).
	const FVector ShipIntroCamera(190.f, -190.f, 205.f);
	const FVector ShipIntroLookAt(-55.f, 0.f, 70.f);
	constexpr float ShipIntroFadeIn = 1.2f;
	// The clip stands up right beside the bed; your capsule spawns this much further out.
	constexpr float ShipIntroStandBack = 40.f;
}

APressureShipIntro::APressureShipIntro()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // the mannequin faces +Y in its own space
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Body->SetBoundsScale(4.f); // the lying pose is far from the component's usual bounds

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocationAndRotation(ShipIntroCamera, (ShipIntroLookAt - ShipIntroCamera).Rotation());
	Camera->SetFieldOfView(65.f);
}

APressureShipIntro* APressureShipIntro::Play(APlayerController* InController, ACharacter* InCharacter)
{
	UAnimSequence* WakeUp = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Pressure/Ship/A_WakeUp.A_WakeUp"));
	USkeletalMesh* Mesh = InCharacter->GetMesh() ? InCharacter->GetMesh()->GetSkeletalMeshAsset() : nullptr;
	if (!WakeUp || !Mesh)
	{
		UE_LOG(LogPressure, Warning, TEXT("Ship: wake-up intro skipped (missing animation or mesh)"));
		return nullptr;
	}

	const float HalfHeight = InCharacter->GetSimpleCollisionHalfHeight();
	const FRotator Facing(0.f, InCharacter->GetActorRotation().Yaw, 0.f);
	const FTransform Floor(Facing,
		InCharacter->GetActorLocation() - Facing.Vector() * ShipIntroStandBack - FVector(0.f, 0.f, HalfHeight));

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	APressureShipIntro* Intro = InController->GetWorld()->SpawnActor<APressureShipIntro>(StaticClass(), Floor, Params);
	if (!Intro)
	{
		return nullptr;
	}
	Intro->Controller = InController;
	Intro->Character = InCharacter;
	Intro->Remaining = WakeUp->GetPlayLength();
	Intro->Body->SetSkeletalMesh(Mesh);
	Intro->Body->PlayAnimation(WakeUp, false);

	// Hide the real body (component visibility isn't replicated, so other players still see you).
	InCharacter->GetMesh()->SetVisibility(false);
	InCharacter->DisableInput(InController);
	InController->SetIgnoreMoveInput(true);
	InController->SetIgnoreLookInput(true);
	InController->SetViewTarget(Intro);
	if (InController->PlayerCameraManager)
	{
		InController->PlayerCameraManager->StartCameraFade(1.f, 0.f, ShipIntroFadeIn, FLinearColor::Black, false, false);
	}
	UE_LOG(LogPressure, Log, TEXT("Ship: wake-up intro started (%.1f s)"), Intro->Remaining);
	return Intro;
}

void APressureShipIntro::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Remaining -= DeltaSeconds;
	if (!bFinished && Remaining <= 0.f)
	{
		Finish();
	}
}

void APressureShipIntro::Finish()
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	if (ACharacter* Pawn = Character.Get())
	{
		Pawn->GetMesh()->SetVisibility(true);
		if (APlayerController* PC = Controller.Get())
		{
			Pawn->EnableInput(PC);
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
			PC->SetViewTargetWithBlend(Pawn, 0.6f);
		}
	}
	SetLifeSpan(1.f); // outlive the camera blend
}
