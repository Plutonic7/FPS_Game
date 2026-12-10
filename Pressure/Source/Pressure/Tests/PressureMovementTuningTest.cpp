// Movement feel pass (2026-12-09): tuning values and wall-run entry momentum.
// Run: UnrealEditor-Cmd Pressure.uproject -ExecCmds="Automation RunTests Pressure.Movement;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "PressureMovementComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags TuningFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementTuningDefaults, "Pressure.Movement.Tuning.Defaults", TuningFlags)
bool FMovementTuningDefaults::RunTest(const FString&)
{
	const UPressureMovementComponent* CMC = GetDefault<UPressureMovementComponent>();
	TestEqual(TEXT("walk speed"), CMC->MaxWalkSpeed, 520.f, 0.01f);
	TestEqual(TEXT("gravity scale"), CMC->GravityScale, 0.85f, 0.0001f);
	TestEqual(TEXT("wall jump push-off (450 x 1.6 speed scale)"), CMC->WallJumpOffSpeed, 720.f, 0.01f);
	TestEqual(TEXT("slide glide time"), CMC->SlideGlideTime, 3.f, 0.0001f);
	TestEqual(TEXT("slide friction"), CMC->SlideFriction, 0.06f, 0.0001f);
	TestEqual(TEXT("slide decay ramp"), CMC->SlideDecayRampTime, 1.f, 0.0001f);
	TestEqual(TEXT("max slide speed (1000 x 1.6 speed scale)"), CMC->MaxSlideSpeed, 1600.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWallRunEntryKeepsSpeed, "Pressure.Movement.WallRun.EntryKeepsSpeedAt45Degrees", TuningFlags)
bool FWallRunEntryKeepsSpeed::RunTest(const FString&)
{
	// Wall faces -X (normal (-1,0,0)); running in at 45 degrees at 1000 cm/s.
	const FVector In = FVector(1, 1, 0).GetSafeNormal() * 1000.0;
	const FVector Out = UPressureMovementComponent::RedirectAlongWall(In, FVector(-1, 0, 0));
	TestEqual(TEXT("speed kept"), Out.Size2D(), 1000.0, 0.01);
	TestEqual(TEXT("nothing into the wall"), Out.X, 0.0, 0.01);
	TestTrue(TEXT("runs the way you were going"), Out.Y > 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWallRunEntryKeepsZ, "Pressure.Movement.WallRun.EntryKeepsVertical", TuningFlags)
bool FWallRunEntryKeepsZ::RunTest(const FString&)
{
	const FVector Out = UPressureMovementComponent::RedirectAlongWall(FVector(500, 500, 120), FVector(-1, 0, 0));
	TestEqual(TEXT("Z untouched (caller clamps it)"), Out.Z, 120.0, 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWallRunEntryHeadOn, "Pressure.Movement.WallRun.HeadOnGivesNoSpeed", TuningFlags)
bool FWallRunEntryHeadOn::RunTest(const FString&)
{
	// Straight into the wall: no along-wall direction, so no made-up speed in a random direction.
	const FVector Out = UPressureMovementComponent::RedirectAlongWall(FVector(1000, 0, 0), FVector(-1, 0, 0));
	TestTrue(TEXT("no horizontal speed"), Out.Size2D() < 1.0);
	return true;
}

#endif
