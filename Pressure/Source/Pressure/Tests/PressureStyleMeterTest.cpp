// Style meter ranks, drain and hits (2026-12-10).

#include "Misc/AutomationTest.h"
#include "PressureCombo.h"
#include "PressureStyleMeter.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags StyleFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStyleMeterRankUp, "Pressure.StyleMeter.RankUpCarriesOverflow", StyleFlags)
bool FStyleMeterRankUp::RunTest(const FString&)
{
	FPressureStyleMeter M;
	TestFalse(TEXT("starts hidden"), M.IsActive());
	TestEqual(TEXT("a full D bar plus half of C's ranks up once"), M.Add(FPressureStyleMeter::PointsForRank(0) + FPressureStyleMeter::PointsForRank(1) * 0.5f), 1);
	TestEqual(TEXT("now C"), M.Rank, 1);
	TestTrue(TEXT("overflow carried as points"), FMath::IsNearlyEqual(M.Fill, 0.5f, 0.001f));
	M.Add(100000.f);
	TestEqual(TEXT("capped at the top rank"), M.Rank, FPressureStyleMeter::NumRanks - 1);
	TestEqual(TEXT("with a full bar"), M.Fill, 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStyleMeterDrain, "Pressure.StyleMeter.DrainDropsOneRank", StyleFlags)
bool FStyleMeterDrain::RunTest(const FString&)
{
	FPressureStyleMeter M;
	M.Rank = 4;
	M.Fill = 0.05f;
	int32 Drops = 0;
	for (int32 i = 0; i < 10; ++i)
	{
		Drops += M.Tick(0.1f);
	}
	TestEqual(TEXT("an empty bar costs exactly one rank"), M.Rank, 3);
	TestEqual(TEXT("reported once"), Drops, -1);
	TestTrue(TEXT("and lands high in the lower bar"), M.Fill > 0.5f);

	FPressureStyleMeter Idle;
	Idle.Add(10.f);
	for (int32 i = 0; i < 600; ++i)
	{
		Idle.Tick(0.05f);
	}
	TestFalse(TEXT("D drains to hidden"), Idle.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStyleMeterHit, "Pressure.StyleMeter.HitCostsStyle", StyleFlags)
bool FStyleMeterHit::RunTest(const FString&)
{
	FPressureStyleMeter M;
	M.Rank = 2;
	M.Fill = 0.3f;
	TestEqual(TEXT("a hit on a low bar drops a rank"), M.Hit(), -1);
	TestEqual(TEXT("to C"), M.Rank, 1);
	FPressureStyleMeter Empty;
	TestEqual(TEXT("a hit with no style does nothing"), Empty.Hit(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStyleMeterJumpSpam, "Pressure.StyleMeter.JumpSpamStaysLow", StyleFlags)
bool FStyleMeterJumpSpam::RunTest(const FString&)
{
	// Jumping every 0.4 s for 20 s: the combo's repeat penalty starves the meter, so it never climbs past C.
	FPressureCombo Combo;
	FPressureStyleMeter M;
	int64 Seen = 0;
	int32 Best = 0;
	for (int32 Step = 0; Step < 400; ++Step)
	{
		const double Now = Step * 0.05;
		if (Step % 8 == 0)
		{
			Combo.Add(EPressureMove::Jump, Now);
		}
		M.Add(static_cast<float>(Combo.TotalPoints - Seen));
		Seen = Combo.TotalPoints;
		M.Tick(0.05f);
		Best = FMath::Max(Best, M.Rank);
	}
	TestTrue(TEXT("jump spam stays at D or C"), Best <= 1);
	return true;
}

#endif
