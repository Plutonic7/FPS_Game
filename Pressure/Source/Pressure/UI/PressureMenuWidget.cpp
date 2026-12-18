// PRESSURE - pause menu + settings menu.

#include "UI/PressureMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/EditableTextBox.h"
#include "Kismet/GameplayStatics.h"
#include "UI/PressureCrosshairPreview.h"
#include "UI/PressureFont.h"
#include "UI/PressureMenuStyle.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Combat/PressureComboComponent.h"
#include "PressureCharacter.h"
#include "PressureGameUserSettings.h"
#include "Weapons/PressureArsenal.h"
#include "Weapons/PressureArsenalComponent.h"
#include "Weapons/PressureLoadout.h"
#include "PressurePlayerController.h"
#include "UI/PressureSettingRow.h"

#define LOCTEXT_NAMESPACE "PressureMenu"

using namespace PressureMenuStyle;

namespace
{
	TAutoConsoleVariable<int32> CVarMenuStartTab(TEXT("pressure.MenuStartTab"), 0,
		TEXT("Testing aid: 1-6 opens the pause menu straight on that settings tab (1 Gameplay ... 5 Audio, 6 Loadout). 0 = the pause page."));

	/** A solid strip (rules, accent bars). */
	UWidget* MakeStrip(UWidgetTree* Tree, const FLinearColor& Color, float Width, float Height)
	{
		USizeBox* Size = Tree->ConstructWidget<USizeBox>();
		if (Width > 0.f) { Size->SetWidthOverride(Width); }
		if (Height > 0.f) { Size->SetHeightOverride(Height); }
		UBorder* Fill = Tree->ConstructWidget<UBorder>();
		Fill->SetBrush(Box(Color));
		Size->AddChild(Fill);
		return Size;
	}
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

	// The game stays visible behind a dark wash.
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>();
	Dim->SetBrush(Box(FLinearColor(0.f, 0.f, 0.f, 0.72f)));
	UOverlaySlot* DimSlot = Root->AddChildToOverlay(Dim);
	DimSlot->SetHorizontalAlignment(HAlign_Fill);
	DimSlot->SetVerticalAlignment(VAlign_Fill);

	// A red rail down the left edge of the screen.
	UOverlaySlot* RailSlot = Root->AddChildToOverlay(MakeStrip(WidgetTree, Red, 10.f, 0.f));
	RailSlot->SetHorizontalAlignment(HAlign_Left);
	RailSlot->SetVerticalAlignment(VAlign_Fill);

	PageSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	UOverlaySlot* PageSlot = Root->AddChildToOverlay(PageSwitcher);
	PageSlot->SetHorizontalAlignment(HAlign_Center);
	PageSlot->SetVerticalAlignment(VAlign_Center);

	PageSwitcher->AddChild(BuildPausePage());

	USizeBox* PanelSize = WidgetTree->ConstructWidget<USizeBox>();
	PanelSize->SetWidthOverride(1000.f);
	PanelSize->SetHeightOverride(760.f);
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrush(Box(Black, Red, 2.f));
	Panel->SetPadding(FMargin(32.f, 24.f));
	PanelSize->AddChild(Panel);
	Panel->SetContent(BuildSettingsPage());
	PageSwitcher->AddChild(PanelSize);

	PageSwitcher->AddChild(BuildMultiplayerPage());

