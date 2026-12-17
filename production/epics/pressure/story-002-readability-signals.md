# Story 002: Readability signals

> **Epic**: Pressure (MVP)
> **Status**: Ready
> **Layer**: Presentation
> **Type**: Visual/Feel
> **Estimate**: M
> **Build step**: core
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: not started

## Context

**GDD**: `design/game-brief.md`
**Requirement**: Brief Features: "Readability signals" (Build order 2)

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal Engine 5.9 | **Risk**: HIGH (5.9 is partly verified; see `docs/engine-reference/unreal/breaking-changes.md`)
**Engine Notes**: none (no ADR engine-compatibility analysis at minimal)

**Control Manifest Rules (this layer)**:
- N/A (minimal — no control manifest)

---

## Acceptance Criteria

*From `Plan.md` (Design Bible update, "Readability, look and open items"):*

- [ ] The crosshair changes shape when the player can finish a target.
- [ ] Players at rank A or above glow, with ember trails and buff auras.
- [ ] A steam whistle rises in pitch as the player nears elimination, with an edge-of-screen marker.
- [ ] Each ultimate shape has its own charge sound and look during its charge (at least 0.5 s, fires at 1.0 s).
- [ ] Each player shows at most two visible layers.
- [ ] The four group colours are distinguishable to colour-blind readers.
- [ ] Visual evidence: a retained screenshot of each signal in `production/qa/evidence/`, plus sign-off.
- [ ] Playtest (not automated): new players read the signals correctly 80% of the time at 10 m.

---

## Implementation Notes

*minimal: no ADR. Notes from the brief and the existing code:*

- The crosshair shape already exists as a preview in `UI/PressureCrosshairPreview` and `UI/PressureCrosshairShape.h`. Check it before adding a new one.
- Ultimate charge state is in `Combat/PressureComboComponent`. Drive the charge look and sound from its state, not from a timer in the HUD.

---

## Out of Scope

- Story 001: bot matches (this story may be verified in them, but does not build them).

---

## Files

- `Pressure/Source/Pressure/PressureHUDCombat.cpp`
- `Pressure/Source/Pressure/UI/PressureCrosshairShape.h`
- `Pressure/Source/Pressure/Combat/PressureComboComponent.cpp`
- `Pressure/Source/Pressure/Tests/PressureReadabilityTest.cpp` (new, rule-level thresholds only)

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Visual/Feel
**Required evidence**:
- Visual/Feel: a retained screenshot in `production/qa/evidence/` + sign-off in `production/qa/evidence/readability-signals-evidence.md`. This is never waived, even at `qa.level: minimal`.

**Status**: [ ] Not yet created

---

## Dependencies

- Depends on: `production/epics/pressure/story-001-bot-matches-and-intro.md` (signals are checked in bot matches)
- Unlocks: None
