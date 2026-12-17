# PRESSURE: "Slayer" combat direction (draft for PR #21)

Status: DRAFT, nothing built. Needs the user's approval, then the creative director's gate, before any of it is built. PR #21 is not opened or released until the user approves it.

## Intent
The user wants combat to feel fast and aggressive, like a traditional first-person hack-and-slash: melee is the main loop, melee hits heal, and aggression is what keeps you alive. The look is heavy inspiration (not copying) from the reference images: dark angular low-poly weapons and hands with hot red edge-lines, a katana with a red slash trail, scythe/axe blades, small framed triangular weapon-slot boxes. Sound should hit like the Dimenshot launch trailer. Text and HUD should shake, and violence should be exaggerated.

## Decided
- Mode for now: solo deathmatch (everyone is an enemy). 3v3 and 2v2v2 stay possible but are NOT part of this update; they come in a later patch with the main map. Keep the existing team logic dormant, do not add team features here. (User, 2026-12-11)
- STAGGER, HEAT and RESERVE are dropped from this direction; they may come back later for weapons in slot 7. Their HUD panels are removed in the restyle; the code stays dormant. (User, 2026-12-11)
- Guns stay as ranged pokes and finishers; the combo tree still starts from them. Melee is the main loop. (User, 2026-12-11)
- Melee landing heals (already in the game via the combo: +150 on a finishing hit); this direction pushes it further, it does not replace it.
- Default FOV 120, slider 60 to 150 (today: default 100).
- PR #21 stacks on PR #20 (`feature/playtest-pass`). Not released until the user approves.

## The clarity problem, and the answer
Risk: a hack-and-slash with shake, flashes and gore makes it hard to track a human opponent in a 3v3.
Answer: slow commitment, not movement, and keep the view stable.
1. **Swing commitment.** A melee swing slows you 15 to 25 percent for its duration and lunges you about 1 m toward the target; dash cancels out of recovery. Movement stays fast between swings.
2. **Hit-stop.** A landed hit freezes attacker and victim for 0.05 to 0.08 s (the weight comes from the pause, not from camera chaos).
3. **Shake budget.** HUD text, panels, weapon model and the screen edges shake; the 3D view around the crosshair does not. A "Violence" slider (0 to 100 percent) scales shake, flashes and gore.
4. **Readable enemy.** Enemies always keep a strong outline (rim light) and a readable wind-up pose; effects near an enemy are dimmed or capped so they never hide the silhouette.
5. **Wide FOV (120)** helps tracking; enemy outline has a minimum on-screen size so distance does not lose it.
6. **Audio clarity.** Enemy wind-up and hit cues are loudest of the combat sounds and directional.

## Work, in the order I would build it
1. Foundations: FOV 120 (60 to 150), Violence slider, shake budget, hit-stop, swing commitment and lunge.
2. Fire-rate cooldown on every weapon (no more click-spam), and the combo-prompt lock: while the prompt shows, only the prompted weapons can fire.
3. Combo bar disappears at S; Momentum line reads "Momentum (+N)" for the speed past 1000; more expressive combo words in the game's voice.
4. Grapple: bounces you away and high into the air on an enemy hit; new look and sound; throw more vertical.
5. Shoto as a katana with a red slash trail; the green parry slash synced to the swing. Axes and scythes with large angular blades. Left-handed kunai.
6. Art pass: dark angular low-poly weapons and hands, red edge-lines (our red, our shapes).
7. HUD pass: health, dash and grapple restyled to match the combo meter but distinct; weapon slots as their own framed boxes, disconnected from the health bar.
8. Sound pass: a new, punchier sound set (needs the reference audio or a description; the trailer cannot be downloaded or heard from here).
9. Screen-shake text everywhere (PressureTech font only).

## Answered (user, 2026-12-11)
- Violence: both gore (blood, dismemberment) and red flashes/impact effects, behind the Violence presets (Off, Normal, Max).
- Hands: per weapon; some use only the left, some only the right, some both.
- First reference weapon: the Shoto.
- Still open: the Dimenshot audio reference (a copy of the trailer from an earlier session is at `%TEMP%\dimen_dl\trailer.mp4`).

