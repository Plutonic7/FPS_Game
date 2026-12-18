# Story 004: Items and inspect, deepen

> **Epic**: Pressure (MVP)
> **Status**: Ready
> **Layer**: Presentation
> **Type**: Visual/Feel
> **Estimate**: S
> **Build step**: deepen — items and inspect
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: not started

## Context

**GDD**: `design/game-brief.md` (Your systems: items and first-person inspect, thin stand-in, guessed)
**Requirement**: Brief Your systems: items and first-person inspect

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal Engine 5.9 | **Risk**: HIGH (5.9 is partly verified; see `docs/engine-reference/unreal/breaking-changes.md`)
**Engine Notes**: none (no ADR engine-compatibility analysis at minimal)

**Control Manifest Rules (this layer)**:
- N/A (minimal — no control manifest)

---

## Acceptance Criteria

- [ ] Built out as `design/gdd/items.md` describes. **No design doc exists yet: run `/design-system items` before building this story.**

---

## Implementation Notes

*minimal: no ADR. The thin version is in place: `PressureItems` (upgradeable items and the inspect rules) and `PressureCharacterItems`.*

---

## Out of Scope

- Ship hub: story 003.

---

## Files

- `Pressure/Source/Pressure/PressureItems.cpp`
- `Pressure/Source/Pressure/PressureItems.h`
- `Pressure/Source/Pressure/PressureCharacterItems.cpp`
- `Pressure/Source/Pressure/Tests/PressureItemsTest.cpp`

---

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above.*

---

## Test Evidence

**Story Type**: Visual/Feel
**Required evidence**:
- Visual/Feel: a retained screenshot in `production/qa/evidence/` + sign-off in `production/qa/evidence/items-inspect-evidence.md`. This is never waived, even at `qa.level: minimal`.

**Status**: [ ] Not yet created

---

## Dependencies

- Depends on: None
- Unlocks: None