	// "Are you sure?" for Reset to defaults, over everything (Quinn 2026-12-13): Yes or No.
	UBorder* Confirm = WidgetTree->ConstructWidget<UBorder>();
	Confirm->SetBrush(Box(FLinearColor(0.f, 0.f, 0.f, 0.6f)));
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>();
	Card->SetBrush(Box(Black, Red, 2.f));
	Card->SetPadding(FMargin(40.f, 28.f));
	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* Ask = UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("ResetAsk", "ARE YOU SURE?"), 34, TextMain);
	Stack->AddChildToVerticalBox(Ask)->SetHorizontalAlignment(HAlign_Center);
	UTextBlock* Sub = UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("ResetSub", "Every setting goes back to its default."), 16, TextDim);
	UVerticalBoxSlot* SubSlot = Stack->AddChildToVerticalBox(Sub);
	SubSlot->SetHorizontalAlignment(HAlign_Center);
	SubSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 18.f));
	UHorizontalBox* Choices = WidgetTree->ConstructWidget<UHorizontalBox>();
	MakeButton(LOCTEXT("ResetYes", "YES"), Choices)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnResetYes);
	MakeButton(LOCTEXT("ResetNo", "NO"), Choices)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnResetNo);
	Stack->AddChildToVerticalBox(Choices)->SetHorizontalAlignment(HAlign_Center);
	Card->SetContent(Stack);
	UOverlay* Center = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* CardSlot = Center->AddChildToOverlay(Card);
	CardSlot->SetHorizontalAlignment(HAlign_Center);
	CardSlot->SetVerticalAlignment(VAlign_Center);
	Confirm->SetContent(Center);
	Confirm->SetVisibility(ESlateVisibility::Collapsed);
	UOverlaySlot* ConfirmSlot = Root->AddChildToOverlay(Confirm);
	ConfirmSlot->SetHorizontalAlignment(HAlign_Fill);
	ConfirmSlot->SetVerticalAlignment(VAlign_Fill);
	ResetConfirm = Confirm;
}

UTextBlock* UPressureMenuWidget::AddTextButton(UVerticalBox* Page, const FText& Label, UButton*& OutButton)
{
	OutButton = WidgetTree->ConstructWidget<UButton>();
	OutButton->SetStyle(Button());
	UTextBlock* Text = UPressureSettingRow::MakeText(WidgetTree, Label, 26, TextMain);
	FSlateFontInfo Font = PressureFont(26.f, true);
	Font.LetterSpacing = 60;
	Text->SetFont(Font);
	Text->SetJustification(ETextJustify::Center);
	if (UButtonSlot* TextSlot = Cast<UButtonSlot>(OutButton->AddChild(Text)))
	{
		TextSlot->SetPadding(FMargin(40.f, 8.f));
		TextSlot->SetHorizontalAlignment(HAlign_Center);
	}
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(440.f);
	Size->AddChild(OutButton);
	UVerticalBoxSlot* ButtonSlot = Page->AddChildToVerticalBox(Size);
	ButtonSlot->SetPadding(FMargin(0.f, 5.f));
	ButtonSlot->SetHorizontalAlignment(HAlign_Center);
	return Text;
}

void UPressureMenuWidget::AddWordmark(UVerticalBox* Page, const FText& Subtitle)
{
	// The name painted like the HUD's rank words (Quinn 2026-12-12: more character): a rough red brush slash behind,
	// a huge P, the rest in the aggressive brush weight, the whole mark leaning up like BURSTING.
	UOverlay* Mark = WidgetTree->ConstructWidget<UOverlay>();
	if (UTexture2D* Stroke = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Pressure/UI/T_HudBarStroke.T_HudBarStroke")))
	{
		UImage* Slash = WidgetTree->ConstructWidget<UImage>();
		FSlateBrush SlashBrush;
		SlashBrush.SetResourceObject(Stroke);
		SlashBrush.ImageSize = FVector2D(760.f, 72.f);
		SlashBrush.TintColor = FSlateColor(FLinearColor(0.75f, 0.02f, 0.02f, 0.95f));
		Slash->SetBrush(SlashBrush);
		Slash->SetRenderTransformAngle(-3.f);
		UOverlaySlot* SlashSlot = Mark->AddChildToOverlay(Slash);
		SlashSlot->SetHorizontalAlignment(HAlign_Center);
		SlashSlot->SetVerticalAlignment(VAlign_Bottom);
		SlashSlot->SetPadding(FMargin(40.f, 0.f, 0.f, 6.f));
	}
	UHorizontalBox* Letters = WidgetTree->ConstructWidget<UHorizontalBox>();
	auto Paint = [&](const TCHAR* Word, float Size, const FLinearColor& Ink)
	{
		UTextBlock* Text = UPressureSettingRow::MakeText(WidgetTree, FText::FromString(Word), 0, Ink);
		Text->SetFont(PressureBrushFont(Size, 3));
		Text->SetShadowOffset(FVector2D(5.f, 5.f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
		Letters->AddChildToHorizontalBox(Text)->SetVerticalAlignment(VAlign_Bottom);
	};
	Paint(TEXT("P"), 190.f, FLinearColor::White); // same colour as the rest (user 2026-12-13)
	Paint(TEXT("RESSURE"), 112.f, FLinearColor::White);
	UOverlaySlot* LettersSlot = Mark->AddChildToOverlay(Letters);
	LettersSlot->SetHorizontalAlignment(HAlign_Center);
	Mark->SetRenderTransformAngle(-5.f);
	UVerticalBoxSlot* MarkSlot = Page->AddChildToVerticalBox(Mark);
	MarkSlot->SetHorizontalAlignment(HAlign_Center);
	MarkSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));

	// The page name on a red tag.
	UBorder* Tag = WidgetTree->ConstructWidget<UBorder>();
	Tag->SetBrush(Notched(Red));
	Tag->SetPadding(FMargin(18.f, 0.f, 12.f, 0.f));
	UTextBlock* Sub = UPressureSettingRow::MakeText(WidgetTree, Subtitle, 22, FLinearColor(0.02f, 0.f, 0.f));
	FSlateFontInfo Spaced = PressureFont(22.f);
	Spaced.LetterSpacing = 600;
	Sub->SetFont(Spaced);
	Tag->SetContent(Sub);
	UVerticalBoxSlot* SubSlot = Page->AddChildToVerticalBox(Tag);
	SubSlot->SetHorizontalAlignment(HAlign_Center);
	SubSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 56.f));
}

