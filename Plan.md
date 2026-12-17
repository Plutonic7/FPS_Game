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

1. Game Overview & Design Philosophy

PRESSURE is a fast-paced, competitive 3v3 arena combat game built around movement mastery, combo-based combat, weapon customization and strategic team progression. Players compete inside a large, enclosed industrial reactor facility where mechanical skill, positioning, timing and teamwork determine the outcome of each encounter. Unlike traditional shooters, where individual weapon attacks directly reduce an opponent's health, PRESSURE revolves around building STAGGER against opponents before converting their vulnerability into damaging combos. Players must understand when to apply *pressure*, when to initiate an attack sequence, when to extend a combo and when to disengage. Matches last approximately 15–20 minutes and progress through two distinct phases. The first phase focuses on collecting resources, developing initial equipment builds and competing to activate a central reactor. The second phase transforms the arena into an objective-based attacking and defending experience. **Players can only fight other players when their offensive pressure bar (HEAT) is high enough** **Defensive pressure bar (Reserve) can be used whenever, provided the bar is not empty**

Every hero begins with identical fundamental attributes, including:
  Base health.
  Movement speed.
  Baseline defensive capabilities.
  Fundamental movement abilities.

Heroes are differentiated through their primary and secondary weapons, signature PRESSURE mechanics and equipment configurations rather than predetermined statistical advantages. The central design philosophy is to prioritize mechanical skill and meaningful decisions over excessive character advantages or runaway progression.

**The defining gameplay loop is Movement → STAGGER → Combo Execution → Resource Generation → Build Development → Objective Control.**

2. Movement & Arena Design
Movement is one of PRESSURE's primary gameplay pillars. Players should be rewarded for maintaining momentum, understanding the arena and chaining movement techniques together to create offensive and defensive opportunities.

All heroes have access to universal movement mechanics:

Dashing.
Sliding.
Bunny hopping.
Double jumping.
Air strafing.
Wall climbing.
Momentum preservation.
Environmental traversal.

Momentum should carry between compatible movement actions, allowing experienced players to chain techniques without constantly losing velocity. Movement should also interact with combat, allowing players to create opportunities through positioning, aerial approaches and movement-based weapon interactions. However, advanced movement should never be mandatory for basic combat effectiveness. New players should be able to participate without mastering every movement technique.

Arena layout
The arena is a continuous, stretched rectangular industrial environment featuring multiple elevations and interconnected combat spaces. It should contain recognizable areas without forcing players into isolated 1v1 lanes.

The environment includes:
  Tight corridors for close-range encounters.
  Open combat spaces for ranged interactions.
  Elevated platforms and vertical traversal routes.
  Machinery and environmental hazards.
  Resource locations and weapon caches.
  Ziplines and traversal shortcuts.
  Temporary platforms and interactive structures.
  Dedicated team bases and protected respawn areas.

All six players can participate in team-based encounters from the beginning.

   Environmental interactions:
      Players can activate designated environmental mechanisms to unlock shortcuts, extend platforms, reveal resource locations, activate temporary traversal routes and modify portions of the arena.
      These interactions should provide meaningful strategic opportunities without making the environment unnecessarily complicated.

  Territory resistance
      Teams defending their own territory receive limited defensive advantages when enemies push too deeply into their base. These could include improved defensive resource recovery, additional environmental protections or access to defensive traversal routes.
      Territory resistance should encourage counterattacks without making defenders invulnerable.

3. Match Progression & Major Objectives
Matches are divided into two distinct phases, each with different strategic priorities.

Phase 1
UPPER FLOOR — ESTABLISH THE *"PRESSURE"* 0-7/9 min
During the first phase, both teams fight across the upper floor, collecting resources, contesting objectives and developing their initial equipment configurations. The primary objective is to collect three unique reactor components distributed throughout the arena.
    
  Components can be obtained through:
      Looting designated resource locations.
      Completing environmental challenges.
      Winning contested encounters.
      Defeating opponents carrying components.
      Crafting compatible components using collected resources.

Once a team collects all three components, they can attempt to activate the central reactor mechanism. Activation should trigger a contested encounter rather than immediately completing the phase. Both teams must have opportunities to interrupt the process, contest control and potentially reclaim the objective.

The team that successfully activates the reactor receives a strategic advantage entering the second phase.
  
  Potential rewards include: (These rewards must be meaningful without making the second phase predetermined.)
    Shared team economy bonuses.
    Temporary HEAT or RESERVE enhancements.
    Additional starting equipment resources. 
    A limited extra-life advantage.

