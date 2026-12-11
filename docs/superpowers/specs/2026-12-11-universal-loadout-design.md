# Universal character, chosen loadout, freer combos (design)

Status: decided with Quinn, 2026-12-11. Changes parts of the combo design (`design/gdd/combo-system.md`, PR #13) and the arsenal built in #12 and #14.

## Intent

Quinn playtested the combo build and wants:

1. **No classes.** One universal character. Players choose their own weapons instead of getting them from a class.
2. **Four starting weapons** instead of three.
3. **No combo lock.** You are never forced to use the next weapon in the combo.
4. **Combos slightly harder to charge, and slower to decay.**

Why, as far as Quinn said: the class system and the forced weapon order take choice away from the player. The skill should be in how you fight, not in which suit you picked or which weapon the game allows next.

## Goals

- Every player has the same body and movement: 2 dashes at the standard dash speed and length, the standard punch speed, and a grapple at level 1.
- Each player picks **any 4 of the five light weapons**: Saw, Shotgun, Knives, Chain Whip, Flame Arm. No duplicates.
- The pick lives in a new **LOADOUT** tab in the Esc menu and is saved with the other settings.
- Every carried weapon can fire at any time during a combo.
- Lit weapons still exist as advice and pay a bonus when you follow them.

## Non-goals

- New weapons. The four starters come from the five light weapons that already exist.
- Changes to how heavy weapons are earned (every 5 S combos, or the arena rack) or to the slot 6 map pickups (Railcannon, Greatsword).
- Changes to finishers, parry, tricks or the damage-by-rank table.
- Body art. The suit colors go away; there is no new character look in this round.

## Anti-goals (would make this a failure even if it works)

- A loadout picked in the menu that the server silently ignores, or that differs between what the HUD shows and what fires.
- Following the lit weapons stops being worth anything, so the combo loses its rhythm entirely.
- A client that sends a made-up loadout (heavy weapons in starter slots, duplicates) gets it.

## Approaches considered

**Where players pick:** (A) a LOADOUT tab in the Esc menu, (B) weapon racks at spawn that replace the class bays, (C) a pick on the death screen. **Quinn chose A**: it is saved between sessions, works on any map, and needs no map changes. B can be added later on top, writing to the same saved loadout.

**Which weapons can be picked:** (1) Saw and Shotgun fixed plus 2 of the other three, (2) any 4 of the five light weapons, (3) any 4 from light and heavy weapons together. **Quinn chose 2.**

## Decisions

### Slots: 6 become 7

| Slot (key) | Holds | Source |
|---|---|---|
| 1-4 | The 4 light weapons from your loadout, in the order you picked them | Loadout |
| 5-6 | Earned heavy weapons (`Intermediate0/1`) | Unchanged: every 5 S combos, or the arena rack |
| 7 | Advanced map pickup | Unchanged |

- `FPressureArsenalRules::NumSlots` = 7. Add the `Weapon7` action, default key **Seven**, rebindable in CONTROLS like keys 1-6.
- The HUD weapon bar draws 7 slots.
- Anything that splits light from heavy by slot index ("slot < 3 is basic") becomes "slot < 4", or better, uses the weapon's tier.

### Loadout

- Saved in `UPressureGameUserSettings` as 4 weapons. **Default** (first launch, or an invalid saved value): Saw, Shotgun, Knives, Chain Whip.
- The LOADOUT tab is a sixth tab after AUDIO. It shows four rows, SLOT 1 to SLOT 4. Clicking a row cycles it through the light weapons, skipping any already in another slot. Each row shows the weapon's name (`FPressureWeaponSpec::Name`).
- The client sends its loadout to the server on spawn and whenever it changes (a server RPC, like today's `ServerRestoreLoadout`). The server **validates**: exactly 4, all light (tier 1, and not Shoto or Grapple), no duplicates. Anything invalid falls back to the default.
- **When a change applies:** immediately if you are not in a combo (no opening hit yet and rank D); otherwise on your next respawn. *(Builder's call; it replaces the "in the spawn area" idea, because the arena has no spawn area and "not in a combo" is the same intent: you can't swap weapons mid-fight.)* The tab shows "APPLIES ON RESPAWN" while a change is waiting.
- Respawn keeps the loadout, as classes did.
- **The server is the truth** *(builder's call)*. Slots are already replicated, so the HUD always shows what the server gave you. A waiting change is held on the server and applied at respawn. If the server rejects a loadout, the client's saved setting is overwritten with what the server applied, so the tab and the weapon bar never disagree.
- **Every game mode** uses the loadout *(builder's call)*. The ship maps are gone, so the ship-mode early return and the "first N seconds" request window in `ServerRestoreLoadout` don't apply to the loadout RPC, which can arrive at any time. The grapple-level restore keeps its own window.
- **Applying a loadout while holding a weapon it drops** *(builder's call)*: switch to slot 1. Light weapons have unlimited charges, so nothing carries over. Cooldowns are per weapon and stay as they were.
- **No migration** *(builder's call)*: the class was only stored in `UPressureShipSession`, a game-instance subsystem that isn't saved to disk. Old settings files without a loadout get the default, and without a `Weapon7` binding get Seven, the same way a missing binding defaults today.

### Classes removed

- Delete `EPressureClass`, `FPressureClassKit`, `FPressureLoadoutRules::Kit`, `ClassBasic`, `SetLoadoutClass`, `ApplyClassLook` and the suit materials lookup. `FPressureLoadoutRules` keeps only the punch chain.
- Movement uses the component's own defaults: 2 dash charges, standard `DashSpeed` and `DashDuration`. Punch rate 1.0.
- The harpoon never pulls the victim (Loom's pull goes away). It always reels you in.
- `UPressureShipSession` stops storing a class. The grapple level it stores stays.
- `APressureStation`'s `ClassBay` kind is removed, and `Scripts/build_test_arena.py` stops placing the four class bays. The Locker kind (grapple) stays. Rebuild `Lvl_TestArena`.

### Combo: no lock

- `UPressureComboComponent::CanUse` returns true for any carried weapon that is ready, whatever is lit. The switch and cycle code no longer skips unlit weapons. The grapple-step rule ("counts as a step only when lit") is unchanged.
- `FPressureComboState::Lit` still says which group is suggested. The HUD keeps the lit frame and chevron, but **unlit weapons are no longer greyed out or marked as locked**.
- **Lit bonus:** a hit with a lit weapon scores **x1.5** points. Unlit hits score normally. *(Builder's call on what counts:)* only after the opening hit (before it, everything is lit, so a bonus would be free), and never for the shoto or grapple. They are always lit as fallbacks and S-step payoffs, so a bonus on them would let you skip the weapons entirely.
- **What lights next follows what you actually used:** after a light hit, heavy weapons light; after a heavy hit (or a shoto/grapple step), light weapons light. *(Builder's call: today it alternates on every hit regardless, which only made sense while you could only fire what was lit.)* The existing fallbacks stay: if no heavy weapon is carried and ready, the shoto and grapple light instead, and at rank A (the S step) every payoff lights.

### Combo: harder to charge, slower to decay

- `BarSize` goes up by 20%: 45/50/60/75 becomes **54/60/72/90**.
- The landed-hit guarantee (`MarkRank`) needs **2 more hits at each threshold** (not cumulative). Today: B at 4, A at 8 (advanced opening) or 9, S at 13 (advanced), 14 (intermediate) or 15 (basic). New: **B at 6, A at 10 or 11, S at 15, 16 or 17.** *(Builder's call: without this, the bigger bars would barely matter, because the guarantee would rank you up first.)*
- `MovePointsPerSecond` (D to C through movement) stays at 15. Quinn asked about combos, and D to C is movement, not a combo.
- `ComboTime` (time from a hit before the combo ends) goes from 3.3 s to **4.5 s**.

## Tests

- Rules tests: `BarSize`, `MarkRank` and `ComboTime` values; a lit hit scores 1.5x an unlit one; the next lit group follows the tier of the last hit.
- Loadout validation: default, duplicates, a heavy weapon, the wrong count, out-of-range values.
- Settings test: `Weapon7` defaults to Seven and can be rebound.
- Remove the class tests in `PressureLoadoutTest.cpp`, and update `Pressure.Combo.Lit` (it checks the old lock).
- All `Pressure` tests pass, `-game` loads `Lvl_TestArena` with 4 starting weapons, and the LOADOUT tab changes what you carry.

## Left to the builder

- The look of the LOADOUT tab, within the existing menu style (`UI/PressureMenuStyle.h`).
- How the loadout is stored in the config (4 bytes, an array of names, and so on).
- The order of the work, provided every step builds.
