// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PressurePlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UUserWidget;
class UPressureMenuWidget;

/**
 *  First person Player Controller.
 *  - Builds the keyboard/mouse/gamepad input mapping at runtime from the player's saved key
 *    bindings (so keys can be rebound in the settings menu).
 *  - Owns the Slide, Dash and Menu input actions (created in code, no assets needed).
 *  - Opens and closes the pause/settings menu (Esc, F10 in the editor, or gamepad Start).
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

	/** Rebuilds the runtime input mapping from the saved key bindings. */
	void RebuildKeyBindings();

	/** Opens the menu if closed, closes it if open. */
	void ToggleMenu();
	void CloseMenu();

	/** Console preview of the Reactor transformation: "PressurePhase 2" retracts the upper floor,
	 *  "PressurePhase 1" puts it back. Local only (see UPressureMatchSubsystem). */
	UFUNCTION(Exec)
	void PressurePhase(int32 Phase = 2);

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
	UPROPERTY() TObjectPtr<UInputAction> MenuAction;

	/** The mapping context built from the player's key bindings. */
	UPROPERTY() TObjectPtr<UInputMappingContext> RuntimeMappingContext;

	UPROPERTY() TObjectPtr<UPressureMenuWidget> MenuWidget;

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

private:
	void OpenMenu();
};