## Pillars (from the creative director's gate, trimmed for solo deathmatch)
1. **Commit to the kill.** Every swing is a readable commitment. Test: a new player can dodge a wind-up on the first try.
2. **Guns open, blades close.** Guns start the combo tree from range; melee finishes and heals. Test: a melee-only player and a gun-only player both lose to a balanced one.
3. **Violence is loud, never opaque.** Exaggeration goes on the HUD, weapons and audio; the enemy silhouette and view centre stay clean. Test: with Violence at max, a tester names an enemy's position in under 0.5 s of a still frame.
4. **Heal by hitting, not by hiding.** Healing comes only from landing melee hits, capped per target and per second. Test: a player in a corner cannot recover.
(Dropped for now: "stay in the team fight", which returns with 3v3.)

## Creative director gate: CONCERNS (2026-12-11)
Wants: heal caps, shake budget in numbers (max HUD offset, flash luminance, a no-shake zone around the crosshair), a reserved audio band for enemy wind-ups, a minimum wind-up per melee weapon, slowdown only during wind-up and recovery, three Violence presets (Off, Normal, Max), and a first slice of ONE melee weapon with swing commitment, hit-stop, heal cap, enemy outline and FOV, playtested before any art or sound work. Defer dismemberment, left-hand kunai, the full art pass, the grapple rework, the sound pass and the Momentum line.

## First slice (proposed)
The Shoto as the melee reference weapon: swing commitment (slow in wind-up and recovery), hit-stop, melee-only healing with caps, enemy outline, FOV 120 with 60 to 150 slider, Violence presets. Playtest in solo deathmatch, then decide what comes next.

## Sound targets measured from the user's capture (`OneDrive\Videos\Captures\2026-12-11 18-11-09.mkv`, music bed filtered out below 150 Hz)
Numbers only, nobody has heard it; the attack times could not be measured reliably.
- Sword slash (0:03): bright and airy, centroid about 3.1 kHz, 54% of energy above 1.5 kHz, dies about 60 ms after its peak.
- Chain (0:14, 0:38, 0:53): metallic clank, centroid 2.6 to 3.4 kHz, a lot of energy at 150 to 500 Hz (44 to 65%), partly noisy (flatness about 0.3 to 0.5), dies in 40 to 90 ms; 0:38 shows a repeating rattle at about 3 Hz.
- Spinning axe (1:04): a low whoosh pulsing about 4 times a second, 70% of energy under 500 Hz, centroid 2.4 kHz.
Common thread: short (under 100 ms tails), dry, crunchy, a bright crack over low-mid weight.

## Swing timing per weapon (user, 2026-12-11)
- **Shoto: no wind-up.** The cut starts the instant you press V and is quick; the commitment is a short recovery (about 0.2 s of reduced speed after the cut, dash can cancel it), not a telegraph. It stays readable through its red slash trail, its slash sound and the enemy outline.
- **Heavy swords (the Greatsword in slot 7, and similar): a wind-up.** A visible pose and a cue sound before the cut, so the opponent can dodge it; the longer the wind-up, the harder the hit.
- This replaces the creative director's "minimum wind-up for every melee weapon": the floor applies to heavy weapons only, and the Shoto is the fast, low-damage-per-cut weapon that earns its heals by landing many cuts.

## Shoto is a tool, not a damage weapon (user, 2026-12-11)
The Shoto (V) does NO damage. It only interacts: it parries projectiles, smacks the axe, and splits or redirects thrown projectiles like the coin. It has no wind-up and plays the quick cut and the synced green slash. It cannot be the first melee reference weapon any more; the first slice needs a melee weapon that deals damage (proposal: the chain whip).

Knock-on effects in the current game that need a decision before building:
- The combo tree treats a Shoto hit as an attack (Shoto is lit for hits, "FINISH WITH SHOTO: +150 HEALTH" at A, and the Shoto/Grapple group of 120 S words). With no damage, a Shoto cut can no longer be an attack hit.
- The A-rank finisher heal and the S-word "Shoto path" need another route (proposal: a parry, a deflected projectile or a redirected coin counts as the Shoto's combo action instead; the finishing blow is a damaging melee weapon).
- Healing comes from landing melee hits with the damaging melee weapons (whip, greatsword, knives, axe), not from the Shoto.

### Decision (user, 2026-12-11)
A parry, a deflected projectile or a redirected coin replaces a Shoto hit in the combo, and it also feeds the S combo the way the Shoto/Grapple group does in `docs/S Words Tree.pdf` (so those actions keep building toward an S word). Proposal still to confirm: the chain whip as the first damaging melee reference weapon.
