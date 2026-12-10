// Combo ranks and the punch chain (2026-12-10).

#include "Misc/AutomationTest.h"
#include "PressureCombo.h"
#include "Weapons/PressureLoadout.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ComboFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using E = EPressureMove;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FComboAirDash, "Pressure.Combo.DashSpamStaysD", ComboFlags)
bool FComboAirDash::RunTest(const FString&)
{
	FPressureCombo C;
	for (int32 i = 0; i < 40; ++i)
	{
		C.Add(i % 3 == 0 ? E::DoubleJump : E::Dash, i * 0.5);
	}
	TestEqual(TEXT("dashing and double jumping alone is D"), C.Rank(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FComboMantleSlide, "Pressure.Combo.MantleSlide", ComboFlags)
bool FComboMantleSlide::RunTest(const FString&)
{
	FPressureCombo Tight;
	Tight.Add(E::Mantle, 0.0);
	Tight.Hold(E::Mantle, 0.5);
	Tight.Add(E::Slide, 0.7);
	FPressureCombo Late;
	Late.Add(E::Mantle, 0.0);
	Late.Add(E::Slide, 2.0);
	TestTrue(TEXT("immediate slide out of a mantle pays a bonus"), Tight.Score > Late.Score + 50);
	TestTrue(TEXT("and leaves D"), Tight.Rank() >= 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FComboRich, "Pressure.Combo.VarietyReachesTop", ComboFlags)
bool FComboRich::RunTest(const FString&)
{
	FPressureCombo C;
	double T = 0.0;
	for (const E Move : { E::Dash, E::Slide, E::Jump, E::Grapple, E::WallRun, E::Jump, E::Bar, E::Mantle, E::Slide, E::Jump })
	{
		C.Add(Move, T += 0.25);
	}
	TestEqual(TEXT("a long linked chain is S"), C.Rank(), 4);
	TestEqual(TEXT("S is 100%"), C.Percent(T), 1.f);
	C.Add(E::Dash, T + 10.0);
	TestEqual(TEXT("a new chain starts at D"), C.Rank(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPunchChain, "Pressure.Loadout.PunchChain", ComboFlags)
bool FPunchChain::RunTest(const FString&)
{
	using R = FPressureLoadoutRules;
	TestEqual(TEXT("first punch is the right"), R::NextPunch(INDEX_NONE, 100.f), 0);
	TestEqual(TEXT("then the left"), R::NextPunch(0, 0.1f), 1);
	TestEqual(TEXT("then the overhead"), R::NextPunch(1, 0.1f), 2);
	TestEqual(TEXT("then the right again"), R::NextPunch(2, 0.1f), 0);
	TestEqual(TEXT("waiting resets the chain"), R::NextPunch(1, 2.f), 0);
	return true;
}

#endif
