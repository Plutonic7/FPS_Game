// PRESSURE - melee numbers: damage by combo, healing by rank, reach. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"

struct FPressureMeleeRules
{
	static constexpr float PunchReach = 260.f;   // cm, flat distance
	static constexpr float YoyoReach = 450.f;
	static constexpr float MaxHeight = 200.f;
	static constexpr float ConeDot = 0.5f;       // 60 degrees either side of where you look
	static constexpr float PunchImpactFraction = 0.35f; // how far into the punch clip it lands
	static constexpr float HitFreeze = 0.08f;
	static constexpr float RespawnDelay = 3.f;

	/** Exponential: 5% of full damage with no combo, all of it at 100%. */
	static float DamageScale(float Percent) { return 0.05f * FMath::Pow(20.f, FMath::Clamp(Percent, 0.f, 1.f)); }

	/** Punch 0 right, 1 left, 2 overhead, INDEX_NONE yoyo. Quicker punches hit softer. */
	static float Damage(int32 Punch, float Percent, float PunchRate)
	{
		const float Full = Punch == 2 ? 50.f : 35.f;
		return Full * DamageScale(Percent) / (Punch == INDEX_NONE ? 1.f : PunchRate);
	}

	/** Share of the damage you deal that comes back to you, by rank D..S. */
	static float HealShare(int32 Rank)
	{
		static constexpr float Shares[] = { 0.f, 0.16f, 0.36f, 0.6f, 1.f };
		return Shares[FMath::Clamp(Rank, 0, 4)];
	}

	static float Dealt(float Damage, float TargetHealth) { return FMath::Clamp(Damage, 0.f, FMath::Max(0.f, TargetHealth)); }

	/**
	 *  The server's rate limit, one attack per clip. A client's attacks can arrive early, or two at once
	 *  after a lost packet, so up to LagSlack of that is forgiven without raising the long-run rate.
	 */
	static bool AllowAttack(double Now, double& NextAllowed, float Duration)
	{
		constexpr double LagSlack = 0.25;
		if (Now < NextAllowed - LagSlack)
		{
			return false;
		}
		NextAllowed = FMath::Max(NextAllowed, Now - LagSlack) + Duration * 0.95;
		return true;
	}

	/** The chain can always restart from the right; otherwise only the next punch is allowed. */
	static bool AcceptsPunch(int32 Punch, int32 LastPunch) { return Punch == 0 || (Punch > 0 && Punch < 3 && Punch == LastPunch + 1); }
};

enum class EPressureDummyState : uint8 { Idle, WindUp, Down };

/** The training dummy's loop: wait, wind up, swing; knocked down at no health, then back. */
struct FPressureSparring
{
	static constexpr float MaxHealth = 100.f;
	static constexpr float SwingEvery = 2.5f;
	static constexpr float WindUpTime = 0.6f;
	static constexpr float DownTime = 3.f;
	static constexpr float Reach = 260.f;
	static constexpr float SwingDamage = 20.f;

	float Health = MaxHealth;
	EPressureDummyState State = EPressureDummyState::Idle;
	float Timer = 0.f; // seconds in this state

	/** True on the frame the swing lands. */
	bool Tick(float DeltaSeconds, bool bPlayerNear)
	{
		if (State == EPressureDummyState::Idle && !bPlayerNear)
		{
			Timer = 0.f;
			return false;
		}
		Timer += DeltaSeconds;
		const float Length = State == EPressureDummyState::Idle ? SwingEvery - WindUpTime
			: State == EPressureDummyState::WindUp ? WindUpTime : DownTime;
		if (Timer < Length)
		{
			return false;
		}
		const bool bSwing = State == EPressureDummyState::WindUp;
		if (State == EPressureDummyState::Down)
		{
			Health = MaxHealth;
		}
		State = State == EPressureDummyState::Idle ? EPressureDummyState::WindUp : EPressureDummyState::Idle;
		Timer = 0.f;
		return bSwing;
	}

	/** Returns the damage actually taken. */
	float Hurt(float Damage)
	{
		const float Taken = State == EPressureDummyState::Down ? 0.f : FPressureMeleeRules::Dealt(Damage, Health);
		Health -= Taken;
		if (Taken > 0.f && Health <= 0.f)
		{
			State = EPressureDummyState::Down;
			Timer = 0.f;
		}
		return Taken;
	}
};
