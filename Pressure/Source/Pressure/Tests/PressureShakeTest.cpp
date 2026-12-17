// Screen shake (PressureShake.h): trauma in, smooth shake out, scaled by the player's setting.

#include "Misc/AutomationTest.h"
#include "PressureShake.h"
#include "PressureGameUserSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags ShakeFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShakeTrauma, "Pressure.Shake.Trauma", ShakeFlags)
bool FShakeTrauma::RunTest(const FString&)
{
	using R = FPressureShakeRules;
	TestEqual(TEXT("adds up"), R::Add(0.2f, 0.3f), 0.5f, 0.001f);
	TestEqual(TEXT("never past 1"), R::Add(0.9f, 0.5f), 1.f);
	TestEqual(TEXT("a held weapon stops at its cap"), R::Add(0.19f, 0.05f, 0.2f), 0.2f, 0.001f);
	TestEqual(TEXT("but a cap never lowers a bigger shake already running"), R::Add(0.8f, 0.05f, 0.2f), 0.8f);
	TestEqual(TEXT("nothing negative"), R::Add(0.4f, -1.f), 0.4f);
	float T = 1.f;
	for (int32 i = 0; i < 120; ++i) { T = R::Decay(T, 1.f / 60.f); }
	TestEqual(TEXT("drains to nothing within a second"), T, 0.f);
	TestEqual(TEXT("never below 0"), R::Decay(0.1f, 1.f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShakeOffset, "Pressure.Shake.Offset", ShakeFlags)
bool FShakeOffset::RunTest(const FString&)
{
	using R = FPressureShakeRules;
	const R::FOffset None = R::Offset(0.f, 1.234f, 1.f);
	TestTrue(TEXT("no trauma, no shake"), None.Rotation.IsNearlyZero() && None.Location.IsNearlyZero());
	const R::FOffset Off = R::Offset(1.f, 1.234f, 0.f);
	TestTrue(TEXT("the setting at 0 turns it off"), Off.Rotation.IsNearlyZero() && Off.Location.IsNearlyZero());
	float Biggest = 0.f, Small = 0.f;
	for (float Time = 0.f; Time < 2.f; Time += 0.013f)
	{
		const R::FOffset Full = R::Offset(1.f, Time, 1.f);
		TestTrue(TEXT("stays within its limits"), FMath::Abs(Full.Rotation.Pitch) <= R::MaxPitch + 0.01f && FMath::Abs(Full.Rotation.Yaw) <= R::MaxYaw + 0.01f
			&& FMath::Abs(Full.Rotation.Roll) <= R::MaxRoll + 0.01f && Full.Location.GetAbsMax() <= R::MaxOffset + 0.01f);
		Biggest = FMath::Max(Biggest, FMath::Abs(Full.Rotation.Roll));
		Small = FMath::Max(Small, FMath::Abs(R::Offset(0.5f, Time, 1.f).Rotation.Roll));
	}
	TestTrue(TEXT("full trauma really shakes"), Biggest > 0.5f);
	TestTrue(TEXT("half the trauma is a quarter of the shake (trauma squared)"), Small < Biggest * 0.3f);
	// Smooth noise, not jitter: a sixtieth of a second apart, the view barely moves.
	const float Step = FMath::Abs(R::Offset(1.f, 0.5f, 1.f).Rotation.Pitch - R::Offset(1.f, 0.5f + 1.f / 240.f, 1.f).Rotation.Pitch);
	TestTrue(TEXT("smooth from frame to frame"), Step < R::MaxPitch * 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShakeSources, "Pressure.Shake.Sources", ShakeFlags)
bool FShakeSources::RunTest(const FString&)
{
	using R = FPressureShakeRules;
	using W = EPressureWeapon;
	for (int32 i = 0; i < static_cast<int32>(W::Count); ++i)
	{
		const float Kick = R::FireTrauma(static_cast<W>(i));
		TestTrue(TEXT("every weapon's kick is in range"), Kick >= 0.f && Kick <= 0.6f);
	}
	TestTrue(TEXT("the rail kicks hardest of the guns"), R::FireTrauma(W::Railcannon) > R::FireTrauma(W::SuperShotgun));
	TestTrue(TEXT("the super shotgun out-kicks the shotgun"), R::FireTrauma(W::SuperShotgun) > R::FireTrauma(W::Shotgun));
	TestTrue(TEXT("the rifle's bullets are small"), R::FireTrauma(W::AssaultRifle) < 0.1f);
	TestEqual(TEXT("melee shakes on contact, not on the swing"), R::FireTrauma(W::TrickCleaver), 0.f);
	TestTrue(TEXT("a held beam can't build a big shake"), R::HeldCap(W::LightningGun) <= 0.25f);
	TestEqual(TEXT("a blast's centre"), R::ExplosionTrauma(0.f, 300.f), 0.6f, 0.001f);
	float Last = 1.f;
	for (float D = 0.f; D <= 1200.f; D += 50.f)
	{
		const float Here = R::ExplosionTrauma(D, 300.f);
		TestTrue(TEXT("falls off with distance"), Here <= Last + KINDA_SMALL_NUMBER);
		Last = Here;
	}
	TestEqual(TEXT("nothing past three radii"), R::ExplosionTrauma(901.f, 300.f), 0.f);
	TestTrue(TEXT("bigger hits shake more"), R::HurtTrauma(60.f) > R::HurtTrauma(10.f));
	TestTrue(TEXT("but never more than half"), R::HurtTrauma(1000.f) <= 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShakeSetting, "Pressure.Shake.Setting", ShakeFlags)
bool FShakeSetting::RunTest(const FString&)
{
	UPressureGameUserSettings* Settings = NewObject<UPressureGameUserSettings>();
	Settings->ResetPressureSettings();
	TestEqual(TEXT("on by default"), Settings->ScreenShake, 1.f);
	TestEqual(TEXT("full scale"), Settings->GetShakeScale(), 1.f);
	Settings->ScreenShake = 0.5f;
	TestEqual(TEXT("the slider scales it"), Settings->GetShakeScale(), 0.5f);
	Settings->bReduceMotion = true;
	TestEqual(TEXT("Reduce motion caps it at a quarter"), Settings->GetShakeScale(), 0.125f);
	Settings->ScreenShake = 3.f;
	TestEqual(TEXT("out-of-range saves are clamped"), Settings->GetShakeScale(), 0.25f);
	TestTrue(TEXT("right click is the alt fire"), UPressureGameUserSettings::GetDefaultKey(UPressureGameUserSettings::ActionAltFire) == EKeys::RightMouseButton);
	TestTrue(TEXT("and it can be rebound"), UPressureGameUserSettings::GetRebindableActions().Contains(UPressureGameUserSettings::ActionAltFire));
	return true;
}

#endif
