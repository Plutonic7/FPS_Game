# PRESSURE: combo system (design)

Status: IN REVIEW. Revisions applied, not re-reviewed (Game Studios full review, 2026-12-10; see `reviews/combo-system-review-log.md`). Decided with Declan in a planning chat. Nothing here is built.

Values marked **[P]** are proposals that nobody has confirmed. All numbers are starting values for playtests.

## Overview

Movement starts a combo. Hitting enemies with the weapons that light up climbs it from D through C, B and A to S, and S pays out a finisher chosen by the route taken: an instant kill, a large heal, or a boost saved for the next S. Damage grows steeply with rank, so the combo is the fight, not a score on top of it. This is for PvP (3v3).

## Player Fantasy

You are a movement fighter who writes your own kill in real time. The game keeps telling you what you can do next, each upgrade slams onto the screen, and the finisher you reach is one you steered toward. Combos must feel very smooth: no dropped chain because of an animation, no menu to memorise.

## Detailed Rules

### Loadout

| Slots | Weapons | How you get them |
|---|---|---|
| 1-3 basic | Saw (fires blades, one per press), Shotgun, and one of Throwing Knives (VESPER), Chain Whip (LOOM) **[P]** or Flame Arm (BRACE) **[P]** | At spawn, set by character |
| 4-5 intermediate | Hand Cannon, Super Shotgun, Nailgun (fires bursts), Rocket Arm | Every 5 S combos earns one pick, offered at your next death |
| 6 advanced | Railcannon, Greatsword (thrown) | Found in the map. Dropped where you die, for anyone to take; picking up another also drops the old one |

- Shoto on V (replaces the punch) and Grapple on Q are always available and use no slot.
- Intermediate picks fill empty slots first, then replace one **[P]**. S combos accumulate across deaths for the match **[P]**.
- Advanced pickup spots refill after a delay, swapping takes a key press, and everything resets at match end **[P]**.

### Combo flow

1. Movement fills the bar from D to C.
2. At C your first hit on an enemy is the **opening hit**.
3. Weapons then light up in alternating groups: basic (1-3), then heavier (4-6). If no heavier weapon is carried and ready, the shoto and grapple light instead.
4. Points fill the bar. The hit that fills it ranks you up and counts as that rank's choice **[P]**.
5. During a combo only lit weapons can be used. Grapple movement and parry are never locked. The grapple counts as a combo step only when lit.
6. A missed shot does not change what is lit. Weapons lock only from the opening hit onward **[P]**. If no lit weapon is usable, every ready weapon lights **[P]**.
6a. One trigger pull, swing or burst is one hit and one damage event, however many pellets or nails land **[P]**.
7. The combo belongs to the attacker, not to a target: switching enemies keeps it.
8. Rank only goes up. The meter never steps down.
9. A combo ends when its timer runs out, when its S finisher fires, or on death. It then resets to D.
10. If it ends at B or A without reaching S, a weaker finisher fires on the last enemy damaged **[P: target]**, with its type set by the opening hit. Ending at C gives nothing. Death gives nothing.
11. If a combo reached at least B **[P]**, all weapon cooldowns and charges are restored when it ends.

Typical route, in Declan's own example: basic, advanced, basic (B), advanced, basic (A), advanced (S). It is a rhythm, not a fixed hit count.

### Paths and finishers

A finisher is built from three choices:

| Choice | Decides |
|---|---|
| Opening hit | Element |
| Hit that reaches A | Shape |
| Hit that reaches S | Payoff: any weapon = ultimate attack, shoto = massive heal, grapple = boost for your next S |

