---
phase: 15-libfuturo-adapter-fit
plan: 02
subsystem: host-adapter
tags: [libfuturo, c, gate, marker-check, sha256, e0, env-i, provenance]

# Dependency graph
requires:
  - phase: 15-libfuturo-adapter-fit
    provides: the vendored PROV-0002 header, the 12-function lf_* adapter, and the one-frame adapter-vs-direct tracer from 15-01
provides:
  - a 60-frame fit-check on the fixed 30 neutral / 10 held-I / 20 released schedule with per-frame and whole-audio digest equality
  - observed media and snapshot capability/operation refusals on loaded and unloaded instances
  - scripts/libfuturo-check with geometry-first validation, exactly-once markers, 60 paired digests and a canonical --sample
  - a registered, fail-closed stage_libfuturo that re-verifies the vendored body hash and runs under env -i
affects: [15-libfuturo-adapter-fit, 16]

actuals:
  tokens: 7254
  tasks: 2
  commits: 2
  plan_head_before: c21149ff4dd4b8ccfc78b62a8a81ecc5f29e84d7
  plan_head_after: a2e34fb7b057ca923ca2a1c7090714fa48fe84e0

tech-stack:
  added: []
  patterns:
    - one fixed input schedule driven identically by the adapter and the direct path, pushing only on a mask change at the returned machine time
    - a typed-marker checker that validates the full profile shape before any count so a geometry mutation is attributed correctly
    - a fail-closed gate stage that re-verifies the vendored body hash and marker and runs the harness under env -i with scratch HOME/TMPDIR

key-files:
  created:
    - scripts/libfuturo-check
  modified:
    - hosts/libfuturo/fitcheck.c
    - scripts/check

key-decisions:
  - "The 60-frame schedule is one static table used by both paths; neither path pushes a zero mask at load, and each pushes only when the mask changes."
  - "Capability queries require the exact LF_OK/supported=1 or LF_UNSUPPORTED/supported=0 pair; the media and snapshot operations are observed on the loaded instance and the three snapshot operations again on an unloaded instance."
  - "The checker validates the full LF_PROFILE shape first and pairs LF_FRAME with LF_DIRECT_FRAME before the counts, so a geometry mutation is reason=geometry and a missing direct line is reason=frame-digest."
  - "stage_libfuturo re-verifies the tail -n +4 body hash f02dfea3... and the line-1 PROV-0002 marker on every run, then rejects any log containing the repository or scratch paths."

patterns-established:
  - "Fixed-schedule adapter fit-check: the same mask table drives lf_set_input/lf_advance and duospool_input_push/duospool_run."
  - "Marker checker: full-shape regex for variable lines, exact once-only lines for fixed results, per-index paired digests, and a canonical --sample for negative controls."
  - "Gate stage: fixture_build_run + stage_build, vendored-hash re-check, env -i run, path-leak rejection, checker verdict mapping 1/2."

requirements-completed: [LF-02, LF-03]

coverage:
  - id: D1
    description: "The fit-check runs 60 frames on the adapter and an independent direct path with the fixed input schedule; every paired RGB24 frame digest and the whole S16 audio digest match, and the fixture colours 0166/0038/01C0 are observed."
    requirement: LF-03
    verification:
      - kind: e2e
        ref: "sh scripts/check --stage libfuturo"
        status: pass
    human_judgment: false
  - id: D2
    description: "The eight capability queries return the exact supported pairs, the five media/snapshot operations return LF_UNSUPPORTED on a loaded instance, and the three snapshot operations return LF_INVALID_ARGUMENT on an unloaded instance."
    requirement: LF-02
    verification:
      - kind: integration
        ref: "build/gate/hosts/libfuturo/libfuturo_fitcheck --rom build/gate/fixtures/consumer-io.pce --frames 60"
        status: pass
    human_judgment: false
  - id: D3
    description: "scripts/libfuturo-check rejects missing, duplicated, mutated and vacuous logs; stage_libfuturo is registered and the full gate passes without CHECK_STAGE_NOT_RUN."
    requirement: LF-03
    verification:
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false

duration: 17min
completed: 2026-12-10
status: complete
---

# Phase 15 Plan 02: LibFuturo Adapter Fit Summary

**A 60-frame adapter-vs-direct fit-check with a fixed input schedule, observed media/snapshot refusals, a fail-closed marker checker, and a registered `libfuturo` gate stage.**

## Performance

- **Duration:** 17 min
- **Started:** 2026-12-10T05:41:30Z
- **Completed:** 2026-12-10T05:58:00Z
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- Expanded the fit-check from one frame to 60 on both paths with the fixed 30 neutral / 10 held-I / 20 released schedule. Each path pushes one mask only when the schedule changes, at the returned machine time; neither pushes a zero mask at load. All 60 `LF_FRAME` digests equal their `LF_DIRECT_FRAME` partners and the whole S16 audio digest matches (`LF_AUDIO frames=112186 min=1869 max=1870`).
- Observed the fixture colours through the adapter's RGB24 surface at row 120 column 0: `LF_INPUT ok neutral_color=0166 held_color=0038 released_color=01C0`.
- Exercised all eight capability queries with the exact status/supported pairs, the five media/snapshot operations on the loaded instance (`LF_UNSUPPORTED`), and the three snapshot operations on an unloaded instance (`LF_INVALID_ARGUMENT`).
- Added `scripts/libfuturo-check`: the full `LF_PROFILE` shape is checked first, every fixed marker exactly once, 60 frame pairs by index with equal 64-hex digests, at least two distinct frame digests, the audio window/digest, the compare line, and the result count. `--sample` emits a canonical valid log; empty, marker-removed, geometry-mutated and digest-mutated logs fail with typed reasons.
- Added and registered `stage_libfuturo` in `scripts/check`: it builds, re-verifies the vendored `tail -n +4` body hash `f02dfea3...` and the line-1 `PROV-0002` marker, runs the fit-check under `env -i` with scratch `HOME`/`TMPDIR`, rejects a path leak, and prints `LIBFUTURO_STAGE ok frames=60 evidence=E0-repeatability-only`. The full gate passed with no `CHECK_STAGE_NOT_RUN`; `TIMING libfuturo 2` (recorded in `build/gate/results.tsv`).

