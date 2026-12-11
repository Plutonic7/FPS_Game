// Class kits (2026-12-09 loadouts).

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
	TestEqual(TEXT("everyone has the grapple"), None.GrappleLevel, 1);
	TestEqual(TEXT("Vesper has the grapple"), FPressureLoadoutRules::Kit(EPressureClass::Vesper).GrappleLevel, 1);
	TestEqual(TEXT("Vesper has 3 dashes"), FPressureLoadoutRules::Kit(EPressureClass::Vesper).DashCharges, 3);
	TestEqual(TEXT("Loom keeps 2 dashes"), FPressureLoadoutRules::Kit(EPressureClass::Loom).DashCharges, 2);
	TestEqual(TEXT("Brace has 1 dash"), FPressureLoadoutRules::Kit(EPressureClass::Brace).DashCharges, 1);
	TestEqual(TEXT("junk value falls back to no class"), FPressureLoadoutRules::Kit(static_cast<EPressureClass>(200)).GrappleLevel, 1);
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