Once the reactor is successfully activated, the upper floor undergoes a large-scale mechanical transformation. Platforms retract, machinery moves, industrial structures separate and the ground floor becomes accessible. Both teams remain active throughout the transition. This transformation should become one of PRESSURE's most recognizable visual moments, clearly communicating that the match has entered a different stage.


Phase 2
GROUND FLOOR — CONVERT THE *"PRESSURE"*

The second phase revolves around an unstable energy payload that must travel through the arena toward the opposing team's base. The team that wins reactor activation becomes the attacking team, while the opposing team becomes the defending team. The attacking team must escort the payload through five checkpoints before reaching the enemy core. The defending team must interrupt its progress, win encounters and prevent the attack from succeeding. Both teams continue developing their builds throughout this phase. Neither team should become permanently disadvantaged because of the first phase.

4. Payload & Checkpoint System
The payload travels along a predetermined route through the arena, with five major checkpoints separating the attacking team's starting position from the defending team's core. Each checkpoint represents a different gameplay encounter rather than simply another location where players fight.

  Checkpoints primary purpose:

  1 — Departure

  Introduces payload activation and team coordination

  2 — Midway Approach

  Tests resource management and combat efficiency

  3 — Reactor Event

  Tests advanced weapon combinations and team synergy

  4 — Final Approach

  Emphasizes environmental traversal and coordinated defense

  5 — Enemy Core

  Final confrontation and victory objective

Payload progression:

The attacking team must complete checkpoint-specific objectives to advance the payload. The defending team can interrupt its progress by winning designated encounters or disabling checkpoint mechanisms. The payload should not automatically advance regardless of which team wins. **Every checkpoint victory must have a meaningful effect on the match.** During payload travel, players should be encouraged to scavenge for floor loot, complete challenges, collect resources and prepare their builds before the next engagement.
  
  When a checkpoint is completed:
    The payload advances to its next destination.
    The winning team receives a reward.
    Both teams gain an opportunity to reassess their equipment and strategy.
  Additional resources or traversal routes may become available.

Checkpoint 3 — The Signature Reactor Event (**ALL PRESSURE PLAYER LIMITATIONS ARE OFF UNTIL THE POINT TIMER ENDS**)

The third checkpoint introduces a special encounter designed specifically to test PRESSURE's defining combat systems. The payload activates a reactor event featuring recognizable attack patterns, timing-based parry opportunities, STAGGER interactions, weapon combination challenges, coordinated team combos and environmental attack opportunities. This encounter should require approximately 1.5–2 times as long to complete as an ordinary checkpoint. Winning the encounter rewards each participating player with reactor crystals. The rewards should create exciting power moments without permanently determining the outcome of the match.

  These crystals provide powerful temporary PRESSURE enhancements, such as:
    Improved movement responsiveness.
    Increased HEAT generation.
    Enhanced combo extension opportunities.
    Improved RESERVE generation.
    Temporary weapon interaction modifications.

Players can return to their team's base to claim their rewards, provided sufficient time remains before the next checkpoint becomes active.

5. Core Combat — STAGGER System
STAGGER is the defining combat mechanic of PRESSURE. Instead of traditional direct-damage combat, eligible weapon attacks accumulate STAGGER against opponents. STAGGER represents an opponent's growing vulnerability and creates opportunities for players to initiate damaging combos.

  How STAGGER works:
  Players land eligible attacks against opponents.
  Successful attacks accumulate STAGGER.
  STAGGER increases until the opponent reaches a vulnerable threshold.
  The vulnerable opponent can be targeted with an eligible combo starter.
  The initiating player begins a combo sequence.
  **Additional attacks, weapons, abilities and teammates can extend the sequence.**
  The combo is confirmed, converting the sequence into actual health damage.

STAGGER should primarily be tracked individually for each opponent. Certain team abilities and weapon interactions can contribute additional STAGGER, but ordinary attacks should not allow unlimited team-based accumulation.

  Defensive counterplay:
    Reaching maximum STAGGER should not automatically guarantee a successful combo. Opponents must retain meaningful opportunities to:
    Parry eligible attacks.
    Interrupt certain combo starters.
    Escape specific combo sequences.
    Use defensive abilities.
    Reposition through movement.

STAGGER gradually decays when *pressure* stops being applied. Repeated combo sequences against the same opponent can introduce temporary resistance or diminishing returns.

The objective is to create a combat rhythm:

Pressure → Vulnerability → Initiation → Extension → Confirmation → Recovery → Re-engagement.

An important additional design principle is that teammates should be able to interfere with enemy combos. Players should have opportunities to protect vulnerable allies, interrupt enemy extensions and create defensive openings. This creates a team combat experience where players are not simply attacking opponents independently but actively controlling the flow of engagements.

