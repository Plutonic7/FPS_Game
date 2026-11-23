// Copyright Epic Games, Inc. All Rights Reserved.

#include "PressureCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Misc/PackageName.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Pressure.h"
#include "PressureGameUserSettings.h"
#include "PressureMovementComponent.h"
#include "PressurePlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

APressureCharacter::APressureCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UPressureMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	// You can't see your own character: the first-person arms are hidden too. They keep animating
	// (the camera is attached to their head bone), they just never draw.
	FirstPersonMesh->SetHiddenInGame(true);
	FirstPersonMesh->SetCastShadow(false);
	FirstPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// Create the Camera Component
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Movement tuning lives in UPressureMovementComponent. Only jump count is an ACharacter setting.
	JumpMaxCount = 2; // double jump

	// Imported by Scripts/import_body_animations.py into /Game/Pressure/Animations (always cooked).
	SlideAnimation = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Pressure/Animations/A_Slide.A_Slide")));
	CrouchIdleAnimation = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Pressure/Animations/A_CrouchIdle.A_CrouchIdle")));
	CrouchWalkAnimation = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Pressure/Animations/A_CrouchWalkFwd.A_CrouchWalkFwd")));
	MantleAnimation = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/Pressure/Animations/A_Mantle.A_Mantle")));

	// Grapple rope: the engine's basic cylinder (100 cm tall, centred), stretched between you and the hook.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> RopeMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	GrappleRope = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Grapple Rope"));
	GrappleRope->SetupAttachment(GetCapsuleComponent());
	GrappleRope->SetStaticMesh(RopeMesh.Object);
	GrappleRope->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GrappleRope->SetCastShadow(false);
	GrappleRope->SetUsingAbsoluteLocation(true);
	GrappleRope->SetUsingAbsoluteRotation(true);
	GrappleRope->SetUsingAbsoluteScale(true);
	GrappleRope->SetHiddenInGame(true);
}

UPressureMovementComponent* APressureCharacter::GetPressureMovement() const
{
	return Cast<UPressureMovementComponent>(GetCharacterMovement());
}

void APressureCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APressureCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APressureCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APressureCharacter::MoveInput);

		// Looking/Aiming (separate sensitivities for stick and mouse)
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APressureCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &APressureCharacter::MouseLookInput);

		// Slide and dash: their Input Actions are created by the player controller at runtime.
		if (const APressurePlayerController* PC = Cast<APressurePlayerController>(GetController()))
		{
			EnhancedInputComponent->BindAction(PC->GetSlideAction(), ETriggerEvent::Started, this, &APressureCharacter::SlidePressed);
			EnhancedInputComponent->BindAction(PC->GetSlideAction(), ETriggerEvent::Completed, this, &APressureCharacter::SlideReleased);
			EnhancedInputComponent->BindAction(PC->GetDashAction(), ETriggerEvent::Started, this, &APressureCharacter::DashPressed);
			EnhancedInputComponent->BindAction(PC->GetGrappleAction(), ETriggerEvent::Started, this, &APressureCharacter::GrapplePressed);
		}
	}
	else
	{
		UE_LOG(LogPressure, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void APressureCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void APressureCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis (gamepad stick)
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	const float Sensitivity = Settings ? Settings->ControllerSensitivity : 1.f;
	const float InvertY = (Settings && Settings->bInvertLookY) ? -1.f : 1.f;

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X * Sensitivity, LookAxisVector.Y * Sensitivity * InvertY);
}

void APressureCharacter::MouseLookInput(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	const float Sensitivity = Settings ? Settings->MouseSensitivity : 1.f;
	const float InvertY = (Settings && Settings->bInvertLookY) ? -1.f : 1.f;

	DoAim(LookAxisVector.X * Sensitivity, LookAxisVector.Y * Sensitivity * InvertY);
}

void APressureCharacter::SlidePressed()
{
	UPressureMovementComponent* PressureMovement = GetPressureMovement();
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!PressureMovement)
	{
		return;
	}
	if (Settings && Settings->bToggleSlide)
	{
		bSlideToggledOn = !bSlideToggledOn;
		PressureMovement->SetWantsToSlide(bSlideToggledOn);
	}
	else
	{
		PressureMovement->SetWantsToSlide(true);
	}
}

