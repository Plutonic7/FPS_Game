# Movement Feel Pass Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Slower, floatier movement (walk 650, gravity 0.65x) where wall runs and slides keep momentum but top speed is a soft cap; cleaner SFX.

**Architecture:** Tuning lives in `UPressureMovementComponent`'s constructor (one `TargetWalkSpeed` scales all horizontal speeds). A pure static soft-cap helper is unit-tested with a UE automation test and used in slide + wall-run physics. SFX come from `Scripts/generate_movement_sounds.py` (run by the editor commandlet).

**Tech Stack:** UE 5.8 C++ (engine `E:\Fortnite\UE_5.8`), UE Automation tests, UE Python commandlet.

**Spec:** `docs/superpowers/specs/2026-12-09-movement-feel-pass-design.md`

## Global Constraints
- `TargetWalkSpeed = 650.f`, `GravityScale = 0.65f`.
- Soft-cap gain factor: `FMath::Clamp(1 - (SpeedBefore/Cap)^2, 0, 1)`; never reduces speed below `SpeedBefore`.
- Slide: `SlideGlideTime = 3.f`, `SlideFriction = 0.06f`, `SlideDecayRampTime = 1.f`.
- Movement must stay deterministic for CMC replay (no randomness, no frame-rate-dependent state outside `DeltaTime`).

## Review Focus
- Already above the cap (grapple/mantle boost into a slide): soft cap must not pull speed down -> test `SoftCap_AboveCapKeepsSpeed`.
- Steering at the cap: direction must still change even when gain is 0 -> test `SoftCap_SteeringKeepsDirection`.
- Wall hit nearly head-on (along-wall component ~0): must not wall run in a random direction -> keep the existing `MinWallRunSpeed` check on the *along-wall* component.
- Zero/near-zero velocity inputs to the helper -> test `SoftCap_ZeroVelocity`.
- Cap <= 0 (misconfigured) -> helper returns velocity unchanged (`SoftCap_ZeroCapNoOp`).

---

### Task 1: Soft-cap helper + tests

**Files:**
- Modify: `Pressure/Source/Pressure/PressureMovementComponent.h` (public static), `.cpp`
- Create: `Pressure/Source/Pressure/Tests/PressureSoftCapTest.cpp`

**Interfaces:**
- Produces: `static FVector UPressureMovementComponent::ApplySoftCap(const FVector& VelocityBefore, const FVector& VelocityAfter, float Cap)` - operates on the horizontal (2D) part, Z of `VelocityAfter` passed through. Result direction = `VelocityAfter` 2D direction; result 2D speed = `Before + max(0, After - Before) * Factor(Before)` if After > Before, else `After`.

- [ ] Step 1: Write tests (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`, prefix `Pressure.Movement.SoftCap`): below cap at 0 speed gains fully (Before 0, After 100, Cap 1000 -> 100); at half cap gains 75%; `AboveCapKeepsSpeed` (Before 1200, After 1250, Cap 1000 -> 1200); `SteeringKeepsDirection` (rotated After, same size -> direction of After); `ZeroVelocity`; `ZeroCapNoOp`; losses pass through (After < Before -> After).
- [ ] Step 2: Build editor target, run `UnrealEditor-Cmd Pressure.uproject -ExecCmds="Automation RunTests Pressure.Movement;Quit" -unattended -nullrhi` -> fails (missing symbol / compile error).
- [ ] Step 3: Implement.
- [ ] Step 4: Re-run -> all pass.
- [ ] Step 5: Commit.

### Task 2: Tuning + physics changes

**Files:** Modify `PressureMovementComponent.cpp` (ctor ~171-205, `CalcVelocity` slide block ~397-428, `TryWallRun` ~807-812, `PhysWallRun` ~866-868), `.h` slide defaults + class comment.

- [ ] Step 1: Ctor: `TargetWalkSpeed 650`, `GravityScale 0.65`; header slide defaults per Global Constraints; update comments.
- [ ] Step 2: Slide: capture velocity before slope pull + strafe, apply `ApplySoftCap(Before, Velocity, MaxSlideSpeed)` after both, keep the hard `MaxSlideSpeed` clamp as a backstop.
- [ ] Step 3: `TryWallRun`: keep the min-speed check on `AlongWall`, then set horizontal velocity = `AlongWall.GetSafeNormal2D() * Velocity.Size2D()`.
- [ ] Step 4: `PhysWallRun`: wrap `CalcVelocity` with `ApplySoftCap(Before, Velocity, MaxWallRunSpeed)`.
- [ ] Step 5: Build (`Build.bat PressureEditor Win64 Development -Project=...`) -> succeeds; re-run Task 1 tests -> pass. Commit.

### Task 3: Cleaner SFX

**Files:** Modify `Pressure/Scripts/generate_movement_sounds.py`, `PressureCharacter.cpp` (`PlaySfx` + loop spawns).

- [ ] Step 1: Generator: `RATE = 48000`; each one-shot <= 0.25 s with <= 5 ms attack, tonal body + short filtered click instead of long noise; loops low-passed and quieter (peak 0.35); keep asset names.
- [ ] Step 2: Run the commandlet (editor closed) -> log shows 11 `SFX imported` lines.
- [ ] Step 3: `PlaySfx`: one-shots of the same type don't stack - keep one `UAudioComponent` per one-shot type and restart it; loops at volume 0.5.
- [ ] Step 4: Build -> succeeds. Commit.

### Task 4: Docs + package
- [ ] Update `Pressure.md` log in the vault, README movement numbers. Package build for the user to playtest in the gym (user judges feel).
