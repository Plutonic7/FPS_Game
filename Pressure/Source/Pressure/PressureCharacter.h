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
class UAnimSequenceBase;
class UStaticMeshComponent;
class USoundBase;
class UAudioComponent;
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

	/** Your own legs: a copy of the body mesh that only you see, with everything from the chest up
	 *  hidden, so you can see your legs and feet when you look down. Other players see the full body. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* LegsMesh;

protected:

	/** Your legs sit this far behind the camera so looking down doesn't show the inside of your hips (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float LegsBackOffset = 18.f;

	/** This bone and everything attached to it is hidden on your own legs mesh (chest, arms, head). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	FName LegsHiddenFromBone = TEXT("spine_03");

	// ---- health

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Pressure|Health")
	float MaxHealth = 100.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Pressure|Health")
	float Health = 100.f;

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Console test command: "PressureDamage 25" hurts you, "PressureDamage -25" heals you. */
	UFUNCTION(Exec)
	void PressureDamage(float Amount = 25.f);
	UFUNCTION(Server, Reliable)
	void ServerPressureDamage(float Amount);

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

	/** Grapple key: fire the hook, or let go */
	void GrapplePressed();

	/** The grapple rope everyone sees (a thin stretched cylinder; no asset needed). */
	UPROPERTY(VisibleAnywhere, Category="Pressure|Grapple")
	TObjectPtr<UStaticMeshComponent> GrappleRope;

	/** Rope thickness (cm). */
	UPROPERTY(EditAnywhere, Category="Pressure|Grapple")
	float GrappleRopeThickness = 3.f;

	/** Other players' machines don't run your movement, so the server sends them the hook state. */
	UPROPERTY(Replicated) bool bRepGrappling = false;
	UPROPERTY(Replicated) FVector_NetQuantize RepGrappleAnchor;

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
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** How far your view drops while crouched (cm). Crouch removes 2/3 of your height. */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float CrouchViewDrop = 105.f;

	/** How far your view drops while sliding (cm), a little lower than crouching, like Apex. */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float SlideViewDrop = 112.f;

	/** Extra field of view while sliding, for a sense of speed (degrees). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float SlideFOVKick = 6.f;

	/** Body animations other players see (imported from the GASP->Manny pack). Missing = fallback pose. */
	UPROPERTY(EditDefaultsOnly, Category="Pressure|Animation")
	TSoftObjectPtr<UAnimSequenceBase> SlideAnimation;
	UPROPERTY(EditDefaultsOnly, Category="Pressure|Animation")
	TSoftObjectPtr<UAnimSequenceBase> CrouchIdleAnimation;
	UPROPERTY(EditDefaultsOnly, Category="Pressure|Animation")
	TSoftObjectPtr<UAnimSequenceBase> CrouchWalkAnimation;
	UPROPERTY(EditDefaultsOnly, Category="Pressure|Animation")
	TSoftObjectPtr<UAnimSequenceBase> MantleAnimation;

	/** Speed (cm/s) at which the crouch-walk animation plays at normal rate. */
	UPROPERTY(EditDefaultsOnly, Category="Pressure|Animation")
	float CrouchWalkAnimSpeed = 150.f;

	/** Movement sounds, generated by Scripts/generate_movement_sounds.py into /Game/Pressure/Audio. */
	enum class ESfx : uint8 { Jump, Land, Slide, Dash, WallRun, Mantle, GrappleFire, GrappleRelease, WallRunLoop, JumpVoice, BarGrab, Count };
	static const TCHAR* SfxAssetName(ESfx Sfx);

	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;

	/** Other players see your body lean back this far while you slide (degrees). */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float SlideLeanBack = 25.f;

	/** How quickly the view eases down and back up. */
	UPROPERTY(EditAnywhere, Category="Pressure|Body")
	float BodyHeightInterpSpeed = 12.f;

private:
	/** Positions the body mesh (and with it the arms and camera) for standing, crouching or sliding. */
	void UpdateBodyPose(float DeltaSeconds);
	/** Plays crouch/slide/mantle animations on the body (other players' view) and on your own legs. */
	void UpdateBodyAnimation();
	/** Shows your own legs only while you control this character, and keeps them on the floor. */
	void UpdateLegs();
	/** Stretches the rope from the character to the hook, or hides it. */
	void UpdateGrappleRope();
	/** Plays sounds when movement states start/stop (slide, wall run, mantle, dash, grapple). */
	void UpdateMovementSounds();
	void PlaySfx(ESfx Sfx, float Volume = 1.f, float Pitch = 1.f);
	bool IsGrapplingForEffects() const;

	enum class EBodyAnim : uint8 { Default, Slide, CrouchIdle, CrouchWalk, Mantle };
	EBodyAnim CurrentBodyAnim = EBodyAnim::Default;
	EBodyAnim CurrentLegsAnim = EBodyAnim::Default;
	float BodyMantleAnimEndTime = 0.f;
	float LegsMantleAnimEndTime = 0.f;
	bool bLegsSetUp = false;

	/** Picks the animation a body mesh should play right now. */
	EBodyAnim ChooseBodyAnim(EBodyAnim Current, float MantleAnimEndTime) const;
	/** Switches Target to Desired if it changed; starting a mantle clip sets MantleAnimEndTime. */
	void ApplyBodyAnim(USkeletalMeshComponent* Target, EBodyAnim Desired, EBodyAnim& Current, float& MantleAnimEndTime);

	/** How long the mantle clip keeps playing after the climb itself ends (the recovery). */
	UPROPERTY(EditDefaultsOnly, Category="Pressure|Animation")
	float MantleAnimRecoveryTime = 0.3f;

	UPROPERTY(Transient) TObjectPtr<UAudioComponent> WallRunAudio;
	float LastJumpVoiceTime = -10.f;
	bool bWasOnBar = false;

	UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> LoadedSlideAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> LoadedCrouchIdleAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> LoadedCrouchWalkAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> LoadedMantleAnim;

	UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> LoadedSounds;
	/** One reusable audio component per one-shot sound: replaying restarts it instead of stacking copies. */
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> OneShotAudio;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> SlideAudio;

	// Previous-tick states, to play sounds on transitions.
	bool bWasSliding = false;
	bool bWasWallRunning = false;
	bool bWasMantling = false;
	bool bWasDashing = false;
	bool bWasGrappling = false;

	float CurrentViewDrop = 0.f;
	float CurrentLean = 0.f;
	float CurrentFOVKick = 0.f;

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

	UFUNCTION(BlueprintPure, Category="Pressure|Health") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category="Pressure|Health") float GetMaxHealth() const { return MaxHealth; }

};

