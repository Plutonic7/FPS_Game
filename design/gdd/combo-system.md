# PRESSURE: combo system (design)

Status: APPROVED for build stages 1-3; stages 4-7 need their own review; decisions on the parried axe, trick choices and head start came after (Game Studios, 2026-12-11; see `reviews/combo-system-review-log.md`). Decided with Declan in a planning chat. Nothing here is built.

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
| 4-5 intermediate | Hand Cannon, Super Shotgun, Nailgun (fires bursts), Rocket Arm, Axe (thrown, returns), Coin | Every 5 S combos earns one pick, offered at your next death |
| 6 advanced | Railcannon, Greatsword (thrown) | Found in the map. Dropped where you die, for anyone to take; picking up another also drops the old one |

- Shoto on V (replaces the punch) and Grapple on Q are always available and use no slot.
- Intermediate picks fill empty slots first, then replace one **[P]**. S combos accumulate across deaths for the match **[P]**.
- Advanced pickup spots refill after a delay, swapping takes a key press, and everything resets at match end **[P]**.

### Combo flow

1. Movement fills the bar from D to C: 15 points per second spent wall running, sliding or grappling **[P]**.
2. At C your first hit on an enemy is the **opening hit**.
3. Weapons then light up in alternating groups: basic (1-3), then heavier (4-6). If no heavier weapon is carried and ready, the shoto and grapple light instead.
4. Points fill the bar, and landed hits guarantee it: a combo of 13-15 hits, depending on its tree, always reaches S (see Formulas). The hit that ranks you up, by either route, counts as that rank's choice **[P]**.
5. During a combo only lit weapons can be used. Grapple movement and parry are never locked. The grapple counts as a combo step only when lit. A **grapple step** is a grapple that latches while the last enemy you damaged is within 15 m and in sight; it deals no damage but counts as a landed hit **[P]**. The grapple's cooldown clears whenever it lights **[P]**.
6. A missed shot does not change what is lit. Weapons lock only from the opening hit onward **[P]**. If no lit weapon is usable, every ready weapon lights **[P]**.
6a. One trigger pull, swing or burst is at most one hit and one damage event, however many pellets or nails land **[P]**. Exception: two parried coins are one hit but two damage events **[P]**.
7. The combo belongs to the attacker, not to a target: switching enemies keeps it.
8. Rank only goes up. The meter never steps down.
9. A combo ends when its timer (which starts at the opening hit) runs out, when its S finisher fires, or on death. It then resets to D.
10. If it ends at B or A without reaching S, a weaker finisher fires on the last enemy damaged **[P: target]**, with its type set by the opening hit. Ending at C gives nothing. Death gives nothing.
11. If a combo reached at least B **[P]**, all weapon cooldowns and charges are restored when it ends.

Typical route, in Declan's own example: basic, advanced, basic (B), advanced, basic (A), advanced (S). It shows the rhythm of lit weapons, not the rank at each hit: an advanced hit ranks up at once, so with advanced weapons S can take about 5 hits. This is accepted because advanced weapons have long cooldowns, which must stay long.

### Paths and finishers

A finisher is built from three choices:

| Choice | Decides |
|---|---|
| Opening hit | Element |
| Hit that reaches A | Shape |
| Hit that reaches S | Payoff: any weapon = ultimate attack, shoto = massive heal, grapple = boost for your next S |

- At A, a grapple step also needs that enemy near your crosshair (within 15 degrees **[P]**), so an escape grapple does not pick the boost.
- On the S step the shoto and grapple always light, and basic weapons also light if nothing heavier is ready, so all three payoffs are always selectable **[P]**. The S step is the whole of rank A.
- Once your tree has begun, a trick's free rank-up also makes that rank's choice (element or shape), using the attack that performed the trick **[P: which attack]**.
- **Head start:** a perfect parry (or other trick) before your opening hit raises your starting rank but does not begin the tree. The tree begins with your own first hit, which is the opening hit and sets the element. A head start expires after 10 s without that hit, shown by a draining line on the meter; the combo then resets to D with no finisher.
- If a parry or trick takes you to S, the payoff is the ultimate. If the hit that reaches S kills, the ultimate has no target and does nothing, but cooldowns still restore **[P]**.
- Every path shows a short description as it builds, and each finisher has a one-word name. There are hundreds of paths. The names and effects are not written yet.
- Elements **[P]**, except bleed, heal and boost: Saw bleed, Hand Cannon armour break, Shotgun knockback, Super Shotgun stun, Nailgun slow, Rocket burn, Railcannon mark, shoto heal, Knives poison. Chain Whip, Flame Arm, Greatsword and Axe have none yet.
- **Advanced branches:** an advanced hit that makes a choice (element, shape or payoff) opens a branch that no other weapon reaches, with its own names and effects. Starting names **[P]**:

| Advanced hit as | Railcannon | Greatsword |
|---|---|---|
| Element (opening hit) | VERDICT | REQUIEM |
| Shape (reaches A) | LANCE | CLEAVE |
| Ultimate (reaches S) | SMITE | GUILLOTINE |

- The Saw route's headline ultimate: the bleed erupts into a large fire.
- Special named sequences (example: Bash, Shotgun, Super Shotgun, Hand Cannon, Shotgun) may be hand-made on top **[P]**.
- **Ultimate:** instant kill on the main target after a wind-up under 1 s **[P]**. The only escape is a dash started during the wind-up, of any length **[P]**; it cannot be parried. The target gets a clear sound and visual warning **[P]**. Spreading effects damage others heavily but do not instantly kill them **[P]**.
- **Next-S boost:** switches on when you next reach S, only one can be held, death loses it, enemies can see you carry it **[P]**.

### Kills

- At rank A or S a player can kill normally.
- Below A, damage cannot take a target under 1 health.
- Exception: a hard trick (below) with its kill switch on can kill at C or B.
- Damage uses the attacker's rank when its source was created; a weak finisher uses the rank the combo ended at **[P]**.

### Parry

- V does one thing per press, in this order: parry an incoming enemy shot, smack your returning axe, parry your hovering coin, swing the shoto **[P]**.
- Hitting your own axe or coin is not a parry: no parry score, perfect parry or timer refill from it **[P]**. A normal parry's score and refill pay on reflecting; the perfect-parry trick pays when the returned shot hits **[P]**.
- Only travelling projectiles can be parried (rockets, nails, saw blades, knives, the axe). Instant-hit weapons cannot.
- The prompt appears left of and below the crosshair, lasts under 1 s, and only when there is time to react. A burst gets one prompt.
- Success reflects the shot, adds score and refills the combo timer. It is not a sequence step. Missing has no extra penalty.
- **Perfect parry** (within 0.1 s): large score, one rank up, and its returned shot can kill at C or B.
- A parried shot can be parried back. Each return is faster and burns more visibly, homes gently toward its target, and ends on a wall. Speed has a ceiling.
- **Homing marker:** thin angled brackets above, below and beside an enemy show who a homing attack will hit. They appear on the sender as soon as the parry prompt does, stay while the shot flies, and tighten as it closes in **[P]**. Other homing attacks use the same marker. They do not show through walls **[P]**.

### Axe

- Thrown forward, it flies out and returns to you. Only one can be out **[P]**. During a combo, throwing it needs it to be lit **[P]**.
- Swinging the shoto (V) at your returning axe fires it forward again, much faster. This is never locked by the lit rule and shows the parry prompt **[P]**.
- **One smack per throw.** A smacked axe cannot be smacked again; it comes back to be caught.
- The smacked axe homes gently on the enemy nearest your crosshair **[P: which enemy]**, shown by the homing marker as it returns to you.
- A smacked axe that hits an enemy **counts as a combo hit**: toward the meter and the 13-15, as an intermediate hit with the trick bonus, whatever is lit **[P]**. Repeats follow the trick halving. No automatic rank jump and no kill below A **[P]**. Speed has a ceiling **[P]**.
- If that hit reaches S, it unlocks a finisher only the smacked axe can give: **CYCLONE** **[P: name]**, an ultimate attack with the same dash-only escape. The axe spins in orbit around the target, then lands one final heavy strike.
- Enemies can parry the axe like any other flying attack. A parried axe flies back to you; you can parry it in turn (a parry, not a smack), and if you do not, it still ends up back with you **[P: damage and catch]**.