6. Combo Execution, Rankings & Team Synergy
Combos are divided into three stages: initiation (Creates an opening and begins the combo), extension (Connects additional attacks, weapons, abilities or movement interactions) and confirmation (Converts the combo into actual health damage).

 PRESSURE uses five combo rankings:
    D Rank: Not enough for a combo
    C Rank: Basic successful combo execution.
    B Rank: Improved timing and execution.
    A Rank: Advanced weapon interactions and extensions.
    S Rank: Highly technical combos involving movement and precise execution.
    SS Rank: Exceptional team combos requiring contributions from multiple players.

Rankings are determined by execution quality, timing, difficulty, weapon transitions, movement integration and team coordination. SS combos are exclusively available through coordinated team interactions.

Individual combos:
  Individual combos can be initiated and executed by a single player. They reward mechanical skill, weapon familiarity, movement execution and timing.

Team combos:
  Team combos allow multiple players to contribute to one sequence. The initiating player maintains combo ownership, while teammates contribute additional attacks, extensions and specialized abilities. Each participant receives contribution rewards, while the player who confirms the combo receives additional recognition.

Combo rewards:
  Higher-ranked combos provide increased HEAT generation and shared team currency. They can also improve compatible weapon cooldown recovery, subject to minimum cooldown limits. Combo rankings should reward quality rather than simply increasing damage without limits. The system must prevent infinite combo loops, excessive cooldown reduction and unavoidable team eliminations.

Special objective combos:
  Major objectives can introduce special combo interactions that allow coordinated abilities and items to interact across greater distances under specific conditions. These interactions should be limited to recognizable objective events rather than allowing unrestricted long-distance combo initiation.

Environmental combo interactions:
  A major opportunity for PRESSURE is making the arena part of the combat system. Players could use environmental machinery, platforms and interactive structures to create additional combo opportunities.
    Examples include:
      Using an active mechanical structure to interrupt an opponent's positioning.
      Launching an opponent toward an environmental interaction.
      Using elevated platforms to extend aerial combos.
      Activating environmental mechanisms during coordinated team attacks.

These interactions should reward creativity and mechanical execution without replacing the core combat system.

7. PRESSURE Resources — HEAT & RESERVE
PRESSURE uses two distinct combat resources representing offensive and defensive potential.

HEAT (Offensive resource)
  Generated through successfully confirmed combos and offensive achievements.
  HEAT is spent on offensive conversions, enhanced weapon interactions, advanced combo extensions and hero-specific ultimate abilities. Each hero has a signature PRESSURE mechanic that defines how they generate, store and spend HEAT.
    Ultimate abilities should reflect each hero's combat identity rather than simply providing a powerful generic attack.
    
RESERVE (Defensive resource)
  Generated through successful parries and defensive achievements.
  RESERVE is used for defensive conversions, counterattacks, enhanced parries and specialized defensive abilities.
  Successful parries generate RESERVE, creating opportunities for players who excel at defensive timing.
    
  Parrying:
     Parrying is a timing-based defensive mechanic rather than a universal blocking system. Only designated attacks are parryable, and every eligible attack features recognizable audio and visual cues.
        Successful parries:
          Interrupt eligible attacks.
          Generate RESERVE.
          Create counterattack opportunities.
          Reward accurate defensive timing.
          Missed parries trigger a cooldown.
          Defensive equipment can modify parry windows, cooldowns and resource generation, but cannot eliminate the importance of timing.
          Consecutive successful parries can generate a temporary performance bonus, with diminishing returns to prevent parry farming.

8. Team Economy, Equipment & Survivability
PRESSURE uses a shared team economy in which all three players contribute toward a common currency pool.
Currency is earned through confirmed combos, bounties, eliminations, successful parries, checkpoint victories, floor loot, environmental challenges and contested objectives. The shared economy funds equipment modifications, weapon upgrades and specialized PRESSURE enhancements.

Individual and team progression:
  Individual performance remains important through personal HEAT, RESERVE, combat achievements and weapon mastery. However, major equipment purchases benefit the entire team. The economy should create meaningful decisions without allowing early advantages to become irreversible.
    
  Equipment categories:
    Equipment is divided into five general categories:
      Offensive: Enhances attack interactions and combo potential
      Defensive: Improves defensive options and recovery
      Mobility: Modifies traversal and movement interactions
      Utility: Provides environmental and objective advantages
      Combo: Improves specific combo extensions and interactions

Each hero has a maximum of five equipment slots, with two initially available.

The remaining capacity is part of the hero's predefined equipment framework rather than something purchased during a match. Additional slots should not be purchasable through the team economy. Players can replace and upgrade compatible equipment through designated purchase opportunities.

