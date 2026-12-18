# Story 003: Ship hub, deepen

> **Epic**: Pressure (MVP)
> **Status**: Ready
> **Layer**: Feature
> **Type**: Integration
> **Estimate**: M
> **Build step**: deepen — ship hub
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: not started

## Context

**GDD**: `design/game-brief.md` (Your systems: ship hub, thin stand-in, guessed)
**Requirement**: Brief Your systems: ship hub

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal Engine 5.9 | **Risk**: HIGH (5.9 is partly verified; see `docs/engine-reference/unreal/breaking-changes.md`)
**Engine Notes**: none (no ADR engine-compatibility analysis at minimal)

**Control Manifest Rules (this layer)**:
- N/A (minimal — no control manifest)

---

## Acceptance Criteria

- [ ] Built out as `design/gdd/ship-hub.md` describes. **No design doc exists yet: run `/design-system ship-hub` before building this story.**

---

## Implementation Notes

*minimal: no ADR. The thin version is in place: `PressureShipGameMode` (bedroom doors, force-start launch table) and `PressureShipSession` (remembers the loadout).*

- Keep the rules in `PressureShipRules.h` pure, so they stay unit-testable.

---

## Out of Scope

- Match phases and the Reactor transformation: superseded by `Plan.md`, which is the source of truth.

---

## Files

- `Pressure/Source/Pressure/PressureShip.cpp`
- `Pressure/Source/Pressure/PressureShipRules.h`
- `Pressure/Source/Pressure/PressureShipSession.h`
- `Pressure/Source/Pressure/Tests/PressureShipTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Integration
**Required evidence**:
- Integration: a test under `Pressure/Source/Pressure/Tests/` OR a playtest doc. At `qa.level: minimal` tests are waived (advisory).

**Status**: [ ] Not yet created

---

## Dependencies

- Depends on: None
- Unlocks: None
