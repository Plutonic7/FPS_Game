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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeleeFeedLines, "Pressure.Melee.FeedStacksRepeats", MeleeFlags)
bool FMeleeFeedLines::RunTest(const FString&)
{
	FPressureCombo C;
	C.Add(EPressureMove::Punch, 0.0, TEXT("RIGHT"));
	C.Add(EPressureMove::Punch, 0.2, TEXT("RIGHT"));
	C.Add(EPressureMove::Dash, 0.4);
	const TArray<TPair<FString, bool>> Lines = C.FeedLines();
	TestEqual(TEXT("two rows"), Lines.Num(), 2);
	TestEqual(TEXT("newest first"), Lines.Num() > 0 ? Lines[0].Key : FString(), FString(TEXT("DASH")));
	TestEqual(TEXT("repeats stack"), Lines.Num() > 1 ? Lines[1].Key : FString(), FString(TEXT("RIGHT x2")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeleeSparring, "Pressure.Melee.DummySwingsAndRecovers", MeleeFlags)
bool FMeleeSparring::RunTest(const FString&)
{
	using EDummy = EPressureDummyState;
	FPressureSparring D;
	TestFalse(TEXT("nobody near"), D.Tick(10.f, false));
	TestFalse(TEXT("not yet"), D.Tick(1.8f, true));
	TestTrue(TEXT("still waiting"), D.State == EDummy::Idle);
	D.Tick(0.2f, true);
	TestTrue(TEXT("winds up first"), D.State == EDummy::WindUp);
	TestFalse(TEXT("no early hit"), D.Tick(0.5f, true));
	TestTrue(TEXT("swing lands after 0.6 s"), D.Tick(0.2f, true));
	TestEqual(TEXT("takes damage"), D.Hurt(35.f), 35.f);
	D.Tick(2.f, true); // winding up again
	TestEqual(TEXT("overkill is clipped"), D.Hurt(100.f), 65.f);
	TestTrue(TEXT("down"), D.State == EDummy::Down);
	TestEqual(TEXT("can't hurt it while down"), D.Hurt(10.f), 0.f);
	TestFalse(TEXT("a killed wind-up never lands"), D.Tick(1.f, true));
	D.Tick(2.1f, true);
	TestTrue(TEXT("back up"), D.State == EDummy::Idle);
	TestEqual(TEXT("at full health"), D.Health, 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeleeRate, "Pressure.Melee.RateAllowsLagNotSpam", MeleeFlags)
bool FMeleeRate::RunTest(const FString&)
{
	using R = FPressureMeleeRules;
	constexpr float Clip = 0.4f;
	double Next = 0.0;
	TestTrue(TEXT("first"), R::AllowAttack(10.0, Next, Clip));
	TestTrue(TEXT("a lost packet: the late punch"), R::AllowAttack(10.8, Next, Clip));
	TestTrue(TEXT("and the one that arrives with it"), R::AllowAttack(10.8, Next, Clip));

	Next = 0.0;
	R::AllowAttack(10.0, Next, Clip);
	TestTrue(TEXT("0.12 s early from jitter"), R::AllowAttack(10.28, Next, Clip));

	Next = 0.0;
	int32 Burst = 0;
	for (int32 i = 0; i < 10; ++i) { Burst += R::AllowAttack(10.0, Next, Clip); }
	TestTrue(TEXT("a burst of 10 is at most 2"), Burst <= 2);

	Next = 0.0;
	int32 Spammed = 0;
	for (int32 i = 0; i < 1000; ++i) { Spammed += R::AllowAttack(10.0 + i * 0.01, Next, Clip); }
	TestTrue(TEXT("10 s of spam gets no more than the animation allows"), Spammed <= 29);
	return true;
}

#endif
