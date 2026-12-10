// PRESSURE - pause menu + settings menu.

#include "UI/PressureMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PressureGameUserSettings.h"
#include "PressurePlayerController.h"
#include "UI/PressureSettingRow.h"

#define LOCTEXT_NAMESPACE "PressureMenu"

namespace
{
	const FLinearColor Accent(1.f, 0.55f, 0.1f);          // HEAT orange
	const FLinearColor ButtonIdle(0.12f, 0.12f, 0.13f);
	const FLinearColor TextMain(0.92f, 0.92f, 0.92f);
	const FLinearColor TextDim(0.6f, 0.6f, 0.62f);
}

void UPressureMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	Build();
}

void UPressureMenuWidget::Build()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;

	// Dim the game behind the menu.
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>();
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	UOverlaySlot* DimSlot = Root->AddChildToOverlay(Dim);
	DimSlot->SetHorizontalAlignment(HAlign_Fill);
	DimSlot->SetVerticalAlignment(VAlign_Fill);

	// Centered panel.
	USizeBox* PanelSize = WidgetTree->ConstructWidget<USizeBox>();
	PanelSize->SetWidthOverride(1000.f);
	PanelSize->SetHeightOverride(760.f);
	UOverlaySlot* PanelSlot = Root->AddChildToOverlay(PanelSize);
	PanelSlot->SetHorizontalAlignment(HAlign_Center);
	PanelSlot->SetVerticalAlignment(VAlign_Center);

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.025f, 0.025f, 0.03f, 0.96f));
	Panel->SetPadding(FMargin(32.f, 24.f));
	PanelSize->AddChild(Panel);

	PageSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	Panel->SetContent(PageSwitcher);
	PageSwitcher->AddChild(BuildPausePage());
	PageSwitcher->AddChild(BuildSettingsPage());
}

UButton* UPressureMenuWidget::MakeButton(const FText& Label, UPanelWidget* Parent)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	Button->SetBackgroundColor(ButtonIdle);
	UTextBlock* Text = UPressureSettingRow::MakeText(WidgetTree, Label, 16, TextMain, true);
	Text->SetJustification(ETextJustify::Center);
	if (UButtonSlot* TextSlot = Cast<UButtonSlot>(Button->AddChild(Text)))
	{
		TextSlot->SetPadding(FMargin(18.f, 8.f));
	}
	if (Parent)
	{
		Parent->AddChild(Button);
	}
	return Button;
}

UVerticalBox* UPressureMenuWidget::BuildPausePage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();

	UTextBlock* Title = UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("Paused", "PAUSED"), 40, Accent, true);
	Page->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 120.f, 0.f, 32.f));

	auto AddMainButton = [this, Page](const FText& Label) -> UButton*
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
		Box->SetWidthOverride(360.f);
		Box->SetHeightOverride(56.f);
		UButton* Button = MakeButton(Label, nullptr);
		Box->AddChild(Button);
		UVerticalBoxSlot* ButtonSlot = Page->AddChildToVerticalBox(Box);
		ButtonSlot->SetPadding(FMargin(0.f, 6.f));
		ButtonSlot->SetHorizontalAlignment(HAlign_Left);
		return Button;
	};

	AddMainButton(LOCTEXT("Resume", "Resume"))->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnResumeClicked);
	AddMainButton(LOCTEXT("Settings", "Settings"))->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnSettingsClicked);
	AddMainButton(LOCTEXT("Quit", "Quit to desktop"))->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnQuitClicked);

	UTextBlock* Hint = UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("Hint", "Esc (F10 in the editor) to resume"), 14, TextDim);
	Page->AddChildToVerticalBox(Hint)->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
	return Page;
}

UScrollBox* UPressureMenuWidget::AddTabPage()
{
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	TabSwitcher->AddChild(Scroll);
	return Scroll;
}

UPressureSettingRow* UPressureMenuWidget::AddRow(UPanelWidget* Parent)
{
	UPressureSettingRow* Row = CreateWidget<UPressureSettingRow>(this, UPressureSettingRow::StaticClass());
	Row->OnChanged = [this]() { OnSettingChanged(); };
	Parent->AddChild(Row);
	Rows.Add(Row);
	return Row;
}