Survivability:
  All heroes begin with identical base health.
  Health regeneration is stronger when players are outside combat and should be interrupted or delayed by incoming damage.
  HEAT and RESERVE should not directly increase maximum health.
  Defensive builds can instead improve recovery opportunities, parry effectiveness and defensive utility.
  This allows players to specialize without creating excessively durable or difficult-to-eliminate builds.

9. Heroes, Weapons, Customization & Visual Identity
Every hero possesses a unique primary weapon, secondary weapon, signature PRESSURE mechanic, specialized combat identity and distinct weapon interactions. Heroes share identical fundamental starting statistics, but their weapons and mechanics create different combat experiences.

Hero identities:
  Rather than traditional tank, healer and DPS classifications, heroes should be differentiated through their contribution to the combat loop.
  
  Potential identities include:
    STAGGER specialists.
    Parry and counterattack specialists.
    Combo extension specialists.
    Movement and aerial specialists.
    Environmental control specialists.
    Combo confirmation specialists.

These identities should create meaningful team combinations without restricting players to rigid roles.

Weapon categories: PRESSURE supports multiple weapon categories:
  Melee weapons.
  Thrown projectiles.
  Returning weapons.
  Precision weapons.
  Heavy weapons.

Examples include blades, gauntlets, rings, cards, yoyos and other unusual weapon designs. The weapon roster should prioritize interesting mechanical interactions over simply creating large numbers of similar weapons.

Weapon ranges should be specific to their intended identity rather than using a universal effective range. Projectile assistance should remain subtle and weapon-specific, prioritizing predictable trajectories, readable attacks and consistent hit detection.

**Weapon discovery and fusion:**
  Players can discover additional weapons throughout the arena and transport compatible weapons to their team's base. At designated crafting stations that show up throughout the game, compatible weapons can be combined into specialized variants. Weapon fusion should produce meaningful gameplay differences rather than simply increasing damage.
  
  Examples include:
  A returning projectile gaining an additional trajectory.
  A melee weapon gaining an alternative combo extension.
  A precision weapon developing a specialized STAGGER interaction.
  A heavy weapon gaining an environmental interaction.
  The goal is to encourage experimentation and allow players to develop their own weapon combinations.

Visual identity and HUD

PRESSURE should combine industrial machinery, experimental energy technology and competitive combat presentation. Something like a underground competitive combat circuit operating inside an experimental industrial reactor facility. This allows the world to support competitive rankings, team identities, spectators, weapon experimentation and the transforming arena. 
  The HUD should use a distinctive industrial interface rather than a conventional military shooter layout.
  
  Recommended elements include:
    STAGGER: Segmented mechanical pressure indicator.
    HEAT: Orange energy meter.
    RESERVE: Blue defensive energy meter.
    Weapon cooldowns: Compact mechanical indicators.
    Combo ranking: Dynamic C–SS execution display.
    Combo ownership: Clear player identification.
    Team status: Three-player team display.
    Objective: Reactor and payload progression tracker.
    Economy: Shared team currency.
    Ultimate ability: Signature hero ability indicator.

Additional presentation features should include STAGGER threshold warnings, recognizable combo confirmation animations, distinctive SS execution effects, reactor instability visuals and subtle momentum trails.The HUD should communicate combat information without overwhelming players.

10. Victory Conditions, Respawns, Competitive Balance & Development Direction

**Victory conditions:**

