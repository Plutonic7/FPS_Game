# Playtest pass (2026-12-11)

One pull request with the changes the user asked for in one planning session. Everything was approved in conversation as it came up.

## Changes

| # | Change | Where |
|---|---|---|
| 1 | Movement fills the combo meter at D: double jump 0.5 s, dash and mantle 1 s, wall bounce 1.5 s, slide-hop 2 s of wall-run value (15 points/s); the same move again pays 100/50/25%. Speed above 1000 pays up to the full rate at 1600 (horizontal only). | `FPressureRules` (`BurstSeconds`, `MomentumFraction`), `UPressureComboComponent::OnMoveEvent`/`ServerTick`, `UPressureMovementComponent::OnMoveEvent` |
| 2 | Feed words for every move (DOUBLE JUMP, DASH, MANTLE, WALL BOUNCE, SLIDE HOP, MOMENTUM, plus WALL RUN / SLIDE / GRAPPLE on start), shown at D and C only. | `ShowsMoveWords`, `ClientFeed` |
| 3 | Bunny hop on a slope no longer traps you while jump is held: the hop drops any velocity into the slope. Cause confirmed in engine code (any walkable hit counts as a landing, even while rising); not reproduced by a human. | `HopVelocity`, `ProcessLanded` |
| 4 | E on a dummy toggles its blades (start OFF), replicated, with a label. | `APressureTarget`, `ServerToggleDummy` |
| 5 | Meter title: no rank letter; the word's first letter is 1.4x and white. | `PressureHUDCombat.cpp` |
| 6 | Feed rows fade and shrink toward the bottom; a row that falls off slides down and fades. | `FeedOut`, `DrawRow` |
| 7 | Wall-run prompt: `< WALL RUN` / `WALL RUN >` with a closeness bar, shown when airborne, fast enough, high enough and close to a runnable wall (3x latch distance). | `CouldWallRunSoon` |
| 8 | Menu sounds: soft tick on hover, firmer click on press (buttons, checkboxes, slider grab). | `PressureMenuStyle::UiSound` |
| 9 | Parry window 0.8 s -> 0.5 s; the parry bar no longer resets when the shot slows (time-to-hit counts the coming slow-down). | `ParryPrompt`, `SecondsToReach` |
| 10 | Parry sounds: soft tick (parry), "ear candy" chime + thump (perfect parry, rises one major-scale step per perfect parry in a row, up to 5). Rank-up sounds are warm and quiet, one per rank; S plays a finisher sound; they duck under a perfect parry. | `MulticastParried`, `S_*` in `generate_movement_sounds.py` |
| 11 | Double-jump air cloud: 7 translucent puffs, 0.35 s; Reduce motion keeps them still. | `APressureAirPuff`, `M_AirPuff` |
| 12 | Health-loss marker is dark red, holds 1 s and drains at 150/s (player and enemy bars). | `TrailColor`, `TrailHold`, `TrailDrain` |
| 13 | Weapon pullout: the held block swings up from low and right over 0.2 s (ease out), also on spawn. Reduce motion: the old grow. | `PulloutOffset`, `PulloutPitch` |
| 14 | Rough Blender blockouts for the 14 weapons that had no file (two flat materials, no textures). Not used in game. | `ArtSource/Weapons/build_weapon_blockouts.py` |

## Not done / limits
- No human playtest. HUD changes (title, feed, trail colour, wall-run prompt) and all sounds were not seen or heard; tune the constants after playing.
- Other players see the pullout as the old grow, not the swing.
- No automated test for the dummy toggle (needs a world); no test that other players see the air cloud.
- Sounds are generated placeholders (see `generate_movement_sounds.py`).