- On the S step the shoto and grapple always light, and basic weapons also light if nothing heavier is ready, so all three payoffs are always selectable **[P]**.
- Every path shows a short description as it builds, and each finisher has a one-word name. There are hundreds of paths. The names and effects are not written yet.
- Elements **[P]**, except bleed, heal and boost: Saw bleed, Hand Cannon armour break, Shotgun knockback, Super Shotgun stun, Nailgun slow, Rocket burn, Railcannon mark, shoto heal, Knives poison. Chain Whip, Flame Arm and Greatsword have none yet.
- The Saw route's headline ultimate: the bleed erupts into a large fire.
- Special named sequences (example: Bash, Shotgun, Super Shotgun, Hand Cannon, Shotgun) may be hand-made on top **[P]**.
- **Ultimate:** instant kill on the main target after a wind-up under 1 s **[P]**. The only escape is dashing out of it; it cannot be parried. The target gets a clear sound and visual warning **[P]**. Spreading effects damage others heavily but do not instantly kill them **[P]**.
- **Next-S boost:** switches on when you next reach S, only one can be held, death loses it, enemies can see you carry it **[P]**.

### Kills

- At rank A or S a player can kill normally.
- Below A, damage cannot take a target under 1 health.
- Exception: a hard trick (below) with its kill switch on can kill at C or B.

### Parry

- V parries while the parry prompt is showing, and swings the shoto otherwise **[P]**.
- Only travelling projectiles can be parried (rockets, nails, saw blades, knives). Instant-hit weapons cannot.
- The prompt appears left of and below the crosshair, lasts under 1 s, and only when there is time to react. A burst gets one prompt.
- Success reflects the shot, adds score and refills the combo timer. It is not a sequence step. Missing has no extra penalty.
- **Perfect parry** (within 0.1 s): large score, one rank up, and its returned shot can kill at C or B.
- A parried shot can be parried back. Each return is faster and burns more visibly, homes gently toward its target, and ends on a wall. Speed has a ceiling.

### Tricks

| Trick | Reward | Kill switch (start) |
|---|---|---|
| Perfect parry | Large score, +1 rank | On |
| Shoot your own rocket in midair into an enemy | Large score, +1 rank | On |
| Shoot your own thrown greatsword in midair | Large score, +1 rank | Off |

A trick pays only if it hits an enemy. The rank jump and kill apply once per combo for each trick **[P]**. Whether a trick keeps its kill switch depends on how reliably players land it.

### Screen and sound

- Meter in the top right, in from the corner, tilted rising to the right: big coloured title, bar with the heal or boost amount, then a feed with repeats collapsed.
- All text uses the PressureTech font.
- On a rank up the new word slams into the old one and shatters it (about 0.25 s). The title shakes harder as rank grows.
- Lit weapon slots at the bottom get a subtle electric aura noticeable in peripheral vision, fading as time runs out, coloured by tier **[P]**.
- New segmented health bar: 7 blocks of 50, damage trail, green heal fill, red pulse under 25% **[P]**.
- One reduce-motion and reduce-flashing setting covers shake, aura, word shatter, rally fire, health pulse and finisher effects; no more than three flashes a second **[P]**.
- Lit state and tier never rely on colour alone, and the next lit slots also show beside the crosshair **[P]**.
- Feedback for: pressing a locked or empty weapon, damage held at 1 health, timer cut by a hit, combo ended, weak finisher, cooldowns restored **[P]**.
- Controller **[P]**: one button cycles lit weapons, dedicated parry/shoto and grapple buttons, all remappable.

## Formulas

### Health and damage

All characters have 350 health **[P: all]**.

| Attacker rank | D | C | B | A | S |
|---|---|---|---|---|---|
| Damage per hit **[P]** | 1 | 2 | 8 | 30 | ultimate kills |

Damage grows about 4x per rank. Weapons vary around these values (not yet defined).

`if rank < A and not killTrick: health = max(1, health - damage)` else `health = health - damage`.

### Score **[P]**

`points = 10 * tier * difficulty * repeat`

