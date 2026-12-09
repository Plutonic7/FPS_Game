# Movement feel pass (2026-12-09)

## Why
v0.4.0 (walk 1500) feels way too fast. The user wants floaty, low-gravity movement where wall runs and
slides keep your momentum, but top speed takes skill to reach. Sounds should be clear and precise (Deadlock).

## Decided by the user
- Slower overall: walk 1500 -> **650** cm/s (SpeedScale 2.0 over the 325 base; every horizontal speed scales with it).
- Gravity **0.65x** Earth (`GravityScale = 0.65`). Jump speed unchanged -> jump ~212 cm high, ~1.6 s airtime.
- Wall run and slide keep momentum better; the max cap is harder to reach.
- SFX: clear and precise, like Deadlock.

## Approaches considered
- Speed: retune `TargetWalkSpeed` (chosen; one number, everything scales) vs hand-tuning each value (more churn, no benefit now).
- "Harder to reach cap": **soft cap** (chosen) - speed *gains* shrink as you approach the cap (`1 - (v/cap)^2`), losses untouched;
  vs lowering hard caps (makes it harder but feels like hitting a wall) vs higher friction (fights "preserve momentum").
- SFX: re-synthesize with the existing generator at 48 kHz with tight envelopes (chosen) vs sourcing recordings (none available).

## Design
1. `PressureMovementComponent` ctor: `TargetWalkSpeed = 650`, `GravityScale = 0.65`.
2. Wall run entry: keep full horizontal speed, redirected along the wall (was: into-wall part dropped, ~30% loss at 45deg).
   Downward speed is still zeroed on contact (that helps the player; keeping it would cut runs short).
3. Soft cap helper `ApplySoftCap(SpeedBefore, Cap)`: applied to slide slope pull + slide strafe (cap `MaxSlideSpeed`)
   and wall-run input acceleration (cap `MaxWallRunSpeed`). Never removes speed you already have.
4. Slide glide lasts longer and fades gently: `SlideGlideTime` 2 -> 3 s, `SlideFriction` 0.1 -> 0.06, `SlideDecayRampTime` 0.4 -> 1.0 s.
5. SFX generator: 48 kHz, short sharp transients, short tails, less broadband hiss, distinct pitch per move, loops quieter.
   Character playback: loops at reduced volume, one-shots don't stack (restart instead of overlap).

## Non-goals
Grapple/dash/monkey-bar retuning beyond the shared scale; new sound recordings; inspect animations (parked).

## Left to the builder
Exact sound envelopes/pitches; loop volume. User playtests feel in the movement gym.
