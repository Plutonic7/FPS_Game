// PRESSURE - one row of the settings menu (label + control + value), built in code.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Framework/Commands/InputChord.h"
#include "Types/SlateEnums.h"
#include "PressureSettingRow.generated.h"

class UCheckBox;
class UComboBoxString;
class UHorizontalBox;
class UInputKeySelector;
class USlider;
class UTextBlock;
class UWidgetTree;

/**
 *  A settings row. Simple rows read and write a UPROPERTY of UPressureGameUserSettings by name
 *  (float -> slider, bool -> checkbox, int32 -> dropdown); custom rows take a getter/setter.
 *  OnChanged fires after the player changes the value.
 */
UCLASS()
class PRESSURE_API UPressureSettingRow : public UUserWidget
{
	GENERATED_BODY()

protected:
	/** UInputKeySelector can't capture the scroll wheel, so the row does. */
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

public:
	void InitSlider(const FText& Label, FName Property, float Min, float Max, float Step, int32 Decimals);
	void InitCheck(const FText& Label, FName Property);
	void InitIntCombo(const FText& Label, FName Property, const TArray<FString>& Options);
	void InitCustomCombo(const FText& Label, const TArray<FString>& Options, TFunction<int32()> Getter, TFunction<void(int32)> Setter);
	void InitKey(const FText& Label, FName Action);

	/** Re-reads the value from the settings (e.g. after "Reset to defaults"). */
	void Refresh();

	TFunction<void()> OnChanged;

	/** Shared text helper for the menu. */
	static UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, const FLinearColor& Color);

private:
	enum class EKind : uint8 { None, Slider, Check, IntCombo, CustomCombo, Key };

	UHorizontalBox* BuildFrame(const FText& Label);

	UFUNCTION() void HandleSlider(float Value);
	UFUNCTION() void HandleSliderGrab();
	UFUNCTION() void HandleCheck(bool bIsChecked);
	UFUNCTION() void HandleCombo(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION() void HandleKey(FInputChord SelectedKey);
	UFUNCTION() UWidget* MakeComboEntry(FString Item);

	void UpdateValueText(float Value);

	EKind Kind = EKind::None;
	FName Property;
	int32 Decimals = 0;
	bool bRefreshing = false;
	TFunction<int32()> CustomGetter;
	TFunction<void(int32)> CustomSetter;

	UPROPERTY() TObjectPtr<USlider> Slider;
	UPROPERTY() TObjectPtr<UTextBlock> ValueText;
	UPROPERTY() TObjectPtr<UCheckBox> Check;
	UPROPERTY() TObjectPtr<UComboBoxString> Combo;
	UPROPERTY() TObjectPtr<UInputKeySelector> KeySelector;
};
