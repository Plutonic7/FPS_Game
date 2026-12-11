## Review — 2026-12-10 — Verdict: NEEDS REVISION
Review mode: full · Workflow: full
Scope signal: XL (rough; producer should verify)
Specialists: game-designer, systems-designer (also qa-lead), network-programmer, ux-designer, creative-director
Blocking items: 4 designer decisions open | Editor fixes: applied
Summary: The core idea is strong and needs none of the designer's choices overturned. As first written S was effectively unreachable, heal and boost were often unselectable and core rules were undefined. Server authority is a build blocker.
Findings:
- [BLOCKING] Formulas: bar sizes miss the six-hit example route (open decision)
- [BLOCKING] Paths and finishers: ultimate has no counter for instant-hit weapons (open decision)
- [BLOCKING] Health and damage: 30 at A is 12 hits, so the ultimate dominates (open decision)
- [BLOCKING] Loadout: unlocks, kept advanced weapon and refills snowball (open decision)
- [FIXED] Formulas: repeat penalty made S unreachable
- [FIXED] Combo flow: pellet counting, heal and boost selectability, weapon-lock fallback
- [RECOMMENDED] Dependencies: ungated heal RPC in existing code

### Designer decisions — 2026-12-11 (not re-reviewed)
- About 15 hits to S; bar sizes reset to match.
- Ultimate escape: dash only.
- A-rank damage stays 30 (reviewers recommended 60-90).
- Advanced weapon drops on death.
