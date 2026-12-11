// The combo system's rules (design/gdd/combo-system.md).

#include "Misc/AutomationTest.h"
#include "Combat/PressureRules.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags RulesFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using EW = EPressureWeapon;

	FPressureHitInfo RulesHit(EW Attack)
	{
		FPressureHitInfo Info;
		Info.Attack = Attack;
		return Info;
	}

	/** A combo that has earned C by moving. */
	FPressureComboState RulesAtC()
	{
		FPressureComboState C;
		C.Move(EPressureMoveKind::Slide, 3.f, true);
		return C;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesFloor, "Pressure.Combo.DamageFloor", RulesFlags)
bool FRulesFloor::RunTest(const FString&)
{
	TestEqual(TEXT("C can't kill"), FPressureRules::Hurt(1.5f, 100.f, 1, false), 1.f);
	TestEqual(TEXT("B can't kill"), FPressureRules::Hurt(10.f, 25.f, 2, false), 1.f);
	TestEqual(TEXT("A kills"), FPressureRules::Hurt(10.f, 30.f, 3, false), 0.f);
	TestEqual(TEXT("a kill trick works at C"), FPressureRules::Hurt(1.f, 2.f, 1, true), 0.f);
	TestEqual(TEXT("but not at D"), FPressureRules::Hurt(1.f, 2.f, 0, true), 1.f);
	TestEqual(TEXT("D does 1"), FPressureRules::Damage(0), 1.f);
	TestEqual(TEXT("A does 30"), FPressureRules::Damage(3), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesMovement, "Pressure.Combo.MovementToC", RulesFlags)
bool FRulesMovement::RunTest(const FString&)
{
	FPressureComboState C = RulesAtC();
	TestEqual(TEXT("a 3 s slide reaches C"), C.Rank, 1);
	C.Move(EPressureMoveKind::Slide, 60.f, true);
	TestEqual(TEXT("movement stops at C"), C.Rank, 1);
	TestTrue(TEXT("no timer before the opening hit"), C.Tick(1000.f) == FPressureComboState::EEnd::None);
	FPressureComboState D;
	D.Hit(RulesHit(EW::Saw));
	TestTrue(TEXT("a hit at D fills the bar"), D.Bar > 0.f && D.Rank == 0);
	TestFalse(TEXT("but starts no tree"), D.bTree);
	for (int32 i = 0; i < 6 && D.Rank == 0; ++i)
	{
		D.Hit(RulesHit(EW::Saw));
	}
	TestTrue(TEXT("seven hits of one weapon reach C"), D.Rank == 1 && !D.bTree);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesGuarantee, "Pressure.Combo.HitGuarantee", RulesFlags)
bool FRulesGuarantee::RunTest(const FString&)
{
	// Score forced to zero: only the landed-hit marks rank you up (acceptance criterion 11).
	const TPair<EW, int32> Trees[] = { { EW::Saw, 17 }, { EW::HandCannon, 16 }, { EW::Railcannon, 15 } };
	for (const TPair<EW, int32>& Tree : Trees)
	{
		FPressureComboState C = RulesAtC();
		int32 Hits = 0;
		while (C.Rank < 4 && Hits < 40)
		{
			FPressureHitInfo Info = RulesHit(Hits == 0 ? Tree.Key : EW::Saw);
			Info.Volley = 0.f;
			C.Hit(Info);
			++Hits;
		}
		TestEqual(TEXT("S exactly on the mark"), Hits, Tree.Value);
	}
	// With score on, never later.
	FPressureComboState C = RulesAtC();
	int32 Hits = 0;
	while (C.Rank < 4 && Hits < 40)
	{
		C.Hit(RulesHit(Hits % 2 ? EW::Shoto : EW::Saw));
		++Hits;
	}
	TestTrue(TEXT("alternating basics reaches S by hit 17"), Hits <= 17);
	TestEqual(TEXT("every weapon is recorded"), C.Used.Num(), Hits);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesAdvanced, "Pressure.Combo.AdvancedRanksAtOnce", RulesFlags)
bool FRulesAdvanced::RunTest(const FString&)
{
	FPressureComboState C = RulesAtC();
	C.Hit(RulesHit(EW::Railcannon));
	TestEqual(TEXT("C to B"), C.Rank, 2);
	C.Hit(RulesHit(EW::Saw));
	// After a light hit the heavy weapons are lit, and the game marks the hit lit (x1.5): that is what still ranks B to A at once.
	FPressureHitInfo LitRail = RulesHit(EW::Railcannon);
	LitRail.bLit = true;
	C.Hit(LitRail);
	TestEqual(TEXT("B to A"), C.Rank, 3);
	TestTrue(TEXT("the A hit sets the shape"), C.Shape == EW::Railcannon);
	TestTrue(TEXT("the opening hit sets the element"), C.Element == EW::Railcannon);
	TestEqual(TEXT("advanced shape names the branch"), FPressureRules::UltimateWord(C.Element, C.Shape), FString(TEXT("LANCE")));
	TestEqual(TEXT("heal payoff"), FPressureRules::FinisherWord(EW::Saw, EW::Saw, EW::Shoto, false), FString(TEXT("RENEWAL")));
	TestEqual(TEXT("smacked axe"), FPressureRules::FinisherWord(EW::Saw, EW::Saw, EW::Axe, true), FString(TEXT("CYCLONE")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesScore, "Pressure.Combo.Score", RulesFlags)
bool FRulesScore::RunTest(const FString&)
{
	TestEqual(TEXT("full burst at C"), FPressureRules::Volley(5, 5, 1), 1.5f);
	TestEqual(TEXT("full burst at B"), FPressureRules::Volley(5, 5, 2), 1.25f);
	TestEqual(TEXT("full burst at A"), FPressureRules::Volley(5, 5, 3), 1.125f);
	TestEqual(TEXT("attack repeat floor"), FPressureRules::AttackRepeat(5), 0.5f);
	TestEqual(TEXT("movement third time"), FPressureRules::MoveRepeat(2), 0.25f);
	TestEqual(TEXT("tricks keep halving"), FPressureRules::TrickRepeat(3), 0.125f);
	const FPressureComboState C = RulesAtC();
	TestEqual(TEXT("first saw hit: 10 x different"), C.Score(RulesHit(EW::Saw)), 15.f);
	FPressureHitInfo Everything = RulesHit(EW::Saw);
	Everything.bMoving = Everything.bTargetAirborne = Everything.bLongRange = true;
	Everything.Bonus = EPressureTrick::Coin;
	TestEqual(TEXT("difficulty caps at 3"), C.Score(Everything), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesTimer, "Pressure.Combo.Timer", RulesFlags)
bool FRulesTimer::RunTest(const FString&)
{
	FPressureComboState C = RulesAtC();
	C.Hit(RulesHit(EW::Saw));
	C.Tick(0.1f);
	C.TookHit();
	C.TookHit();
	TestEqual(TEXT("two hits in a second cost one second"), C.TimeLeft, 3.4f, 0.001f);
	TestTrue(TEXT("idle combo ends"), C.Tick(3.5f) == FPressureComboState::EEnd::TimedOut);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesHeadStart, "Pressure.Combo.HeadStart", RulesFlags)
bool FRulesHeadStart::RunTest(const FString&)
{
	FPressureComboState C = RulesAtC();
	C.Trick(EPressureTrick::PerfectParry, EW::Shoto);
	TestEqual(TEXT("perfect parry before the opening hit starts you at B"), C.Rank, 2);
	TestFalse(TEXT("but the tree hasn't begun"), C.bTree);
	TestTrue(TEXT("held for 10 s"), C.Tick(9.9f) == FPressureComboState::EEnd::None);
	TestTrue(TEXT("then lost"), C.Tick(0.2f) == FPressureComboState::EEnd::HeadStartExpired);
	C.Trick(EPressureTrick::PerfectParry, EW::Shoto);
	TestEqual(TEXT("each trick jumps a rank only once per combo"), C.Rank, 2);
	C.Hit(RulesHit(EW::Shotgun));
	TestTrue(TEXT("your own hit sets the element"), C.Element == EW::Shotgun);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesLit, "Pressure.Combo.Lit", RulesFlags)
bool FRulesLit::RunTest(const FString&)
{
	const EW Starting[] = { EW::Saw, EW::Shotgun, EW::Knives, EW::ChainWhip, EW::Count, EW::Count, EW::Count };
	const EW Full[] = { EW::Saw, EW::Shotgun, EW::Knives, EW::ChainWhip, EW::HandCannon, EW::Axe, EW::Railcannon };
	auto Has = [](uint32 Mask, EW Attack) { return (Mask & FPressureRules::Bit(Attack)) != 0; };
	FPressureComboState C = RulesAtC();
	TestTrue(TEXT("nothing locked before the opening hit"), Has(C.Lit(Full, ~0u), EW::Railcannon));
	C.Hit(RulesHit(EW::Saw));
	TestTrue(TEXT("after a basic: heavier"), Has(C.Lit(Full, ~0u), EW::HandCannon));
	TestFalse(TEXT("and not basic"), Has(C.Lit(Full, ~0u), EW::Saw));
	TestTrue(TEXT("no heavier weapon: shoto"), Has(C.Lit(Starting, ~0u), EW::Shoto));
	for (int32 i = 0; i < 20 && C.Rank < 3; ++i)
	{
		C.Hit(RulesHit(i % 2 ? EW::Saw : EW::Shoto));
	}
	TestEqual(TEXT("at A"), C.Rank, 3);
	for (const EW Payoff : { EW::Shoto, EW::Grapple })
	{
		TestTrue(TEXT("every payoff selectable on the S step"), Has(C.Lit(Starting, ~0u), Payoff) && Has(C.Lit(Full, ~0u), Payoff));
	}
	TestTrue(TEXT("starting gear keeps a weapon payoff"), Has(C.Lit(Starting, ~0u), EW::Saw));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesPicks, "Pressure.Combo.Picks", RulesFlags)
bool FRulesPicks::RunTest(const FString&)
{
	TestEqual(TEXT("4 S combos: nothing"), FPressureRules::PicksPending(4, 0), 0);
	TestEqual(TEXT("the 5th: one"), FPressureRules::PicksPending(5, 0), 1);
	TestEqual(TEXT("taken, 6: none"), FPressureRules::PicksPending(6, 1), 0);
	EW Slots[2] = { EW::Count, EW::Count };
	FPressureRules::TakePick(Slots, EW::Axe);
	FPressureRules::TakePick(Slots, EW::Coin);
	FPressureRules::TakePick(Slots, EW::Nailgun);
	TestTrue(TEXT("fills, then replaces the older"), Slots[0] == EW::Coin && Slots[1] == EW::Nailgun);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesTuning, "Pressure.Combo.Tuning", RulesFlags)
bool FRulesTuning::RunTest(const FString&)
{
	// 2026-12-11 (Quinn): slightly harder to charge, slower to decay.
	TestEqual(TEXT("D bar unchanged (movement)"), FPressureRules::BarSize(0), 45.f);
	TestEqual(TEXT("C bar"), FPressureRules::BarSize(1), 60.f);
	TestEqual(TEXT("B bar"), FPressureRules::BarSize(2), 72.f);
	TestEqual(TEXT("A bar"), FPressureRules::BarSize(3), 90.f);
	TestEqual(TEXT("combo timer"), FPressureRules::ComboTime, 4.5f);
	TestEqual(TEXT("5 hits: no promise yet"), FPressureRules::MarkRank(1, 5), 0);
	TestEqual(TEXT("B at 6"), FPressureRules::MarkRank(1, 6), 2);
	TestEqual(TEXT("basic: still B at 10"), FPressureRules::MarkRank(1, 10), 2);
	TestEqual(TEXT("basic: A at 11"), FPressureRules::MarkRank(1, 11), 3);
	TestEqual(TEXT("basic: still A at 16"), FPressureRules::MarkRank(1, 16), 3);
	TestEqual(TEXT("basic: S at 17"), FPressureRules::MarkRank(1, 17), 4);
	TestEqual(TEXT("intermediate: S at 16"), FPressureRules::MarkRank(2, 16), 4);
	TestEqual(TEXT("advanced: A at 10"), FPressureRules::MarkRank(6, 10), 3);
	TestEqual(TEXT("advanced: still A at 14"), FPressureRules::MarkRank(6, 14), 3);
	TestEqual(TEXT("advanced: S at 15"), FPressureRules::MarkRank(6, 15), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesLitBonus, "Pressure.Combo.LitBonus", RulesFlags)
bool FRulesLitBonus::RunTest(const FString&)
{
	auto Lit = [](EW Attack) { FPressureHitInfo Info = RulesHit(Attack); Info.bLit = true; return Info; };
	FPressureComboState Opening = RulesAtC();
	TestEqual(TEXT("the opening hit gets no bonus"), Opening.Score(Lit(EW::Saw)), Opening.Score(RulesHit(EW::Saw)), 0.01f);
	FPressureComboState C = RulesAtC();
	C.Hit(RulesHit(EW::Saw));
	TestEqual(TEXT("a lit hit scores x1.5"), C.Score(Lit(EW::HandCannon)), 1.5f * C.Score(RulesHit(EW::HandCannon)), 0.01f);
	TestEqual(TEXT("no bonus for the shoto"), C.Score(Lit(EW::Shoto)), C.Score(RulesHit(EW::Shoto)), 0.01f);
	TestEqual(TEXT("no bonus for the grapple"), C.Score(Lit(EW::Grapple)), C.Score(RulesHit(EW::Grapple)), 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesLitFollowsTier, "Pressure.Combo.LitFollowsTier", RulesFlags)
bool FRulesLitFollowsTier::RunTest(const FString&)
{
	const EW Full[] = { EW::Saw, EW::Shotgun, EW::Knives, EW::ChainWhip, EW::HandCannon, EW::Axe, EW::Railcannon };
	auto Has = [](uint32 Mask, EW Attack) { return (Mask & FPressureRules::Bit(Attack)) != 0; };
	FPressureComboState C = RulesAtC();
	C.Hit(RulesHit(EW::Saw));
	TestTrue(TEXT("after a light opening: heavy lit"), Has(C.Lit(Full, ~0u), EW::HandCannon) && !Has(C.Lit(Full, ~0u), EW::Saw));
	C.Hit(RulesHit(EW::HandCannon));
	TestTrue(TEXT("after a heavy hit: light lit"), Has(C.Lit(Full, ~0u), EW::Saw) && !Has(C.Lit(Full, ~0u), EW::HandCannon));
	C.Hit(RulesHit(EW::HandCannon));
	TestTrue(TEXT("another heavy hit: light still lit"), Has(C.Lit(Full, ~0u), EW::Saw) && !Has(C.Lit(Full, ~0u), EW::HandCannon));
	C.Hit(RulesHit(EW::Shoto));
	TestTrue(TEXT("after a shoto step: light lit"), Has(C.Lit(Full, ~0u), EW::Saw));
	TestTrue(TEXT("still below A (no S-step mask)"), C.Rank < 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulesLitAtFire, "Pressure.Combo.LitAtFire", RulesFlags)
bool FRulesLitAtFire::RunTest(const FString&)
{
	TestTrue(TEXT("lit when fired, unlit when it lands: still lit"), FPressureRules::LitForStrike(1, false));
	TestFalse(TEXT("unlit when fired, lit when it lands: still unlit"), FPressureRules::LitForStrike(0, true));
	TestTrue(TEXT("no snapshot (hitscan, melee, trick shot): judged now"), FPressureRules::LitForStrike(-1, true));
	TestFalse(TEXT("no snapshot, unlit now"), FPressureRules::LitForStrike(-1, false));
	return true;
}

#endif
