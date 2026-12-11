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

## Review — 2026-12-11 — Verdict: APPROVED
Review mode: lean (one fresh reviewer as creative-director and systems-designer/qa-lead, then a confirmation pass) · Workflow: full
Scope signal: XL
Specialists: creative-director, systems-designer
Blocking items: 0 | Recommended: 0
Summary: No blocking items remain for the first two build stages (teams and player state; server combo and damage floor). Later stages and the open questions were not judged ready. Existing code was not checked in this pass.
Prior verdict resolved: Yes
Findings:
- none
Reviewed-Content-Hash: ../FPS_Game-combo/design/gdd/combo-system.md 24e9ae131a8d3b2624962e46e6870c919a694a38
Reviewed-Content-Hash: design/registry/entities.yaml dfeacb02917f751cb1dfd88cf490c7ec3d8d2d0f
Reviewed-Content-Hash: .claude/skills/design-review/SKILL.md 4dcc8b81162613c757144532f1b72708ab3ba27f

## Review — 2026-12-11 (whole document) — Verdict: NEEDS REVISION
Review mode: full · Workflow: full
Scope signal: XL
Specialists: game-designer, systems-designer (also qa-lead), network-programmer, ux-designer, creative-director
Blocking items: 3 designer decisions open | Editor fixes: applied
Summary: The settled core holds. One exploit (axe re-smacks reach S with one button), one false acceptance criterion and several undefined rules.
Prior verdict resolved: Yes
Findings:
- [BLOCKING] Axe: unlimited re-smacks count as hits (open decision)
- [BLOCKING] Timer: reaching C takes 3.0 s of a 3.3 s window (open decision)
- [BLOCKING] Finishers: an escape grapple at A can spend S on boost (open decision)
- [FIXED] AC11, hit marks, grapple steps, V priority, own-axe parry, coin damage events, letter build, HUD overlaps
- [RECOMMENDED] Server rules for volleys, hit order, coin window and homing (technical design)

### Designer decisions — 2026-12-11
- One smack per axe throw.
- No timer before the opening hit (reviewers noted C can then be held indefinitely).
- At A, a grapple step needs the enemy near the crosshair.

## Review — 2026-12-11 (confirmation) — Verdict: APPROVED
Review mode: lean (creative-director confirmation of the full review) · Workflow: full
Scope signal: XL
Specialists: creative-director
Blocking items: 0 | Recommended: 1
Summary: Approved for build stages 1-3 (teams and player state; server combo and damage floor; lit locking with prediction). Stages 4-7 each need review once their open questions are answered. Existing code and network feasibility were not checked in this pass.
Prior verdict resolved: Yes
Findings:
- [RECOMMENDED] Parry: say whether a perfect-parry return is the opening hit
Reviewed-Content-Hash: ../FPS_Game-combo/design/gdd/combo-system.md 01a876fc35c1b670ef1e4e6f33cd6eb778d2a8e7
Reviewed-Content-Hash: design/registry/entities.yaml dfeacb02917f751cb1dfd88cf490c7ec3d8d2d0f
Reviewed-Content-Hash: .claude/skills/design-review/SKILL.md 4dcc8b81162613c757144532f1b72708ab3ba27f
