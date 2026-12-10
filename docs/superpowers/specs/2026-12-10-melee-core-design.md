# Melee core: design

Date: 2026-12-10. Status: **waiting for approval**.

## Intent

Combat like Dimenshot's "Early Access Trailer": melee does the damage, hits feel heavy, and playing
with style heals you. No dropped or scavenged weapons. This replaces the STAGGER system (Plan.md §5)
and the rule that HEAT must be high before you can fight.

This is step 1 of 3. Step 2: parry (freeze + green flash). Step 3: throw a weapon and grapple to it.

## Approaches

- **A. Core first (picked by the user).** Damage, death, healing, a practice enemy. Parry and throw later.
- B. Feel first. Effects on the current dummy. Quick, but nothing takes damage.
- C. Everything at once. Nothing to playtest until late.

## What you get

- **Attacks hurt, by combo.** Health is 100. Full damage is right 35, left 35, overhead 50, yoyo 35,
  and you only get it at 100% combo. Below that it falls off exponentially:
  `damage = full x 0.05 x 20^combo`, where combo runs 0 to 1.

  | Combo | Rank starts | Right punch | Overhead |
  |---|---|---|---|
  | 0% | D | 2 | 3 |
  | 15% | C | 3 | 4 |
  | 37% | B | 5 | 8 |
  | 63% | A | 12 | 17 |
  | 100% | S | 35 | 50 |

  Combo % is the chain's value out of the 600 needed for S. The variety rule still caps it: a capped
  chain stops just short of the next rank's %, so punching on the spot stays in D. The meter shows
  the %. Reach stays as now (punch 260, yoyo 450), in a 60° cone, and not through walls. Quicker or
  slower classes scale damage so damage per second matches.
- **Hits feel heavy.** A 0.08 s freeze of your own arms and camera, a red spray of shards, a hit
  marker, and hit and kill sounds (made by the existing sound script).
- **Others see you punch.** The same punch clip plays on your body for other players.
- **Death and respawn.** At 0 health you drop, then respawn after 3 s at a spawn point with the same
  class and items. Your combo resets.
- **Style heals.** Each hit that damages heals you a share of that damage by rank:
  D 0%, C 16%, B 36%, A 60%, S 100%. The meter shows `HEAL +N%` and stacks repeats as `NAME x2`.
- **Practice enemy.** The ship's training dummy gets 100 health and swings at you every 2.5 s for 20,
  after a clear 0.6 s wind-up (parry will use it). It gets back up 3 s after you kill it.

## Constraints

- The server decides damage, healing, death and rank. The owner's screen only predicts the feel.
- The freeze is local. Never slow the world clock: it would freeze every player.
- No map or build-script changes: the arena is being redesigned separately. The dummy is upgraded in
  code where it already stands.
- Movement tuning and the class dash table stay as they are.

## Not in this step

Parry, throw and grapple, new weapons (katana, axe, claws), teams, third-person yoyo, ragdoll polish.
Anti-goal: picking up enemies' weapons.

## For the builder

- `FPressureCombo` (PressureCombo.h) lives in the HUD today. Run it on the character, on server and
  owner, so heals come from the server's rank; the HUD reads it.
- `AttackPressed` / `StrikeDummy` are local only. Add a server request that checks rate, range, cone
  and line of sight, then `ApplyDamage` (`TakeDamage` already lowers Health).
- Respawn through `RestartPlayer`, so it works under both the match and the ship game modes.
- The dummy needs replicated health and swing state (stations are not replicated today).
- Remove the placeholder STAGGER readout in the HUD, and note in Plan.md §5 that it is superseded.
- Tests: damage, heal-by-rank and death rules as `Pressure.*` unit tests; one headless host + client
  run where one player kills the other and the victim respawns.

## My calls (change any)

1. All numbers above, including the damage curve (the user asked for exponential, with D and C doing
   almost none). The trailer only let me read 0%, 16% and 36% for healing; 60% and 100% are mine,
   as is what the percentage applies to.
2. No teams yet, so every player can hurt every other player in a match.
3. Players cannot hurt each other on the ship; only the dummy fights there.
4. Yoyo ammo and reload stay.
5. A hit that lands still builds combo even when it barely hurts.
6. The dummy has no combo: its swing is a flat 20.
