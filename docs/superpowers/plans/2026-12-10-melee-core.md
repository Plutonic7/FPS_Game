# Melee Core Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Punches and the yoyo damage players and a practice enemy, scaled by combo, with healing, death and respawn.

**Architecture:** Pure rules in headers (unit tested). The combo moves from the HUD to the character and runs on server and owner. The server owns attack timing, targets, damage, healing and death; the owner predicts only the feel.

**Tech Stack:** UE 5.8 C++ (`E:\Fortnite\UE_5.8`), UE automation tests, the existing Python sound script.

**Spec:** `docs/superpowers/specs/2026-12-10-melee-core-design.md`

## Global Constraints

- Health 100. Full damage: right 35, left 35, overhead 50, yoyo 35. Damage = full x 0.05 x 20^combo (combo 0..1).
- S needs a chain value of 600; rank thresholds 0 / 90 / 220 / 380 / 600; the variety cap stays.
- Heal share of damage dealt by rank D..S: 0, 0.16, 0.36, 0.60, 1.00.
- Reach: punch 260, yoyo 450 (2D), height 200, within 60° either side of view yaw (the existing `0.5` dot), not through walls.
- Respawn after 3 s with the same class and items; combo resets.
- Dummy: 100 health, swings every 2.5 s for 20 after a 0.6 s wind-up, back up 3 s after dying.
- Hit freeze 0.08 s, local only. Never change world or global time dilation.
- No map or build-script changes. No dropped-weapon pickups from enemies. No teams; no player-vs-player damage on the ship.
- All HUD text goes through `APressureHUD::Text` (PressureFont).
- Work on branch `combat/melee-core` cut from `ship/hud-pass`, in a worktree (other sessions share the main tree). Carry over the uncommitted meter restyle in `PressureHUDPanels.cpp`. PR base: `ship/hud-pass`.

## Review Focus

- Dying on the ship: `PossessedBy` resets the class to None. The respawned player must still have their class and items.
- Listen-server host: each landed hit adds one combo strike, not two.
- Dying mid-punch, mid-throw, sliding or grappling: the new pawn has normal input, camera and no stray yoyo.
- Two attackers on one target, or hitting a body: one death, and no heal from a dead target.
- A client sending attacks faster than the animation: the server ignores the extras.

## Commands

