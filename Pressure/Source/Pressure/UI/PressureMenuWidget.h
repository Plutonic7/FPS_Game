// PRESSURE - pause menu + settings menu, built entirely in code (no widget assets).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PressureMenuWidget.generated.h"

class UButton;
class UPanelWidget;
class UPressureSettingRow;
class UScrollBox;
class UVerticalBox;
class UWidgetSwitcher;

/**
 *  Pause page: Resume / Settings / Quit.
 *  Settings page: Gameplay, Controls, Crosshair, Video and Audio tabs.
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
	UScrollBox* AddTabPage();
	UButton* MakeButton(const FText& Label, UPanelWidget* Parent);
	UPressureSettingRow* AddRow(UPanelWidget* Parent);
	void AddSectionHeader(UPanelWidget* Parent, const FText& Text);
	void SelectTab(int32 Index);
	void OnSettingChanged();
	void RefreshRows();

	UFUNCTION() void OnResumeClicked();
	UFUNCTION() void OnSettingsClicked();
	UFUNCTION() void OnQuitClicked();
	UFUNCTION() void OnBackClicked();
	UFUNCTION() void OnApplyVideoClicked();
	UFUNCTION() void OnResetClicked();
	UFUNCTION() void OnTab0();
	UFUNCTION() void OnTab1();
	UFUNCTION() void OnTab2();
	UFUNCTION() void OnTab3();
	UFUNCTION() void OnTab4();

	UPROPERTY() TObjectPtr<UWidgetSwitcher> PageSwitcher;
	UPROPERTY() TObjectPtr<UWidgetSwitcher> TabSwitcher;
	UPROPERTY() TArray<TObjectPtr<UButton>> TabButtons;
	UPROPERTY() TArray<TObjectPtr<UPressureSettingRow>> Rows;
};
