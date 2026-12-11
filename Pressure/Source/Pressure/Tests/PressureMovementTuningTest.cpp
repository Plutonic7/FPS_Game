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
	TestEqual(TEXT("gravity scale (0.85 -> 1.15, 2026-12-11)"), CMC->GravityScale, 1.15f, 0.0001f);
	TestEqual(TEXT("jump speed keeps ~160 cm jumps under the heavier gravity"), CMC->JumpZVelocity, 600.f, 0.01f);
	TestEqual(TEXT("wall bounce up"), CMC->WallJumpUpSpeed, 450.f, 0.01f);
	TestEqual(TEXT("wall-run gravity rising (1.0 x 0.85/1.15)"), CMC->WallRunGravityScaleRising, 0.74f, 0.0001f);
	TestEqual(TEXT("wall-run gravity holding (0.15 x 0.85/1.15)"), CMC->WallRunGravityScaleHolding, 0.11f, 0.0001f);
	TestEqual(TEXT("wall-run gravity idle (0.6 x 0.85/1.15)"), CMC->WallRunGravityScaleIdle, 0.44f, 0.0001f);
	TestEqual(TEXT("fast fall"), CMC->FastFallGravityMultiplier, 1.25f, 0.0001f);
	TestEqual(TEXT("coyote time"), CMC->CoyoteTime, 0.1f, 0.0001f);
	TestEqual(TEXT("jump buffer"), CMC->JumpBufferTime, 0.1f, 0.0001f);
	TestEqual(TEXT("wall bounce push-off (650 x 1.6 speed scale)"), CMC->WallJumpOffSpeed, 1040.f, 0.01f);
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

// ---- 2026-12-11: heavier gravity, wall bounce, no air crouch, coyote time, jump buffer.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWallBounceVelocity, "Pressure.Movement.WallBounce.Velocity", TuningFlags)
bool FWallBounceVelocity::RunTest(const FString&)
{
	// Wall faces -X. Running along it (+Y) and a little into it (+X), falling.
	const FVector Out = UPressureMovementComponent::WallBounceVelocity(FVector(200, 800, -300), FVector(-1, 0, 0), 1040.f, 450.f);
	TestEqual(TEXT("pushed straight off the wall"), Out.X, -1040.0, 0.01);
	TestEqual(TEXT("speed along the wall kept"), Out.Y, 800.0, 0.01);
	TestEqual(TEXT("up speed set, the fall is cancelled"), Out.Z, 450.0, 0.01);
	const FVector Away = UPressureMovementComponent::WallBounceVelocity(FVector(-300, 0, 0), FVector(-1, 0, 0), 1040.f, 450.f);
	TestEqual(TEXT("already moving away: that speed adds to the push"), Away.X, -1340.0, 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFastFall, "Pressure.Movement.FastFall", TuningFlags)
bool FFastFall::RunTest(const FString&)
{
	TestEqual(TEXT("rising: normal gravity"), UPressureMovementComponent::FallingGravityScale(300.f, 1.25f), 1.f, 0.0001f);
	TestEqual(TEXT("falling: heavier"), UPressureMovementComponent::FallingGravityScale(-10.f, 1.25f), 1.25f, 0.0001f);
	TestEqual(TEXT("apex: normal"), UPressureMovementComponent::FallingGravityScale(0.f, 1.25f), 1.f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoAirCrouch, "Pressure.Movement.NoAirCrouch", TuningFlags)
bool FNoAirCrouch::RunTest(const FString&)
{
	TestTrue(TEXT("crouch held on the ground: crouch"), UPressureMovementComponent::ShouldCrouch(true, false));
	TestFalse(TEXT("crouch held in the air: no crouch"), UPressureMovementComponent::ShouldCrouch(true, true));
	TestFalse(TEXT("not held"), UPressureMovementComponent::ShouldCrouch(false, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJumpAssists, "Pressure.Movement.JumpAssists", TuningFlags)
bool FJumpAssists::RunTest(const FString&)
{
	TestTrue(TEXT("coyote: just left the ledge"), UPressureMovementComponent::InJumpWindow(0.05f, 0.1f));
	TestTrue(TEXT("coyote: at the edge of the window"), UPressureMovementComponent::InJumpWindow(0.1f, 0.1f));
	TestFalse(TEXT("coyote: too late"), UPressureMovementComponent::InJumpWindow(0.15f, 0.1f));
	TestFalse(TEXT("never pressed / never grounded"), UPressureMovementComponent::InJumpWindow(-1.f, 0.1f));
	return true;
}

#endif
