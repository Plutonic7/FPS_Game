# Upgrade Inspect + Weapon Models Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Upgrading an item plays a one-time first-person inspect animation showing the new model; arms show only during inspect or when looking down; Blender-made grapple and yoyo models in 3 levels.

**Architecture:** Blender 5.3.1 headless scripts build meshes and key animations (FBX out). UE Python commandlet scripts import them. C++ on `APressureCharacter` owns item levels, mesh swapping, arms visibility and inspect playback; pure decision logic lives in a small static helper class so it is unit-testable.

**Tech Stack:** Blender 5.3.1 (bpy), UE 5.8 C++, UE Python commandlet, UE Automation tests.

**Spec:** `docs/superpowers/specs/2026-12-09-upgrade-inspect-and-weapon-models-design.md`

## Global Constraints
- Blender: `C:\Program Files\Blender Foundation\Blender 5.3\blender.exe -b --factory-startup --python <script>`.
- Source art: `Pressure/ArtSource/Weapons/<Item>/`; game assets: `/Game/Pressure/Weapons/<Item>/` (`SM_Grapple_L1..L3`, `SM_Yoyo_L1..L3`, `M_Weapon_*`); clips: `/Game/Pressure/Animations/A_Inspect_LeftHand`, `A_Inspect_RightHand` on `/Game/Characters/Mannequins/Meshes/SK_Mannequin`.
- < 5k tris per mesh; material slots body / trim / glow.
- Arms visible iff inspecting OR camera pitch < `ArmsLookDownPitch` (-55). Head (`neck_01`) and thighs hidden on the FP mesh when shown.
- Levels: grapple starts 1, yoyo starts 0 (not owned); max 3; debug F6/F7 wrap 3 -> 1 (not shipping).
- Inspect cancels on grapple fire, dash, mantle. Owner-only cosmetics; levels replicate.
- Stage only this work's files (another session edits HUD/controller/map files).

## Review Focus
- Upgrade during an inspect: restarts the clip, mesh is the new level -> test `Inspect.RestartOnUpgrade` (logic helper).
- Looking down mid-inspect then up after it ends: arms hide only when both conditions are false -> test `Arms.VisibilityTruthTable`.
- Yoyo at level 0: no mesh, no right-hand inspect until granted -> test `Items.YoyoStartsUnowned`.
- Simulated proxies: never play the inspect or show FP arms (owner-only) -> guarded by `IsLocallyControlled()`.
- Camera jump at clip start/end -> manual gym check (clip first/last frame = ABP idle pose).

---

### Task 1: Weapon models in Blender + import
**Files:** Create `Pressure/ArtSource/Weapons/build_weapons.py` (bpy; writes `.blend` + one FBX per level + a render PNG per level), `Pressure/Scripts/import_weapon_assets.py` (UE commandlet: FBX -> static meshes + flat materials).
- [ ] Step 1: test `Pressure/ArtSource/Weapons/tests/check_weapon_fbx.py` (runs in Blender): each of the 6 FBX loads, has 1 mesh, tris < 5000, material slots exactly {body, trim, glow}. Run -> FAIL (files missing).
- [ ] Step 2: write `build_weapons.py`, run it -> FBX + PNGs exist; re-run check -> PASS.
- [ ] Step 3: import with commandlet -> log lists 6 `SM_*` assets. Commit.

### Task 2: Inspect animations
**Files:** Create `Pressure/Scripts/export_mannequin.py` (UE commandlet, SKM_Manny_Simple -> FBX), `Pressure/ArtSource/Animations/build_inspect_anims.py` (bpy), `Pressure/Scripts/import_inspect_anims.py`.
- [ ] Step 1: check script (Blender): each clip FBX has an action of 1.8-2.4 s; first and last frame bone rotations equal the rest/idle pose within 0.5 deg; `hand_l` (or `hand_r`) world Z rises > 25 cm mid-clip; `head` rotation change <= 5 deg. Run -> FAIL.
- [ ] Step 2: export mannequin, build clips -> check PASS.
- [ ] Step 3: import onto `SK_Mannequin` -> 2 AnimSequence assets. Commit.

### Task 3: Character code
**Files:** Create `Pressure/Source/Pressure/PressureItems.h/.cpp` (`EPressureItem`, `FPressureItemRules` static helpers), `Tests/PressureItemsTest.cpp`; modify `PressureCharacter.h/.cpp`, `PressurePlayerController.*` only if needed for F6/F7 (prefer binding raw keys in the character's `SetupPlayerInputComponent` under `#if !UE_BUILD_SHIPPING`).
**Interfaces (produces):**
- `enum class EPressureItem : uint8 { Grapple, Yoyo, Count };`
- `FPressureItemRules::StartLevel(EPressureItem) -> int32` (Grapple 1, Yoyo 0); `MaxLevel = 3`; `NextDebugLevel(int32 Current) -> int32` (0->1, 1->2, 2->3, 3->1); `ShouldShowArms(bool bInspecting, float PitchDeg, float Threshold) -> bool`; `InspectHand(EPressureItem) -> EPressureHand { Left, Right }`.
- `APressureCharacter::ApplyItemUpgrade(EPressureItem Item, int32 NewLevel)` (BlueprintCallable; server-authoritative via `ServerApplyItemUpgrade`), replicated `ItemLevels` (`TArray<uint8>`, OnRep -> refresh meshes + play inspect locally if owner).
- [ ] Step 1: tests in `PressureItemsTest.cpp` for every helper (incl. Review Focus truth table, yoyo unowned, debug wrap). Build -> FAIL (missing).
- [ ] Step 2: implement helpers -> tests PASS.
- [ ] Step 3: character wiring (meshes on `lowerarm_l`/`hand_r` sockets, visibility, inspect play/cancel, F6/F7). Build -> PASS; full `Pressure.*` suite green. Commit.

### Task 4: Docs + vault notes
- [ ] Vault `60 Projects/Pressure/Weapons/Grapple Launcher.md`, `Twin Orbit Yoyo.md` with renders; Pressure.md log; README controls (F6/F7). Commit repo docs.
