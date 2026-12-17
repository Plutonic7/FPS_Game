# Epic: Pressure (MVP)

> **Source**: `design/game-brief.md` (Pressure, reverse-documented 2026-12-17 at commit 358f576)
> **Engine**: Unreal Engine 5.9, C++ primary (`project.yaml`)
> **Rigor**: minimal · no ADRs, no control manifest, no GDD. The brief is the design record.

## Goal

Pressure is a competitive first-person arena shooter: build a combo from rank C to S with varied weapons and movement, then cast an ultimate to finish a victim. *(from the brief's Pitch)*

## Scope

Unbuilt items from the brief's Features list and Your systems list. Built items (combo, movement, arsenal, loadout, harpoon, parry, ultimate windup) are not part of this epic.

## Order

1. **Core:** bot matches and PvE introduction (story 001), then readability signals (story 002).
2. **Deepen:** ship hub (story 003), then items and inspect (story 004).

`Plan.md` is the source of truth. The two-phase team match in the code is superseded, and replacing it with the 6-player free-for-all is not yet a story in this epic.

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | Bot matches and PvE introduction | Integration | Ready | N/A (minimal) |
| 002 | Readability signals | Visual/Feel | Ready | N/A (minimal) |
| 003 | Ship hub, deepen | Integration | Ready | N/A (minimal) |
| 004 | Items and inspect, deepen | Visual/Feel | Ready | N/A (minimal) |
