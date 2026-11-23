// Copyright Epic Games, Inc. All Rights Reserved.

#include "PressureCharacter.h"
#include "Animation/AnimInstance.h"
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
	const float TargetDrop = bSliding ? SlideViewDrop : (bIsCrouched ? CrouchViewDrop : 0.f);
	// Leaning would also tilt your own first-person arms, so only other players see it.
	const float TargetLean = (bSliding && !IsLocallyControlled()) ? SlideLeanBack : 0.f;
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