### Coin

- Using it flicks a coin into the air in front of you. By itself it does no damage.
- **Shoot it** midair: the coin launches at the target **much faster**, with subtle homing and the homing marker. It is the quick, single option; parrying sends two slower coins.
- **Parry it** with the shoto (V): two coins launch instead, each at reduced damage (60% of a shot coin **[P]**).
- **Hover:** the flicked coin stays on the middle left of your screen wherever you move or look. It slows slightly as it falls, giving you time to choose, and expires after 1 s. If you do nothing you catch it again: the attack resets and no charge is spent. Nothing else slows down.
- Because the coin moves with your view you cannot aim at it: while it hovers, fire shoots it and V parries it **[P]**.
- Shooting or parrying your own coin is never locked by the lit rule. A coin that hits counts as one combo hit (two coins are still one), with the trick bonus and trick repeat halving; no rank jump and no kill below A **[P]**.
- Limited charges (3 **[P]**).

### Tricks

| Trick | Reward | Kill switch (start) |
|---|---|---|
| Perfect parry | Large score, +1 rank | On |
| Shoot your own rocket in midair into an enemy | Large score, +1 rank | On |
| Shoot your own thrown greatsword in midair | Large score, +1 rank | Off |

A trick pays only if it hits an enemy. The rank jump and kill apply once per combo for each trick **[P]**. Whether a trick keeps its kill switch depends on how reliably players land it.

### Screen and sound

- Meter in the top right, in from the corner, tilted rising to the right: big coloured title, bar with the heal or boost amount, then a feed, newest on top, tilted with the meter and without a background box. Each attack has one line per combo with a counter, such as `NAIL HITS (X5)` after a full five-nail burst and `(X10)` after two; the counter counts every nail or pellet that lands in a hit that counts. Each new one ticks it up, pops it and moves it to the top, even if other attacks came between **[P]**. The counter is display only: a whole burst or blast is still one hit toward the 13-15 and one damage event. Ordinary lines are white; tricks and special moves are orange. The whole meter stays on screen and noticeable in peripheral vision; nothing overlaps it.
- All text uses the PressureTech font.
- On a rank up the new word slams into the old one and shatters it (about 0.25 s). The title shakes harder as rank grows.
- **Finisher word build:** in the PressureTech font, like all combo text, including every letter, the crashing word and the shattered pieces; at A, the title spot spells out the finisher word one letter at a time, in order, as the bar fills (the path name moves to a smaller line under it **[P]**). On reaching S the finished word crashes into the same spot and the finisher goes off. The letters spell the ultimate for your element and shape; if the S hit picks heal, boost, SMITE, GUILLOTINE, CYCLONE or another special finisher, that word smashes through the letters instead **[P]**. A combo that ends at A shatters the unfinished letters as the weak finisher fires **[P]**.
- Lit weapon slots at the bottom get a subtle electric aura noticeable in peripheral vision, fading as time runs out, coloured by tier **[P]**.
- New segmented health bar: 7 blocks of 50, damage trail, green heal fill, red pulse under 25% **[P]**.
- **Enemy health bar:** when you can see an enemy within range (25 m **[P]**), a wide bar appears at the top centre, labelled with that player's name, and tracks their health in real time, with a pale trail on fresh damage. It needs line of sight and hides when they leave range or cover. With several in view it shows the one nearest your crosshair, but while your homing attack is flying it follows the bracketed target **[P]**. It shows health only: no rank or other combo information. It stays clear of the combo meter.
- One reduce-motion and reduce-flashing setting covers shake, aura, word shatter, letter build, word crash, feed pop, bracket tightening, rally fire, health pulse and finisher effects (brackets stay visible); no more than three flashes a second **[P]**.
- Lit state and tier never rely on colour alone, and the next lit slots also show to the right of the crosshair **[P]**. Trick lines carry a symbol as well as orange, and a draining timer line sits under the meter bar **[P]**.
- Feedback for: pressing a locked or empty weapon, damage held at 1 health, timer cut by a hit, combo ended, weak finisher, cooldowns restored **[P]**.
- Controller **[P]**: one button cycles lit weapons, dedicated parry/shoto and grapple buttons, all remappable.

