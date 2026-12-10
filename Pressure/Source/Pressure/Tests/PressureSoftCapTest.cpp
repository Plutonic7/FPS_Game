// Unit tests for UPressureMovementComponent::ApplySoftCap (speed gains shrink near the cap).
// Run: UnrealEditor-Cmd Pressure.uproject -ExecCmds="Automation RunTests Pressure.Movement;Quit" -unattended -nullrhi

#include "Misc/AutomationTest.h"
#include "PressureMovementComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags SoftCapFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr double Tol = 0.01;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapFullGainFromRest, "Pressure.Movement.SoftCap.FullGainFromRest", SoftCapFlags)
bool FSoftCapFullGainFromRest::RunTest(const FString&)
{
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector(0, 0, 0), FVector(100, 0, 0), 1000.f);
	TestEqual(TEXT("speed"), R.Size2D(), 100.0, Tol);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapHalfCap, "Pressure.Movement.SoftCap.HalfCapGains75Percent", SoftCapFlags)
bool FSoftCapHalfCap::RunTest(const FString&)
{
	// 1 - (500/1000)^2 = 0.75 of the 100 gain
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector(500, 0, 0), FVector(600, 0, 0), 1000.f);
	TestEqual(TEXT("speed"), R.Size2D(), 575.0, Tol);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapAboveCap, "Pressure.Movement.SoftCap.AboveCapKeepsSpeed", SoftCapFlags)
bool FSoftCapAboveCap::RunTest(const FString&)
{
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector(1200, 0, 0), FVector(1250, 0, 0), 1000.f);
	TestEqual(TEXT("no gain, no loss"), R.Size2D(), 1200.0, Tol);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapSteering, "Pressure.Movement.SoftCap.SteeringKeepsDirection", SoftCapFlags)
bool FSoftCapSteering::RunTest(const FString&)
{
	const FVector Before(1200, 0, 0);
	const FVector After = FVector(1300, 0, 0).RotateAngleAxis(20.f, FVector::UpVector);
	const FVector R = UPressureMovementComponent::ApplySoftCap(Before, After, 1000.f);
	TestTrue(TEXT("direction follows After"), R.GetSafeNormal2D().Equals(After.GetSafeNormal2D(), 1e-4f));
	TestEqual(TEXT("speed kept"), R.Size2D(), 1200.0, Tol);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapLossPassesThrough, "Pressure.Movement.SoftCap.LossPassesThrough", SoftCapFlags)
bool FSoftCapLossPassesThrough::RunTest(const FString&)
{
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector(800, 0, 0), FVector(700, 0, 50), 1000.f);
	TestTrue(TEXT("unchanged"), R.Equals(FVector(700, 0, 50), Tol));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapZeroVelocity, "Pressure.Movement.SoftCap.ZeroVelocity", SoftCapFlags)
bool FSoftCapZeroVelocity::RunTest(const FString&)
{
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector::ZeroVector, FVector::ZeroVector, 1000.f);
	TestTrue(TEXT("zero"), R.IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapZeroCap, "Pressure.Movement.SoftCap.ZeroCapNoOp", SoftCapFlags)
bool FSoftCapZeroCap::RunTest(const FString&)
{
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector(500, 0, 0), FVector(600, 0, 10), 0.f);
	TestTrue(TEXT("unchanged"), R.Equals(FVector(600, 0, 10), Tol));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoftCapKeepsZ, "Pressure.Movement.SoftCap.KeepsVerticalSpeed", SoftCapFlags)
bool FSoftCapKeepsZ::RunTest(const FString&)
{
	const FVector R = UPressureMovementComponent::ApplySoftCap(FVector(500, 0, 0), FVector(600, 0, -300), 1000.f);
	TestEqual(TEXT("Z"), R.Z, -300.0, Tol);
	return true;
}

#endif
