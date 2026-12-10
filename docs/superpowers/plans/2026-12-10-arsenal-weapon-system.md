# Built-in Arsenal: Weapon System Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Give PRESSURE its 7-slot built-in arsenal, the Zweihander harpoon (with Loom's pull variant), power-weapon charges and blood splatter, all networked, with placeholder visuals that the art plan replaces.

**Architecture:** Pure, world-free rule structs (`FPressureArsenalRules`, `FPressureCharges`, `FPressureHarpoonRules`) carry every number and decision and are unit-tested like `FPressureStyleMeter`. A replicated `UPressureArsenalComponent` on the character owns the slot, switching, firing (server-authoritative) and charges. The harpoon's reel is predicted movement state in `UPressureMovementComponent`, synced like `FGrappleState`. Visuals attach to named sockets so art can drop in later.

**Tech Stack:** Unreal Engine 5.8 C++, Enhanced Input, Character Movement saved moves, UE Automation tests, Python editor commandlets for generated assets.

**Spec:** `docs/superpowers/specs/2026-12-10-arsenal-and-bodies-design.md`

## Global Constraints

- Arsenal (shared by all classes): 1 Saw-Arm, 2 Hand Cannon, 3 Shotgun, 4 Super Shotgun, 5 Nailgun, 6 Rocket Arm, 7 Railcannon. Mouse wheel cycles. Harpoon on **F**, Grapple stays on **Q**. **Every weapon key (1-7, next, previous, harpoon) is rebindable in the settings menu's Controls tab** (Quinn).
- Unlimited: Saw-Arm, Hand Cannon, Shotgun, Nailgun. Charges: Super Shotgun, Rocket Arm, Railcannon. Charges refill by damage dealt and style kills. **A Saw-Arm kill refills all power charges.**
- Harpoon: the spine throws the sword on a cable; on a player hit it reels you in, then an automatic kick (bonus damage, knockback on them, you launch up and back). A miss retracts with a short cooldown. **The target dashing snaps the cable.** Usable while holding any arm weapon.
- LOOM's harpoon reverses: it pulls the victim to Loom, who arrives briefly staggered; Loom doesn't launch.
- The Yoyo is retired. VESPER and BRACE kits are otherwise unchanged.
- Hit detection is server-authoritative. Hitscan: Hand Cannon, Shotgun, Super Shotgun, Railcannon. Projectiles: Nailgun, Rocket. No lag-compensation rewind in this pass.
- Switch time about 0.2 s; firing is allowed before the transform finishes.
- Blood: a hit sprays blood scaled by damage; dark red low-res decals land on nearby walls and floors; kills spray more. No gibs.
- Movement saved-move flags `FLAG_Custom_0..3` are all used. New predicted state goes in `FSavedMove_Pressure` as timed state, not a flag.
- Work in worktree `C:\Projects\FPS_Game-wt\arsenal` (branch `doom/arsenal`). Never open the GUI editor while Quinn's is open. Build: `Build.bat PressureEditor Win64 Development "-Project=<worktree>\Pressure\Pressure.uproject" -WaitMutex`.
- Tests: `UnrealEditor-Cmd.exe <uproject> -ExecCmds="Automation RunTests Pressure.<Group>; Quit" -unattended -nullrhi -nosplash -log`. Pass = the log shows `Result={Success}` for each test and no `Result={Fail}`.
- Commit messages end with `Co-Authored-By: Claude <model> <noreply@anthropic.com>` (the executing model's name).

## Starting numbers (all tuning; Quinn adjusts by playtest)

| Weapon | Mode | Damage | Interval | Other |
|---|---|---|---|---|
| Saw-Arm | melee | 6 per tick, tick 0.1 s | continuous | range 250 cm; kill = refill all |
| Hand Cannon | hitscan, pierces | 35 (head x2) | 0.4 s | range 10000 |
| Shotgun | hitscan | 10 pellets x 7 | 0.9 s | spread 6 deg, range 3000 |
| Super Shotgun | hitscan | 20 pellets x 7 | 1.4 s | spread 10 deg, **max 2 charges** |
| Nailgun | projectile | 8 | 0.07 s | 6000 cm/s, spread 1.5 deg |
| Rocket Arm | projectile | 80 direct + 60 splash | 1.0 s | splash radius 350, self-damage 25%, **max 3 charges** |
| Railcannon | hitscan, pierces | 100 | charge 0.6 s, cooldown 6 s | **max 1 charge** |

Charges: +1 to every power weapon per 100 damage dealt (shared counter); +1 to every power weapon on a kill at style rank S or higher; Saw kill = all full. Start full.
Harpoon: range 2000 cm, flight 6000 cm/s, arrive within 200 cm, kick 40 damage, victim knockback 1200, self launch back 800 / up 700, cooldown 4 s, miss cooldown 2 s, max attached 1.5 s. Loom pull: victim pulled at 2500 cm/s, stagger 0.6 s.
Switch: 0.2 s, fire allowed from 0.12 s.

## Review Focus

1. **Harpoon on a player who dies or disconnects mid-reel:** the reel must end cleanly (no pull toward a destroyed actor, no stuck state). Pinned in Task 4 (`HarpoonTargetLost`).
2. **Switching weapons in the middle of a reload, charge-up or saw grind:** the old weapon's pending shot must cancel, never fire after the switch. Pinned in Task 2 (`SwitchCancelsPending`).
3. **Spending a charge with 0 left, or refill beyond max:** never negative, never above max. Pinned in Task 1 (`ChargesClamp`).
4. **Rocket self-damage killing you mid rocket jump at low health:** self-damage is capped so a rocket jump can't kill you from above 15 HP. Pinned in Task 3 (`RocketSelfDamageFloor`).
5. **Rebinding a weapon key onto a key another action already uses** (e.g. Shotgun onto Space): the existing menu swaps the two binds (`PressureSettingRow.cpp`), so Jump moves to 3 and nothing is left unbound. This must work for the new rows, including the mouse wheel. Pinned in Task 2, Step 4 (rebind check).
6. **Two harpoons on each other at once** (both players harpoon simultaneously): the server resolves the first attach, and the second harpoon misses. Pinned in Task 4 (`MutualHarpoon`).

---

### Task 1: Arsenal rules, charges and harpoon rules (pure, tested)

**Files:**
- Create: `Pressure/Source/Pressure/Weapons/PressureArsenal.h`, `Weapons/PressureArsenal.cpp`
- Create: `Pressure/Source/Pressure/Weapons/PressureHarpoon.h`
- Test: `Pressure/Source/Pressure/Tests/PressureArsenalTest.cpp`, `Tests/PressureHarpoonTest.cpp`

**Interfaces:**
- Produces:
  - `enum class EPressureWeapon : uint8 { Saw, HandCannon, Shotgun, SuperShotgun, Nailgun, RocketArm, Railcannon, Count };` (UENUM, BlueprintType). Slot key = index + 1.
  - `enum class EPressureFireMode : uint8 { Melee, Hitscan, Projectile };`
  - `struct FPressureWeaponSpec { const TCHAR* Name; EPressureFireMode Mode; float Damage; int32 Pellets; float SpreadDeg; float Interval; float Range; bool bPierces; int32 MaxCharges; /*0 = unlimited*/ float ChargeUpTime; float Cooldown; float SplashDamage; float SplashRadius; float ProjectileSpeed; };`
  - `struct FPressureArsenalRules { static const FPressureWeaponSpec& Spec(EPressureWeapon W); static EPressureWeapon Cycle(EPressureWeapon From, int32 Dir); static constexpr float SwitchTime = 0.2f; static constexpr float FireAllowedAfter = 0.12f; static constexpr float DamagePerCharge = 100.f; };` Values from the Starting numbers table.
  - `struct FPressureCharges { int32 Get(EPressureWeapon) const; bool TrySpend(EPressureWeapon); void AddDamage(float Dealt); void OnKill(bool bStyleRankSOrHigher, bool bSawKill); void RefillAll(); }`. Starts full; the damage counter is carried over between calls.
  - `enum class EHarpoonPhase : uint8 { Idle, Flying, Attached, Kicking, Cooldown };` `struct FPressureHarpoonRules` with the harpoon numbers as constants, and `static EHarpoonPhase Next(EHarpoonPhase, const FHarpoonEvent&)` where `FHarpoonEvent { bool bFire, bHitPlayer, bHitWorldOrNothing, bArrived, bTargetDashed, bTargetLost, bTimedOut, bCooldownDone; }`.

- [ ] **Step 1: Write the failing tests** in `PressureArsenalTest.cpp` (`Pressure.Arsenal.*`):
  - `Specs`: 7 weapons; `Spec(SuperShotgun).MaxCharges == 2`, `RocketArm == 3`, `Railcannon == 1`, `Saw/HandCannon/Shotgun/Nailgun == 0`; `Spec(Shotgun).Pellets == 10`; `Spec(Railcannon).bPierces`.
  - `Cycle`: `Cycle(Railcannon, +1) == Saw`, `Cycle(Saw, -1) == Railcannon`.
  - `ChargesClamp`: spend Railcannon twice → second `TrySpend` false, `Get == 0`; `AddDamage(1000)` → `Get(Railcannon) == 1`, never above max.
  - `ChargesFromDamage`: from empty, `AddDamage(60)` twice → +1 each power weapon (counter carries 20).
  - `SawKillRefills`: empty all, `OnKill(false, true)` → all at max; `OnKill(true, false)` from empty → +1 each.
  And in `PressureHarpoonTest.cpp` (`Pressure.Harpoon.*`): `Idle --bFire--> Flying`; `Flying --bHitPlayer--> Attached`; `Flying --bHitWorldOrNothing--> Cooldown`; `Attached --bArrived--> Kicking`; `Attached --bTargetDashed--> Cooldown`; `Attached --bTargetLost--> Cooldown` (`HarpoonTargetLost`); `Attached --bTimedOut--> Cooldown`; `Cooldown` ignores `bFire` until `bCooldownDone`.
- [ ] **Step 2: Build and run** `Pressure.Arsenal` and `Pressure.Harpoon`. Expected: compile errors / fails (types missing).
- [ ] **Step 3: Implement** the headers and `PressureArsenal.cpp` (spec table as a static array indexed by `EPressureWeapon`, `static_assert` one entry per weapon, like `PressureLoadout.cpp`).
- [ ] **Step 4: Run tests.** Expected: all `Pressure.Arsenal.*` and `Pressure.Harpoon.*` pass.
- [ ] **Step 5: Commit** "Arsenal rules: weapon specs, charges, harpoon state machine".

### Task 2: Arsenal component: slots, switching, input, hitscan, saw

**Files:**
- Create: `Weapons/PressureArsenalComponent.h/.cpp`, `Weapons/PressureArsenalSockets.h`
- Modify: `PressureCharacter.h/.cpp` (add the component; route Attack to it), `PressurePlayerController.h/.cpp` (actions and `RebuildKeyBindings`), `PressureGameUserSettings.h/.cpp` (new rebindable actions), `UI/PressureMenuWidget.cpp` (Controls tab rows)
- Test: `Tests/PressureArsenalTest.cpp` (add `SwitchCancelsPending`), `Tests/PressureSettingsTest.cpp` (new, `Pressure.Settings.WeaponBinds`)

**Interfaces:**
- Consumes: Task 1 types.
- Produces:
  - `namespace PressureSockets { const FName ArmModule = "arm_module_r"; const FName BackBlade = "back_blade"; const FName SpineSpool = "spine_spool"; }` Sockets on the mannequin skeleton: `arm_module_r` on `lowerarm_r`, `back_blade` and `spine_spool` on `spine_05`. The art plan adds them to the skeleton; until then the component falls back to the bone names.
  - `UPressureArsenalComponent : UActorComponent` (replicated): `EPressureWeapon GetCurrent() const; float GetSwitchAlpha() const /*0..1 transform progress*/; const FPressureCharges& GetCharges() const; void RequestSlot(EPressureWeapon); void RequestCycle(int32 Dir); void FirePressed(); void FireReleased();` and `UFUNCTION(Server, Reliable) void ServerFire(FVector_NetQuantize Origin, FVector_NetQuantizeNormal Dir, EPressureWeapon W);` Replicated: `Current`, `SwitchStartTime`, charges (as `TArray<uint8>`). Delegate `FOnPressureWeaponHit(AActor* Victim, float Damage, bool bKill, bool bHeadshot, FVector Point)` for HUD, style and blood.
  - `struct FPressureSwitchState { EPressureWeapon Weapon; float StartTime; bool bChargeUpPending; void Start(EPressureWeapon W, float Now); /*clears bChargeUpPending*/ bool CanFire(float Now) const; /*Now - StartTime >= FireAllowedAfter*/ };` in `PressureArsenal.h`.
  - Visuals: one `USkeletalMeshComponent` per weapon on `arm_module_r`, visible when current. Loads `/Game/Pressure/Arsenal/<Enum>/SK_<Enum>` and plays `A_<Enum>_Deploy` on switch-in (rate so it lasts `SwitchTime`) and `A_<Enum>_Fire` on fire, where `<Enum>` is the enum name (`Saw`, `HandCannon`, `Shotgun`, `SuperShotgun`, `Nailgun`, `RocketArm`, `Railcannon`). If the asset doesn't exist yet, it uses a scaled engine cube (a static mesh) that scales up from 0 over `SwitchTime`. The art plan fills these paths; no code change is needed when it does.
  - **Rebindable weapon keys (Quinn, 2026-12-10): every new key is editable in the settings menu**, through the existing system (`UPressureGameUserSettings` action names, `GetDefaultKey`, `GetRebindableActions`, saved `KeyBindings`, and `InitKey` rows in the Controls tab). New actions and defaults: `ActionHarpoon` = F; `ActionWeapon1`..`ActionWeapon7` = One..Seven; `ActionWeaponNext` = `EKeys::MouseScrollUp`; `ActionWeaponPrev` = `EKeys::MouseScrollDown`. Menu rows under a "WEAPONS" heading in the Controls tab, labels "Harpoon", "Saw-Arm (1)", "Hand Cannon (2)", "Shotgun (3)", "Super Shotgun (4)", "Nailgun (5)", "Rocket Arm (6)", "Railcannon (7)", "Next weapon", "Previous weapon". Input: one `UInputAction` per action (`IA_Harpoon`, `IA_Weapon1`..`IA_Weapon7`, `IA_WeaponNext`, `IA_WeaponPrev`), created in the controller constructor like `IA_Grapple` and mapped in `RebuildKeyBindings` from `Settings->GetKey(...)`, so a rebind applies immediately. Gamepad defaults: harpoon `Gamepad_RightShoulder`, next/previous `Gamepad_DPad_Up`/`Gamepad_DPad_Left` (fixed, like the other gamepad mappings). The rebind UI must accept the mouse wheel as a key.
- [ ] **Step 1a: Write the failing test** `Pressure.Settings.WeaponBinds` (new `Tests/PressureSettingsTest.cpp`): `GetRebindableActions()` contains the 10 new actions in that order after `ActionDrop`; `GetDefaultKey(ActionHarpoon) == EKeys::F`, `GetDefaultKey(ActionWeapon1) == EKeys::One`, `GetDefaultKey(ActionWeapon7) == EKeys::Seven`, `GetDefaultKey(ActionWeaponNext) == EKeys::MouseScrollUp`; on a fresh `NewObject<UPressureGameUserSettings>()`, `SetKey(ActionWeapon3, EKeys::Z)` then `GetKey(ActionWeapon3) == EKeys::Z`; a settings object whose saved `KeyBindings` predate these actions (only the old 12) returns the defaults for the new ones.
- [ ] **Step 1b: Write the failing test** `SwitchCancelsPending`: with a pending Railcannon charge-up, `RequestSlot(Shotgun)` → no Railcannon shot fires and `TrySpend` is not called. (Test the pure part: extract `FPressureSwitchState { bool CanFire(float Now) const; void Start(EPressureWeapon, float Now); }` into `PressureArsenal.h`; assert `CanFire(Start+0.11) == false`, `CanFire(Start+0.12) == true`, and a new `Start` clears `bChargeUpPending`.)
- [ ] **Step 2: Run** → fails.
- [ ] **Step 3: Implement** the component. Hitscan: client sends origin and direction, server re-traces from the server's eye position along the client direction (`ECC_Pawn` then world), pellets spread by a seeded random stream sent with the shot, headshot = bone `head`, pierce continues the trace. Saw: server sphere sweep 250 cm in front, ticks every 0.1 s while held. Damage via `UGameplayStatics::ApplyPointDamage`; on damage, `Charges.AddDamage`; on kill, `OnKill(styleRankS, W==Saw)`. Call `APressureHUD::ShowHitMarker(bKill)` and `AddStyleBonus` (names: "HEADSHOT", "SAW KILL", "RAILSHOT", "AIRSHOT" when the victim is falling) on the owning client.
- [ ] **Step 4: Run tests and build.** Expected: `Pressure.Arsenal.*` and `Pressure.Settings.WeaponBinds` pass. `-game` launch: keys 1-7 and the wheel switch the placeholder cube; LMB fires; the HUD hit marker shows on a dummy. **Rebind check:** open the menu → Controls, rebind Shotgun to Z and Harpoon to the side mouse button, close the menu: Z selects the Shotgun at once; quit and relaunch: the binds persist; "Reset to defaults" restores 3 and F. Rebinding Shotgun onto Space swaps: Jump becomes 3. Screenshot the WEAPONS section of the Controls tab.
- [ ] **Step 5: Commit** "Arsenal component: 7 slots, switching, hitscan and saw".

### Task 3: Projectiles (Nailgun, Rocket Arm)

**Files:**
- Create: `Weapons/PressureProjectile.h/.cpp`
- Modify: `Weapons/PressureArsenalComponent.cpp` (spawn)
- Test: `Tests/PressureArsenalTest.cpp` (add `RocketSelfDamageFloor`)

**Interfaces:**
- Produces: `APressureProjectile : AActor` (replicated, `UProjectileMovementComponent`, sphere collision 6 cm) with `void Init(EPressureWeapon, AController* InstigatorController)`. Splash via `ApplyRadialDamageWithFalloff`. Self-hit: pure helper `static float FPressureArsenalRules::SelfDamage(float Raw, float CurrentHealth)` returns `Raw * 0.25`, reduced so health never ends below 15 when it started above 15; at 15 or less there's no protection. Rocket knockback on self: `LaunchCharacter` away from the blast, 900 at the center, falling off linearly to the radius.
- [ ] **Step 1: Failing test** `RocketSelfDamageFloor`: `SelfDamage(60, 100) == 15`; `SelfDamage(60, 20) == 5` (stops at 15 HP); `SelfDamage(60, 10) == 15` (already at or below 15: no protection).
- [ ] **Step 2: Run** → fails. **Step 3: Implement.** **Step 4: Run tests; `-game`: rockets jump you, nails travel.** **Step 5: Commit** "Projectiles: nailgun and rocket arm".

### Task 4: Harpoon (predicted reel and kick)

**Files:**
- Modify: `PressureMovementComponent.h/.cpp` (new `FHarpoonState`, saved-move fields in `FSavedMove_Pressure`, reel physics), `Weapons/PressureArsenalComponent.*` (throw, attach, kick on the server)
- Create: `Weapons/PressureHarpoonBlade.h/.cpp` (the flying sword actor plus cable; the cable is the same stretched-cylinder trick the grapple rope uses)
- Test: `Tests/PressureHarpoonTest.cpp` (add `MutualHarpoon`)

**Interfaces:**
- Consumes: Task 1 `FPressureHarpoonRules`, Task 2 component.
- Produces: `struct FHarpoonState { EHarpoonPhase Phase; TWeakObjectPtr<ACharacter> Target; float TimeRemaining; float CooldownRemaining; };` with `GetHarpoonState()/SetHarpoonState()` mirroring `FGrappleState`. The reel uses the grapple's pull (`GrapplePullAcceleration`, `GrappleMaxSpeed`) toward `Target->GetActorLocation()` each tick. Saved moves store and restore `FHarpoonState` like `Grapple`. The harpoon and grapple can't both be active: firing one releases the other.
- Server: the blade is a fast server projectile; hitting a character → `Attached`, multicast the cable. **Mutual harpoon:** the server keeps `TSet<ACharacter*> HarpoonedThisFrame`; an attach onto someone whose own harpoon is already attached to you is treated as a miss. Arrival (`< 200 cm`) → kick: 40 damage, victim `LaunchCharacter` 1200 along your view, you `LaunchCharacter(-Forward*800 + Up*700)`, style bonus "HARPOON" then "KICK". Target dashing (`IsDashing()` on the victim) or the timeout → `Cooldown`, cable snaps.
- [ ] **Step 1: Failing test** `MutualHarpoon` on the pure resolver: `FPressureHarpoonRules::ResolveAttach(bool bTargetAlreadyHarpoonedMe) == false` when true.
- [ ] **Step 2: Run** → fails. **Step 3: Implement.** **Step 4:** tests pass; with 2 clients and 100 ms emulated lag (`-game` listen server plus client, `NetEmulation.PktLag 100`): harpoon reels in without rubber-banding, the kick launches, a dash snaps it. **Step 5: Commit** "Harpoon: predicted reel, kick, dash snap".

### Task 5: Loom pull variant and stagger

**Files:** Modify `Weapons/PressureLoadout.h/.cpp` (kit gets `bool bHarpoonPulls`; Loom true), `Weapons/PressureArsenalComponent.cpp`, `PressureCharacter.h/.cpp` (stagger: `void ApplyStagger(float Seconds)`; movement input ignored, replicated end time). Test: `Tests/PressureLoadoutTest.cpp`.
- [ ] **Step 1: Failing test:** `Kit(Loom).bHarpoonPulls == true`, `Kit(Vesper).bHarpoonPulls == false`, `Kit(Brace).bHarpoonPulls == false`.
- [ ] **Step 2: Run → fails. Step 3: Implement:** when the thrower's kit pulls, on attach the server drives the *victim* toward the thrower at 2500 cm/s (server-set velocity each tick, victim not predicted); on arrival, `ApplyStagger(0.6)` on the victim and no kick-launch for the thrower. The victim's dash still snaps it. **Step 4:** tests pass; a 2-client check as in Task 4. **Step 5: Commit** "Loom: harpoon pulls the victim".

### Task 6: Blood splatter

**Files:** Create `Weapons/PressureBlood.h/.cpp`, `Scripts/import_blood_assets.py`; Modify `Weapons/PressureArsenalComponent.cpp` (multicast on hit).
**Interfaces:** `static void FPressureBlood::Spray(UWorld*, FVector Point, FVector Normal, float Damage, bool bKill)`, called from a `NetMulticast, Unreliable` RPC. Spray = `round(Damage/5)` (x2 on a kill, max 40) tiny unlit dark-red cubes (2-4 cm) launched in a cone around `Normal` with gravity, each dying after 0.6-1.0 s; on hitting world they leave a decal. Decals: `M_BloodDecal` (deferred decal, 64 px pixel-art splat texture with point filtering, colour `#5a0b06`), size 30-90 cm scaled by damage, fade after 20 s, max 64 alive (oldest removed). `import_blood_assets.py` generates the texture with PIL-free Python (write a PNG via `unreal` or raw bytes) and creates `M_Blood` and `M_BloodDecal` under `/Game/Pressure/Blood`; add that folder to `DirectoriesToAlwaysCook`.
- [ ] **Step 1:** run the import script headless; expected: the 3 assets exist (`EditorAssetLibrary.does_asset_exist`). **Step 2:** implement `Spray`. **Step 3:** `-game` + screenshot: shooting a dummy sprays and leaves decals. **Step 4: Commit** "Blood splatter on hits".

### Task 7: Retire the Yoyo

**Files:** `PressureItems.h/.cpp` (remove `Yoyo` from `EPressureItem`), `Weapons/PressureLoadout.*` (kits lose `YoyoLevel`), `Weapons/PressureCharacterWeapons.cpp` (yoyo throw, ammo, reload), `PressureCharacter.h` (yoyo members, `ServerRestoreLoadout` signature), `PressureShipSession.h`, `Weapons/PressureStation.*` (workshop kind), `Scripts/build_test_arena.py` (remove the TWIN ORBIT workshop station; then rebuild the map headless), the yoyo assets (`/Game/Pressure/Weapons/Yoyo/*`, `A_YoyoThrow`) via reference walk; Tests: `PressureItemsTest.cpp`, `PressureLoadoutTest.cpp` (drop yoyo cases, keep the rest green).
- [ ] **Step 1:** update the tests (remove yoyo assertions; `Kit(Loom)` still has 2 dashes). **Step 2:** remove the code until it builds. **Step 3:** run `Pressure.Items`, `Pressure.Loadout`, and the asset load check (`C:\Users\Quinn\scripts\load_all_assets.py`): 0 failures. **Step 4: Commit** "Retire the yoyo".

### Task 8: HUD slot bar and damageable range targets

**Files:** `PressureHUD.h/.cpp` (status block weapon row → 7-slot bar: slot number, short name, charge pips for power weapons, current slot highlighted, a dimmed slot when out of charges; harpoon cooldown under the grapple bar); Create `Weapons/PressureTarget.h/.cpp` (`APressureTarget`: takes damage, flashes, shows the last damage number above it, resets after 3 s, never dies); `Scripts/build_test_arena.py` (range targets and dummies become `APressureTarget`; rebuild headless).
- [ ] **Step 1:** implement. **Step 2:** `-game` screenshots at 1600x900 and 1280x720: the bar reads clearly; shooting a 25 m target shows the number and the hit marker. **Step 3: Commit** "HUD weapon bar and damageable range targets".

### Task 9: Netplay verification

- [ ] **Step 1:** Listen server plus 1 client (`Scripts/launchers/Host.bat` style, or two `-game` processes, one with `?listen`), with `NetEmulation.PktLag 100` on the client.
- [ ] **Step 2:** Check, and write results into the PR description: every weapon damages the other player; charges spend and refill (deal 100 damage → +1); a saw kill refills all; harpoon reel plus kick; Loom pull plus stagger; a dash snaps the cable; switching mid charge-up never fires; blood shows on both screens; no `Fatal` or new `Error` in either log.
- [ ] **Step 3:** Push `doom/arsenal` and open a PR stacked on `doom/round-1` (#10), body ending with `🤖 Generated with [Claude Code](https://claude.com/claude-code)`.

## Execution split (Claudian sessions)

All on branch `doom/arsenal` in worktree `C:\Projects\FPS_Game-wt\arsenal`, one task at a time in order; each session commits and reports to the coordinator (`conv-1796803346418-lva5t2nb1`).

| Session | Model / effort | Tasks | Why |
|---|---|---|---|
| Arsenal core | opus / high | 1, 2, 3, 6, 8 | Gameplay feel plus networking |
| Harpoon | opus / xhigh | 4, 5 (after Task 2 is committed) | Predicted movement plus server pulls is the hardest, most bug-prone part |
| Cleanup | sonnet / medium | 7 (after Task 5), 9 | Mechanical removal and a checklist |

Tasks touching the same files run one after another, never at the same time.
