# Story 001: Bot matches and PvE introduction

> **Epic**: Pressure (MVP)
> **Status**: Ready
> **Layer**: Core
> **Type**: Integration
> **Estimate**: L
> **Build step**: core
> **Manifest Version**: N/A (minimal — no control manifest)
> **Last Updated**: not started

## Context

**GDD**: `design/game-brief.md`
**Requirement**: Brief Features: "Bot matches to fill empty slots and a PvE introduction" (Build order 1)

**ADR Governing Implementation**: N/A (minimal — no ADRs)
**ADR Decision Summary**: N/A (minimal — no ADRs)
**ADR Version**: N/A (minimal — no ADRs)

**Engine**: Unreal Engine 5.9 | **Risk**: HIGH (5.9 is partly verified; see `docs/engine-reference/unreal/breaking-changes.md`)
**Engine Notes**: none (no ADR engine-compatibility analysis at minimal)

**Control Manifest Rules (this layer)**:
- N/A (minimal — no control manifest)

---

## Acceptance Criteria

*From `design/game-brief.md` and `Plan.md` (Design Bible update, 17 Dec 2026):*

- [ ] A match with empty player slots fills them with bots up to the match size.
- [ ] Bot hits use the same rank-based damage as player hits (`FPressureRules::Damage`).
- [ ] A PvE introduction plays before a new player's first match, with slow motion that fades out.
- [ ] Parents and buffs appear the first time the player reaches rank A, and not again on later ranks.
- [ ] Bot matches do not start a skill matchmaking queue.
- [ ] Playtest (not automated): a new player lands an S kill in their first match.

---

## Implementation Notes

*minimal: no ADR. Notes from the brief and the existing code:*

- Match rules live in `PressureMatchSubsystem` and `PressureGameMode`. Bot fill belongs there.
- The existing combo rules are pure functions in `Combat/PressureRules.h`, with a rules test. Bot damage should reuse them, not copy them.
- Do not reuse the template `ShooterNPC` and its AI for bots without checking it against the combo rules.

---

## Out of Scope

- Story 002: readability signals.
- Skill matchmaking: parked in the brief until the player base is large enough.

---

## Files

- `Pressure/Source/Pressure/PressureMatchSubsystem.cpp`
- `Pressure/Source/Pressure/PressureGameMode.cpp`
- `Pressure/Source/Pressure/PressureBotController.h` (new)
- `Pressure/Source/Pressure/PressureBotController.cpp` (new)
- `Pressure/Source/Pressure/Tests/PressureBotTest.cpp` (new)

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
- Unlocks: `production/epics/pressure/story-002-readability-signals.md`
