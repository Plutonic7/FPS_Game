# Round arena match map - design

Status: approved 2026-12-10, with two changes from the user: a ship docked at both ends, and the
look of their second reference (dark overgrown VESPER atrium) in place of the bright one.

## Intent
Make the match map feel like the Splitgate arena in the reference screenshot: compact, round,
stacked in levels around a centre, so fights start quickly. Arena fight only: no payload, reactor
components or match phases on this map.

## Goals
- Round arena about 60 m across, about 20 m high (about 9 s to cross at walk 650).
- Three levels: floor, mid ring at about 4.5 m, top walkway at about 9 m, plus a ring hung over the centre.
- Round centre feature on the floor, two curved raised tracks crossing the space, curved ramps,
  cover cubes.
- Look of the second reference: dark rusted concrete, wet floor, tiered balconies with white strip
  lights and red lamps, a ringed opening to a dusky red sky, hanging vines, VESPER banners, stairs,
  and a caged sphere on a plinth as the centre feature.
- A ship docked at each end (east one is the west one turned 180 degrees).
- Mirrored east/west. Every level reachable on foot, with four floor jump pads (up to either balcony) and two swing bars.

## Non-goals
Portals, scoring, damage, team assignment, finished art, any change to the ship hub or movement,
any change to Plan.md.

## Approaches
1. Shrink the old layout (about 80 x 50 m): cheapest, still a rectangle. Rejected by user.
2. **New round arena: picked by user.** Objective: arena fight only (picked over keeping both phases).

## Calls (correct any of these)
- Rewrite `Pressure/Scripts/build_reactor_map.py`, keeping the map name `Lvl_VesperReactor`, so the
  ship's launch table, packaging and launchers keep working. The old layout stays in git.
- Both ramps land on the mid ring. Everyone still spawns aboard the west ship, so the party stays
  together; there are no teams yet.
- The top-of-screen objective strip becomes a plain arena header (clock, WEST/EAST at 0).
- The phase/payload C++ stays in the code, unused, so the objective can come back later.

## Constraints
- Gravity 0.65x, double jump about 4.2 m, mantle 2 m, grapple 35 m; capsule radius 55 cm.
- Jump pad speed from the height wanted (v = sqrt(2 * 637 * h)); old pad values are far too strong.
- Roof tagged `MinimapHide`; a few `APressureMapZone`s so the minimap names areas.
- Check that the docked ship's station markers do not count as match objectives for the header.

## Left to the builder
Exact radii and placement, number of cubes, pads and monkey bars, lighting values, how curves are
segmented.

## Done when
Map builds from the script; a host spawns aboard and walks into the arena; each level is reachable;
offscreen screenshots look right; `Pressure.*` and the CI checks pass locally; pull request opened
(stacked on #8), not merged.
