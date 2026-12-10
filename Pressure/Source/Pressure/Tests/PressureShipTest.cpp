// Ship hub rules. Run: UnrealEditor-Cmd Pressure.uproject -ExecCmds="Automation RunTests Pressure.Ship;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "PressureShipRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ShipFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShipBedrooms, "Pressure.Ship.Bedrooms", ShipFlags)
bool FShipBedrooms::RunTest(const FString&)
{
	TestEqual(TEXT("first player gets bedroom 0"), FPressureShipRules::FreeBedroom({}), 0);
	TestEqual(TEXT("second gets bedroom 1"), FPressureShipRules::FreeBedroom({0}), 1);
	TestEqual(TEXT("a vacated bedroom is reused"), FPressureShipRules::FreeBedroom({1, 2}), 0);
	TestEqual(TEXT("fourth player has none"), FPressureShipRules::FreeBedroom({0, 1, 2}), (int32)INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShipForceStart, "Pressure.Ship.ForceStart", ShipFlags)
bool FShipForceStart::RunTest(const FString&)
{
	TestTrue(TEXT("host can launch"), FPressureShipRules::CanForceStart(true, false));
	TestFalse(TEXT("guest cannot"), FPressureShipRules::CanForceStart(false, false));
	TestFalse(TEXT("no restarting a countdown"), FPressureShipRules::CanForceStart(true, true));
	return true;
}

#endif
