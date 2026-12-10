// PRESSURE - the combo, and what attacks do: server-side hits, healing, death.

#include "PressureCharacter.h"
#include "Engine/World.h"
#include "PressureMovementComponent.h"

void APressureCharacter::AddStrike(int32 Punch, bool bFinisher)
{
	static const TCHAR* Names[] = { TEXT("RIGHT"), TEXT("LEFT"), TEXT("OVERHEAD") };
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bPunch = Punch >= 0 && Punch < 3;
	const EPressureMove Move = bPunch ? EPressureMove::Punch : EPressureMove::Yoyo;
	Combo.Add(Move, Now, bPunch ? Names[Punch] : nullptr);
	if (bFinisher)
	{
		Combo.AddLink(TEXT("THREE HIT"), 30, Move, Now);
	}
}

void APressureCharacter::TickCombo()
{
	const UPressureMovementComponent* Move = GetPressureMovement();
	if (!Move)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSliding = Move->IsSliding();
	const bool bWallRun = Move->IsWallRunning();
	const bool bGrapple = Move->IsGrappling();
	const bool bMantle = Move->IsMantling();
	const bool bBar = Move->IsOnMonkeyBar();
	const bool bDash = Move->IsDashing();
	const int32 Jumps = JumpCurrentCount;

	// Held moves first, so a link made on this frame still sees them.
	const TPair<bool, EPressureMove> Held[] = { { bSliding, EPressureMove::Slide }, { bWallRun, EPressureMove::WallRun },
		{ bGrapple, EPressureMove::Grapple }, { bMantle, EPressureMove::Mantle }, { bBar, EPressureMove::Bar } };
	for (const TPair<bool, EPressureMove>& Pair : Held)
	{
		if (Pair.Key)
		{
			Combo.Hold(Pair.Value, Now);
		}
	}
	// Leaving a wall upwards is a wall jump even though it spends no jump.
	const bool bWallJump = bPrevWallRun && !bWallRun && Move->Velocity.Z > 100.f;
	if (bWallJump || Jumps > PrevJumpCount) { Combo.Add(!bWallJump && Jumps >= 2 ? EPressureMove::DoubleJump : EPressureMove::Jump, Now); }
	if (bDash && !bPrevDash)       { Combo.Add(EPressureMove::Dash, Now); }
	if (bMantle && !bPrevMantle)   { Combo.Add(EPressureMove::Mantle, Now); }
	if (bSliding && !bPrevSliding) { Combo.Add(EPressureMove::Slide, Now); }
	if (bWallRun && !bPrevWallRun) { Combo.Add(EPressureMove::WallRun, Now); }
	if (bGrapple && !bPrevGrapple) { Combo.Add(EPressureMove::Grapple, Now); }
	if (bBar && !bPrevBar)         { Combo.Add(EPressureMove::Bar, Now); }

	bPrevDash = bDash; bPrevSliding = bSliding; bPrevWallRun = bWallRun; bPrevGrapple = bGrapple;
	bPrevMantle = bMantle; bPrevBar = bBar; PrevJumpCount = Jumps;
}
