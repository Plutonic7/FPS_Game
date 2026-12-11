// The weapon keys are rebindable like every other action.

#include "Misc/AutomationTest.h"
#include "PressureGameUserSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSettingsWeaponBinds, "Pressure.Settings.WeaponBinds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FSettingsWeaponBinds::RunTest(const FString&)
{
	using S = UPressureGameUserSettings;
	const TArray<FName>& Actions = S::GetRebindableActions();
	const FName Expected[] = { S::ActionWeapon1, S::ActionWeapon2, S::ActionWeapon3, S::ActionWeapon4,
		S::ActionWeapon5, S::ActionWeapon6, S::ActionWeapon7, S::ActionWeaponNext, S::ActionWeaponPrev };
	const int32 Last = Actions.IndexOfByKey(S::ActionMelee);
	for (int32 i = 0; i < UE_ARRAY_COUNT(Expected); ++i)
	{
		TestTrue(TEXT("weapon actions follow Punch, in order"), Actions.IsValidIndex(Last + 1 + i) && Actions[Last + 1 + i] == Expected[i]);
	}
	TestTrue(TEXT("slot 1"), S::GetDefaultKey(S::ActionWeapon1) == EKeys::One);
	TestTrue(TEXT("slot 6"), S::GetDefaultKey(S::ActionWeapon6) == EKeys::Six);
	TestTrue(TEXT("slot 7"), S::GetDefaultKey(S::ActionWeapon7) == EKeys::Seven);
	TestTrue(TEXT("wheel"), S::GetDefaultKey(S::ActionWeaponNext) == EKeys::MouseScrollUp);

	S* Settings = NewObject<S>();
	Settings->SetKey(S::ActionWeapon3, EKeys::Z);
	TestTrue(TEXT("rebinds"), Settings->GetKey(S::ActionWeapon3) == EKeys::Z);
	// A save from before these actions existed has no entry for them.
	Settings->KeyBindings.RemoveAll([&](const FPressureKeyBinding& B) { return B.Action == S::ActionWeapon6; });
	Settings->KeyBindings.RemoveAll([&](const FPressureKeyBinding& B) { return B.Action == S::ActionWeapon7; });
	TestTrue(TEXT("old saves get the default"), Settings->GetKey(S::ActionWeapon6) == EKeys::Six);
	TestTrue(TEXT("old saves get key 7"), Settings->GetKey(S::ActionWeapon7) == EKeys::Seven);
	return true;
}

#endif