## Formulas

### Health and damage

All characters have 350 health **[P: all]**.

| Attacker rank | D | C | B | A | S |
|---|---|---|---|---|---|
| Damage per hit **[P]** | 1 | 2 | 8 | 30 | ultimate kills |

Damage grows about 4x per rank. Weapons vary around these values (not yet defined).

`if rank < A and not (killTrick and rank >= C): health = max(1, health - damage)` else `health = health - damage`.

### Score **[P]**

`points = 10 * tier * difficulty * repeat * volley`

- `volley = 1 + (landed / fired) * 0.5^r` for weapons that fire several nails or pellets at once, with `r` = 1 at C, 2 at B, 3 at A **[P]**; every other weapon is 1. A full burst or blast is worth +50% at C, +25% at B, +12.5% at A. Extra shots add score only: not damage, and not hits toward the 13-15. Once the bar is full the rank goes up and the rest is lost.

- `tier`: basic 1 (including the shoto), intermediate 2, advanced 6 **[P]** (an advanced hit's first use fills any bar, so it ranks you up at once). A grapple step scores as tier 1 **[P]**.
- A normal parry adds 25% of the current bar; a trick adds 50% on top of its rank jump **[P]**.
- `difficulty = min(3, 1 + sum of bonuses)`: you wall running, sliding or grappling +0.5; target airborne +0.5; long range (20 m or more **[P]**) +0.5; different attack from your last +0.5; trick +1.0.
- `repeat = max(0.5, 1 / (1 + times this attack already used since the last rank up))`. This is for attacks.
- Repeated movement **[P]**: the same movement again in one combo (including D) earns 100%, 50%, then 25% from there on.
- Repeated tricks and parries, rallies included **[P]**: the same one again in one combo scores 100%, 50%, 25% and keeps halving, with no floor and no reset on rank up.
- Bar size per step: D to C 45, C to B 50, B to A 60, A to S 75. Overflow does not carry over. A bar fills when points are equal to or above its size, and the opening hit counts as a different attack.
- **Hit guarantee:** rank also goes up when the combo's landed hits, counting the opening hit, reach the marks below, whatever the points. The tree is set by the opening hit; which tree gets which length is **[P]**. Points and rank-jump tricks can get there sooner, never later. A mark sets a minimum rank: it never adds a rank on top of one that points already gave **[P]**.

| Tree (opening hit) | B at hit | A at hit | S at hit |
|---|---|---|---|
| Basic **[P]** | 4 | 9 | 15 |
| Intermediate **[P]** | 4 | 9 | 14 |
| Advanced **[P]** | 4 | 8 | 13 |

- Damage dealt along a 15-hit route: 4 x 2 + 5 x 8 + 6 x 30 = 228 of 350 health (the hit that ranks up deals the old rank's damage).

### Timer **[P]**

There is no timer before the opening hit: D and C progress earned by movement is kept until you die; a head start from a trick lasts 10 s. From the opening hit it is 3.3 s, refilled by each hit, shortened by 1.0 s when you take a hit, at most once per second. Grapple steps refill it; burn, bleed and poison ticks do not.

## Edge Cases

- No heavier weapon carried or ready: shoto and grapple light in that spot.
- Charged weapon empty: it does not light.
- Nailgun burst: counts as one hit if at least 2 of 5 nails land; with fewer there is no damage and no points **[P]**.
- A second enemy attacks mid-combo: you can only use lit weapons, plus parry and grapple movement.
- Weak finisher and burns obey the 1-health floor below A.
- Parry prompt and shoto swing share V: the prompt wins.
- A target with no dash charge left cannot escape an ultimate.
- Network lag: the 0.1 s perfect parry is judged from what the parrying player saw, with server checks.
- Training dummy shows the same numbers; its rank does not carry into a match.

## Dependencies

- **Server-side combo state.** Today the combo (`FPressureCombo`) and meter (`FPressureStyleMeter`) live on the HUD, and the server trusts the client's style rank in `ServerFire`. Rank must be server-authoritative before it can drive damage, healing, kills or unlocks.
- **Arsenal (PR #12, `doom/arsenal`).** This changes it: 6 earned slots instead of all 7 carried, greatsword in slot 6 instead of F for everyone, ranged Saw, burst Nailgun. Quinn agreed (2026-12-10). Later changes here (350 health, rank-based damage) were made after that.
- **Grapple:** today it is an item some loadouts lack, with a 6 s cooldown. It must be given to everyone and its cooldown cleared when it lights.
- **Not in the game yet:** teams (needed for 3v3 "enemy" rules; allies take no damage and give no points **[P]**), per-player server state that survives respawn, and lag compensation for parry and midair shots.
- **Existing code to close first:** `ServerPressureDamage` lets any client heal itself.
- **For the technical design (server):** a volley ID and resolve time for multi-projectile hits, the server's own hit order, a server window for the coin choice, and server-chosen homing targets and axe-smack judging.
- **Build order:** teams and player state; server combo and damage floor; lit locking with prediction; loadout and shoto; parry; rallies and midair tricks; finishers, unlocks and pickups. Test each at 50, 100 and 150 ms with a playing host.
- **New work:** the Coin, the Axe, Throwing Knives, Chain Whip, Flame Arm, shoto, parry and reflect, shootable rockets and greatsword, map pickups, death-screen weapon pick, health bar, meter rebuild.
- **Plan.md** conflicts: STAGGER combat, SS team combos and identical base stats are not covered here.

## Tuning Knobs

S combos per intermediate pick (5); damage per rank; health (350); tier and difficulty multipliers; bar sizes; timer and hit penalty; parry prompt length and perfect window; rally speed step and ceiling; kill switch per trick; wind-up length; pickup respawn delay.

## Acceptance Criteria

1. A C-rank hit, a C-rank burn and a weak finisher from a combo ending at B, each dealing more than the target's remaining health, all leave the target at 1.
2. a) A combo whose timer reaches zero shows rank D. b) Ending by timer at B or A fires exactly one weak finisher. c) Ending at C fires none.
3. After the opening hit, pressing an unlit weapon does not fire it; parry and grapple movement still work.
4. From A with 74 of 75 bar points, with starting gear and again with a full loadout, a weapon hit, a shoto hit and a grapple step give ultimate, heal and boost.
4a. At A, a grapple with the last enemy outside 15 degrees of the crosshair picks nothing.
4b. A second shoto swing at an already smacked axe does not relaunch it.
5. After a combo of at least B ends, every carried weapon has full charges and no cooldown.
6. A death with 4 S combos offers no pick; the death after the 5th offers one; with that pick taken, a death at 6 offers none.
7. An advanced weapon drops where its owner dies and can be picked up by anyone.
8. With the server's record at C, a client claiming S deals 2 damage and fires no finisher; a parry claimed for a shot the server never gave a parry window does not reflect it.
9. All combo text renders in PressureTech.
10. With reduce-motion on, none of the effects it lists animates, and nothing flashes more than three times a second.
11. With score points forced to zero, S is reached on exactly hit 15 (basic tree), 14 (intermediate) or 13 (advanced); with points on, never later.
12. A dash started during the wind-up avoids the ultimate; parrying does not.
13. After the opening hit an idle combo ends after 3.3 s, while an idle player at C before it stays at C; two hits taken within one second shorten it by 1.0 s, not 2.0.
14. At C, B or A, an advanced weapon's first hit since the last rank up raises the rank once, and that choice shows its advanced branch name.

## Later (on the radar, not in the first build)

- **Custom finisher per branch:** reaching S performs a finisher unique to that path, combining all the weapons used to build the combo into one large attack (for example, a CYCLONE route). Deferred because each one needs its own code. Until then finishers are assembled from element, shape and payoff, and the combo should keep a record of every weapon used so this can be added.

## Open questions

- Can a hit start a combo from D, or only movement?
- What does the next-S boost actually increase, and by how much?
- How big are the massive heal and the two weak finishers?
- Is 5 S combos per pick reachable in one match? Declan keeps 5; heavier weapons shorten the route (an intermediate alternated with basics reaches S in about 10 hits; one advanced hit saves 2 to 5, depending on the rank it lands at).
- Is it fair that BRACE, with one dash charge, often cannot escape an ultimate?
