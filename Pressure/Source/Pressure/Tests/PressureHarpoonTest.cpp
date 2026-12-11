// The Zweihander harpoon's phase machine.

#include "Misc/AutomationTest.h"
#include "Weapons/PressureHarpoon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags HarpoonFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	EHarpoonPhase Step(EHarpoonPhase From, bool FHarpoonEvent::*Flag)
	{
		FHarpoonEvent E;
		E.*Flag = true;
		return FPressureHarpoonRules::Next(From, E);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHarpoonPhases, "Pressure.Harpoon.Phases", HarpoonFlags)
bool FHarpoonPhases::RunTest(const FString&)
{
	using P = EHarpoonPhase;
	TestTrue(TEXT("fire"), Step(P::Idle, &FHarpoonEvent::bFire) == P::Flying);
	TestTrue(TEXT("stick"), Step(P::Flying, &FHarpoonEvent::bHitPlayer) == P::Attached);
	TestTrue(TEXT("miss"), Step(P::Flying, &FHarpoonEvent::bHitWorldOrNothing) == P::Cooldown);
	TestTrue(TEXT("arrive"), Step(P::Attached, &FHarpoonEvent::bArrived) == P::Kicking);
	TestTrue(TEXT("dash snaps"), Step(P::Attached, &FHarpoonEvent::bTargetDashed) == P::Cooldown);
	TestTrue(TEXT("HarpoonTargetLost"), Step(P::Attached, &FHarpoonEvent::bTargetLost) == P::Cooldown);
	TestTrue(TEXT("time out"), Step(P::Attached, &FHarpoonEvent::bTimedOut) == P::Cooldown);
	TestTrue(TEXT("no refire on cooldown"), Step(P::Cooldown, &FHarpoonEvent::bFire) == P::Cooldown);
	TestTrue(TEXT("recovers"), Step(P::Cooldown, &FHarpoonEvent::bCooldownDone) == P::Idle);
	TestTrue(TEXT("kick ends in cooldown"), FPressureHarpoonRules::Next(P::Kicking, FHarpoonEvent()) == P::Cooldown);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHarpoonMutual, "Pressure.Harpoon.MutualHarpoon", HarpoonFlags)
bool FHarpoonMutual::RunTest(const FString&)
{
	TestTrue(TEXT("a free target is hooked"), FPressureHarpoonRules::ResolveAttach(false));
	TestFalse(TEXT("two harpoons on each other: the second misses"), FPressureHarpoonRules::ResolveAttach(true));
	return true;
}

#endif