UVerticalBox* UPressureMenuWidget::BuildMultiplayerPage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	AddWordmark(Page, LOCTEXT("MultiplayerSub", "MULTIPLAYER"));

	UButton* Button = nullptr;
	AddTextButton(Page, LOCTEXT("Host", "HOST GAME"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnHostClicked);

	AddressBox = WidgetTree->ConstructWidget<UEditableTextBox>();
	AddressBox->SetHintText(LOCTEXT("AddressHint", "HOST ADDRESS"));
	FEditableTextBoxStyle AddressStyle = AddressBox->GetWidgetStyle();
	AddressStyle.TextStyle.SetFont(PressureFont(18.f));
	AddressStyle.SetBackgroundImageNormal(Box(Black, Edge, 2.f))
		.SetBackgroundImageHovered(Box(Black, FLinearColor::White, 2.f))
		.SetBackgroundImageFocused(Box(Black, Red, 2.f))
		.SetForegroundColor(FSlateColor(TextMain))
		.SetFocusedForegroundColor(FSlateColor(TextMain))
		.SetPadding(FMargin(12.f, 8.f));
	AddressBox->SetWidgetStyle(AddressStyle);
	USizeBox* AddressSize = WidgetTree->ConstructWidget<USizeBox>();
	AddressSize->SetWidthOverride(440.f);
	AddressSize->AddChild(AddressBox);
	UVerticalBoxSlot* AddressSlot = Page->AddChildToVerticalBox(AddressSize);
	AddressSlot->SetHorizontalAlignment(HAlign_Center);
	AddressSlot->SetPadding(FMargin(0.f, 20.f, 0.f, 4.f));

	AddTextButton(Page, LOCTEXT("Join", "JOIN"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnJoinClicked);
	AddTextButton(Page, LOCTEXT("MpBack", "BACK"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnBackClicked);
	return Page;
}

UButton* UPressureMenuWidget::MakeButton(const FText& Label, UPanelWidget* Parent)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	Button->SetStyle(PressureMenuStyle::Button());
	UTextBlock* Text = UPressureSettingRow::MakeText(WidgetTree, Label, 17, TextMain);
	Text->SetJustification(ETextJustify::Center);
	if (UButtonSlot* TextSlot = Cast<UButtonSlot>(Button->AddChild(Text)))
	{
		TextSlot->SetPadding(FMargin(18.f, 5.f));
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

	AddWordmark(Page, LOCTEXT("Paused", "PAUSED"));

	UButton* Button = nullptr;
	AddTextButton(Page, LOCTEXT("Resume", "RETURN TO GAME"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnResumeClicked);
	AddTextButton(Page, LOCTEXT("Multiplayer", "MULTIPLAYER"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnMultiplayerClicked);
	AddTextButton(Page, LOCTEXT("Settings", "SETTINGS"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnSettingsClicked);
	if (APressurePlayerController* PC = Cast<APressurePlayerController>(GetOwningPlayer()); PC && !PC->IsOnShipHub())
	{
		const FText Label = PC->GetNetMode() == NM_ListenServer
			? LOCTEXT("PartyHub", "RETURN PARTY TO HUB") : LOCTEXT("Hub", "RETURN TO HUB");
		AddTextButton(Page, Label, Button);
		Button->OnClicked.AddDynamic(PC, &APressurePlayerController::ReturnToShip);
	}
	QuitLabel = AddTextButton(Page, LOCTEXT("QuitGame", "QUIT GAME"), Button);
	Button->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnQuitClicked);

	UVerticalBoxSlot* HintSlot = Page->AddChildToVerticalBox(UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("PauseHint", "ESC  RESUME"), 15, TextDim));
	HintSlot->SetHorizontalAlignment(HAlign_Center);
	HintSlot->SetPadding(FMargin(0.f, 22.f, 0.f, 0.f));
	return Page;
}

UScrollBox* UPressureMenuWidget::AddTabPage()
{
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	FScrollBarStyle Bar = Scroll->GetWidgetBarStyle();
	Bar.SetVerticalBackgroundImage(Box(FLinearColor(1.f, 1.f, 1.f, 0.04f)))
		.SetNormalThumbImage(Box(FLinearColor(1.f, 1.f, 1.f, 0.3f)))
		.SetHoveredThumbImage(Box(Red))
		.SetDraggedThumbImage(Box(Red));
	Scroll->SetWidgetBarStyle(Bar);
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
	// A red block, then the heading in orange.
	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* BlockSlot = Header->AddChildToHorizontalBox(MakeStrip(WidgetTree, Red, 6.f, 18.f));
	BlockSlot->SetVerticalAlignment(VAlign_Center);
	BlockSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	Header->AddChildToHorizontalBox(UPressureSettingRow::MakeText(WidgetTree, Text, 16, Orange))->SetVerticalAlignment(VAlign_Center);
	if (UScrollBoxSlot* HeaderSlot = Cast<UScrollBoxSlot>(Parent->AddChild(Header)))
	{
		HeaderSlot->SetPadding(FMargin(0.f, 14.f, 0.f, 4.f));
	}
}

UVerticalBox* UPressureMenuWidget::BuildSettingsPage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	TitleRow->AddChildToHorizontalBox(UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("SettingsTitle", "SETTINGS"), 44, TextMain))
		->SetVerticalAlignment(VAlign_Bottom);
	TitleRow->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleRow->AddChildToHorizontalBox(UPressureSettingRow::MakeText(WidgetTree, LOCTEXT("SettingsHint", "ESC  BACK"), 15, TextDim))
		->SetVerticalAlignment(VAlign_Center);
	Page->AddChildToVerticalBox(TitleRow);
	Page->AddChildToVerticalBox(MakeStrip(WidgetTree, Red, 0.f, 3.f))->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));

	// Tab bar.
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	const FText TabNames[] = { LOCTEXT("TabGameplay", "GAMEPLAY"), LOCTEXT("TabControls", "CONTROLS"),
		LOCTEXT("TabCrosshair", "CROSSHAIR"), LOCTEXT("TabVideo", "VIDEO"), LOCTEXT("TabAudio", "AUDIO"),
		LOCTEXT("TabLoadout", "LOADOUT") };
	for (const FText& Name : TabNames)
	{
		UButton* Tab = MakeButton(Name, nullptr);
		Tabs->AddChildToHorizontalBox(Tab)->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
		TabButtons.Add(Tab);
	}
	TabButtons[0]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab0);
	TabButtons[1]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab1);
	TabButtons[2]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab2);
	TabButtons[3]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab3);
	TabButtons[4]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab4);
	TabButtons[5]->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnTab5);

	TabSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	UVerticalBoxSlot* TabSlot = Page->AddChildToVerticalBox(TabSwitcher);
	TabSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// ---- Gameplay
	{
		UScrollBox* P = AddTabPage();
		AddSectionHeader(P, LOCTEXT("View", "VIEW"));
		AddRow(P)->InitSlider(LOCTEXT("FOV", "Field of view (horizontal)"), TEXT("FieldOfView"), 60.f, 150.f, 1.f, 0);
		AddRow(P)->InitCheck(LOCTEXT("Tilt", "Camera tilt while wall running"), TEXT("bCameraTilt"));
		AddRow(P)->InitSlider(LOCTEXT("Shake", "Screen shake"), TEXT("ScreenShake"), 0.f, 1.f, 0.05f, 2);
		AddSectionHeader(P, LOCTEXT("Movement", "MOVEMENT"));
		AddRow(P)->InitCheck(LOCTEXT("HoldHop", "Hold jump to bunny hop"), TEXT("bHoldToBunnyHop"));
		AddRow(P)->InitCheck(LOCTEXT("ToggleGrapple", "Toggle grapple"), TEXT("bToggleGrapple"));
		AddRow(P)->InitCheck(LOCTEXT("ToggleSlide", "Toggle slide / crouch"), TEXT("bToggleSlide"));
		AddSectionHeader(P, LOCTEXT("HUD", "HUD"));
		AddRow(P)->InitCheck(LOCTEXT("Speedometer", "Show speedometer"), TEXT("bShowSpeedometer"));
		AddRow(P)->InitCheck(LOCTEXT("ShowFPS", "Show FPS counter"), TEXT("bShowFPS"));
		AddRow(P)->InitCheck(LOCTEXT("ReduceMotion", "Reduce motion and flashing"), TEXT("bReduceMotion"));
		AddRow(P)->InitCheck(LOCTEXT("Rumble", "Controller rumble"), TEXT("bRumble"));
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
		AddRow(P)->InitKey(LOCTEXT("KeyMelee", "Shoto / parry"), S::ActionMelee);
		AddRow(P)->InitKey(LOCTEXT("KeyAltFire", "Alt fire (cleaver transform, shotgun core)"), S::ActionAltFire);
		AddSectionHeader(P, LOCTEXT("Weapons", "WEAPONS"));
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon1", "Loadout weapon (1)"), S::ActionWeapon1);
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon2", "Loadout weapon (2)"), S::ActionWeapon2);
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon3", "Loadout weapon (3)"), S::ActionWeapon3);
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon4", "Loadout weapon (4)"), S::ActionWeapon4);
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon5", "Earned weapon (5)"), S::ActionWeapon5);
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon6", "Earned weapon (6)"), S::ActionWeapon6);
		AddRow(P)->InitKey(LOCTEXT("KeyWeapon7", "Found weapon (7)"), S::ActionWeapon7);
		AddRow(P)->InitKey(LOCTEXT("KeyWeaponNext", "Next weapon"), S::ActionWeaponNext);
		AddRow(P)->InitKey(LOCTEXT("KeyWeaponPrev", "Previous weapon"), S::ActionWeaponPrev);
		P->AddChild(UPressureSettingRow::MakeText(WidgetTree,
			LOCTEXT("PadNote", "Controller: A jump, B slide, X dash, LB grapple, RT attack, R3 shoto, D-pad right reload, D-pad down drop, Start menu (not rebindable yet)"), 13, TextDim));
	}

	// ---- Crosshair
	{
		UScrollBox* P = AddTabPage();
		// Live preview: the same shape the HUD draws, from the same settings.
		USizeBox* PreviewSize = WidgetTree->ConstructWidget<USizeBox>();
		PreviewSize->SetWidthOverride(200.f);
		PreviewSize->SetHeightOverride(140.f);
		PreviewSize->AddChild(WidgetTree->ConstructWidget<UPressureCrosshairPreview>());
		P->AddChild(PreviewSize);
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

	// ---- Loadout: slots 1-4, any four of the light weapons. Clicking a slot cycles it.
	{
		UScrollBox* P = AddTabPage();
		AddSectionHeader(P, LOCTEXT("LoadoutHeader", "YOUR FOUR WEAPONS"));
		P->AddChild(UPressureSettingRow::MakeText(WidgetTree,
			LOCTEXT("LoadoutHint", "Click a slot for the next light weapon. Slots 5-6 are earned, 7 is found."), 13, TextDim));
		for (int32 i = 0; i < FPressureLoadoutRules::LoadoutSize; ++i)
		{
			UButton* SlotButton = MakeButton(FText::GetEmpty(), P);
			if (UScrollBoxSlot* ButtonSlot = Cast<UScrollBoxSlot>(SlotButton->Slot))
			{
				ButtonSlot->SetHorizontalAlignment(HAlign_Left);
				ButtonSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
			}
			LoadoutLabels.Add(Cast<UTextBlock>(SlotButton->GetContent()));
			switch (i)
			{
			case 0: SlotButton->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnLoadoutSlot0); break;
			case 1: SlotButton->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnLoadoutSlot1); break;
			case 2: SlotButton->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnLoadoutSlot2); break;
			default: SlotButton->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnLoadoutSlot3); break;
			}
		}
		LoadoutNote = UPressureSettingRow::MakeText(WidgetTree, FText::GetEmpty(), 15, Orange);
		if (UScrollBoxSlot* NoteSlot = Cast<UScrollBoxSlot>(P->AddChild(LoadoutNote)))
		{
			NoteSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
		}
		RefreshLoadoutLabels();
	}

	// Bottom bar.
	Page->AddChildToVerticalBox(MakeStrip(WidgetTree, FLinearColor(1.f, 1.f, 1.f, 0.12f), 0.f, 1.f))->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	UHorizontalBox* Bottom = WidgetTree->ConstructWidget<UHorizontalBox>();
	Page->AddChildToVerticalBox(Bottom)->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));
	MakeButton(LOCTEXT("Reset", "RESET TO DEFAULTS"), Bottom)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnResetClicked);
	Bottom->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MakeButton(LOCTEXT("ApplyVideo", "APPLY"), Bottom)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnApplyVideoClicked);
	Bottom->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetPadding(FMargin(4.f, 0.f));
	MakeButton(LOCTEXT("Back", "BACK"), Bottom)->OnClicked.AddDynamic(this, &UPressureMenuWidget::OnBackClicked);
	return Page;
}

