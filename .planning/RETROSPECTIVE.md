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
