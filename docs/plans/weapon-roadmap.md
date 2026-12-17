# Pressure weapon roadmap

The weapons Pressure borrows ideas from, and how each one plugs into the combo system: STAGGER, ranks C to S, lit weapons, tricks and parries.

Updated 2026-12-16. The aim is weapons that are fun on their own **and** give the combo system something to reward. Each one should have a skill move that earns a trick (`EPressureTrick`) or a rank-up, not just more damage.

## Built in `feature/arsenal-expansion`

| Weapon | Inspired by | Tier | What it does | How it feeds the combo |
|---|---|---|---|---|
| Assault Rifle | — | Basic | Hitscan, 9 rounds a second, thin tracers | Each bullet gives 35% of a hit's combo points (`ComboScale`). Rifle kills refill power-weapon charges. |
| Lightning Gun | Quake | Basic | A held beam, about 19 m long | Damages 20 times a second, but counts as a combo hit only every 0.5 s (`BeamCountsHit`). |
| Grenade Launcher | Quake, ULTRAKILL core eject | Intermediate | A bouncing grenade with a 1.6 s fuse; grenade jumps | **Shoot it in the air** and it goes off early, 1.5× wider. That's the `Grenade` trick: a rank jump and a kill trick, like the rocket redirect. |
| Stake Gun | Painkiller | Intermediate | A fast, heavy stake with knockback | If a wall is within 3 m behind the victim, they're **pinned**: stagger for 0.7 s, plus the `Pin` bonus. |
| Reactor Orb | DOOM BFG 9000 | Advanced (map pickup, 1 charge) | A slow orb that zaps the nearest 3 enemies within 7 m every 0.25 s, then a huge blast | Each zapped enemy counts as one combo hit per orb. **Shoot the orb** for an early 1.5× blast: the `Orb` trick. |
| Trick Cleaver | Bloodborne trick weapons | Basic | Right mouse switches between a short cleaver (2.5 m, quick) and a long sweep (4.5 m, slow, hits 1.5× harder) | **The switch is itself a swing.** Landing it gives the `Transform` bonus, which halves each time you repeat it, so mixing forms pays. |

**Shotgun core eject** (ULTRAKILL), added 2026-12-17. Right mouse with the shotgun lobs a core that bursts on contact or after 1.2 s. Shoot it in the air and it goes off 1.5× wider, earning the `Grenade` trick. It has a 3 s cooldown, and a core jump costs about 10 HP.

**Game feel**, added 2026-12-17:
- **Hit-stop.** Heavy blows freeze your weapon's motion for 0.06–0.11 s: the super shotgun, stake, rail, axe, greatsword and the cleaver's long form.
- **FOV punch.** The rail, stake, orb, super shotgun and rocket briefly widen your view.
- **Weapon sway, bob and a landing dip.** Turned off by Reduce motion.
- **Muzzle-flash lights** and spark streaks where bullets hit walls.
- **Controller rumble** that follows the screen shake, with its own toggle in Settings.
- **The rank guarantee now weighs rifle bullets** like their combo points, so 17 bullets no longer promise S.

Screen shake: shake comes from accumulated "trauma" (0 to 1) and grows with its square. It's set per weapon in `PressureShake.h` and can be scaled down in Settings. Reduce motion caps it at 25%.

## Next candidates

Roughly in order of how much they would add.

1. **Ricochet disc launcher** (Unreal Tournament Ripper). Discs bounce off walls up to 3 times, and each bounce before a hit adds points. Hits after a bounce count as long-range, rewarding bank shots. Reuses the grenade's bounce setup (`bShouldBounce`) without gravity.
2. **Gravity gauntlet** (Half-Life 2 gravity gun). Alt fire catches an enemy projectile in mid-air; fire throws it back at 1.5× speed. A held parry, built on the `Reflect()` path. A catch counts as a `Parry` trick, and a throw-back kill counts as a `PerfectParry`.
3. **Piercer revolver** (ULTRAKILL). Hold to charge a shot that pierces every enemy in a line, plus walls up to 30 cm thick. Pierces like the Hand Cannon, with the rail's charge-up time. Shooting a coin with the charged shot splits it into four ricochets.
4. **Leash whip** (Bulletstorm). Yanks an enemy toward you and into the air, so they count as airborne (+0.5 combo bonus) for your next hit. Uses the reel code in `PressureHarpoonComponent`.
5. **Heat-vent plasma rifle** (DOOM Eternal plasma rifle with heat blast). Fire builds heat; alt fire vents it in a short-range shockwave whose size grows with the heat. Pairs with the HEAT bar from `Plan.md`.
6. **Smart pistol** (Titanfall). Locks on to up to 3 targets while held, then fires on release. Basic tier. Easy to land, but its combo points are low, so it suits players still learning combos.
7. **Explosive-bolt crossbow** (DUSK). A bolt sticks where it lands and goes off after 1 s. A stuck bolt in an enemy marks them: the next hit gets the long-range bonus at any range.

## Fusion recipes (`Plan.md` §9, crafting stations)

| Recipe | Result |
|---|---|
| Grenade Launcher + Stake Gun | **Stake mine**: a stake that sticks to walls and goes off when an enemy passes. A pin from the blast counts as a trick. |
| Reactor Orb + Lightning Gun | **Tesla orb**: the orb's zaps chain one more jump each pulse. |
| Trick Cleaver + Chain Whip | **Chain cleaver**: the long form throws the blade on a chain, giving it the kusarigama's reach for one swing. |
| Assault Rifle + Coin | **Ricochet rounds**: every 10th bullet bounces off a coin in the air toward the nearest enemy. |

## Rules for adding a weapon

- Add the enum value at the end, before `Count`. Every per-weapon table has a `static_assert`, so the build lists anything you missed.
- The tables: spec, HitWord, PulloutStyle, BlockSizes, fire sound, FireTrauma, ElementWord, PathLine, the S words row and the finisher theme (`S_FinTheme_<n>`).
- Make the Blender blockout with `ArtSource/Weapons/build_weapon_blockouts.py`, then add its name to `Scripts/import_weapon_blockouts.py`.
- Give it one skill move that earns a trick, and a test in `Tests/PressureArsenalTest.cpp`.