void UPressureMenuWidget::ShowPauseMenu()
{
	PageSwitcher->SetActiveWidgetIndex(0);
	const int32 StartTab = CVarMenuStartTab.GetValueOnGameThread();
	if (StartTab >= 1 && StartTab <= TabButtons.Num())
	{
		OnSettingsClicked();
		SelectTab(StartTab - 1);
	}
}

void UPressureMenuWidget::SelectTab(int32 Index)
{
	TabSwitcher->SetActiveWidgetIndex(Index);
	for (int32 i = 0; i < TabButtons.Num(); ++i)
	{
		TabButtons[i]->SetStyle(PressureMenuStyle::Button(i == Index));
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
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Right || Key == EKeys::Gamepad_FaceButton_Right)
	{
		if (ResetConfirm && ResetConfirm->GetVisibility() == ESlateVisibility::Visible)
		{
			OnResetNo(); // Esc answers No
			return FReply::Handled();
		}
		if (PageSwitcher->GetActiveWidgetIndex() != 0)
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
	RefreshLoadoutLabels();
	PageSwitcher->SetActiveWidgetIndex(1);
	SelectTab(TabSwitcher->GetActiveWidgetIndex());
}

void UPressureMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UPressureMenuWidget::OnMultiplayerClicked()
{
	PageSwitcher->SetActiveWidgetIndex(2);
}

void UPressureMenuWidget::OnHostClicked()
{
	OnResumeClicked();
	UGameplayStatics::OpenLevel(this, APressurePlayerController::HubMap(), true, TEXT("listen"));
}

void UPressureMenuWidget::OnJoinClicked()
{
	// Only a host name or IP[:port]: '/' or '?' would turn it into a map path or travel options.
	const FString Address = AddressBox->GetText().ToString().TrimStartAndEnd();
	int32 Unused;
	if (Address.IsEmpty() || Address.FindChar(TEXT(' '), Unused) || Address.FindChar(TEXT('?'), Unused) || Address.FindChar(TEXT('/'), Unused))
	{
		return;
	}
	APlayerController* PC = GetOwningPlayer();
	OnResumeClicked();
	if (PC)
	{
		PC->ClientTravel(Address, TRAVEL_Absolute);
	}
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
	if (ResetConfirm) { ResetConfirm->SetVisibility(ESlateVisibility::Visible); } // asks first
}

void UPressureMenuWidget::OnResetNo()
{
	if (ResetConfirm) { ResetConfirm->SetVisibility(ESlateVisibility::Collapsed); }
}

void UPressureMenuWidget::OnResetYes()
{
	OnResetNo();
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
void UPressureMenuWidget::OnTab5() { SelectTab(5); }
void UPressureMenuWidget::OnLoadoutSlot0() { CycleLoadoutSlot(0); }
void UPressureMenuWidget::OnLoadoutSlot1() { CycleLoadoutSlot(1); }
void UPressureMenuWidget::OnLoadoutSlot2() { CycleLoadoutSlot(2); }
void UPressureMenuWidget::OnLoadoutSlot3() { CycleLoadoutSlot(3); }

void UPressureMenuWidget::RefreshLoadoutLabels()
{
	const UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	EPressureWeapon Loadout[FPressureLoadoutRules::LoadoutSize];
	FPressureLoadoutRules::DefaultLoadout(Loadout);
	if (Settings)
	{
		Settings->GetLoadout(Loadout);
	}
	for (int32 i = 0; i < FMath::Min(LoadoutLabels.Num(), FPressureLoadoutRules::LoadoutSize); ++i)
	{
		if (LoadoutLabels[i])
		{
			LoadoutLabels[i]->SetText(FText::FromString(FString::Printf(TEXT("SLOT %d   %s"), i + 1,
				FPressureArsenalRules::Spec(Loadout[i]).Name)));
		}
	}

	// Server truth: the replicated slots say whether the pick is on yet.
	const APressureCharacter* Pawn = Cast<APressureCharacter>(GetOwningPlayerPawn());
	if (Pawn && Pawn->GetArsenal())
	{
		EPressureWeapon Slots[FPressureArsenalRules::NumSlots];
		Pawn->GetArsenal()->GetSlots(Slots);
		SetLoadoutNote(FPressureLoadoutRules::IsEquipped(Loadout, Slots));
	}
}

void UPressureMenuWidget::SetLoadoutNote(bool bEquipped)
{
	if (LoadoutNote)
	{
		LoadoutNote->SetText(bEquipped ? LOCTEXT("LoadoutEquipped", "EQUIPPED")
			: LOCTEXT("LoadoutWaiting", "APPLIES WHEN YOUR COMBO ENDS"));
		LoadoutNote->SetColorAndOpacity(bEquipped ? TextMain : Orange);
	}
}

void UPressureMenuWidget::CycleLoadoutSlot(int32 SlotIndex)
{
	UPressureGameUserSettings* Settings = UPressureGameUserSettings::Get();
	if (!Settings || SlotIndex < 0 || SlotIndex >= FPressureLoadoutRules::LoadoutSize)
	{
		return;
	}
	EPressureWeapon Loadout[FPressureLoadoutRules::LoadoutSize];
	Settings->GetLoadout(Loadout);
	Loadout[SlotIndex] = FPressureLoadoutRules::NextChoice(Loadout, SlotIndex);
	Settings->SetLoadout(Loadout);
	RefreshLoadoutLabels();

	// The new slots haven't replicated back yet, so this note predicts the server's rule.
	if (APressureCharacter* Pawn = Cast<APressureCharacter>(GetOwningPlayerPawn()))
	{
		Pawn->SendSavedLoadout();
		if (const UPressureComboComponent* Combo = Pawn->GetCombo())
		{
			SetLoadoutNote(FPressureLoadoutRules::CanApplyNow(Combo->Get().bTree, Combo->Get().Rank));
		}
	}
}

#undef LOCTEXT_NAMESPACE