void APressureCharacter::SlideReleased()
{
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (Settings && Settings->bToggleSlide)
	{
		return; // toggle mode: release does nothing
	}
	if (UPressureMovementComponent* PressureMovement = GetPressureMovement())
	{
		PressureMovement->SetWantsToSlide(false);
	}
}

void APressureCharacter::DashPressed()
{
	if (UPressureMovementComponent* PressureMovement = GetPressureMovement())
	{
		PressureMovement->RequestDash();
	}
}

const TCHAR* APressureCharacter::SfxAssetName(ESfx Sfx)
{
	switch (Sfx)
	{
	case ESfx::Jump:           return TEXT("S_Jump");
	case ESfx::Land:           return TEXT("S_Land");
	case ESfx::Slide:          return TEXT("S_SlideLoop");
	case ESfx::Dash:           return TEXT("S_Dash");
	case ESfx::WallRun:        return TEXT("S_WallRun");
	case ESfx::Mantle:         return TEXT("S_Mantle");
	case ESfx::GrappleFire:    return TEXT("S_GrappleFire");
	case ESfx::GrappleRelease: return TEXT("S_GrappleRelease");
	default:                   return TEXT("");
	}
}

void APressureCharacter::PlaySfx(ESfx Sfx, float Volume, float Pitch)
{
	const int32 Index = static_cast<int32>(Sfx);
	if (LoadedSounds.IsValidIndex(Index) && LoadedSounds[Index])
	{
		UGameplayStatics::PlaySoundAtLocation(this, LoadedSounds[Index], GetActorLocation(), Volume, Pitch);
	}
}

void APressureCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	PlaySfx(ESfx::Jump, 0.7f, FMath::FRandRange(0.95f, 1.05f));
}

void APressureCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	// Louder for harder landings.
	const float Impact = FMath::Clamp(-GetVelocity().Z / 1000.f, 0.25f, 1.f);
	PlaySfx(ESfx::Land, Impact, FMath::FRandRange(0.9f, 1.1f));
}

bool APressureCharacter::IsGrapplingForEffects() const
{
	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		return bRepGrappling;
	}
	const UPressureMovementComponent* PressureMovement = GetPressureMovement();
	return PressureMovement && PressureMovement->IsGrappling();
}

void APressureCharacter::UpdateMovementSounds()
{
	const UPressureMovementComponent* PressureMovement = GetPressureMovement();
	if (!PressureMovement)
	{
		return;
	}
	// Movement modes replicate to every machine, so these play for other players too.
	const bool bSliding = PressureMovement->IsSliding();
	const bool bWallRunning = PressureMovement->IsWallRunning();
	const bool bMantling = PressureMovement->IsMantling();
	const bool bDashing = PressureMovement->IsDashing(); // only known to you and the server
	const bool bGrappling = IsGrapplingForEffects();

	// Slide: a looping scrape while it lasts.
	if (bSliding && !bWasSliding)
	{
		const int32 Index = static_cast<int32>(ESfx::Slide);
		if (LoadedSounds.IsValidIndex(Index) && LoadedSounds[Index])
		{
			SlideAudio = UGameplayStatics::SpawnSoundAttached(LoadedSounds[Index], GetRootComponent(), NAME_None,
				FVector(0.f, 0.f, -40.f), EAttachLocation::KeepRelativeOffset, true, 0.6f);
		}
	}
	else if (!bSliding && bWasSliding && SlideAudio)
	{
		SlideAudio->FadeOut(0.15f, 0.f);
		SlideAudio = nullptr;
	}

	if (bWallRunning && !bWasWallRunning) { PlaySfx(ESfx::WallRun, 0.7f); }
	if (bMantling && !bWasMantling)       { PlaySfx(ESfx::Mantle, 0.8f); }
	if (bDashing && !bWasDashing)         { PlaySfx(ESfx::Dash, 0.8f); }
	if (bGrappling && !bWasGrappling)     { PlaySfx(ESfx::GrappleFire, 0.8f); }
	if (!bGrappling && bWasGrappling)     { PlaySfx(ESfx::GrappleRelease, 0.6f); }

	bWasSliding = bSliding;
	bWasWallRunning = bWallRunning;
	bWasMantling = bMantling;
	bWasDashing = bDashing;
	bWasGrappling = bGrappling;
}

