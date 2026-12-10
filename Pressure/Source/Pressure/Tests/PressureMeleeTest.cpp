// Melee damage, healing and combo percent (2026-12-10).

#include "Misc/AutomationTest.h"
#include "PressureCombo.h"
#include "Weapons/PressureMelee.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags MeleeFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeleeCurve, "Pressure.Melee.Damage", MeleeFlags)
bool FMeleeCurve::RunTest(const FString&)
{
	using R = FPressureMeleeRules;
	TestEqual(TEXT("no combo"), R::DamageScale(0.f), 0.05f, 0.001f);
	TestEqual(TEXT("C"), R::DamageScale(0.15f), 0.078f, 0.002f);
	TestEqual(TEXT("A"), R::DamageScale(380.f / 600.f), 0.333f, 0.005f);
	TestEqual(TEXT("full"), R::Damage(2, 1.f, 1.f), 50.f, 0.01f);
	TestEqual(TEXT("fast class"), R::Damage(0, 1.f, 1.4f), 25.f, 0.01f);
	TestEqual(TEXT("yoyo"), R::Damage(INDEX_NONE, 1.f, 1.4f), 35.f, 0.01f);
	TestEqual(TEXT("over 100% clamps"), R::DamageScale(3.f), 1.f, 0.001f);
	TestEqual(TEXT("heal B"), R::HealShare(2), 0.36f);
	TestEqual(TEXT("corpse"), R::Dealt(35.f, 0.f), 0.f);
	TestEqual(TEXT("overkill"), R::Dealt(35.f, 10.f), 10.f);
	TestTrue(TEXT("chain"), R::AcceptsPunch(2, 1));
	TestFalse(TEXT("no skipping to overhead"), R::AcceptsPunch(2, INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeleeMash, "Pressure.Melee.MashingStaysD", MeleeFlags)
bool FMeleeMash::RunTest(const FString&)
{
	FPressureCombo Mash;
	for (int32 i = 0; i < 40; ++i) { Mash.Add(EPressureMove::Punch, i * 0.4); }
	TestEqual(TEXT("mashing stays D"), Mash.Rank(), 0);
	TestTrue(TEXT("and under C's percent"), Mash.Percent(39 * 0.4) < 0.15f);
	TestEqual(TEXT("dead chain"), Mash.Percent(100.0), 0.f);
	return true;
}

#endif
