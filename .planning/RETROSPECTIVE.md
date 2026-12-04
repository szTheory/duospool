# Retrospective

## Milestone: v1 — First Vertical Slice

**Shipped:** 2026-12-01 (locally; not pushed)
**Phases:** 8 (incl. 04.1 and 05.1) | **Plans:** 114

### What Was Built
A deterministic C11 PC Engine/TG-16 core for one named HuCard profile (`pce-hucard-2btn` r1): HuCard loader with typed refusals, HuC6280 CPU/bus/timer/IRQ/pad, VCE/VDC raw video with sprites, PSG raw audio with LFO, a headless runner with per-observation artifacts and `--verify`, an installed-package consumer proof, staged fuzz and bench workflows, and a fail-closed gate (`scripts/check`, 413 results, 33 controls, 228 selftest mutations).

### What Worked
- Pre-registered protocol and fail-closed gates; every checker has a must-fail control.
- Splitting oversized phases (4 → 4.1, 5 → 5.1) at explicit cuts.
- Re-verifying earlier phases after a late phase changed shared files.

### What Was Inefficient
- 114 plans for 8 phases; Phase 2 and 3 plan counts (22, 38) were high.
- Earlier phase verifications went stale when Phase 6 touched shared scripts, needing a re-verify pass.
- No hosted CI run since Phase 5.1; the push is gated on the owner.

### Patterns Established
- Evidence tier named on every claim; matching hashes are labelled repeatability only.
- Single source tables (`outcomes.def`, `refusals.def`) synced by gate stages.

### Key Lessons
- Push and observe CI earlier than the end of the milestone; 7 Phase 6 stages have never run on a hosted runner.
- Make stage inventory fail closed so a deleted `run_stage` line cannot pass.

### Cost Observations
- Model mix and session counts were not recorded.

## Milestone: v1.2 — Owner-first Host Workflow Discovery

**Shipped:** 2026-12-04 (locally; not pushed)
**Phases:** 1 | **Plans:** 1 | **Tasks:** 1

### What Was Built
A source-linked local HuCard play scenario, host/core responsibility map, current installed-consumer gap analysis, and acceptance evidence handoff for `pce-hucard-2btn@r1`. The recommendation is native macOS for a later consumer; no host, API, package, CI workflow, or content session was implemented.

### What Worked
- The source and code review distinguished existing installed-consumer evidence from operations the current API cannot expose.
- Semantic verification, review, integration checking, and milestone audit gave useful evidence for this documentation-only phase without human UAT.
- Rights boundaries and owner-only acceptance prerequisites stayed explicit.

### What Was Inefficient
- Review found a proof-order gap: a consumer cannot verify live input or raw video through an API that exposes neither. The handoff needed a correction pass to make the minimal interface candidate part of a separately approved feasibility proof.
- Quick-task folders have no milestone provenance, so they could not be safely grouped into this archive; they remain separate.

### Patterns Established
- When a required consumer operation is absent from the current API, include the smallest candidate interface as provisional proof material, then gather installed-consumer evidence before any stable API/ABI decision.
- Record semantic verification separately from conventional behavior-test coverage; the latter remains partial for this docs-only phase.

### Key Lessons
- A documented host direction is planning input, not implementation approval.
- Exact content identity, provenance, owner declarations, input action, expected response, and time bound remain prerequisites for any owner-content acceptance.
- Keep hashes as identifiers or repeatability evidence unless an independent oracle supports the correctness claim.

### Cost Observations
- The full local `sh scripts/check` gate passed before the archive checkpoint. No hosted CI run or push occurred.
- Model mix, session count, and token cost were not recorded, so no cost breakdown is available.