void APressureCharacter::GrapplePressed()
{
	if (UPressureMovementComponent* PressureMovement = GetPressureMovement())
	{
		PressureMovement->RequestGrapple();
	}
}

void APressureCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// The owner already knows (it predicts its own grapple), so only send it to everyone else.
	DOREPLIFETIME_CONDITION(APressureCharacter, bRepGrappling, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(APressureCharacter, RepGrappleAnchor, COND_SkipOwner);
}

void APressureCharacter::UpdateGrappleRope()
{
	const UPressureMovementComponent* PressureMovement = GetPressureMovement();
	if (!GrappleRope || !PressureMovement)
	{
		return;
	}

	// The server publishes the hook state for other players' machines.
	if (HasAuthority())
	{
		bRepGrappling = PressureMovement->IsGrappling();
		RepGrappleAnchor = PressureMovement->GetGrappleAnchor();
	}

	// Simulated proxies (other players on your screen) use the replicated copy; everyone else has the real state.
	const bool bUseReplicated = GetLocalRole() == ROLE_SimulatedProxy;
	const bool bGrappling = bUseReplicated ? bRepGrappling : PressureMovement->IsGrappling();
	const FVector Anchor = bUseReplicated ? FVector(RepGrappleAnchor) : PressureMovement->GetGrappleAnchor();
	if (!bGrappling)
	{
		GrappleRope->SetHiddenInGame(true);
		return;
	}

	// Your own rope leaves from just below and left of your view so you can see it; other players'
	// ropes leave from the chest.
	FVector Start = GetActorLocation() + FVector(0.f, 0.f, 40.f);
	if (IsLocallyControlled())
	{
		const FTransform View = FirstPersonCameraComponent->GetComponentTransform();
		Start = View.GetLocation() + View.GetRotation().GetForwardVector() * 40.f
			- View.GetRotation().GetRightVector() * 18.f - View.GetRotation().GetUpVector() * 22.f;
	}

	const FVector Span = Anchor - Start;
	const float Length = Span.Size();
	if (Length < 1.f)
	{
		GrappleRope->SetHiddenInGame(true);
		return;
	}
	GrappleRope->SetWorldLocationAndRotation(Start + Span * 0.5f, FRotationMatrix::MakeFromZ(Span / Length).Rotator());
	GrappleRope->SetWorldScale3D(FVector(GrappleRopeThickness / 100.f, GrappleRopeThickness / 100.f, Length / 100.f));
	GrappleRope->SetHiddenInGame(false);
}

bool APressureCharacter::CanJumpInternal_Implementation() const
{
	// The engine forbids jumping while crouched; the slide key crouches, and jumping out of a
	// slide is a core move, so only the movement component's rules apply here.
	if (const UPressureMovementComponent* PressureMovement = GetPressureMovement())
	{
		FVector WallNormal;
		if (PressureMovement->FindWallJumpWall(WallNormal))
		{
			return PressureMovement->CanAttemptJump(); // wall jumps don't need a spare double jump
		}
	}
	return JumpIsAllowedInternal();
}

void APressureCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Optional: until the animation pack is imported these are missing and the fallback pose is used.
	auto LoadIfPresent = [](const TSoftObjectPtr<UAnimSequenceBase>& Soft) -> UAnimSequenceBase*
	{
		return FPackageName::DoesPackageExist(Soft.ToSoftObjectPath().GetLongPackageName()) ? Soft.LoadSynchronous() : nullptr;
	};
	LoadedSlideAnim = LoadIfPresent(SlideAnimation);
	LoadedCrouchIdleAnim = LoadIfPresent(CrouchIdleAnimation);
	LoadedCrouchWalkAnim = LoadIfPresent(CrouchWalkAnimation);
	LoadedMantleAnim = LoadIfPresent(MantleAnimation);

	// Sounds are optional too (generated by Scripts/generate_movement_sounds.py).
	LoadedSounds.SetNum(static_cast<int32>(ESfx::Count));
	for (int32 i = 0; i < LoadedSounds.Num(); ++i)
	{
		const FString Package = FString::Printf(TEXT("/Game/Pressure/Audio/%s"), SfxAssetName(static_cast<ESfx>(i)));
		if (FPackageName::DoesPackageExist(Package))
		{
			LoadedSounds[i] = LoadObject<USoundBase>(nullptr, *Package);
		}
	}

	ApplyUserSettings();
}

void APressureCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	ApplyUserSettings();
}

void APressureCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateBodyPose(DeltaSeconds);
	UpdateBodyAnimation();
	UpdateGrappleRope();
	UpdateMovementSounds();

	// Apex-style speed feel: a few extra degrees of FOV while sliding (your own camera only).
	if (IsLocallyControlled())
	{
		const UPressureMovementComponent* PressureMovement = GetPressureMovement();
		const bool bSliding = PressureMovement && PressureMovement->IsSliding();
		CurrentFOVKick = FMath::FInterpTo(CurrentFOVKick, bSliding ? SlideFOVKick : 0.f, DeltaSeconds, 8.f);
		const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
		FirstPersonCameraComponent->SetFieldOfView((Settings ? Settings->FieldOfView : 90.f) + CurrentFOVKick);
	}
}

void APressureCharacter::UpdateBodyAnimation()
{
	USkeletalMeshComponent* Body = GetMesh();
	const UPressureMovementComponent* PressureMovement = GetPressureMovement();
	if (!Body || !PressureMovement)
	{
		return;
	}

	// Your own body is hidden (your first-person arms copy its normal pose), so only other
	// players' characters play these. Each machine picks the animation from replicated state
	// (movement mode and crouch), so nothing extra is sent over the network.
	EBodyAnim Desired = EBodyAnim::Default;
	if (!IsLocallyControlled())
	{
		if (PressureMovement->IsMantling() && LoadedMantleAnim)
		{
			Desired = EBodyAnim::Mantle;
		}
		else if (PressureMovement->IsSliding())
		{
			Desired = LoadedSlideAnim ? EBodyAnim::Slide : EBodyAnim::Default;
		}
		else if (bIsCrouched && LoadedCrouchIdleAnim)
		{
			Desired = (LoadedCrouchWalkAnim && GetVelocity().Size2D() > 40.f) ? EBodyAnim::CrouchWalk : EBodyAnim::CrouchIdle;
		}
	}

	if (Desired != CurrentBodyAnim)
	{
		switch (Desired)
		{
		case EBodyAnim::Slide:      Body->PlayAnimation(LoadedSlideAnim, true); break;
		case EBodyAnim::CrouchIdle: Body->PlayAnimation(LoadedCrouchIdleAnim, true); break;
		case EBodyAnim::CrouchWalk: Body->PlayAnimation(LoadedCrouchWalkAnim, true); break;
		case EBodyAnim::Mantle:
			// The clip includes a run-in and recovery; speed it up so the climb fits the short mantle.
			Body->PlayAnimation(LoadedMantleAnim, false);
			Body->SetPlayRate(LoadedMantleAnim->GetPlayLength() / FMath::Max(0.1f, PressureMovement->MantleDuration * 2.f));
			break;
		default:                    Body->SetAnimationMode(EAnimationMode::AnimationBlueprint); break; // back to the normal Anim Blueprint
		}
		CurrentBodyAnim = Desired;
	}

	if (CurrentBodyAnim == EBodyAnim::CrouchWalk)
	{
		Body->SetPlayRate(FMath::Clamp(GetVelocity().Size2D() / CrouchWalkAnimSpeed, 0.5f, 2.f));
	}
}

void APressureCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UpdateBodyPose(0.f); // re-apply right away, so the engine's mesh adjustment never shows for a frame
}

void APressureCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UpdateBodyPose(0.f);
}