void UPressureMenuWidget::AddSectionHeader(UPanelWidget* Parent, const FText& Text)
{
	UTextBlock* Header = UPressureSettingRow::MakeText(WidgetTree, Text, 13, Accent, true);
	Parent->AddChild(Header);
}

UVerticalBox* UPressureMenuWidget::BuildSettingsPage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	Page->AddChildToVerticalBox(UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("SettingsTitle", "SETTINGS"), 30, Accent, true))
		->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	// Tab bar.
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	const FText TabNames[] = { LOCTEXT("TabGameplay", "Gameplay"), LOCTEXT("TabControls", "Controls"),
		LOCTEXT("TabCrosshair", "Crosshair"), LOCTEXT("TabVideo", "Video"), LOCTEXT("TabAudio", "Audio") };
	for (const FText& Name : TabNames)
	{
		UButton* Tab = MakeButton(Name, nullptr);
		Tabs->AddChildToHorizontalBox(Tab)->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
		TabButtons.Add(Tab);
	}
	TabButtons[0]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab0);
	TabButtons[1]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab1);
	TabButtons[2]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab2);
	TabButtons[3]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab3);
	TabButtons[4]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab4);

	TabSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	UVerticalBoxSlot* TabSlot = Page->AddChildToVerticalBox(TabSwitcher);
	TabSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// ---- Gameplay
	{
		UScrollBox* P = AddTabPage();
		AddSectionHeader(P, LOCTEXT("View", "VIEW"));
		AddRow(P)->InitSlider(LOCTEXT("FOV", "Field of view (horizontal)"), TEXT("FieldOfView"), 70.f, 120.f, 1.f, 0);
		AddRow(P)->InitCheck(LOCTEXT("Tilt", "Camera tilt while wall running"), TEXT("bCameraTilt"));
		AddSectionHeader(P, LOCTEXT("Movement", "MOVEMENT"));
		AddRow(P)->InitCheck(LOCTEXT("HoldHop", "Hold jump to bunny hop"), TEXT("bHoldToBunnyHop"));
		AddRow(P)->InitCheck(LOCTEXT("ToggleSlide", "Toggle slide / crouch (instead of hold)"), TEXT("bToggleSlide"));
		AddSectionHeader(P, LOCTEXT("HUD", "HUD"));
		AddRow(P)->InitCheck(LOCTEXT("Speedometer", "Show speedometer"), TEXT("bShowSpeedometer"));
		AddRow(P)->InitCheck(LOCTEXT("ShowFPS", "Show FPS counter"), TEXT("bShowFPS"));
	}

	// ---- Controls
	{
		UScrollBox* P = AddTabPage();
		AddSectionHeader(P, LOCTEXT("Look", "LOOK"));
		AddRow(P)->InitSlider(LOCTEXT("MouseSens", "Mouse sensitivity"), TEXT("MouseSensitivity"), 0.05f, 5.f, 0.05f, 2);
		AddRow(P)->InitSlider(LOCTEXT("PadSens", "Controller sensitivity"), TEXT("ControllerSensitivity"), 0.1f, 5.f, 0.05f, 2);
		AddRow(P)->InitCheck(LOCTEXT("InvertY", "Invert look up/down"), TEXT("bInvertLookY"));
		AddSectionHeader(P, LOCTEXT("Keys", "KEY BINDINGS  (click, then press a key)"));
		using S = UPressureGameUserSettings;
		AddRow(P)->InitKey(LOCTEXT("KeyFwd", "Move forward"), S::ActionMoveForward);
		AddRow(P)->InitKey(LOCTEXT("KeyBack", "Move backward"), S::ActionMoveBackward);
		AddRow(P)->InitKey(LOCTEXT("KeyLeft", "Move left"), S::ActionMoveLeft);
		AddRow(P)->InitKey(LOCTEXT("KeyRight", "Move right"), S::ActionMoveRight);
		AddRow(P)->InitKey(LOCTEXT("KeyJump", "Jump"), S::ActionJump);
		AddRow(P)->InitKey(LOCTEXT("KeySlide", "Slide / crouch"), S::ActionSlide);
		AddRow(P)->InitKey(LOCTEXT("KeyDash", "Dash"), S::ActionDash);
		AddRow(P)->InitKey(LOCTEXT("KeyGrapple", "Grapple"), S::ActionGrapple);
		AddRow(P)->InitKey(LOCTEXT("KeyAttack", "Attack"), S::ActionAttack);
		AddRow(P)->InitKey(LOCTEXT("KeyMelee", "Punch"), S::ActionMelee);
		P->AddChild(UPressureSettingRow::MakeText(WidgetTree,
			LOCTEXT("PadNote", "Controller: A jump, B slide, X dash, LB grapple, RT attack, R3 punch, Start menu (not rebindable yet)"), 13, TextDim));
	}

	// ---- Crosshair
	{
		UScrollBox* P = AddTabPage();
		AddRow(P)->InitIntCombo(LOCTEXT("XStyle", "Style"), TEXT("CrosshairStyle"),
			{TEXT("Cross"), TEXT("Dot"), TEXT("Cross + dot"), TEXT("Circle"), TEXT("T-shape")});
		TArray<FString> ColorNames;
		for (const auto& Color : UPressureGameUserSettings::GetCrosshairColors())
		{
			ColorNames.Add(Color.Key);
		}
		AddRow(P)->InitIntCombo(LOCTEXT("XColor", "Color"), TEXT("CrosshairColorIndex"), ColorNames);
		AddRow(P)->InitSlider(LOCTEXT("XSize", "Length"), TEXT("CrosshairSize"), 2.f, 40.f, 1.f, 0);
		AddRow(P)->InitSlider(LOCTEXT("XThick", "Thickness"), TEXT("CrosshairThickness"), 1.f, 10.f, 1.f, 0);
		AddRow(P)->InitSlider(LOCTEXT("XGap", "Gap"), TEXT("CrosshairGap"), 0.f, 30.f, 1.f, 0);
		AddRow(P)->InitSlider(LOCTEXT("XOpacity", "Opacity"), TEXT("CrosshairOpacity"), 0.1f, 1.f, 0.05f, 2);
		AddRow(P)->InitCheck(LOCTEXT("XOutline", "Black outline"), TEXT("bCrosshairOutline"));
	}

	// ---- Video (applied with the "Apply video" button)
	{
		UScrollBox* P = AddTabPage();
		UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();

		AddRow(P)->InitCustomCombo(LOCTEXT("WindowMode", "Window mode"),
			{TEXT("Fullscreen"), TEXT("Windowed fullscreen"), TEXT("Windowed")},
			[Settings]() { return static_cast<int32>(Settings->GetFullscreenMode()); },
			[Settings](int32 Index) { Settings->SetFullscreenMode(static_cast<EWindowMode::Type>(Index)); });

		TArray<FIntPoint> Resolutions;
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
		Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y > B.X * B.Y; });
		TArray<FIntPoint> Unique;
		TArray<FString> ResolutionNames;
		for (const FIntPoint& R : Resolutions)
		{
			if (!Unique.Contains(R))
			{
				Unique.Add(R);
				ResolutionNames.Add(FString::Printf(TEXT("%d x %d"), R.X, R.Y));
			}
		}
		AddRow(P)->InitCustomCombo(LOCTEXT("Resolution", "Resolution"), ResolutionNames,
			[Settings, Unique]() { return Unique.IndexOfByKey(Settings->GetScreenResolution()); },
			[Settings, Unique](int32 Index) { if (Unique.IsValidIndex(Index)) { Settings->SetScreenResolution(Unique[Index]); } });

		AddRow(P)->InitCustomCombo(LOCTEXT("Quality", "Graphics quality"),
			{TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic"), TEXT("Cinematic")},
			[Settings]() { const int32 Level = Settings->GetOverallScalabilityLevel(); return Level < 0 ? 2 : Level; },
			[Settings](int32 Index) { Settings->SetOverallScalabilityLevel(Index); });

		static const float FrameLimits[] = { 30.f, 60.f, 120.f, 144.f, 165.f, 240.f, 0.f };
		AddRow(P)->InitCustomCombo(LOCTEXT("FrameLimit", "Frame rate limit"),
			{TEXT("30"), TEXT("60"), TEXT("120"), TEXT("144"), TEXT("165"), TEXT("240"), TEXT("Unlimited")},
			[Settings]()
			{
				for (int32 i = 0; i < UE_ARRAY_COUNT(FrameLimits); ++i)
				{
					if (FMath::IsNearlyEqual(Settings->GetFrameRateLimit(), FrameLimits[i])) { return i; }
				}
				return static_cast<int32>(UE_ARRAY_COUNT(FrameLimits)) - 1;
			},
			[Settings](int32 Index) { Settings->SetFrameRateLimit(FrameLimits[Index]); });

		AddRow(P)->InitCheck(LOCTEXT("VSync", "VSync"), TEXT("bUseVSync"));
		P->AddChild(UPressureSettingRow::MakeText(WidgetTree,
			LOCTEXT("VideoNote", "Video changes take effect when you press Apply video."), 13, TextDim));
	}

	// ---- Audio
	{
		UScrollBox* P = AddTabPage();
		AddRow(P)->InitSlider(LOCTEXT("Volume", "Master volume"), TEXT("MasterVolume"), 0.f, 1.f, 0.05f, 2);
	}

	// Bottom bar.
	UHorizontalBox* Bottom = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Bottom)->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	MakeButton(LOCTEXT("Reset", "Reset to defaults"), Bottom)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnResetClicked);
	Bottom->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MakeButton(LOCTEXT("ApplyVideo", "Apply video"), Bottom)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnApplyVideoClicked);
	Bottom->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetPadding(FMargin(4.f, 0.f));
	MakeButton(LOCTEXT("Back", "Back"), Bottom)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnBackClicked);
	return Page;
}

