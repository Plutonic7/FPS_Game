PRESSURE — Updated Game Design Overview

Genre: Competitive 3v3 Arena Combat / Movement Shooter

Match Duration: Approximately 15–25 minutes

Engine Recommendation: Unreal Engine 5

Core Pillars: Movement Mastery, STAGGER Combat, Combo Execution, Team Synergy, Weapon Customization and Objective Control.

## Design Bible Update (17 Dec 2026, planning only)

*Summary of the Pressure Design Bible. None of this is in the build yet, and every number is a starting value to tune. Where it conflicts with older sections below (3v3 teams, STAGGER, HEAT/RESERVE, SS ranks, payload phases), this section takes priority.*

**Core loop.** Pressure is now a reverse health bar. It fills from 0%, and at 100% you're eliminated, whoever lands the last point. Matches are 6-player free-for-all, first to 30 kills, aiming for about 15 minutes with a 25-minute cap. You build a combo from rank C to S with varied weapons and movement, then cast your ultimate, which deals 75% Pressure. A full combo on one victim puts them at about 26%, so the ultimate finishes them. The target is an 85% ultimate hit rate. Landing the kill gives you a heal and a buff for the next fight. Match length is set by time per kill. If matches run long or short, change the kill target first and leave the combo pace alone.

**Combo and damage.** Damage per hit comes from the attacker's rank, not the weapon. The meter is 350 points, and an ordinary good hit is worth 20. Weapon group multiplies a hit: light ×1, intermediate ×2, advanced ×6. Moving, an airborne target, 20 m+ range and switching weapons each add ×0.5, up to ×3. Hitting with the suggested (lit) weapon gives ×1.5. Repeating one weapon within a rank cuts that down to as little as ×0.5. C fills almost instantly, A is the real test, and guarantees promote you to B by hit 6, A by 11 and S by 15–17. The combo timer is 4.5 s, about 3.8 s in ranked later. When it runs out you drop one rank instead of resetting: you land halfway along the lower bar and lose what the higher rank gave you. Using S always resets to the start. There are 240 finishers. The opening weapon sets the theme, the group that reached A sets the parent, and the weapon you hold when you cast sets the shape and the buff.

**Ultimates and buffs.** There are four ultimate shapes, one per weapon group, and each has a way to dodge it. Every ultimate charges for at least 0.5 s and fires by itself at 1.0 s. It can't be parried, and each weapon gets its own look on the same timing. A miss gives no buff, but you stay at S for 5 s and can still finish anyone in the red. A kill gives one 25 s buff. Buffs don't stack, and a new S kill replaces the current one. A perfect parry against a buffed player removes their buff, aiming for about 25% of buffs ending that way. The heal on a kill is 15%, or 25% if you used Shoto or Grapple before reaching A. If most of the combo was melee, add 10%. The most one S can heal is 35%.

**Loadout, progression and onboarding.** Slots 1–4 are light weapons, your free choice. Slots 5–6 are intermediate weapons: you pick 2 from 5 offered to you at random before the match, and they unlock with your first S. Slot 7 is an advanced weapon, either a map pickup dropped when you die or earned at 10 ultimate kills. Shoto (V) and Grapple (Q) are always carried. The weapon pool unlocks over your first 5–10 hours, after that progression is cosmetic only, and nothing is for sale. The aim is that every new player lands an S kill in their first match. That comes from a PvE introduction with slow motion that fades out, bot matches with bots filling empty slots, and parents and buffs appearing the first time you reach A. Skill matchmaking comes once the player base is big enough. Respawns give about 2 s of protection, which ends early if you attack, and you spawn far from other players.

**Readability, look and open items.** Close range is where readability breaks, so danger signals must not depend on reading small details on a body:
- The crosshair changes shape when you can finish someone.
- Players at A or above glow, with ember trails and buff auras.
- A steam whistle rises in pitch when you're about to die, with an edge-of-screen marker.
- Each ultimate shape has its own charge sound and look.

Each player shows at most two visible layers. The goal is that new players read the signals correctly 80% of the time at 10 m. The art direction is Victorian Gothic meets heavy industry: church metalwork built into reactor machinery, with lacquered marionette fighters in brass joints and blank masks. The four group colours are checked for colour-blind readers.
- Next up: a different charge warning for each ultimate shape, what the bots need to do, and how to test readability.
- Parked: the theatre map, dropping in from above to spawn, scenery changes that move cover mid-match, and theme buffs as a second buff.
- To measure in playtests: time to reach S, ultimate hit rate, buff uptime under 50%, and intermediate weapon balance within ±10%.

