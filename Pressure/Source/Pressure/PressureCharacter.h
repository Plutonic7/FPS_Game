// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "PressureCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UPressureMovementComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class APressureCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;
	
public:
	/** Swaps the default CMC for UPressureMovementComponent. The default argument keeps
	 *  subclasses (Shooter/Horror variants) with plain constructors compiling. */
	APressureCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input (gamepad stick; uses controller sensitivity) */
	void LookInput(const FInputActionValue& Value);

	/** Called from the mouse look Input Action (uses mouse sensitivity) */
	void MouseLookInput(const FInputActionValue& Value);

	/** Slide/crouch key (hold or toggle, per settings) */
	void SlidePressed();
	void SlideReleased();

	/** Dash key */
	void DashPressed();

	/** Toggle-slide state when the "toggle slide" setting is on */
	bool bSlideToggledOn = false;

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

	/** Jumping is allowed while crouched (out of a slide) and for wall jumps after the double jump. */
	virtual bool CanJumpInternal_Implementation() const override;

	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** How far your view and body drop while crouched (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float CrouchViewDrop = 40.f;

	/** How far your view and body drop while sliding (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float SlideViewDrop = 65.f;

	/** Other players see your body lean back this far while you slide (degrees). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float SlideLeanBack = 25.f;

	/** How quickly the view eases down and back up. */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float BodyHeightInterpSpeed = 12.f;

private:
	/** Positions the body mesh (and with it the arms and camera) for standing, crouching or sliding. */
	void UpdateBodyPose(float DeltaSeconds);

	float CurrentViewDrop = 0.f;
	float CurrentLean = 0.f;

protected:

public:
	/** Applies the local player's settings (FOV, hop preference). Safe to call any time. */
	void ApplyUserSettings();


public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	/** Returns the PRESSURE movement component **/
	UPressureMovementComponent* GetPressureMovement() const;

};