void UPressureMenuWidget::ShowPauseMenu()
{
	PageSwitcher->SetActiveWidgetIndex(0);
}

void UPressureMenuWidget::SelectTab(int32 Index)
{
	TabSwitcher->SetActiveWidgetIndex(Index);
	for (int32 i = 0; i < TabButtons.Num(); ++i)
	{
		TabButtons[i]->SetBackgroundColor(i == Index ? Accent * 0.6f : ButtonIdle);
	}
}

void UPressureMenuWidget::OnSettingChanged()
{
	if (UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get())
	{
		Settings->ApplyGameplaySettings(GetOwningPlayer());
	}
	RefreshRows(); // key swaps change other rows
}

void UPressureMenuWidget::RefreshRows()
{
	for (UPressureSettingRow* Row : Rows)
	{
		Row->Refresh();
	}
}

FReply UPressureMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::F10 || Key == EKeys::Gamepad_Special_Right || Key == EKeys::Gamepad_FaceButton_Right)
	{
		if (PageSwitcher->GetActiveWidgetIndex() == 1)
		{
			OnBackClicked();
		}
		else
		{
			OnResumeClicked();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UPressureMenuWidget::OnResumeClicked()
{
	if (APressurePlayerController* PC = Cast<APressurePlayerController>(GetOwningPlayer()))
	{
		PC->CloseMenu();
	}
}

void UPressureMenuWidget::OnSettingsClicked()
{
	RefreshRows();
	PageSwitcher->SetActiveWidgetIndex(1);
	SelectTab(TabSwitcher->GetActiveWidgetIndex());
}

void UPressureMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UPressureMenuWidget::OnBackClicked()
{
	if (UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get())
	{
		Settings->SaveSettings();
	}
	PageSwitcher->SetActiveWidgetIndex(0);
}

void UPressureMenuWidget::OnApplyVideoClicked()
{
	if (UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get())
	{
		Settings->ApplySettings(false); // applies and saves resolution, window mode, quality, vsync, frame limit
	}
	RefreshRows();
}

void UPressureMenuWidget::OnResetClicked()
{
	if (UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get())
	{
		Settings->ResetPressureSettings();
		Settings->ApplyGameplaySettings(GetOwningPlayer());
	}
	RefreshRows();
}

void UPressureMenuWidget::OnTab0() { SelectTab(0); }
void UPressureMenuWidget::OnTab1() { SelectTab(1); }
void UPressureMenuWidget::OnTab2() { SelectTab(2); }
void UPressureMenuWidget::OnTab3() { SelectTab(3); }
void UPressureMenuWidget::OnTab4() { SelectTab(4); }

#undef LOCTEXT_NAMESPACE