Build (every game and editor window closed, or Live Coding blocks it; never kill the user's):

```powershell
$p="<worktree>\Pressure\Pressure.uproject"
& "E:\Fortnite\UE_5.8\Engine\Build\BatchFiles\Build.bat" PressureEditor Win64 Development "-Project=$p" -WaitMutex
```

Expected `Result: Succeeded`. **A failed build leaves old binaries, so tests would still pass: stop on failure.**

Test:

```powershell
& "E:\Fortnite\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $p "-ExecCmds=Automation RunTests Pressure.;Quit" -unattended -nullrhi -nosplash "-DisablePlugins=ModelContextProtocol,AllToolsets,SequencerAnimMixerToolset,MovieSceneAnimMixer" "-abslog=$env:TEMP\pxtests.log"
```

Expected `TEST COMPLETE. EXIT CODE: 0` and no `Result={Fail` in the log.

---

### Task 1: Rules

**Files:** Create `Pressure/Source/Pressure/Weapons/PressureMelee.h`, `Pressure/Source/Pressure/Tests/PressureMeleeTest.cpp`; modify `PressureCombo.h`.

**Interfaces (produces):**
- `float FPressureCombo::Percent(double Now) const`: 0 if not live; chain value / 600, but a variety-capped chain stops at (next threshold - 1) / 600. `Rank()` keeps its results.
- `struct FPressureMeleeRules` with `static float DamageScale(float Percent)`, `static float Damage(int32 Punch, float Percent, float PunchRate)` (`INDEX_NONE` = yoyo, not rate scaled; punches divide by `PunchRate`), `static float HealShare(int32 Rank)`, `static float Dealt(float Damage, float TargetHealth)`, `static bool AcceptsPunch(int32 Punch, int32 LastPunch)` (0 always, otherwise only `LastPunch + 1`), `static constexpr float PunchReach = 260, YoyoReach = 450, MaxHeight = 200, ConeDot = 0.5, PunchImpactFraction = 0.35, HitFreeze = 0.08, RespawnDelay = 3`.

- [ ] **Step 1: Write the failing tests** (`Pressure.Melee.*`):

```cpp
TestEqual(TEXT("no combo"), R::DamageScale(0.f), 0.05f, 0.001f);
TestEqual(TEXT("C"), R::DamageScale(0.15f), 0.078f, 0.002f);
TestEqual(TEXT("A"), R::DamageScale(380.f / 600.f), 0.333f, 0.005f);
TestEqual(TEXT("full"), R::Damage(2, 1.f, 1.f), 50.f, 0.01f);
TestEqual(TEXT("fast class"), R::Damage(0, 1.f, 1.4f), 25.f, 0.01f);
TestEqual(TEXT("yoyo"), R::Damage(INDEX_NONE, 1.f, 1.4f), 35.f, 0.01f);
TestEqual(TEXT("over 100% clamps"), R::DamageScale(3.f), 1.f, 0.001f);
TestEqual(TEXT("heal B"), R::HealShare(2), 0.36f);
TestEqual(TEXT("corpse"), R::Dealt(35.f, 0.f), 0.f);
TestEqual(TEXT("overkill"), R::Dealt(35.f, 10.f), 10.f);
TestTrue(TEXT("chain"), R::AcceptsPunch(2, 1));
TestFalse(TEXT("no skipping to overhead"), R::AcceptsPunch(2, INDEX_NONE));

FPressureCombo Mash;
for (int32 i = 0; i < 40; ++i) { Mash.Add(EPressureMove::Punch, i * 0.4); }
TestEqual(TEXT("mashing stays D"), Mash.Rank(), 0);
TestTrue(TEXT("and under C's percent"), Mash.Percent(39 * 0.4) < 0.15f);
TestEqual(TEXT("dead chain"), Mash.Percent(100.0), 0.f);
```

Also in `FComboRich` add: `TestEqual(TEXT("S is 100%"), C.Percent(T), 1.f);` before the reset.

- [ ] **Step 2:** Build. Expected: compile errors for the missing names.
- [ ] **Step 3:** Implement the interfaces above.
- [ ] **Step 4:** Build and test. Expected: pass, including the existing `Pressure.Combo.*`.
- [ ] **Step 5:** Commit `Melee rules: combo percent, damage curve, heal share`.

### Task 2: Combo on the character, meter reads it

**Files:** Modify `PressureCharacter.h/.cpp`, `PressureHUD.h`, `PressureHUDPanels.cpp`, `Weapons/PressureCharacterWeapons.cpp`, `Plan.md`, `PressureHUD.cpp`.

**Interfaces (produces):** `const FPressureCombo& APressureCharacter::GetCombo() const`; `void APressureCharacter::AddStrike(int32 Punch, bool bFinisher)` (the old `NotifyStrike` body).

- [ ] **Step 1:** Move `Combo`, the `Prev*` flags and the movement half of `APressureHUD::UpdateCombo` to the character (`TickCombo`, run when `HasAuthority() || IsLocallyControlled()`). HEAT display stays in the HUD. Delete `NotifyStrike`. Comment: `shortcut: server and owner count moves separately; replicate the server's value if the meter and damage visibly disagree.`
- [ ] **Step 2:** `StrikeDummy` calls `AddStrike` (replaced in Task 3).
- [ ] **Step 3:** Meter: show `NN%` (from `Percent`) and `HEAL +N%` (from `HealShare(Rank)`) on the row under the bar, in place of the raw score; show consecutive same-name entries as one `+ NAME x2`.
- [ ] **Step 4:** Remove the STAGGER meter in `PressureHUD.cpp` (and the word in `PressureHUD.h`'s placeholder list); add under Plan.md §5: `Superseded 2026-12-10 by melee core (docs/superpowers/specs/2026-12-10-melee-core-design.md).`
- [ ] **Step 5:** Build and test. Then an offscreen screenshot (`-game -RenderOffscreen` + temporary `FScreenshotRequest::RequestScreenshot`, not committed) at the dummy and with a live chain. Expected: `AFTERBURN` fits inside the 270 box; widen the box if not.
- [ ] **Step 6:** Commit `Combo lives on the character; ULTRAKILL-style meter with percent and heal`.

### Task 3: Server attacks, damage, healing, death, respawn

**Files:** Create `Weapons/PressureCharacterCombat.cpp`; modify `PressureCharacter.h/.cpp`, `Weapons/PressureCharacterWeapons.cpp`.

**Interfaces (produces):**
- `UFUNCTION(Server, Reliable) void ServerAttack(int8 Punch)`: -1 = yoyo (needs yoyo level > 0). Rejects while dead, a punch failing `AcceptsPunch` (chain expires after `PunchChainWindow`), or arriving sooner than 0.8 x the clip's duration. Then runs `MulticastAttackAnim(Punch)` and a timer to impact (punch: `PunchImpactFraction` x duration; yoyo: `YoyoRelease + YoyoOut`).
- `AActor* FindMeleeTarget(int32 Punch) const`: nearest living `APressureCharacter` or `APressureSparringDummy` (Task 4) passing the reach, height and cone limits. Blocked only if a visibility trace hits something more than 80 cm short of the target (the dummy's scenery has collision). Skips characters when the auth game mode is `APressureShipGameMode`.
- `void ResolveHit(int32 Punch)` (server): `Dealt(Damage(...GetCombo().Percent), TargetHealth)`, `ApplyDamage`, `AddStrike`, heal `Dealt x HealShare(Rank)`, then `ClientHitConfirmed(Punch, bFinisher, bKill)`, which calls `AddStrike` only when `!HasAuthority()`. Percent and rank are read before the strike is added.
- `UPROPERTY(ReplicatedUsing=OnRep_Dead) bool bDead; bool IsDead() const`.

- [ ] **Step 1:** Replace `StrikeDummy` with `ServerAttack`, sent where the local clip starts. Delete `PunchesLanded` use on the client; the server tracks the finisher.
- [ ] **Step 2:** `MulticastAttackAnim` (unreliable) plays the punch clip on `GetMesh()` for non-owners with `PlaySlotAnimationAsDynamicMontage(Clip, "DefaultSlot")`. Check the body anim blueprint has that slot; if not, `PlayAnimation` then restore the anim blueprint when it ends.
- [ ] **Step 3:** Death: `TakeDamage` sets `bDead` once at 0 health. `OnRep_Dead`: body ragdolls, capsule stops colliding, owner's input off, yoyo throw and queued punch cancelled. After `RespawnDelay` the server stores class and item levels, unpossesses, destroys, calls `RestartPlayer`, then on the new pawn calls `SetLoadoutClass`, `ApplyItemUpgrade` for both items and sets `bLoadoutRestored = true` (stops the ship-loadout restore overwriting it). Check in `PressureShip.cpp` that restarting on the ship does not replay the intro and picks a free start.
- [ ] **Step 4:** Build and test.
- [ ] **Step 5:** Headless listen host + client run (as for the ship hub; temporary driver code behind a command-line flag, not committed) on the reactor map: client punches the host to death. Log health, rank, `bDead`, the new pawn's class and position. Expected: health falls by the curve's amounts, exactly one death, respawn after 3 s with the same class, one strike per hit on both machines, and a burst of 10 `ServerAttack` calls in one frame lands at most one.
- [ ] **Step 6:** Commit `Attacks damage players: server hits, heal by rank, death and respawn`.

### Task 4: Practice enemy

**Files:** Create `Weapons/PressureSparringDummy.h/.cpp`; modify `PressureShip.cpp` (ship game mode `BeginPlay`).

**Interfaces (produces):** `APressureSparringDummy : AActor`, replicated `float Health = 100` and `State { Idle, WindUp, Down }`, `TakeDamage` override. Spawned by the server at every station with `Kind == Dummy`.

- [ ] **Step 1:** Server loop: with a living player within 260, every 2.5 s go `WindUp` for 0.6 s, then deal 20 to those still in reach. At 0 health go `Down` for 3 s, then reset to 100.
- [ ] **Step 2:** Visual, from engine basic shapes (the dummy's own meshes are map scenery): an arm that rears back and turns bright red during `WindUp`, snaps forward on the swing, hangs while `Down`. Turn to face the nearest player.
- [ ] **Step 3:** Build and test. Headless ship run: stand by the dummy for 10 s, then attack it. Expected: log shows 20 damage per swing, dummy goes down and returns, player death respawns on the ship with class kept.
- [ ] **Step 4:** Offscreen screenshot of the wind-up.
- [ ] **Step 5:** Commit `Training dummy fights back`.

### Task 5: Hit feel and sounds

**Files:** Create `Weapons/PressureHitSpray.h/.cpp`; modify `Weapons/PressureCharacterCombat.cpp`, `PressureCharacter.h/.cpp` (sound enum and `SfxAssetName`), `PressureHUD.h`, `PressureHUDPanels.cpp`, `Scripts/generate_movement_sounds.py`; create `Content/Pressure/Audio/S_Hit`, `S_Kill`.

**Interfaces (produces):** `static void APressureHitSpray::Burst(UWorld*, const FVector& At)` (cosmetic, ~20 small red shards, gone in 0.35 s, nothing on a dedicated server); `void APressureHUD::ShowHitMarker(bool bKill)`.

- [ ] **Step 1:** At local impact time the owner runs `FindMeleeTarget`; on a target: arm mesh `GlobalAnimRateScale = 0` and look input ignored for `HitFreeze`, spray, `S_Hit`. Restore both on a timer and on death.
- [ ] **Step 2:** `ClientHitConfirmed` shows the hit marker and, on a kill, `S_Kill`. Other players get the spray from a server multicast that skips the attacker.
- [ ] **Step 3:** Add `S_Hit` (short, hard thud with click) and `S_Kill` (lower, longer crunch) to `make_sounds()`; import with `PRESSURE_SFX_ONLY=S_Hit,S_Kill`. Run `Scripts/tests/test_sfx_dsp.py` with Blender's Python. Expected: pass.
- [ ] **Step 4:** Build, test, offscreen screenshot of a hit.
- [ ] **Step 5:** Commit `Hit freeze, spray, marker and sounds`, push, open the PR into `ship/hud-pass`. Report: no CI runs there, and nothing is playtested by a person.
