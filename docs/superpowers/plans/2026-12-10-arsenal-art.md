# Built-in Arsenal: Art (Arm Modules, Zweihander, Flesh & Iron Bodies) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make the retro Flesh & Iron bodies for VESPER, LOOM and BRACE, the Zweihander with its back mount and spine spool, and the 7 transforming arm modules, as game-ready assets at the paths the weapon system already loads.

**Architecture:** Built live in Blender 5.3 through the Blender MCP with Quinn watching and approving each piece; every approved asset is also saved as a `.blend` plus a rebuild script under `Pressure/ArtSource/Arsenal/` and imported by one headless commandlet. Bodies are rebuilt on Epic's mannequin skeleton (approach A) so all animations, the head-bone camera and networking keep working.

**Tech Stack:** Blender 5.3 (`C:\Program Files\Blender Foundation\Blender 5.3\blender.exe`) with the `blender` MCP (add-on server on 127.0.0.1:9876), FBX export, UE 5.8 Python commandlets, small C++ hookups.

**Spec:** `docs/superpowers/specs/2026-12-10-arsenal-and-bodies-design.md`. Mockups: `C:\Projects\FPS_Game\.superpowers\brainstorm\mockups\character-direction-v2.html`.

## Global Constraints

- Look: **Flesh & Iron**, detailed, gory, evil. Flesh dark red-brown (never bright); iron black-grey; bone, teeth and nails off-white; glow furnace red on eyes, chest core and weapon vents. Blood and stitches are **painted into textures**, not modeled.
- Retro: low poly (targets: body about 4-6k triangles, arm module about 600-1500, Zweihander about 400); textures 128 or 256 px, **nearest-neighbour (point) filtering, no mipmaps**, one texture atlas per asset.
- **Team glow:** every glowing surface uses one material parameter `GlowColor` (vector) on the master `M_Arsenal_Base`, default `#ff2a12`. The other team uses sickly green `#7dff3a`.
- VESPER: wiry, half-flayed, ribs wired shut, iron jaw with nail teeth, crown of nails, two red eyes. LOOM: cables threaded through the skin, hooks in the flesh, iron cage over a skinless face, glowing heart core. BRACE: huge, iron plates nailed into the meat, spiked shoulders, welded mask with the head sunk low, belly furnace grille.
- The **Zweihander** looks like Dark Souls' Zweihander: long straight blade, wide crossguard, parrying hooks on the ricasso, worn and bloodied steel. It's **stowed strapped across the back**, with a cable spool bolted into the spine.
- Arm modules live in the **right forearm** (grapple stays on the left wrist). Each has a stowed state (folded into the forearm) and a deployed state, with transformations: Saw (forearm splits, blade unfolds), Hand Cannon (palm folds back, barrel rises from the wrist), Shotgun (forearm opens like a jaw), Super Shotgun (both forearm halves become barrels), Nailgun (drum spins out of the elbow), Rocket Arm (lower arm becomes a tube), Railcannon (arm locks straight, rails along both sides).
- Asset paths the weapon system loads (do not rename): `/Game/Pressure/Arsenal/<Enum>/SK_<Enum>`, `A_<Enum>_Deploy` (0.2 s), `A_<Enum>_Fire`, with `<Enum>` in `Saw, HandCannon, Shotgun, SuperShotgun, Nailgun, RocketArm, Railcannon`. Sockets on the mannequin skeleton: `arm_module_r` (on `lowerarm_r`), `back_blade` and `spine_spool` (on `spine_05`).
- Bodies use the existing mannequin skeleton (`SK_Mannequin`) unchanged: same bone names and rest pose.
- Nothing is final until Quinn approves it in the live Blender session. After approval: save the `.blend`, write the rebuild script, export and import.
- Never open the Unreal GUI editor while Quinn's is open; import headless. Worktree `C:\Projects\FPS_Game-wt\arsenal`, branch `doom/arsenal`.

## Review Focus

1. **A body breaks an existing animation** (slide lean, crouch, mantle, punches, first-person arms): skinning must follow the mannequin weights; check every existing clip. Pinned in Task 4, Step 4.
2. **The first-person camera clips into the new head or jaw:** the camera rides the head bone; geometry in front of the eyes must stay outside the near plane. Pinned in Task 4, Step 4.
3. **Unreadable at range or in the dark:** at 30 m in `Lvl_TestArena`, the class must be clear from the outline, and the team from the glow. Pinned in Task 4, Step 5.
4. **Point filtering lost on import** (textures turn blurry): the import script must set `TF_Nearest` and no mips. Pinned in Task 1, Step 3.
5. **A module deploy animation longer than the switch time** makes switching feel sluggish: `A_<Enum>_Deploy` is at most 0.2 s. Pinned in Task 3, Step 3.

---

### Task 1: Pipeline: skeleton sockets, master material, import script