- `tier`: basic 1 (including the shoto), intermediate 2, advanced 3. Grapple scores as movement.
- A normal parry adds 25% of the current bar; a trick adds 50% on top of its rank jump **[P]**.
- `difficulty = min(3, 1 + sum of bonuses)`: you wall running, sliding or grappling +0.5; target airborne +0.5; long range +0.5; different attack from your last +0.5; trick +1.0.
- `repeat = max(0.5, 1 / (1 + times this attack already used since the last rank up))`.
- Bar size per step: D to C 45, C to B 50, B to A 60, A to S 75. Overflow does not carry over.
- Target: about 15 landed hits from the opening hit to S. With starting weapons, alternating three basics with the shoto at difficulty 1.5, that is 4 hits to B, 5 more to A and 6 more to S. Better movement and heavier weapons get there sooner.
- Damage dealt along that route: 4 x 2 + 5 x 8 + 6 x 30 = 228 of 350 health (the hit that ranks up deals the old rank's damage).

### Timer **[P]**

3.3 s, refilled by each hit, shortened by 1.0 s when you take a hit, at most once per second.

## Edge Cases

- No heavier weapon carried or ready: shoto and grapple light in that spot.
- Charged weapon empty: it does not light.
- Nailgun burst: counts as one hit if at least 2 of 5 nails land **[P]**.
- A second enemy attacks mid-combo: you can only use lit weapons, plus parry and grapple movement.
- Weak finisher and burns obey the 1-health floor below A.
- Parry prompt and shoto swing share V: the prompt wins.
- A target with no dash charge left cannot escape an ultimate.
- Network lag: the 0.1 s perfect parry is judged from what the parrying player saw, with server checks.
- Training dummy shows the same numbers; its rank does not carry into a match.

## Dependencies

- **Server-side combo state.** Today the combo (`FPressureCombo`) and meter (`FPressureStyleMeter`) live on the HUD, and the server trusts the client's style rank in `ServerFire`. Rank must be server-authoritative before it can drive damage, healing, kills or unlocks.
- **Arsenal (PR #12, `doom/arsenal`).** This changes it: 6 earned slots instead of all 7 carried, greatsword in slot 6 instead of F for everyone, ranged Saw, burst Nailgun. Quinn agreed (2026-12-10). Later changes here (350 health, rank-based damage) were made after that.
- **Not in the game yet:** teams (needed for 3v3 "enemy" rules), per-player server state that survives respawn, and lag compensation for parry and midair shots.
- **Existing code to close first:** `ServerPressureDamage` lets any client heal itself.
- **Build order:** teams and player state; server combo and damage floor; lit locking with prediction; loadout and shoto; parry; rallies and midair tricks; finishers, unlocks and pickups. Test each at 50, 100 and 150 ms with a playing host.
- **New work:** Throwing Knives, Chain Whip, Flame Arm, shoto, parry and reflect, shootable rockets and greatsword, map pickups, death-screen weapon pick, health bar, meter rebuild.
- **Plan.md** conflicts: STAGGER combat, SS team combos and identical base stats are not covered here.

## Tuning Knobs

S combos per intermediate pick (5); damage per rank; health (350); tier and difficulty multipliers; bar sizes; timer and hit penalty; parry prompt length and perfect window; rally speed step and ceiling; kill switch per trick; wind-up length; pickup respawn delay.

## Acceptance Criteria

1. With a rank below A and no kill trick, no damage source reduces another player under 1 health.
2. A combo that times out shows rank D next; at B or A the weak finisher fires once, at C nothing.
3. During a combo, pressing an unlit weapon does not fire it; parry and grapple movement still work.
4. From A with the bar nearly full, with starting gear and again with a full loadout, a weapon, shoto and grapple hit give ultimate, heal and boost.
5. After a combo of at least B ends, every carried weapon has full charges and no cooldown.
6. The fifth S combo offers one intermediate pick at the next death, and only then.
7. An advanced weapon drops where its owner dies and can be picked up by anyone.
8. The server rejects a rank or parry claimed by a client that its own record does not support.
9. All combo text renders in PressureTech.
10. With shake and aura turned off, neither animates.
11. Alternating the three basics with the shoto at difficulty 1.5, with no hits taken, the 15th landed hit reaches S and the 14th does not.
12. Dashing clear during the wind-up avoids the ultimate; parrying does not.

## Open questions

- Can a hit start a combo from D, or only movement?
- What does the next-S boost actually increase, and by how much?
- How big are the massive heal and the two weak finishers?
- Does a +1 rank trick count as that rank's element or shape choice?
- Is 5 S combos per pick reachable in one match? At about 15 hits per S that is about 75 landed hits for the first pick, likely more than a match allows.
- How far must a dash carry you to escape an ultimate, and what about a character with one dash charge (BRACE)?
