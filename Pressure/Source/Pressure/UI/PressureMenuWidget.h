// PRESSURE - pause menu + settings menu, built entirely in code (no widget assets).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PressureMenuWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UPanelWidget;
class UPressureSettingRow;
class UScrollBox;
class UVerticalBox;
class UWidgetSwitcher;

/**
 *  Pause page: Return to game / Multiplayer / Settings / Quit game, over the dimmed game.
 *  Look: black boxes with square edges and red accents (PressureMenuStyle.h), PressureTech text.
 *  Multiplayer page: host, or join by address.
 *  Settings page: Gameplay, Controls, Crosshair, Video, Audio and Loadout tabs.
 *  Loadout: click a slot to cycle it through the light weapons; saved and sent to the server.
 *  Gameplay/controls/crosshair/audio changes apply immediately; video changes apply with
 *  "Apply video". Everything is saved when the menu closes.
 */
UCLASS()
class PRESSURE_API UPressureMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowPauseMenu();

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void Build();
	UVerticalBox* BuildPausePage();
	UVerticalBox* BuildSettingsPage();
	UVerticalBox* BuildMultiplayerPage();
	void AddWordmark(UVerticalBox* Page, const FText& Subtitle);
	/** A text-only menu item. Returns its label. */
	UTextBlock* AddTextButton(UVerticalBox* Page, const FText& Label, UButton*& OutButton);
	UScrollBox* AddTabPage();
	UButton* MakeButton(const FText& Label, UPanelWidget* Parent);
	UPressureSettingRow* AddRow(UPanelWidget* Parent);
	void AddSectionHeader(UPanelWidget* Parent, const FText& Text);
	void SelectTab(int32 Index);
	void OnSettingChanged();
	void RefreshRows();
	/** Cycles one loadout slot, saves it, sends it to the server, and updates the note. */
	void CycleLoadoutSlot(int32 SlotIndex);
	/** Relabels the slots and sets the note from the replicated slots. */
	void RefreshLoadoutLabels();
	void SetLoadoutNote(bool bEquipped);

	UFUNCTION() void OnResumeClicked();
	UFUNCTION() void OnSettingsClicked();
	UFUNCTION() void OnQuitClicked();
	UFUNCTION() void OnMultiplayerClicked();
	UFUNCTION() void OnHostClicked();
	UFUNCTION() void OnJoinClicked();
	UFUNCTION() void OnBackClicked();
	UFUNCTION() void OnApplyVideoClicked();
	UFUNCTION() void OnResetClicked();
	UFUNCTION() void OnResetYes();
	UFUNCTION() void OnResetNo();
	UFUNCTION() void OnTab0();
	UFUNCTION() void OnTab1();
	UFUNCTION() void OnTab2();
	UFUNCTION() void OnTab3();
	UFUNCTION() void OnTab4();
	UFUNCTION() void OnTab5();
	UFUNCTION() void OnLoadoutSlot0();
	UFUNCTION() void OnLoadoutSlot1();
	UFUNCTION() void OnLoadoutSlot2();
	UFUNCTION() void OnLoadoutSlot3();

	UPROPERTY() TObjectPtr<UWidgetSwitcher> PageSwitcher;
	UPROPERTY() TObjectPtr<class UWidget> ResetConfirm; // "Are you sure?" box over the settings page
	UPROPERTY() TObjectPtr<UTextBlock> QuitLabel;
	UPROPERTY() TObjectPtr<UEditableTextBox> AddressBox;
	UPROPERTY() TObjectPtr<UWidgetSwitcher> TabSwitcher;
	UPROPERTY() TArray<TObjectPtr<UButton>> TabButtons;
	UPROPERTY() TArray<TObjectPtr<UPressureSettingRow>> Rows;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> LoadoutLabels;
	UPROPERTY() TObjectPtr<UTextBlock> LoadoutNote;
};
