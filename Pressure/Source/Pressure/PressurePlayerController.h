// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PressurePlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UUserWidget;
class UPressureMenuWidget;
class APressureStation;

/**
 *  First person Player Controller.
 *  - Builds the keyboard/mouse/gamepad input mapping at runtime from the player's saved key
 *    bindings (so keys can be rebound in the settings menu).
 *  - Owns the Slide, Dash and Menu input actions (created in code, no assets needed).
 *  - Opens and closes the pause/settings menu (Esc or gamepad Start).
 */
UCLASS(abstract, config="Game")
class PRESSURE_API APressurePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APressurePlayerController();

	UInputAction* GetSlideAction() const { return SlideAction; }
	UInputAction* GetDashAction() const { return DashAction; }
	UInputAction* GetGrappleAction() const { return GrappleAction; }
	UInputAction* GetAttackAction() const { return AttackAction; }
	UInputAction* GetMeleeAction() const { return MeleeAction; }
	UInputAction* GetAltFireAction() const { return AltFireAction; }
	UInputAction* GetWeaponAction(int32 Slot) const { return WeaponActions[Slot]; }
	UInputAction* GetWeaponNextAction() const { return WeaponNextAction; }
	UInputAction* GetWeaponPrevAction() const { return WeaponPrevAction; }

	/** The game default map is also the host and return destination. */
	static FName HubMap();

	/** A listen server takes its party, a guest travels alone. */
	UFUNCTION()
	void ReturnToShip();
	void DebugHurt() { ConsoleCommand(TEXT("PressureDamage 20")); } // F7, debug
	/** Debug only: F6 or the console command "PressureRangeRings" draws labelled blue rings on the floor every 3 units (1 unit = 1 m) out to 15. */
	UFUNCTION(Exec) void PressureRangeRings() { bRangeRings = !bRangeRings; }
	void ToggleRangeRings() { ConsoleCommand(TEXT("PressureRangeRings")); } // F6, debug
	bool bRangeRings = false;
	void ToggleThirdPerson() { ConsoleCommand(TEXT("PressureThirdPerson")); } // F3, debug
	void OrbitOn(); // middle mouse, debug third person
	void OrbitOff();
	void ZoomIn();  // + (or numpad +), debug third person
	void ZoomOut(); // - (or numpad -)
	bool IsOnShipHub() const;

	/** Rebuilds the runtime input mapping from the saved key bindings. */
	void RebuildKeyBindings();

	/** Opens the menu if closed, closes it if open. */
	void ToggleMenu();
	void CloseMenu();

	/** Console preview of the Reactor transformation: "PressurePhase 2" retracts the upper floor,
	 *  "PressurePhase 1" puts it back. Local only (see UPressureMatchSubsystem). */
	UFUNCTION(Exec)
	void PressurePhase(int32 Phase = 2);

	/** Ship hub: use the launch table (E / gamepad Y). Also the console command "PressureForceStart",
	 *  which skips the reach check and can wait first ("PressureForceStart 20"), for testing. Host only. */
	void Interact();
	void Inspect(); // F: look your weapon over
	UFUNCTION(Exec)
	void PressureForceStart(float DelaySeconds = 0.f);

protected:
	/** Template mapping contexts: only used for mobile touch controls now. */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Template mapping contexts: no longer added (replaced by the runtime mapping). */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	// Template input actions (assets), mapped by the runtime context.
	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> JumpAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> MouseLookAction;

	// Actions created in code.
	UPROPERTY() TObjectPtr<UInputAction> SlideAction;
	UPROPERTY() TObjectPtr<UInputAction> DashAction;
	UPROPERTY() TObjectPtr<UInputAction> GrappleAction;
	UPROPERTY() TObjectPtr<UInputAction> AttackAction;
	UPROPERTY() TObjectPtr<UInputAction> MeleeAction;
	UPROPERTY() TObjectPtr<UInputAction> AltFireAction;
	UPROPERTY() TArray<TObjectPtr<UInputAction>> WeaponActions;
	UPROPERTY() TObjectPtr<UInputAction> WeaponNextAction;
	UPROPERTY() TObjectPtr<UInputAction> WeaponPrevAction;
	UPROPERTY() TObjectPtr<UInputAction> MenuAction;

	/** The mapping context built from the player's key bindings. */
	UPROPERTY() TObjectPtr<UInputMappingContext> RuntimeMappingContext;

	UPROPERTY() TObjectPtr<UPressureMenuWidget> MenuWidget;

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	/** While dead with an earned weapon waiting, number keys choose it. */
	virtual void PlayerTick(float DeltaTime) override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

private:
	/** A server RPC lives here because clients don't own the table actor. */
	UFUNCTION(Server, Reliable)
	void ServerRequestForceStart(bool bNeedReach);
	UFUNCTION(Server, Reliable)
	void ServerUseStation(APressureStation* Station);
	UFUNCTION(Server, Reliable)
	void ServerToggleDummy(class APressureTarget* Dummy);
	void OpenMenu();
};
