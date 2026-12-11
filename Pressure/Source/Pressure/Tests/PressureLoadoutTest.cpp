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

// ---- universal loadout (2026-12-11): any 4 of the five light weapons.

namespace
{
	using LW = EPressureWeapon;
	using LR = FPressureLoadoutRules;

	bool SameLoadout(const LW (&A)[LR::LoadoutSize], const LW (&B)[LR::LoadoutSize])
	{
		for (int32 i = 0; i < LR::LoadoutSize; ++i) { if (A[i] != B[i]) { return false; } }
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutDefault, "Pressure.Loadout.Default", LoadoutFlags)
bool FLoadoutDefault::RunTest(const FString&)
{
	LW D[LR::LoadoutSize];
	LR::DefaultLoadout(D);
	const LW Expected[] = { LW::Saw, LW::Shotgun, LW::Knives, LW::ChainWhip };
	TestTrue(TEXT("Saw, Shotgun, Knives, Chain Whip"), SameLoadout(D, Expected));
	TestTrue(TEXT("the default is valid"), LR::IsValidLoadout(D));
	for (const LW W : { LW::Saw, LW::Shotgun, LW::Knives, LW::ChainWhip, LW::FlameArm }) { TestTrue(TEXT("light"), LR::IsLight(W)); }
	for (const LW W : { LW::HandCannon, LW::Railcannon, LW::Shoto, LW::Grapple, LW::Count }) { TestFalse(TEXT("not light"), LR::IsLight(W)); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutSanitize, "Pressure.Loadout.Sanitize", LoadoutFlags)
bool FLoadoutSanitize::RunTest(const FString&)
{
	LW D[LR::LoadoutSize];
	LR::DefaultLoadout(D);
	const LW Junk = static_cast<LW>(200);
	const LW Bad[][LR::LoadoutSize] = {
		{ LW::Saw, LW::Saw, LW::Knives, LW::ChainWhip },          // duplicate
		{ LW::Saw, LW::Shotgun, LW::Knives, LW::HandCannon },     // heavy weapon
		{ LW::Saw, LW::Shotgun, LW::Knives, LW::Shoto },          // shoto
		{ LW::Saw, LW::Shotgun, LW::Grapple, LW::Knives },        // grapple
		{ LW::Saw, LW::Shotgun, LW::Knives, Junk },               // junk byte
		{ LW::Count, LW::Count, LW::Count, LW::Count } };         // empty
	for (const auto& Row : Bad)
	{
		LW L[LR::LoadoutSize] = { Row[0], Row[1], Row[2], Row[3] };
		TestFalse(TEXT("invalid"), LR::IsValidLoadout(L));
		LR::Sanitize(L);
		TestTrue(TEXT("falls back to the default"), SameLoadout(L, D));
	}
	LW Out[LR::LoadoutSize];
	LR::FromArray({ LW::FlameArm, LW::Knives, LW::Saw }, Out);
	TestTrue(TEXT("3 entries: default"), SameLoadout(Out, D));
	LR::FromArray({ LW::FlameArm, LW::Knives, LW::Saw, LW::Shotgun, LW::ChainWhip }, Out);
	TestTrue(TEXT("5 entries: default"), SameLoadout(Out, D));
	LR::FromArray({}, Out);
	TestTrue(TEXT("nothing saved: default"), SameLoadout(Out, D));
	const LW Mine[] = { LW::FlameArm, LW::ChainWhip, LW::Shotgun, LW::Saw };
	LR::FromArray({ LW::FlameArm, LW::ChainWhip, LW::Shotgun, LW::Saw }, Out);
	TestTrue(TEXT("a valid pick is kept, in order"), SameLoadout(Out, Mine));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutNextChoice, "Pressure.Loadout.NextChoice", LoadoutFlags)
bool FLoadoutNextChoice::RunTest(const FString&)
{
	const LW D[] = { LW::Saw, LW::Shotgun, LW::Knives, LW::ChainWhip };
	TestTrue(TEXT("Chain Whip -> the unused Flame Arm"), LR::NextChoice(D, 3) == LW::FlameArm);
	const LW F[] = { LW::Saw, LW::Shotgun, LW::Knives, LW::FlameArm };
	TestTrue(TEXT("Flame Arm -> the unused Chain Whip"), LR::NextChoice(F, 3) == LW::ChainWhip);
	for (int32 Slot = 0; Slot < LR::LoadoutSize; ++Slot)
	{
		const LW Next = LR::NextChoice(D, Slot);
		bool bHeldElsewhere = false;
		for (int32 i = 0; i < LR::LoadoutSize; ++i) { bHeldElsewhere |= i != Slot && D[i] == Next; }
		TestFalse(TEXT("never a weapon held in another slot"), bHeldElsewhere);
		TestTrue(TEXT("always light"), LR::IsLight(Next));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutCanApplyNow, "Pressure.Loadout.CanApplyNow", LoadoutFlags)
bool FLoadoutCanApplyNow::RunTest(const FString&)
{
	TestTrue(TEXT("rank D, no combo: now"), LR::CanApplyNow(false, 0));
	TestFalse(TEXT("in a combo"), LR::CanApplyNow(true, 1));
	TestFalse(TEXT("at C before the opening hit"), LR::CanApplyNow(false, 1));
	TestFalse(TEXT("combo begun at D (head start)"), LR::CanApplyNow(true, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLoadoutKeepOrFirst, "Pressure.Loadout.KeepOrFirst", LoadoutFlags)
bool FLoadoutKeepOrFirst::RunTest(const FString&)
{
	const LW Slots[] = { LW::Saw, LW::Shotgun, LW::FlameArm, LW::ChainWhip, LW::Count, LW::Count, LW::Count };
	TestEqual(TEXT("a weapon that stays keeps its slot"), LR::KeepOrFirst(Slots, LW::FlameArm), 2);
	TestEqual(TEXT("a dropped weapon: slot 1"), LR::KeepOrFirst(Slots, LW::Knives), 0);
	return true;
}

#endif
