This is a summary and plan of the Pressure game. Every number below is a starting baseline to tune in playtests. Where this update conflicts with older sections of the plan (3v3 teams, STAGGER, HEAT/RESERVE, SS ranks, two-phase reactor/payload rules, and the S Words Tree), this section takes priority.

Development follows a strict priority order:
1. Core gameplay, weapons, combos and maps come first.
2. Readability and telegraph requirements follow.
3. Bot behaviour is one of the last implementation steps.
4. Parked ideas stay low priority until the core game is ready for them.

Theme & Art Direction

Pressure pairs Victorian Gothic church metalwork with heavy-industry reactor machinery. Combat is framed as a competitive stage performance, without ever breaking combat readability.

- Materials and details: pointed arches, trefoil cutouts, rose-window motifs and selective worn gold inlay, over riveted blackened steel, chipped silver edges, oxblood leather wraps, mechanical pressure gauges and thin vermilion ember seams.
- Palette: Ground #1f1112, Panel #2b1819, Ivory #f1e7d8, Brass #d6a24c.
- Fighters: lacquered marionettes with articulated brass joints and blank masks. There are no visible strings, and the audience exists only as background audio.
- Weapons: stained-glass heraldic emblems represent weapon classes without relying on text. Each weapon has an unmistakable silhouette and a single moving focal highlight. Examples: the Kusarigama's gilded crescent spine and weighted ball, the Nailgun's coffin magazine with five brass studs, and the Railcannon's cathedral-spire rails around a glowing vermilion coil.
- Group colours: Light (#c8903a), Intermediate (#6e8fd6), Advanced (#e0583a) and Shoto/Grapple Utility (#22a596). They are checked for colour-blind readers and always paired with explicit labels.

Core Loop, Pressure & Pacing

Pressure is a reverse health bar. It fills from 0% toward elimination at 100%, and the kill goes to whoever lands the final point.

- Match format: 6-player free-for-all, first to 30 kills. The target is about 15 minutes, with a 25-minute hard cap.
- The loop: you build a combo from rank D through C, B and A to S using varied weapons and movement, then cast your ultimate.
- The ultimate: it deals 25% Pressure. A full solo combo pushes one victim to about 75% Pressure, past the hidden red finish threshold. So a landed ultimate reliably finishes them at 100%.
- Hit rate and reward: the target is an ~85% ultimate hit rate. Landing the kill grants a heal and a 25-second buff for the next fight.
- Match length comes from time per kill. An average cycle is about 60 seconds:
  - 5–10 s to find a fight and land an opener
  - 15–20 s from opening hit to S for an average player, or 8–10 s for a skilled player
  - a 6–8 s minimum, so victims always have time to react
- At that pace the match winner kills roughly every 30 seconds and finishes around the 15-minute mark. If playtests run long or short, adjust the 30-kill target first and leave the combo pace alone.

Combos, Meter & The Route Tree

Damage per hit is set by the attacker's combo rank, not the weapon. It scales up from D through C, B, A and S, so a full solo combo delivers roughly 75% Pressure.

- Meter: 350 points in total. The rank bars are 50 points at C (~2.5 hits), 80 at B (~4 hits) and 120 at A (~6 hits), so C is nearly instant and A is the real test. An ordinary good hit (a Light weapon after a weapon switch, while moving) scores 20 points.
- Meter gain: the base scales by weapon group (Light ×1, Intermediate ×2, Advanced ×6). Add +0.5 each for moving (wall run, slide or grapple), hitting an airborne target, fighting at 20 m+ range and switching weapons, capped at ×3. Hitting with a suggested (lit) weapon multiplies by ×1.5. Repeating the same weapon within a rank decays toward ×0.5.
- Hit-count guarantees: B by hit 6, A by hit 11 (10 for Advanced openers), and S by hit 15–17 (15 Advanced, 16 Intermediate, 17 Light).
- Timer: 4.5 seconds (about 3.8 s in ranked later). When it runs out you drop one rank instead of resetting completely. You land halfway along the lower bar, your hit count is pulled back, and you lose whatever the higher rank unlocked. Falling below A loses your parent. Falling to D keeps only the theme. An unused S drops to A and keeps its parent.
- Casting S always resets the combo to D.

Every combo follows a route through the Pressure Route Tree:

1. Movement (D) starts the combo.
2. Opening hit (C → B): the weapon that lands the opening hit sets the route's theme.
3. 2nd group = parent (A): the weapon group that carries you to A sets the parent.
4. 3rd group = cast (S): the weapon group you hold when you cast at S sets the ultimate attack style and the reward when it hits and kills.

Every weapon in the game opens its own path. With 20 opening weapons × 4 parents × 4 cast groups, there are 320 routes. Finishers are described by what they do, not by named words.

Weapons, Tools & Loadout

Loadouts have seven active weapon slots plus two always-carried utility tools. The full weapon pool unlocks across a player's first 5–10 hours. After that, progression is strictly cosmetic and nothing is for sale.

Slots 1–4 (Light) are free loadout choices: any 4 of the 7 Light weapons, with no duplicates. They're used to open and sustain combos.
- Assault Rifle: 100 m hitscan, 1.2° spread, 0.11 s interval. Each shot deals and charges about a third of a normal hit, so it sustains rather than bursts.
- Shotgun: 30 m hitscan cone, 10 pellets × 6°, 0.9 s interval. Rewards tight volleys and rocket redirects.
- Throwing Knives: left-hand kunai fan, 50 m/s parryable projectiles, 0.35 s interval. Scored as ranged at any range.
- Kusarigama: 5 m three-hit sickle-and-chain sweep, 0.28 s interval. The third hit doubles damage.
- Flame Arm: 5 m hitscan cone, 8 × 14°, 0.2 s interval.
- Lightning Gun: a held ~19 m beam that ticks 20 times a second. It counts as a combo hit once every 0.5 s.
- Trick Cleaver: a 2.5 m melee cleaver, 0.4 s interval. It transforms into a slower long form whose sweep hits 1.5× harder (0.8 s transform cooldown).

Slots 5–6 (Intermediate) are drafted before the match. You're offered 5 of the 8 at random and choose 2, which unlock when you reach your first S. They're kept within ±10% balance, so the choice reflects playstyle rather than raw power.
- Hand Cannon: 100 m zero-spread piercing ray, 2 s.
- Super Shotgun: 30 m hitscan cone, 20 pellets × 10°, 2 s.
- Nailgun: a 5-nail 60 m/s burst over 1.5°, 2 s. A normal strike needs 2+ nails.
- Rocket Arm: a 30 m/s rocket with a 3.5 m blast. Can self-launch at up to 9 m/s, and a hitscan shot redirects it for 1.5×.
- Axe: a 26 m/s returning blade, 2 s. Can be batted with V at 2.2× homing speed.
- Coin: a 2 s hover flick that gives you 1 s to click for a 90 m/s shot, or press V for two 30 m/s homing halves.
- Grenade Launcher: 22 m/s arcing grenades that bounce off walls and go off after 1.6 s, or at once on an enemy. 3 m blast, 2 s. Shooting your own grenade in the air sets it off early in a 1.5× wider blast.
- Stake Gun: a fast 70 m/s stake, 2 s. Knocks the victim back, and pins them for 0.7 s to a wall within 3 m behind them.

Slot 7 (Advanced) holds one advanced weapon. You get it as a map pickup (dropped on death), or earn it permanently at 10 ultimate kills so you can pick it when you respawn.
- Railcannon: a 200 m piercing ray with a 0.60 s charge, 6 s interval, one-charge pool.
- Greatsword: an 11 m dash cut at up to 27 m/s with vertical launch carry, 6 s.
- Reactor Orb: one charge with a 0.4 s wind-up, 6 s. Fires a slow 9 m/s orb that zaps up to 3 enemies within 7 m every 0.25 s, then bursts in a 4.5 m blast. Shooting your own orb sets it off in a wider blast.

Always carried:
- Shoto (V): 2.5 m parry, bat and coin split, plus a 3 s post-parry cut.
- Grapple (Q): 15 m tether and belt bounce.

Using Shoto or Grapple before reaching A unlocks the Grab ending and its 25% heal.

Ultimates & Buffs

Every S ultimate is decided by the route the combo took, as laid out in the Pressure Route Tree. Every weapon currently in the game opens its own path:

- Light: Assault Rifle, Shotgun, Throwing Knives, Kusarigama, Flame Arm, Lightning Gun, Trick Cleaver
- Intermediate: Hand Cannon, Super Shotgun, Nailgun, Rocket Arm, Axe, Coin, Grenade Launcher, Stake Gun
- Advanced: Railcannon, Greatsword, Reactor Orb
- Shoto / Grapple: Shoto, Grapple

There are four ultimate attack styles, set by the group you hold when you cast. All of them are unparryable, deal 25% Pressure, charge for at least their minimum window and fire automatically at 1.0 s.

- Lunge (cast holding Light): an 8 m dash in 0.3 s, 1.5 m wide. Charge 0.5–1.0 s. Dodge by sidestepping, or by jumping during the charge.
- Projectile (cast holding Intermediate): an unguided 1 m shot at 35 m/s, up to 40 m. Charge 0.5–1.0 s. Dodge by strafing or dashing sideways.
- Charged Beam (cast holding Advanced): an instant piercing beam up to 60 m with a visible target line. Charge 0.8–1.0 s. Dodge by breaking line of sight.
- Grab (cast holding Shoto / Grapple): a 15 m tether pull on Ultimate + V or Q. Charge 0.5–1.0 s. Dodge by dashing across the tether. Only available if Shoto or Grapple was used before reaching A.

Ultimate attack styles are subject to change.

When the ultimate hits and the enemy is killed, the cast group gives a positive buff:

- Light → Bloodrush + 15% heal. Bloodrush gives +5% speed per hit for 2 s, stacking to +15% and raising speed caps up to 11.5 m/s.
- Intermediate → Armour Protection + 15% heal. Armour Protection gives flat damage reduction per hit, which shuts down low-rank chip damage.
- Advanced → Mark + 15% heal. Mark puts visible threshold lines on the target's bar, and crossing a line triggers a bonus burst of Pressure.
- Shoto / Grapple → 25% heal, no buff. You trade the buff for the larger heal.

Other rules:
- A mostly-melee combo adds +10% to the heal, capped at 35% per S.
- Buffs last 25 seconds and don't stack. A new S kill replaces the current buff at full duration.
- A perfect parry against a buffed player strips their buff. The target is about 25% of buffs ending this way.
- Missing grants no buff, but keeps you at S for 5 seconds so normal hits can still finish anyone in the red.

Readability & Onboarding

Close range is where readability breaks down. How fast a player sweeps across a defender's view spikes at short distances. For example, 10 m/s of sideways movement sweeps about 115°/s at 5 m but about 57°/s at 10 m. For reference, the movement caps are:
- 3.25 m/s walk
- 4.5 m/s wall run
- 7.5 m/s dash
- 9 m/s air cap
- 9.8 m/s grapple
- 10 m/s slide
- 26–27 m/s homing and Greatsword bursts

Threat signals therefore must not rely on reading small details on a marionette's body:
- The crosshair changes shape when a target can be finished.
- Players at rank A or above have a whole-body glow, ember trails and buff auras.
- An imminent elimination triggers a rising-pitch steam whistle and an edge-of-screen marker.
- Each ultimate attack style has its own charge sound and telegraph.

Each player shows at most two visible layers at once. The target is for new players to read the signals correctly 80% of the time at 10 m.

Onboarding is built so every new player lands an S kill in their first match:
- a PvE introduction against dummies, with slow motion that fades out
- bot-filled first matches
- staged UI reveals, where parents and buffs first appear the moment a player reaches A
- skill-based matchmaking once the player base is big enough

Respawns grant about 2 seconds of protection, cancelled early if you attack, and place players far from active opponents.

Bot Behaviour (Late-Stage Priority)

Bots are deliberately one of the last steps, built after core gameplay, weapons, combos and maps are locked in. When implemented, bots fill empty match slots and carry new players through early matches at a deliberately readable pace:
- slower combo progression
- clearly telegraphed, parryable projectiles and attacks
- restrained movement, without advanced velocity chaining

This lets new players practise reading signals, parrying and finishing combos up to S.

Open Requirements, Parked Ideas & Playtest Metrics

Next up (open design requirements):
- A distinct audio and visual charge telegraph for each of the four ultimate attack styles, matched to weapon silhouettes and readability limits.
- A formal 10 m readability test protocol.
- Late-stage tuning of bot behaviour.

Parked (low priority, implement only when the time is right). These concepts are deliberately deferred and won't be built until the core loop, weapons, combos and existing maps are proven:
- the full Victorian theatre arena (about 100 × 120 m across three levels: auditorium, backstage, fly loft, foyer and under-stage)
- drop-in spawning from above, with a steerable 1.5–2 s descent
- mid-match scene changes that shift cover across the stage
- theme buffs as a second buff layer

Playtest metrics:
- Time from opening hit to S, targeting about 75% Pressure on the victim when the ultimate is cast.
- Ultimate hit rate, split by attack style and player skill.
- Buff uptime under 50% overall, with about 25% of buffs stripped by parries.
- Intermediate weapon pick rates and per-minute contributions, kept within ±10% of each other.