**Files:** Create `Pressure/ArtSource/Arsenal/README.md` (conventions, palette hex values, the Blender export settings), `Pressure/ArtSource/Arsenal/common.py` (shared Blender helpers: palette, pixel-texture painter, FBX export with UE axis settings), `Pressure/Scripts/import_arsenal_assets.py`.
**Interfaces:** Produces `M_Arsenal_Base` at `/Game/Pressure/Arsenal/Materials` (inputs: `BaseTex` with point filtering, `GlowMask` = the texture's alpha, `GlowColor`, `GlowStrength`) and the three sockets on `SK_Mannequin`. `import_arsenal_assets.py` imports every FBX under `ArtSource/Arsenal/Export/` to its `/Game/Pressure/Arsenal/...` path, sets textures to `TF_Nearest` / `NoMipmaps`, assigns material instances, and is idempotent (re-running updates in place).
- [ ] **Step 1:** Confirm the Blender MCP answers (list scene objects). If not: Blender's add-on sidebar → start the server; the session must have been started after `claude mcp add blender`.
- [ ] **Step 2:** Export the mannequin with the existing `Scripts/export_mannequin.py` (it needs `-RenderOffscreen`, not `-nullrhi`), then open it in Blender as the base.
- [ ] **Step 3:** Write the import script; run it headless on a test cube with a 16 px checker texture. Expected: the asset imports, its texture shows `Filter: Nearest`, no mips, and the sockets exist on `SK_Mannequin`.
- [ ] **Step 4:** Add `/Game/Pressure/Arsenal` to `DirectoriesToAlwaysCook`. Commit "Arsenal art pipeline".

### Task 2: Zweihander, back mount and spine spool (live with Quinn)

**Files:** `ArtSource/Arsenal/Zweihander/zweihander.blend`, `build_zweihander.py`; exports `SM_Zweihander`, `SM_BackMount`, `SM_SpineSpool` to `/Game/Pressure/Arsenal/Zweihander/`.
- [ ] **Step 1:** Model live; show Quinn viewport screenshots from front, side and over-the-shoulder (as seen strapped to a body), plus a first-person view of it flying on its cable.
- [ ] **Step 2:** Iterate until Quinn approves. **Step 3:** save the `.blend`, write `build_zweihander.py` (rebuilds the same result headless: `blender -b --factory-startup --python build_zweihander.py`), export, import. **Step 4:** Commit "Zweihander and back mount".

### Task 3: The 7 arm modules (live with Quinn, one at a time, in slot order)

**Files:** per weapon `<Enum>`: `ArtSource/Arsenal/<Enum>/<enum>.blend`, `build_<enum>.py`; exports `SK_<Enum>` (a small rig: forearm root plus the moving parts), `A_<Enum>_Deploy`, `A_<Enum>_Fire`.
- [ ] **Step 1:** For each weapon: model stowed and deployed on the mannequin's right forearm, rig the moving parts, animate deploy (at most 0.2 s, snappy ease-out) and fire (recoil, under 0.15 s). Show Quinn the stowed state, the deployed state and the deploy animation as a screenshot sequence (first person and third person).
- [ ] **Step 2:** Iterate until approved, then save, script, export, import (as in Task 2).
- [ ] **Step 3:** In `-game`, switch to the weapon: the module appears and deploys within the switch time. Check the deploy length in the import log. Commit per weapon: "Arm module: <Enum>".

### Task 4: Flesh & Iron bodies (live with Quinn): VESPER, LOOM, BRACE

**Files:** per class: `ArtSource/Arsenal/Bodies/<class>.blend`, `build_<class>_body.py`; exports `SK_Body_<Class>` (on `SK_Mannequin`) to `/Game/Pressure/Arsenal/Bodies/`.
- [ ] **Step 1:** Per class: reshape the mannequin within the skeleton (vertex edits only, no bone changes): VESPER thinner, BRACE bulkier, LOOM in between. Add iron parts (rigidly weighted to their bone), paint the 256 px flesh/iron/bone texture with the glow mask in alpha, and decimate to the triangle target. Show Quinn front, back and three-quarter views, plus a 30 m silhouette check.
- [ ] **Step 2:** Iterate until approved; save, script, export, import.
- [ ] **Step 3:** Hook up in code (small C++): in `Weapons/PressureCharacterWeapons.cpp`, the class kit swaps the **skeletal mesh** to `SK_Body_<Class>` instead of only the suit material (`Suits` array); the first-person arms use the same mesh with the head and torso hidden (`HideBoneByName` on `neck_01` and the spine chain except the arms); `GlowColor` is set from the player's team (red for team 0, green for team 1; red when there are no teams).
- [ ] **Step 4:** Check every existing animation on each body in `-game` (idle, run, slide lean, crouch, mantle, punches, the inspect clips) and the first-person view: no camera clipping, no broken skinning. Fix the weights where it breaks.
- [ ] **Step 5:** Readability check in `Lvl_TestArena`: screenshots of all three classes at 10 m and 30 m, both team colors. The class must be identifiable from the outline alone. Commit "Flesh & Iron bodies".

## Execution split (Claudian sessions)

| Session | Model / effort | Tasks | Why |
|---|---|---|---|
| Blender art | opus / high, **new session** (so the Blender MCP tools load), with Quinn watching | 1, 2, 3, 4 (Steps 1-2 of each) | Design judgment, live with Quinn; one Blender instance, so one session |
| Art hookup | sonnet / medium | Task 1 Step 3 import script; Task 4 Steps 3-5 | Mechanical C++ and import work, checked against the rules above |

The art plan can start **in parallel with** the weapon system plan: they share only the paths and socket names fixed above. Task 3's in-game check needs weapon-system Task 2 to be committed first.
