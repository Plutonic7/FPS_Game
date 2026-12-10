// Item upgrade + inspect rules (2026-12-09 upgrade inspect design).
// Run: UnrealEditor-Cmd Pressure.uproject -ExecCmds="Automation RunTests Pressure.Items;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "PressureItems.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ItemFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsStartLevels, "Pressure.Items.StartLevels", ItemFlags)
bool FItemsStartLevels::RunTest(const FString&)
{
	TestEqual(TEXT("everyone starts with the grapple"), FPressureItemRules::StartLevel(EPressureItem::Grapple), 1);
	TestEqual(TEXT("yoyo starts unowned"), FPressureItemRules::StartLevel(EPressureItem::Yoyo), 0);
	TestEqual(TEXT("max level"), FPressureItemRules::MaxLevel, 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsDebugWrap, "Pressure.Items.DebugLevelWraps", ItemFlags)
bool FItemsDebugWrap::RunTest(const FString&)
{
	TestEqual(TEXT("0 -> 1 (grant)"), FPressureItemRules::NextDebugLevel(0), 1);
	TestEqual(TEXT("1 -> 2"), FPressureItemRules::NextDebugLevel(1), 2);
	TestEqual(TEXT("2 -> 3"), FPressureItemRules::NextDebugLevel(2), 3);
	TestEqual(TEXT("3 -> 1 (wrap, never back to unowned)"), FPressureItemRules::NextDebugLevel(3), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsClampLevel, "Pressure.Items.ClampLevel", ItemFlags)
bool FItemsClampLevel::RunTest(const FString&)
{
	TestEqual(TEXT("below 0"), FPressureItemRules::ClampLevel(-2), 0);
	TestEqual(TEXT("above max"), FPressureItemRules::ClampLevel(9), 3);
	TestEqual(TEXT("in range"), FPressureItemRules::ClampLevel(2), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmsVisibility, "Pressure.Items.Arms.VisibilityTruthTable", ItemFlags)
bool FArmsVisibility::RunTest(const FString&)
{
	const float Threshold = -55.f;
	TestFalse(TEXT("level view, no inspect: hidden"), FPressureItemRules::ShouldShowArms(false, 0.f, Threshold));
	TestTrue(TEXT("inspecting: shown"), FPressureItemRules::ShouldShowArms(true, 0.f, Threshold));
	TestTrue(TEXT("looking down at legs: shown"), FPressureItemRules::ShouldShowArms(false, -70.f, Threshold));
	TestTrue(TEXT("both: shown"), FPressureItemRules::ShouldShowArms(true, -70.f, Threshold));
	TestFalse(TEXT("just above threshold: hidden"), FPressureItemRules::ShouldShowArms(false, -54.f, Threshold));
	TestFalse(TEXT("looking up: hidden"), FPressureItemRules::ShouldShowArms(false, 60.f, Threshold));
	// Pitch from a controller can arrive as 0..360 (e.g. 290 == -70).
	TestTrue(TEXT("unnormalized pitch 290 == -70: shown"), FPressureItemRules::ShouldShowArms(false, 290.f, Threshold));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsInspectHand, "Pressure.Items.InspectHand", ItemFlags)
bool FItemsInspectHand::RunTest(const FString&)
{
	TestTrue(TEXT("grapple -> left"), FPressureItemRules::InspectHand(EPressureItem::Grapple) == EPressureHand::Left);
	TestTrue(TEXT("yoyo -> right"), FPressureItemRules::InspectHand(EPressureItem::Yoyo) == EPressureHand::Right);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsShouldInspect, "Pressure.Items.Inspect.OnlyOnRealChange", ItemFlags)
bool FItemsShouldInspect::RunTest(const FString&)
{
	TestTrue(TEXT("upgrade"), FPressureItemRules::ShouldInspect(1, 2));
	TestTrue(TEXT("grant (0 -> 1)"), FPressureItemRules::ShouldInspect(0, 1));
	TestTrue(TEXT("debug wrap 3 -> 1 is a modification"), FPressureItemRules::ShouldInspect(3, 1));
	TestFalse(TEXT("same level (e.g. initial replication)"), FPressureItemRules::ShouldInspect(2, 2));
	TestFalse(TEXT("removed (-> 0): nothing to show"), FPressureItemRules::ShouldInspect(2, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsNoInspectBeforePlay, "Pressure.Items.Inspect.NotBeforeBeginPlay", ItemFlags)
bool FItemsNoInspectBeforePlay::RunTest(const FString&)
{
	// Levels restored right after spawn (shop, respawn) replicate before the pawn is ready: no inspect.
	TestFalse(TEXT("not ready: upgrade does not inspect"), FPressureItemRules::ShouldInspect(1, 3, false));
	TestTrue(TEXT("ready: upgrade inspects"), FPressureItemRules::ShouldInspect(1, 3, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsWeaponsAlwaysCooked, "Pressure.Items.WeaponsAlwaysCooked", ItemFlags)
bool FItemsWeaponsAlwaysCooked::RunTest(const FString&)
{
	// Meshes are loaded by path at runtime (nothing hard-references them), so packaging must cook the folder.
	TArray<FString> Dirs;
	GConfig->GetArray(TEXT("/Script/UnrealEd.ProjectPackagingSettings"), TEXT("DirectoriesToAlwaysCook"), Dirs, GGameIni);
	const bool bFound = Dirs.ContainsByPredicate([](const FString& D) { return D.Contains(TEXT("/Game/Pressure/Weapons")); });
	TestTrue(TEXT("/Game/Pressure/Weapons is in DirectoriesToAlwaysCook"), bFound);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsMeshPath, "Pressure.Items.MeshPath", ItemFlags)
bool FItemsMeshPath::RunTest(const FString&)
{
	TestEqual(TEXT("grapple L2"), FPressureItemRules::MeshPath(EPressureItem::Grapple, 2),
		FString(TEXT("/Game/Pressure/Weapons/Grapple/SM_Grapple_L2.SM_Grapple_L2")));
	TestEqual(TEXT("yoyo L3"), FPressureItemRules::MeshPath(EPressureItem::Yoyo, 3),
		FString(TEXT("/Game/Pressure/Weapons/Yoyo/SM_Yoyo_L3.SM_Yoyo_L3")));
	TestTrue(TEXT("unowned has no mesh"), FPressureItemRules::MeshPath(EPressureItem::Yoyo, 0).IsEmpty());
	return true;
}

#endif
