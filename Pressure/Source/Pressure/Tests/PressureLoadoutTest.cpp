// Class kits and the yoyo's forward-pass path (2026-12-09 loadouts).

#include "Misc/AutomationTest.h"
#include "Weapons/PressureLoadout.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags LoadoutFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutKits, "Pressure.Loadout.Kits", LoadoutFlags)
bool FLoadoutKits::RunTest(const FString&)
{
	const FPressureClassKit& None = FPressureLoadoutRules::Kit(EPressureClass::None);
	TestEqual(TEXT("no class = no items"), None.GrappleLevel + None.YoyoLevel, 0);
	TestEqual(TEXT("Vesper has the grapple"), FPressureLoadoutRules::Kit(EPressureClass::Vesper).GrappleLevel, 1);
	TestEqual(TEXT("Vesper has 3 dashes"), FPressureLoadoutRules::Kit(EPressureClass::Vesper).DashCharges, 3);
	TestEqual(TEXT("Loom has the yoyo"), FPressureLoadoutRules::Kit(EPressureClass::Loom).YoyoLevel, 1);
	TestEqual(TEXT("Brace has 1 dash"), FPressureLoadoutRules::Kit(EPressureClass::Brace).DashCharges, 1);
	TestEqual(TEXT("junk value falls back to no class"), FPressureLoadoutRules::Kit(static_cast<EPressureClass>(200)).YoyoLevel, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutForwardPass, "Pressure.Loadout.YoyoPath", LoadoutFlags)
bool FLoadoutForwardPass::RunTest(const FString&)
{
	using R = FPressureLoadoutRules;
	TestEqual(TEXT("in hand during the swing"), R::YoyoReachAlpha(R::YoyoRelease * 0.9f), 0.f);
	TestTrue(TEXT("going out"), R::YoyoReachAlpha(R::YoyoRelease + R::YoyoOut * 0.5f) > 0.5f);
	TestEqual(TEXT("full reach while hanging"), R::YoyoReachAlpha(R::YoyoRelease + R::YoyoOut + R::YoyoHang * 0.5f), 1.f);
	TestTrue(TEXT("coming back"), R::YoyoReachAlpha(R::YoyoCatch - 0.02f) < 0.3f);
	TestEqual(TEXT("caught"), R::YoyoReachAlpha(R::YoyoCatch), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutPuller, "Pressure.Loadout.HarpoonPulls", LoadoutFlags)
bool FLoadoutPuller::RunTest(const FString&)
{
	TestTrue(TEXT("Loom pulls them in"), FPressureLoadoutRules::Kit(EPressureClass::Loom).bHarpoonPulls);
	TestFalse(TEXT("Vesper reels in"), FPressureLoadoutRules::Kit(EPressureClass::Vesper).bHarpoonPulls);
	TestFalse(TEXT("Brace reels in"), FPressureLoadoutRules::Kit(EPressureClass::Brace).bHarpoonPulls);
	return true;
}

#endif