## Task Commits

Each task was committed atomically:

1. **Task 1: Full 60-frame comparison, input schedule, and observed refusals** - `e6943b5` (feat)
2. **Task 2: Marker checker, fail-closed libfuturo stage, and registration** - `a2e34fb` (feat)

**Plan metadata:** committed with the SUMMARY/STATE/ROADMAP update.

## Files Created/Modified

- `hosts/libfuturo/fitcheck.c` - the 60-frame adapter/direct comparison, fixed input schedule, capability/refusal exercise, colour samples, and paired digest/audio checks
- `scripts/libfuturo-check` - the marker validator with geometry-first checking, exactly-once markers, paired frame digests, audio checks and a canonical `--sample`
- `scripts/check` - the `stage_libfuturo` function and its `run_stage libfuturo stage_libfuturo` registration

## Decisions Made

- The fixed schedule is a single static table shared by both paths; frame 0 is neutral and pushes nothing, so the first input event is the held-I mask at frame 30.
- Capability results are printed from the observed `supported` values only after the exact status/supported pair is required; refusal values are printed from the observed statuses.
- The checker pairs `LF_FRAME` with `LF_DIRECT_FRAME` before the line counts so a missing direct line is attributed to `frame-digest`, as the acceptance requires.
- The stage re-checks the vendored header body hash and marker on every run, so a local edit to the pinned contract is a harness error rather than a silent pass.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The schedule initializer had 61 entries**
- **Found during:** Task 1 (build)
- **Issue:** One line carried eleven zeros, so `-Werror` reported excess elements in the 60-entry table.
- **Fix:** Reduced the line to ten entries so the table is exactly 30 zeros, 10 ones, 20 zeros.
- **Files modified:** `hosts/libfuturo/fitcheck.c`
- **Verification:** The gate-preset build succeeds and the run uses the intended schedule.
- **Committed in:** `e6943b5` (Task 1)

**2. [Rule 1 - Bug] `LF_INPUT` printed lowercase hex for the released colour**
- **Found during:** Task 1 (verification)
- **Issue:** `%04x` printed `01c0`, but the required marker line is `released_color=01C0`.
- **Fix:** Switched the colour fields to `%04X`.
- **Files modified:** `hosts/libfuturo/fitcheck.c`
- **Verification:** The exact-line check in the Task 1 verify passes with `LF_INPUT ok neutral_color=0166 held_color=0038 released_color=01C0`.
- **Committed in:** `e6943b5` (Task 1)

**3. [Rule 2 - Missing critical] Checker reported a count reason for a missing direct frame line**
- **Found during:** Task 2 (acceptance review)
- **Issue:** The direct-frame count ran before the per-index pairing, so a missing `LF_DIRECT_FRAME` line failed as `direct_frame_count_59` instead of the required `reason=frame-digest`.
- **Fix:** Moved the 0..59 pairing loop before the count checks; a missing or unequal pair now fails `frame-digest`, and the counts remain as the exactly-60 guard.
- **Files modified:** `scripts/libfuturo-check`
- **Verification:** A log with one direct frame line removed fails with `LIBFUTURO_RESULTS FAIL reason=frame-digest`; the canonical sample still passes.
- **Committed in:** `a2e34fb` (Task 2)

---

**Total deviations:** 3 auto-fixed (2 bugs, 1 missing critical behavior)
**Impact on plan:** All were necessary for the task verifications and the acceptance wording; no scope creep, no dependency, no core API change.

## Issues Encountered

- The full gate ran green on the first attempt (`CHECK RESULT PASS`, exit 0) with the new stage at 2 seconds, so the fast-gate budget is unaffected.

## Known Stubs

None. Every marker is built from returned adapter fields or observed statuses; no placeholder data flows to the result.

## Threat Flags

None beyond the plan's threat model. The stage's `env -i` run, path-leak rejection, vendored-hash re-check and exact-marker checker implement T-15-06, T-15-07, T-15-08 and T-15-SC.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The bounded 60-frame evidence LF-02 and LF-03 require is now gate-enforced and cannot pass silently or vacuously.
- Plan 15-03 can add the adapter README (LF-04), the integration evidence report, and any negative-control stage on top of the registered `libfuturo` stage.
- No LibFuturo adoption, contract change, or compatibility claim is made; all results are E0 repeatability/integration.

---
*Phase: 15-libfuturo-adapter-fit*
*Completed: 2026-12-10*

## Self-Check: PASSED
