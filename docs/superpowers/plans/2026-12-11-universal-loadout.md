# Universal Loadout Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace PRESSURE's class system with one universal character who carries any 4 of the five light weapons, chosen in a LOADOUT menu tab. Remove the combo weapon lock. Make combos slightly harder to charge and slower to decay.

**Architecture:** The rules stay pure and unit-tested in headers: `Combat/PressureRules.h` (combo) and `Weapons/PressureLoadout.h` (loadout validation). The runtime parts are thin: the character holds the server's loadout and builds the 7 slots from it, the combo component stops vetoing weapons, and the settings object saves the pick. Everything that was driven by class (dash kit, suit, harpoon pull, class bays) is deleted, not stubbed.

**Tech Stack:** UE 5.8 C++ (module `Pressure`), Automation tests (`Pressure.*`), editor Python for the arena (`Scripts/build_test_arena.py`).

**Spec:** `docs/superpowers/specs/2026-12-11-universal-loadout-design.md`

## Global Constraints

- Worktree `C:\Projects\FPS_Game-wt\loadout`, branch `loadout/universal`. The uproject is `C:\Projects\FPS_Game-wt\loadout\Pressure\Pressure.uproject` (abbreviated `<uproject>` below). Never open the GUI editor here.
- **Build** (PowerShell; Git Bash's `cmd //c` breaks on the space in the path): `& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" PressureEditor Win64 Development "-Project=<uproject>" -WaitMutex`. Expected: `Result: Succeeded`.
- **Test `<Filter>`**: `& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<uproject>" "-ExecCmds=Automation RunTests <Filter>; Quit" -unattended -nullrhi -nosplash -nopause`. Then read `Pressure\Saved\Logs\Pressure.log`: every `Result={Success}`, no `Result={Fail}`, and `TEST COMPLETE. EXIT CODE: 0`. The `GameFeatureData` ensure does not appear (the plugin is enabled); if it does, stop.
- Light weapons, in this fixed order: **Saw, Shotgun, Knives, ChainWhip, FlameArm**. Default loadout: **Saw, Shotgun, Knives, ChainWhip**.
- Slots: `NumSlots = 7`. Indices 0-3 are the loadout, 4-5 are `Intermediate0/1`, 6 is the advanced pickup.
- Combo numbers: `BarSize` **54/60/72/90**; `MarkRank` B **6**, A **10** (advanced opening) or **11**, S **15** (advanced), **16** (intermediate), **17** (basic); `ComboTime` **4.5**; lit bonus **x1.5**.
- Universal kit = the movement component's own defaults (2 dash charges, archetype `DashSpeed`/`DashDuration`), punch rate 1.0, grapple level 1, and a harpoon that never pulls.
- Commit after each task; messages end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Don't push.

## Review Focus

1. A hand-edited or old config with a duplicate, a heavy weapon, the wrong count or junk bytes in `Loadout`: the game starts with the default loadout and doesn't crash. Pinned by `Pressure.Loadout.Sanitize` (Task 4).
2. Changing the loadout mid-combo: nothing changes until respawn or until the combo ends at D. Pinned by `Pressure.Loadout.CanApplyNow` (Task 4).
3. Holding a weapon that the new loadout drops: you switch to slot 1, and a weapon that stays keeps its slot. Pinned by `Pressure.Loadout.KeepOrFirst` (Task 4).
4. A settings file saved before `Weapon7` existed: key 7 still works (Seven). Pinned in `Pressure.Settings.WeaponBinds` (Task 1).
5. Scroll-wheel cycling with empty slots 5-7: it skips them and wraps. Pinned in `Pressure.Arsenal.Cycle` (Task 1).

---

### Task 1: Seven slots and key 7

**Files:**
- Modify: `Source/Pressure/Weapons/PressureArsenal.h` (`NumSlots`)
- Modify: `Source/Pressure/PressureGameUserSettings.h/.cpp` (`ActionWeapon7`, default key, rebindable list)
- Modify: `Source/Pressure/PressurePlayerController.cpp:197` (`SlotNames`), and wherever `WeaponActions` is filled (line ~51), so there are 7 actions
- Modify: `Source/Pressure/UI/PressureMenuWidget.cpp:~325` (CONTROLS row for key 7)
- Modify: `Source/Pressure/Weapons/PressureCharacterWeapons.cpp` (`SetAdvanced`'s slot array gets 7 entries: `Saw, Shotgun, ClassBasic(...), Count, Intermediate0, Intermediate1, W` for now; Task 5 replaces slots 0-3)
- Modify: `Source/Pressure/PressureHUDCombat.cpp` (the weapon bar draws `NumSlots` slots; fix any hard-coded 6)
- Modify: every 6-entry slot array in `Tests/` (`PressureRulesTest.cpp`, `PressureArsenalTest.cpp`)
- Test: `Tests/PressureSettingsTest.cpp`, `Tests/PressureArsenalTest.cpp`

**Interfaces:**
- Produces: `FPressureArsenalRules::NumSlots == 7`; `UPressureGameUserSettings::ActionWeapon7` (FName `"Weapon7"`), default `EKeys::Seven`, listed after `ActionWeapon6` in `GetRebindableActions()`.

- [ ] **Step 1: Write the failing tests.** In `Pressure.Settings.WeaponBinds`, add `S::ActionWeapon7` to `Expected` between `ActionWeapon6` and `ActionWeaponNext`. Add `TestTrue(TEXT("slot 7"), S::GetDefaultKey(S::ActionWeapon7) == EKeys::Seven);`, and repeat the "old saves get the default" check for `ActionWeapon7` → `EKeys::Seven`. In `Pressure.Arsenal.Cycle`, use `{ Saw, Shotgun, Knives, ChainWhip, Count, Count, Railcannon }`. Assert `CycleSlot(Slots, 3, 1, ~0u) == 6` (skips 4 and 5), `CycleSlot(Slots, 0, -1, ~0u) == 6`, and `CycleSlot(Slots, 6, 1, ~0u) == 0` (wraps).
- [ ] **Step 2: Build.** Expected: compile errors (`ActionWeapon7` undefined; array size mismatch).
- [ ] **Step 3: Implement** the files listed above. The `CONTROLS` row label is `"Found weapon (7)"`, and the key 5 and 6 labels become `"Earned weapon (5)"` and `"Earned weapon (6)"`. Check the current labels first; slots 5-6 are now the earned pair, and 7 is found in the map.
- [ ] **Step 4: Build, then Test `Pressure`.** Expected: all pass.
- [ ] **Step 5: Commit** `"Seven weapon slots: loadout 1-4, earned 5-6, found 7; key 7 rebindable"`.

### Task 2: Combo rules: tuning, lit bonus, lit follows what you used

**Files:**
- Modify: `Source/Pressure/Combat/PressureRules.h`
- Test: `Source/Pressure/Tests/PressureRulesTest.cpp`

**Interfaces:**
- Produces: `FPressureRules::LitBonus = 1.5f`; `FPressureHitInfo::bLit` (bool, default false; the caller sets it, Task 3); `FPressureComboState::Lit(...)` (same signature) now splits slots by `Tier` (tier 1 = light), not by slot index.

- [ ] **Step 1: Run Test `Pressure.Combo`** to record the baseline.
- [ ] **Step 2: Write the failing tests.**
  - `Pressure.Combo.Tuning`:
    - `BarSize(0..3)` == 54, 60, 72, 90; `ComboTime` == 4.5.
    - `MarkRank(1,5)==0`, `MarkRank(1,6)==2`, `MarkRank(1,10)==2`, `MarkRank(1,11)==3`, `MarkRank(1,16)==3`, `MarkRank(1,17)==4`, `MarkRank(2,16)==4`, `MarkRank(6,10)==3`, `MarkRank(6,15)==4`, `MarkRank(6,14)==3`.
  - `Pressure.Combo.LitBonus`: take two copies of a combo at C after an opening `Saw` hit. On a `HandCannon` hit, `Score` with `bLit = true` is 1.5x `Score` with `bLit = false` (tolerance 0.01). For the **opening** hit (fresh `RulesAtC()`), `bLit` changes nothing. For a `Shoto` hit after the opening, `bLit` changes nothing.
  - `Pressure.Combo.LitFollowsTier`, with `Full = { Saw, Shotgun, Knives, ChainWhip, HandCannon, Axe, Railcannon }`:
    - after an opening `Saw`, HandCannon is lit and Saw is not;
    - after a following `HandCannon`, Saw is lit and HandCannon is not;
    - after another `HandCannon`, Saw is **still** lit (no blind alternation);
    - after a `Shoto`, Saw is lit.
    - Stop before rank 3, where the S-step mask adds payoffs.
- [ ] **Step 3: Run Test `Pressure.Combo`.** Expected: the three new tests fail.
- [ ] **Step 4: Implement** in `PressureRules.h`:
  - `BarSize` table `{54, 60, 72, 90}`.
  - `MarkRank`: `S = tier>=6 ? 15 : tier==2 ? 16 : 17`, `A = tier>=6 ? 10 : 11`, `B` threshold 6.
  - `ComboTime = 4.5f`; `LitBonus = 1.5f`.
  - `Score` multiplies by `LitBonus` when `Info.bLit && bTree && Info.Attack != Shoto && Info.Attack != Grapple`. `bTree` is the state before this hit, so the opening hit is excluded.
  - In `Hit`, both branches set `bNextHeavy = Tier(Info.Attack) == 1 && Info.Attack != Shoto && Info.Attack != Grapple`.
  - In `Lit`, a slot counts as `Basic` when `Tier(Slots[i]) == 1`, else `Heavy`.
  - Keep every existing fallback: no heavy → Always; rank 3 adds payoffs; empty mask → All.
- [ ] **Step 5: Run Test `Pressure.Combo`.** Fix the existing tests whose expectations encode the old numbers (bars 45-75, hit marks 4/8/9/13/14/15, 3.3 s, blind alternation in `Pressure.Combo.Lit`) to the new values. Don't change what they test. Expected: all pass.
- [ ] **Step 6: Commit** `"Combo: bars +20%, hit marks +2, 4.5 s timer, x1.5 for lit hits, lit follows the last hit's tier"`.

### Task 3: No weapon lock at runtime

**Files:**
- Modify: `Source/Pressure/Combat/PressureComboComponent.cpp` (`CanUse` at ~141; the `FPressureHitInfo` built at ~350)
- Modify: `Source/Pressure/Weapons/PressureArsenalComponent.cpp:231` (cycle mask)
- Modify: `Source/Pressure/PressureHUDCombat.cpp:~544-575` (lit/locked drawing)

**Interfaces:**
- Consumes: `FPressureHitInfo::bLit`, `FPressureRules::Bit` (Task 2).
- Produces: `UPressureComboComponent::CanUse(EPressureWeapon) const` returns true for every attack; it stays as the single hook so a future rule can veto again. Remove `LitGrace`/`PrevLit` if nothing else reads them.

- [ ] **Step 1: Implement.**
  - `CanUse` returns `true`. Callers in the arsenal and harpoon components already check readiness themselves.
  - The arsenal's `CycleSlot` call passes `ReadyMask()` instead of the lit mask.
  - When building `FPressureHitInfo`, set `Info.bLit = (Net.Lit & FPressureRules::Bit(Strike.Attack)) != 0`. This is the mask from before the hit, which is what the player saw.
  - HUD: remove the `bLocked` dimming, the locked mark and the 0.3 alpha tier pips. Keep the lit frame, chevron and aura. Dimming for an empty power weapon (`Max > 0 && Left <= 0`) stays.
- [ ] **Step 2: Build, then Test `Pressure`.** Expected: all pass.
- [ ] **Step 3: Check in game:** `-game` on the arena (`& UnrealEditor.exe "<uproject>" -game -windowed -ResX=1280 -ResY=720`). Reach C (slide for 3 s), hit a dummy with the Saw, then press 2 for the Shotgun and fire. Expected: it fires (before this task it was locked). Record the result in the commit message.
- [ ] **Step 4: Commit** `"Combo: every weapon usable during a combo; lit weapons are advice worth x1.5"`.

### Task 4: Loadout rules and the saved setting

**Files:**
- Modify: `Source/Pressure/Weapons/PressureLoadout.h/.cpp` (add the loadout rules; class code stays until Task 5)
- Modify: `Source/Pressure/PressureGameUserSettings.h/.cpp`
- Test: `Source/Pressure/Tests/PressureLoadoutTest.cpp` (add; the class tests are removed in Task 5)

**Interfaces** (all in `FPressureLoadoutRules`; `PressureLoadout.h` includes `Weapons/PressureArsenal.h`):
- `static constexpr int32 LoadoutSize = 4;`
- `static bool IsLight(EPressureWeapon W);` true for exactly the five light weapons.
- `static void DefaultLoadout(EPressureWeapon (&Out)[LoadoutSize]);`
- `static bool IsValidLoadout(const EPressureWeapon (&In)[LoadoutSize]);` all light, no duplicates.
- `static void Sanitize(EPressureWeapon (&InOut)[LoadoutSize]);` invalid → default.
- `static void FromArray(const TArray<EPressureWeapon>& In, EPressureWeapon (&Out)[LoadoutSize]);` wrong count → default, then `Sanitize`. Used for the RPC and the config.
- `static EPressureWeapon NextChoice(const EPressureWeapon (&Loadout)[LoadoutSize], int32 SlotIndex);` the next light weapon after `Loadout[SlotIndex]` in the fixed order, wrapping, skipping weapons in the other three slots. With four used of five, it is the one unused weapon.
- `static bool CanApplyNow(bool bTree, int32 Rank);` true only when `!bTree && Rank == 0`.
- `static int32 KeepOrFirst(const EPressureWeapon (&Slots)[FPressureArsenalRules::NumSlots], EPressureWeapon Current);` the index of `Current` in `Slots`, else 0.
- Settings: `UPROPERTY(Config) TArray<EPressureWeapon> Loadout;` (empty by default). `void GetLoadout(EPressureWeapon (&Out)[4]) const` goes through `FromArray`. `void SetLoadout(const EPressureWeapon (&In)[4])` sanitizes, stores and calls `SaveSettings()`.

- [ ] **Step 1: Write the failing tests** in `PressureLoadoutTest.cpp`:
  - `Pressure.Loadout.Default`: equals `{Saw, Shotgun, Knives, ChainWhip}` and is valid.
  - `Pressure.Loadout.Sanitize`: each of these becomes the default: a duplicate `{Saw,Saw,Knives,ChainWhip}`; a heavy weapon `{Saw,Shotgun,Knives,HandCannon}`; `Shoto` and `Grapple`; `static_cast<EPressureWeapon>(200)`; `FromArray` with 3 entries and with 5 entries. A valid `{FlameArm, ChainWhip, Shotgun, Saw}` is kept as is.
  - `Pressure.Loadout.NextChoice`: on the default, slot 3 (ChainWhip) → FlameArm; on `{Saw,Shotgun,Knives,FlameArm}`, slot 3 → ChainWhip; slot 0 never returns a weapon held in slots 1-3.
  - `Pressure.Loadout.CanApplyNow`: `(false,0)` true; `(true,1)`, `(false,1)` and `(true,0)` false.
  - `Pressure.Loadout.KeepOrFirst`: `Current` found at index 2 → 2; not present → 0.
  - `Pressure.Settings.Loadout` (in `PressureSettingsTest.cpp`): a new settings object's `GetLoadout` is the default; after `SetLoadout({FlameArm,Knives,Saw,Shotgun})`, `GetLoadout` returns that; after setting `Loadout` to `{Saw,Saw}` directly, `GetLoadout` returns the default.
- [ ] **Step 2: Build.** Expected: compile errors (functions missing).
- [ ] **Step 3: Implement** the interfaces above.
- [ ] **Step 4: Build, then Test `Pressure.Loadout+Pressure.Settings`.** Expected: all pass.
- [ ] **Step 5: Commit** `"Loadout rules: any 4 of the five light weapons, validated, saved in settings"`.

### Task 5: Classes out, loadout in (character, harpoon, session)

**Files:**
- Modify: `Source/Pressure/PressureCharacter.h`, `Source/Pressure/Weapons/PressureCharacterWeapons.cpp`, `Source/Pressure/PressureCharacterItems.cpp:~255`
- Modify: `Source/Pressure/Weapons/PressureHarpoonComponent.cpp:250,331`
- Modify: `Source/Pressure/PressureShipSession.h`, `Source/Pressure/Combat/PressureRules.h` (delete `ClassBasic`)
- Modify: `Source/Pressure/Weapons/PressureLoadout.h/.cpp` (delete `EPressureClass`, `FPressureClassKit`, `Kit`)
- Modify: `Source/Pressure/Tests/PressureLoadoutTest.cpp` (delete `Pressure.Loadout.Kits` and `Pressure.Loadout.HarpoonPulls`)
- `Weapons/PressureStation.*` still references `EPressureClass`. In this task, delete the `ClassBay` branch and `BayClass` there so it compiles. Task 6 removes the bays from the map.

**Interfaces:**
- Consumes: Task 4's rules and settings; `UPressureArsenalComponent::ServerSetSlots`, `GetCurrent`, `RequestSlot`.
- Produces, on `APressureCharacter`:
  - `UFUNCTION(Server, Reliable) void ServerSetLoadout(const TArray<EPressureWeapon>& Weapons);` the server sanitizes with `FromArray`. If `CanApplyNow(combo bTree, combo Rank)`, it applies now. Otherwise it stores the change as pending.
  - `void SendSavedLoadout();` local owner only: reads `UPressureGameUserSettings::Get()->GetLoadout` and calls the RPC. Call it where `SyncLoadout()` was called (`PressureCharacterItems.cpp:~255`) and from the menu (Task 7).
  - `bool HasPendingLoadout() const;` the server-side flag. The client shows its own note (Task 7).
  - Private: `EPressureWeapon Loadout[4]` (default-initialized with `DefaultLoadout`), `EPressureWeapon PendingLoadout[4]`, `bool bPendingLoadout`.
  - `SetAdvanced(W)` builds slots as `Loadout[0..3], Intermediate0, Intermediate1, W`.
  - Applying calls `ServerSetSlots`, then `RequestSlot(FPressureLoadoutRules::KeepOrFirst(NewSlots, Arsenal->GetCurrent()))`.
- `Respawn()` passes `bPendingLoadout ? PendingLoadout : Loadout` to the fresh pawn, plus the grapple level, as it did with the class.
- `ServerRestoreLoadout(uint8 GrappleLevel)` loses its class parameter. `UPressureShipSession` loses `Class`. `SyncLoadout` keeps only the grapple level.
- Delete `SetLoadoutClass`, `GetLoadoutClass`, `LoadoutClass` (and its rep notify), `ApplyClassLook`, and the `PossessedBy` ship branch that set `EPressureClass::None`. `PossessedBy` calls `SetAdvanced(GetAdvanced())`. On `BeginPlay`, the grapple level is 1 (the old `None` kit), set where `SetLoadoutClass` used to apply it.
- Dash: delete the `OnRep_LoadoutClass` overrides, so the movement component's archetype values apply. The harpoon's pull branches are deleted; it always reels the owner in.

- [ ] **Step 1: Implement** the changes above. There are no new pure rules here (Task 4 covers the logic). The guard is the build plus the full test run.
- [ ] **Step 2: Build.** Expected: `Result: Succeeded`, and `grep -rn "EPressureClass\|LoadoutClass\|ClassBasic\|bHarpoonPulls" Source/Pressure` returns nothing.
- [ ] **Step 3: Test `Pressure`.** Expected: all pass.
- [ ] **Step 4: Check in game:** solo `-game`. Expected: keys 1-4 are Saw, Shotgun, Knives, Chain Whip, and key 5 is empty. Then do a two-window test (`C:\Users\Quinn\scripts\play-pressure.bat duo` pointed at this worktree, or the same command lines): the client also has the 4 weapons, and switching to slot 4 fires the Chain Whip on the server (hit a dummy). Record both checks in the commit message.
- [ ] **Step 5: Commit** `"One universal character: classes removed, slots 1-4 come from the player's loadout"`.

### Task 6: Arena without class bays

**Files:**
- Modify: `Source/Pressure/Weapons/PressureStation.h/.cpp` (remove the `ClassBay` enum value, if Task 5 left it)
- Modify: `Pressure/Scripts/build_test_arena.py` (remove the four `ClassBay` entries at ~473-476 and the `ClassBay` key in the station helper at ~308-310; keep `Locker`)
- Regenerate: `Pressure/Content/Maps/Lvl_TestArena.umap` and its `__ExternalActors__`

- [ ] **Step 1: Edit the script.** If removing the bays leaves a sign or floor marking for "CLASS BAYS", remove it too, or retitle it `ARMORY`.
- [ ] **Step 2: Rebuild the map:** `& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<uproject>" -run=pythonscript "-script=C:\Projects\FPS_Game-wt\loadout\Pressure\Scripts\build_test_arena.py" -unattended -nullrhi -nosplash`. Expected: the log shows the map saved, with no Python traceback.
- [ ] **Step 3: Build, then Test `Pressure`.** Then run `-game`. Expected: no class bays at spawn, the grapple locker still works with E, and there are no errors in `Pressure\Saved\Logs\Pressure.log` about missing stations.
- [ ] **Step 4: Commit** the script, the map and the external actor files: `"Arena: class bays removed"`.

### Task 7: LOADOUT tab

**Files:**
- Modify: `Source/Pressure/UI/PressureMenuWidget.h/.cpp`

**Interfaces:**
- Consumes: `UPressureGameUserSettings::GetLoadout/SetLoadout`, `FPressureLoadoutRules::NextChoice/CanApplyNow`, `APressureCharacter::SendSavedLoadout`, the owner's combo state (`GetCombo()->Get().bTree`, `.Rank`), `FPressureArsenalRules::Spec(W).Name`.
- Produces: tab index 5 `"LOADOUT"` after AUDIO, with handler `UFUNCTION() void OnTab5();`. Four buttons labelled `SLOT n   <WEAPON NAME>`, handlers `OnLoadoutSlot0..3`. A note line: `APPLIES ON RESPAWN` when the owner is in a combo at the time of the click, otherwise `EQUIPPED`.

- [ ] **Step 1: Implement.** Clicking slot *n*:
  1. sets `Loadout[n] = NextChoice(Loadout, n)`;
  2. calls `SetLoadout`;
  3. relabels the button;
  4. calls `SendSavedLoadout()` on the local pawn, if there is one;
  5. sets the note line.

  Style it with `UI/PressureMenuStyle.h` and the same row helpers the other tabs use. Make `pressure.MenuStartTab 5` open it, so it can be screenshotted.
- [ ] **Step 2: Build.** Then run `-game` with `-ExecCmds="pressure.MenuStartTab 5"`, open the menu with Esc, and click slot 4 twice. Expected: the label goes Chain Whip → Flame Arm → Chain Whip. After closing the menu at rank D, key 4 fires the weapon the tab showed. Quit and relaunch: the tab shows the saved pick.
- [ ] **Step 3: Test `Pressure`.** Expected: all pass.
- [ ] **Step 4: Commit** `"LOADOUT menu tab: pick any 4 light weapons, saved"`.

### Task 8: Whole-branch check

- [ ] **Step 1: Test `Pressure`.** Expected: all pass, and the count includes the new tests from Tasks 1, 2 and 4.
- [ ] **Step 2: Run** `C:\Users\Quinn\scripts\package-pressure.ps1` with the `-Version` of your choice, **only if Quinn asks for a build**. Otherwise skip.
- [ ] **Step 3: Check in game, two windows (host + client):**
  1. each picks a different loadout, and each fires their own 4;
  2. during a combo (C, then a Saw hit), switching to an unlit weapon fires, and the HUD shows the lit frame on the suggested group;
  3. a loadout change mid-combo shows `APPLIES ON RESPAWN`, and after dying the new weapons are there.
- [ ] **Step 4:** Update `design/gdd/combo-system.md`, if present on the branch, with a short "Changed 2026-12-11 (Quinn)" note under Loadout and Combo flow that points at the spec. Commit `"Combo design: note the universal loadout changes"`.
