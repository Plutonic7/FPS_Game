// PRESSURE - screen shake (2026-12-16). Pure rules, unit-tested (Tests/PressureShakeTest.cpp).
//
// Trauma-based: events add trauma (0..1), it drains at a steady rate, and the view shakes by trauma squared, so small
// kicks are subtle and big blasts are violent. The motion is smooth noise, not random jitter. Only the view moves:
// aim follows the control rotation, so a shake never throws a shot off.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/PressureArsenal.h"

struct FPressureShakeRules
{
	static constexpr float MaxPitch = 2.5f;     // degrees at full trauma
	static constexpr float MaxYaw = 2.5f;
	static constexpr float MaxRoll = 3.5f;
	static constexpr float MaxOffset = 4.f;     // cm the eye moves at full trauma
	static constexpr float DecayPerSecond = 1.5f;
	static constexpr float Frequency = 18.f;    // noise samples per second

	/** How much one shot of this weapon kicks your own view. Melee weapons shake on contact instead (ContactTrauma). */
	static float FireTrauma(EPressureWeapon W)
	{
		static const float Kicks[] = {
			0.05f, // AssaultRifle: 9 a second, so each is small
			0.25f, // HandCannon
			0.22f, // Shotgun
			0.4f,  // SuperShotgun
			0.1f,  // Nailgun
			0.3f,  // RocketArm
			0.5f,  // Railcannon
			0.f,   // Knives
			0.f,   // ChainWhip
			0.04f, // FlameArm
			0.f,   // Axe
			0.f,   // Coin
			0.f,   // Greatsword: the dash has its own feel
			0.f,   // Shoto
			0.f,   // Grapple
			0.015f,// LightningGun: per tick, 20 a second; HeldCap keeps it from building
			0.2f,  // GrenadeLauncher
			0.35f, // StakeGun
			0.45f, // ReactorOrb
			0.f,   // TrickCleaver
		};
		static_assert(UE_ARRAY_COUNT(Kicks) == static_cast<int32>(EPressureWeapon::Count), "one kick per weapon");
		return W < EPressureWeapon::Count ? Kicks[static_cast<int32>(W)] : 0.f;
	}
	/** A held weapon's kicks never stack its shake past this, however long you hold the trigger. */
	static float HeldCap(EPressureWeapon W) { return W == EPressureWeapon::LightningGun ? 0.2f : W == EPressureWeapon::AssaultRifle ? 0.3f : 1.f; }
	/** A melee hit landing (or striking a wall). */
	static constexpr float ContactTrauma = 0.12f;
	/** Your combo reaching S. */
	static constexpr float FinisherTrauma = 0.35f;
	/** A blast Distance from you: full at the centre, nothing past three times its radius. */
	static float ExplosionTrauma(float Distance, float Radius)
	{
		const float Reach = FMath::Max(Radius * 3.f, 1.f);
		const float Near = FMath::Clamp(1.f - Distance / Reach, 0.f, 1.f);
		return 0.6f * Near * Near;
	}
	/** Taking Damage: a 30 HP hit is about a third. */
	static float HurtTrauma(float Damage) { return FMath::Clamp(Damage / 90.f, 0.f, 0.5f); }

	/** Trauma after adding Amount, never past Cap (a held weapon) or 1. Adding never lowers trauma that is already higher. */
	static float Add(float Trauma, float Amount, float Cap = 1.f)
	{
		return FMath::Max(Trauma, FMath::Min(Trauma + FMath::Max(Amount, 0.f), FMath::Min(Cap, 1.f)));
	}
	static float Decay(float Trauma, float DeltaSeconds) { return FMath::Max(0.f, Trauma - DecayPerSecond * DeltaSeconds); }

	struct FOffset { FRotator Rotation; FVector Location; };
	/** The view offset at Time for this much trauma, times the player's ScreenShake setting (Scale, 0..1). */
	static FOffset Offset(float Trauma, float Time, float Scale)
	{
		const float Shake = FMath::Square(FMath::Clamp(Trauma, 0.f, 1.f)) * FMath::Clamp(Scale, 0.f, 1.f);
		if (Shake <= 0.f)
		{
			return { FRotator::ZeroRotator, FVector::ZeroVector };
		}
		const float T = Time * Frequency;
		auto Noise = [T](float Seed) { return FMath::PerlinNoise1D(T + Seed); }; // -1..1, smooth
		return { FRotator(MaxPitch * Shake * Noise(0.f), MaxYaw * Shake * Noise(31.7f), MaxRoll * Shake * Noise(77.3f)),
			FVector(0.f, MaxOffset * Shake * Noise(113.9f), MaxOffset * Shake * Noise(151.1f)) };
	}
};