void APressureCharacter::UpdateBodyPose(float DeltaSeconds)
{
	// The camera rides on the body mesh's head. When crouching, the engine shrinks the capsule
	// and raises the mesh by the same amount so the feet stay on the floor, which leaves the
	// head (and your view) where it was. Here we lower the mesh on purpose instead.
	const ACharacter* Defaults = GetClass()->GetDefaultObject<ACharacter>();
	USkeletalMeshComponent* Body = GetMesh();
	if (!Defaults || !Defaults->GetMesh() || !Body)
	{
		return;
	}

	const UPressureMovementComponent* PressureMovement = GetPressureMovement();
	const bool bSliding = PressureMovement && PressureMovement->IsSliding();
	const bool bLocal = IsLocallyControlled();
	const float LowDrop = bSliding ? SlideViewDrop : (bIsCrouched ? CrouchViewDrop : 0.f);

	// Your own view: the whole body (and so the arms and camera) drops the full amount.
	// Other players: with animations, the body stays on the floor and the animation shows the pose;
	// without them (pack not imported yet), a half drop plus a lean back is the fallback.
	float TargetDrop = LowDrop;
	float TargetLean = 0.f;
	if (!bLocal)
	{
		const bool bAnimated = bSliding ? LoadedSlideAnim != nullptr : (bIsCrouched && LoadedCrouchIdleAnim != nullptr);
		TargetDrop = bAnimated ? 0.f : LowDrop * 0.5f;
		// Leaning would also tilt your own first-person arms, so only other players see it.
		TargetLean = (bSliding && !bAnimated) ? SlideLeanBack : 0.f;
	}
	if (DeltaSeconds > 0.f)
	{
		CurrentViewDrop = FMath::FInterpTo(CurrentViewDrop, TargetDrop, DeltaSeconds, BodyHeightInterpSpeed);
		CurrentLean = FMath::FInterpTo(CurrentLean, TargetLean, DeltaSeconds, BodyHeightInterpSpeed);
	}

	// Mesh height that keeps the feet on the floor for the current capsule size, minus our drop.
	const float CapsuleShrink = Defaults->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()
		- GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	FVector NewLocation = Defaults->GetMesh()->GetRelativeLocation();
	NewLocation.Z += CapsuleShrink - CurrentViewDrop;
	// Lean back around the feet (pitch up = top of the body tips backward).
	const FQuat NewRotation = FRotator(CurrentLean, 0.f, 0.f).Quaternion() * Defaults->GetMesh()->GetRelativeRotation().Quaternion();

	// Keep any network-smoothing offset the movement component has applied to other players' meshes.
	const FVector SmoothingOffset = Body->GetRelativeLocation() - BaseTranslationOffset;
	const FQuat SmoothingRotation = Body->GetRelativeRotation().Quaternion() * BaseRotationOffset.Inverse();

	BaseTranslationOffset = NewLocation;
	BaseRotationOffset = NewRotation;
	Body->SetRelativeLocationAndRotation(NewLocation + SmoothingOffset, SmoothingRotation * NewRotation);
}

void APressureCharacter::ApplyUserSettings()
{
	if (!IsLocallyControlled())
	{
		return; // settings are the local player's preferences
	}
	if (const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get())
	{
		FirstPersonCameraComponent->SetFieldOfView(Settings->FieldOfView);
	}
}

void APressureCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void APressureCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void APressureCharacter::DoJumpStart()
{
	// Holding jump = bunny hop on every landing (see UPressureMovementComponent::ProcessLanded),
	// unless the player turned that off in the settings menu.
	if (UPressureMovementComponent* PressureMovement = GetPressureMovement())
	{
		const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
		PressureMovement->SetWantsToHop(!Settings || Settings->bHoldToBunnyHop);
	}

	// pass Jump to the character
	Jump();
}

void APressureCharacter::DoJumpEnd()
{
	if (UPressureMovementComponent* PressureMovement = GetPressureMovement())
	{
		PressureMovement->SetWantsToHop(false);
	}

	// pass StopJumping to the character
	StopJumping();
}
