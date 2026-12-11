# PRESSURE: built-in arsenal and Flesh & Iron bodies (design)

Status: draft for Quinn's approval, 2026-12-10. Decided with Quinn in the coordinator Claudian session. Mockups: `.superpowers/brainstorm/mockups/character-direction-v2.html` (local, not committed).

## Intent

PRESSURE is becoming a fast, gory DOOM / ULTRAKILL-style **player-versus-player** shooter (Quinn, 2026-12-10). Round 1 (PR #10) gave it a test arena and an ULTRAKILL-style HUD; there are still **no guns**. This design covers the arsenal and the characters that carry it.

Quinn's core idea: the fighters are **modified, robotic humans whose weapons are built into their bodies**. Switching weapons physically transforms the arm. The look reads like ULTRAKILL's characters (clean, readable outlines, low-poly) but in DOOM's dark, brutal mood.

## Goals

- A shared arsenal of **7 arm weapons** on number keys 1-7, plus two always-available moves outside the slots: the **Zweihander harpoon** (F) and the **Grapple** (Q, existing).
- Every arm weapon is a **module in the right arm** with a stowed and a deployed state, and a visible transformation between them, in first person (your arm) and third person (what opponents see).
- One body per class (VESPER, LOOM, BRACE) in the **Flesh & Iron** style, built on the existing mannequin skeleton so animations, first-person arms and networking keep working.
- Power weapons use limited charges refilled by aggression, which feeds the existing style meter.

## Non-goals (this design)

- Weapon variants or upgrade levels for the new arm weapons (the HUD's "V1" slot stays for later).
- Gibbing or dismemberment on kill (later; this design has blood splatter only).
- Balancing to final numbers. Starting values are the builder's; Quinn tunes by playtest.
- Enemy AI or single-player. It's PvP.
- Hand-sculpted art. Bodies may be replaced by hand-made ones later (approach C below).

## Anti-goals (failure even if it "works")

- Gore that turns into visual noise: you can't tell friend from foe or which class you're looking at in a fast fight.
- A transformation so slow it makes weapon-switching combos feel sluggish (ULTRAKILL switches are near-instant).
- A harpoon that's a guaranteed hit with no counterplay.
- Models that break the existing animations, the head-bone camera, or networked movement.

## Constraints (from the project)

- UE 5.8 C++. Movement is a networked `UPressureMovementComponent` (custom saved-move flags; `FLAG_Custom_0..3` are **all used**: hop, slide, dash, grapple). New predicted movement state (the harpoon reel) needs another way to sync: a timed state in `FSavedMove_Pressure` (as the dash timer and grapple state are) instead of a new flag.
- The grapple pull (`UpdateGrapple`, `FGrappleState`) already pulls the player toward a point; the harpoon reel reuses it with a **moving target** (the victim).
- Health: `APressureCharacter::Health/MaxHealth` (100, replicated) and `TakeDamage` already exist. Melee today is `StrikeDummy` (dummies only).
- HUD hooks from round 1: `APressureHUD::ShowHitMarker(bKill)`, `AddStyleBonus(Name, Points, bHighlight)`; the style meter is the pure `FPressureStyleMeter`.
- Items and classes: `EPressureItem {Grapple, Yoyo}`, `EPressureClass {Vesper, Loom, Brace}` with kits in `PressureLoadout.cpp`. **The Yoyo is retired** by this design, so `EPressureItem`, the Loom kit, the yoyo workshop station in the arena and `A_YoyoThrow` change.
- Body: Epic's mannequin (`SKM_Manny_Simple`) with the camera riding its head bone; the first-person arms are the same skeleton.
- Art pipeline: Blender 5.3 (installed) with the **Blender MCP** for live work (add-on server on port 9876; `claude mcp add blender uvx blender-mcp`, user scope). Every final asset is also reproducible from a script in `Pressure/ArtSource/` (as the Grapple and Yoyo are, `ArtSource/Weapons/build_weapons.py`) and imported by a `Scripts/import_*.py` commandlet.
- Retro look: low poly, small textures (roughly 128-256 px) with **nearest-neighbour filtering**, limited palette. Detail lives in silhouettes and painted textures, not polygon count.

## Approaches considered

**Where weapons live.** A: one built-in signature weapon per class, the rest held. B: **every weapon built in; switching transforms the arm (chosen)**. C: built-in only with no pickups. Quinn chose B, with at least 7 carried at once.

**Arsenal per class.** Shared / shared core plus a signature / separate per class. **Shared (chosen):** classes differ by body and stats only.

**Ammo.** A: DOOM ammo and pickups. B: ULTRAKILL cooldowns and heat. **C: mix (chosen):** basic weapons unlimited; power weapons have limited charges refilled by dealing damage and style kills.

**Sword.** A: harpoon that reels you in plus an automatic kick (chosen). B: throw, then close in yourself. C: extending lance you vault off. Then, with the sword on the back: slot 1, or **its own key (chosen)**.

**Slot 1 weapon.** **Saw-Arm (chosen)** / Flame Arm / Chain Whip.

**How the bodies get made.** **A: rebuild on the mannequin (chosen):** scripts and live Blender work bolt iron parts onto its bones, reshape per class, low-res flesh textures, reduce polygons; this keeps the skeleton. B: AI text-to-3D then cleanup (paid accounts, licences, messy topology, inconsistent style). C: hand-modeled by Quinn or Declan (best art, most human time; still possible later per body).

**How Claude works in Blender.** Live through the Blender MCP so Quinn can watch and steer, **plus** a saved `.blend` and rebuild script for every final asset (so it can be regenerated and parallelised).

## The arsenal (decided)

| Key | Weapon | Behaviour | Ammo | Arm transformation |
|---|---|---|---|---|
| F | **Zweihander harpoon** | Spine throws the greatsword over the shoulder on a cable; on a player hit it sticks and **reels you to them**; arriving triggers an **automatic kick** (bonus damage, knockback on them, launches you up and back). A miss retracts it with a short cooldown. The target can **dash to snap the cable**. Usable while holding any arm weapon. | cooldown | stowed **strapped across the back**, with the cable spool bolted into the spine |
| Q | **Grapple** (existing) | unchanged | recharge | left wrist (existing) |
| 1 | **Saw-Arm** | close-range grinding melee. A **saw kill refills all power-weapon charges** | unlimited | forearm splits, saw blade unfolds |
| 2 | **Hand Cannon** | precise piercing shot, rewards headshots | unlimited | palm folds back, barrel rises from the wrist |
| 3 | **Shotgun** | close-range spread | unlimited | forearm opens like a jaw |
| 4 | **Super Shotgun** | huge double blast, slow reload | **charges** | both forearm halves become barrels |
| 5 | **Nailgun** | fast stream of projectiles | unlimited | drum spins out of the elbow |
| 6 | **Rocket Arm** | splash damage, rocket jumps | **charges** | lower arm becomes a launcher tube |
| 7 | **Railcannon** | charged long-range shot, long cooldown | **charges** | arm locks straight, rails along both sides |

Mouse wheel cycles slots. The Zweihander looks like Dark Souls' **Zweihander**: long straight blade, wide crossguard, parrying hooks on the ricasso, worn and bloodied steel.

## The bodies (decided)

Direction **Flesh & Iron**, made **more detailed, gory and evil** (Quinn): flayed muscle, stitched skin, iron bolted into bone, nail crowns, red furnace light from inside.

- **VESPER** (fast, 3 dashes): wiry, half-flayed, ribs wired shut, iron jaw with nail teeth, crown of nails, two red eyes.
- **LOOM** (balanced): cables threaded through the skin, hooks in the flesh, iron cage over a skinless face, glowing core where the heart was.
- **BRACE** (heavy, 1 dash): huge, iron plates nailed into the meat, spiked shoulders, welded mask, belly furnace grille that glows when hurt or firing.
- All three: the Zweihander on the back; arm modules in the right arm; grapple in the left wrist.

Shared look rules (proposed, Quinn hasn't objected): flesh dark red-brown (never bright); iron black-grey; bone, teeth and nails off-white for crisp detail; glow furnace red on eyes, chest core and weapon vents. **Teams by glow color** (one team red, the other e.g. sickly green). Blood and stitches are painted into textures, not modeled.

## Build order

1. **Weapon system** (C++): slots and switching, the 7 weapons' behaviour with placeholder (cube) visuals, charges and refills, harpoon and kick (plus Loom's pull variant), blood splatter, hit markers and style bonuses, replication. Unit tests for the pure rules (charges, harpoon state), as the style meter has.
2. **Weapon modules** (Blender, live plus script): each module's stowed and deployed models and the transformation animation, in first and third person; the Zweihander and back mount.
3. **Bodies** (Blender, live plus script): VESPER, LOOM, BRACE on the mannequin skeleton, with team glow material parameters.

Parts 2 and 3 can overlap once part 1 fixes the attachment points (sockets) the modules mount to.

## Left to the builder (with defaults)

- All damage, range, fire-rate, cooldown and charge numbers. Start from ULTRAKILL-fast time-to-kill and tune by playtest.
- Hit detection: server-authoritative. Hitscan for the Hand Cannon, Shotgun, Super Shotgun and Railcannon; projectiles for the Nailgun and Rocket. No lag-compensation rewind in the first pass.
- Switch and transform time: about 0.15-0.25 s, and firing allowed before the animation fully ends, if that feels better.
- Socket layout on the mannequin (right forearm, back mount, spine spool) and how the first-person arm shows the transformation.
- Arena changes: replace the yoyo workshop station; add things to shoot (the range targets take damage).

## Class identities (decided)

- **VESPER**: speed. 3 dash charges, short quick dash, fast punches (existing kit).
- **BRACE**: weight. 1 dash charge, long heavy dash, slow heavy punches (existing kit).
- **LOOM**: **the Puller** (Quinn, 2026-12-10). Loom's harpoon reverses: on a hit it **pulls the victim to Loom** instead of reeling Loom in. The victim arrives in front of Loom briefly staggered (a punish window), and Loom doesn't launch off. The dash-to-snap counter still applies. This replaces Loom's Yoyo kit. Exact pull speed and stagger time are tuning.

## Gore in play (decided)

- **Blood splatter** (Quinn, 2026-12-10): hits spray blood (a short particle burst at the impact point, scaled by damage), and blood decals land on nearby walls and floors. Low-res, dark red, matching the retro textures. Kills spray more.
- **Gibs are a later step**, after the bodies exist (they need chunk models per class). Not in this design.