The primary victory condition is destroying the opposing team's core. The attacking team must successfully escort the payload through all five checkpoints before reaching the enemy base. The defending team wins by preventing the attack from being completed before the match timer expires. 
OR 
Payload can start in the middle (at 3) and bounce back and forth (if upper level team wins, payload will start rolling to the other team's side, if the other team wins it goes back to point 3, etc)
    The team that reaches 5 captures wins

**Hearts & finisher requirements (proposed idea):**
  Each player has 5 hearts. Ordinary combo confirmations still reduce health as usual, but bringing a player to zero health only removes a heart if the finishing combo meets that heart's finisher requirement. The requirements get harder as a player loses hearts, so their last heart is the hardest to take.

  Example finisher ladder (placeholder values, to be tuned):
    Heart 5: Any confirmed combo (C Rank or higher).
    Heart 4: B Rank or higher.
    Heart 3: A Rank or higher.
    Heart 2: S Rank with a specific weapon category as the finisher.
    Heart 1 (last heart): SS team combo with a specific weapon finisher (e.g. players on their last heart can only be killed by an SS combo with a yoyo finisher).

  Why it fits PRESSURE:
    Encourages exploration and crafting. The weapon you need to finish an opponent may not be in your starting loadout, so teams have to find weapons around the arena, bring them back to base and use weapon fusion to build loadouts that can take the next heart.
    Makes combo rankings matter more than raw damage, especially the jump from S to SS team combos.
    Gives the team economy, floor loot and crafting stations a clear purpose in both phases.
    Creates comeback tension: a player on their last heart is hard to remove, so the defending team always has a chance.
    Links naturally to the Phase 1 reactor reward "a limited extra-life advantage" (e.g. an extra heart).

  HUD support:
    Each enemy shows their remaining hearts and the finisher needed for their next heart (e.g. in the enemy scan card or above their head), so players know which weapon or combo to set up.

  Open questions:
    What happens when a player reaches zero health but the finisher requirement wasn't met? (Knocked down and respawn without losing a heart? Stay at 1 health and remain vulnerable? Become STAGGER-locked until a valid finisher lands?)
    Are finisher requirements fixed for everyone, set per hero, or randomised and revealed during the match?
    What happens when a player loses all 5 hearts? (Eliminated for the round, long respawn, or the enemy team earns payload/objective progress?)
    How does this interact with the victory conditions? (Could removing all of a team's hearts be an alternative win condition?)
    Stalemate safety: if no one on a team can meet a requirement, does it relax over time or after a checkpoint?
    Should the Checkpoint 3 Reactor Event ("all PRESSURE limitations off") also ignore finisher requirements?

Respawns:
  Players respawn through protected team-side bays.
  Respawn locations can vary between designated bays to prevent predictable spawn camping, but selection should remain controlled to avoid unfair or confusing respawns.
  Respawn timing should depend on the current phase and competitive situation.
  Players should not experience excessively long periods without participation.
  Movement mastery should reward players through better traversal rather than reducing respawn timers and effectively creating additional lives.

Competitive balance:
PRESSURE must be designed around meaningful counterplay. The following problems require particular attention: infinite combo loops, parry spam, excessive cooldown reduction, unkillable defensive builds, permanent aerial advantages, runaway economic snowballing, unavoidable team combos, excessive movement advantages, objective camping, excessive downtime after elimination. Countermeasures include STAGGER decay, combo escape opportunities, cooldown floors, diminishing returns, territory resistance, controlled respawn timing and objective capture restrictions.

11. Personal Spaceship, Lobby & Matchmaking

Spaceship hub:
  Each player is assigned a personal spaceship, their main hub between matches for socialising, customising equipment, preparing for games and accessing other features.
  Sleek, modern, professional design in black, dark grey and muted colours. Streamlined exterior with clean edges and high-quality textures; futuristic but realistic. The interior matches.
  Dark ambient lighting by default; players can customise lighting and atmosphere.
  While aboard, the ship orbits on the outskirts of a vibrant, Earth-like green planet (green landmasses, visible oceans, atmospheric lighting), visible through the primary control room windows.

Interior layout:
  Three bedrooms, a central hallway, a piloting station (primary gathering area), a map display room with a large holographic or digital map of the game world and upcoming destinations, and customisation areas.
  Bedroom doors unlock according to lobby size (two players: two bedrooms open, the third locked).
  Stations for classes, weapons, attachments, skills and equipment, plus a training dummy for testing weapons, aiming and abilities.
  Quest system on board, e.g. land a set number of consecutive melee hit combos, or reach a combo level in combat with certain items.
  First load: a short intro animation of the player's character waking up and getting out of bed.

Lobbies and matchmaking:
  Players can host a lobby on their ship; friends and other players can join, explore it and see everyone's cosmetics and customisation.
  A party stays together on the host's ship while matchmaking.

Planetary deployment:
  When a match is found, the ship leaves orbit and descends toward the planet, with a loading screen during the descent. It reappears near the surface, makes its final approach and lands in a designated deployment zone. The side doors open, which is the transition from lobby to active gameplay.

Post-match rewards:
  Winning grants exclusive rewards on the end-of-game screen (character cosmetics, ship customisation, personal upgrades), giving winning meaning and players a reason to keep playing.

Cockpit (reference, 2026-12-10):
  ![Cockpit reference](docs/superpowers/specs/images/cockpit-reference.png)
  Two pilot consoles with control grips at the nose, tall-backed swivel seats on round pedestals (pilots plus crew), instrument panels along the walls and curved canopy ribs overhead.

Lower deck (2026-12-10):
  A smaller second level under the main deck, reached by a ladder at the back of the ship. It holds the workshop, the front ramp and the cargo access. In a match the ship docks at the team's spawn bay and the front ramp is the way out.
