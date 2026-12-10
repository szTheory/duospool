---
phase: 15-libfuturo-adapter-fit
plan: 03
subsystem: host-adapter
tags: [libfuturo, c, gate, negatives, control-mutate, readme, e0, provenance]

# Dependency graph
requires:
  - phase: 15-libfuturo-adapter-fit
    provides: the vendored PROV-0002 header, the 12-function lf_* adapter, the 60-frame fit-check, scripts/libfuturo-check, and the registered stage_libfuturo from 15-01/15-02
provides:
  - hosts/libfuturo/README.md documenting the frame-boundary input limit, the HuCard-only content limit, the no-stable-ABI local/unpushed pin, and the E0 limit
  - libfuturo_readme_ok enforcement in stage_libfuturo
  - a corrected docs/integration/libfuturo/README.md that points at the adapter instead of denying it
  - a registered libfuturo-negatives stage proving seven log mutations, one DS_LF_WIDTH source mutation, and one README claim-word mutation fail closed
affects: [15-libfuturo-adapter-fit, 16]

actuals:
  tokens: 4253
  tasks: 2
  commits: 2
  plan_head_before: 956ab995752c08e415c68c690b96ad0221ef00f5
  plan_head_after: 025af4e293d903fd210fb0c63ff6a045c62aa73a

tech-stack:
  added: []
  patterns:
    - a README helper that requires a fixed literal list and rejects the docs-check withheld-claim-word expression
    - a negatives stage that proves each checker, source mutation, and README rule can fail
    - a source mutation compiled against the built archive with the gate warning set, where a compile failure or crash is CONTROL BROKEN

key-files:
  created:
    - hosts/libfuturo/README.md
    - tests/gate/libfuturo/source-mutation.rule
  modified:
    - docs/integration/libfuturo/README.md
    - scripts/check

key-decisions:
  - "The adapter README states the fixed contract, the frame-boundary input limit, the HuCard-only content limit, the no-stable-ABI pin, and the E0 limit, using the exact 358995 and no stable ABI literals the gate greps."
  - "libfuturo_readme_ok enforces a fixed required-text list and the same withheld-claim-word expression as scripts/docs-check; stage_libfuturo calls it after the path-leak check and returns 2 on a miss."
  - "The source mutation changes DS_LF_WIDTH from 256u to 255u, which drives both lf_get_profile's video_width and the lf_run_result video_width, so the mutated fit-check prints geometry=255x240 and the checker fails reason=geometry first."
  - "The README control appends one sentence holding compatible to a scratch copy and requires libfuturo_readme_ok to reject it; a passing control is CONTROL BROKEN."

patterns-established:
  - "README enforcement: a fixed literal list plus the shared claim expression, called from the stage before its summary marker."
  - "Negatives stage: seven log mutations with typed reasons, one source mutation compiled against the built archive, and one README mutation; a passing or broken control returns 1, a missing artifact returns 2."

requirements-completed: [LF-04, LF-01, LF-02, LF-03]

coverage:
  - id: D1
    description: "hosts/libfuturo/README.md documents the fixed contract, the frame-boundary input limit, the HuCard-only content limit, the no-stable-ABI local/unpushed pin, and the E0 limit with no withheld claim word; stage_libfuturo enforces it."
    requirement: LF-04
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libfuturo"
        status: pass
    human_judgment: false
  - id: D2
    description: "libfuturo-negatives proves seven log mutations, one DS_LF_WIDTH source mutation, and one README claim-word mutation fail closed, and prints LIBFUTURO_NEG_RESULT ok controls=9."
    requirement: LF-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libfuturo-negatives"
        status: pass
    human_judgment: false
  - id: D3
    description: "docs/integration/libfuturo/README.md no longer says no adapter exists, points at hosts/libfuturo/README.md, and keeps every MISMATCHES.tsv row and verdict untouched."
    requirement: LF-04
    verification:
      - kind: integration
        ref: "sh scripts/check --stage docs-claims"
        status: pass
    human_judgment: false
  - id: D4
    description: "Both new stages are registered and a full gate prints CHECK RESULT PASS with no CHECK_STAGE_NOT_RUN line."
    requirement: LF-01
    verification:
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false

duration: 18min
completed: 2026-12-10
status: complete
---

# Phase 15 Plan 03: LibFuturo Adapter Fit Summary

**The adapter limits are documented and enforced, and a registered `libfuturo-negatives` stage proves the checker, the `DS_LF_WIDTH` source mutation, and the README claim-word rule all fail closed.**

## Performance

- **Duration:** 18 min
- **Started:** 2026-12-10T05:55:00Z
- **Completed:** 2026-12-10T06:13:23Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Added `hosts/libfuturo/README.md` with the fixed contract (`duospool-pce-hucard-2btn-v1`, `duospool-hucard-default`, 256x240 RGB24, 111862/1 Hz audio, 59826/1000 fps, 358995 master clocks per advance, one PCM sample per 192 master clocks, and the statement that the master-clock Hz is not a repository constant), the frame-boundary input limit, the HuCard-only content limit, the no-stable-ABI local/unpushed pin `f13f3a8` with both SHA-256 values, and the E0 limit. It holds no withheld claim word.
- Added `libfuturo_readme_ok` to `scripts/check`: it requires the fixed literal list and rejects the same withheld-claim-word expression as `scripts/docs-check`. `stage_libfuturo` calls it after the path-leak check and returns 2 on a miss.
- Corrected `docs/integration/libfuturo/README.md`: the sentence that denied the adapter's existence now says no LibFuturo implementation code is copied, the pinned header is vendored at `hosts/libfuturo/libfuturo.h` under `PROV-0002`, a fit-check adapter lives at `hosts/libfuturo/` and is not adoption, and it points at `hosts/libfuturo/README.md`. No `MISMATCHES.tsv` row or verdict changed.
- Added and registered `stage_libfuturo_negatives` and `tests/gate/libfuturo/source-mutation.rule`. Seven log mutations (remove `LF_REFUSAL`, geometry 255x240, a changed frame-0 digest, a duplicate frame line, `audio_digest_match=0`, remove `LF_CAPABILITY`, audio min/max out of window) each produce a typed `LIBFUTURO_RESULTS FAIL reason=` line. The source mutation changes `DS_LF_WIDTH` to 255u, compiles a scratch adapter against `build/gate/libduospool.a` with the gate flags, and the checker fails `reason=geometry`. The README control appends `compatible` to a scratch copy and requires the helper to reject it. The stage prints `LIBFUTURO_NEG_RESULT ok controls=9 evidence=E0-repeatability-only`.
- The full gate prints `CHECK RESULT PASS` (exit 0) with 75 CHECK lines and no `CHECK_STAGE_NOT_RUN` for either new stage.

## Task Commits

Each task was committed atomically:

1. **Task 1: Adapter README, README enforcement, and the stale integration note** - `45ac771` (feat)
2. **Task 2: The libfuturo-negatives stage, the source mutation, and the README control** - `025af4e` (feat)

**Plan metadata:** committed with the SUMMARY/STATE/ROADMAP update.

## Files Created/Modified

- `hosts/libfuturo/README.md` - the LF-04 limits, the fixed contract, the no-stable-ABI pin warning, and the E0 limit
- `docs/integration/libfuturo/README.md` - the corrected adapter statement and pointer; rows and verdicts unchanged
- `scripts/check` - `libfuturo_readme_ok`, its call in `stage_libfuturo`, `stage_libfuturo_negatives`, and the registration
- `tests/gate/libfuturo/source-mutation.rule` - the one-line `control-mutate` rule for `DS_LF_WIDTH`

## Gate Timing

- `TIMING libfuturo 3`
- `TIMING libfuturo-negatives 5`

Both are recorded in `build/gate/results.tsv`.

## Decisions Made

- The README helper checks a fixed literal list, not a free-form paragraph, so a deleted limit or a drifted rate turns the stage red.
- The source mutation reuses `scripts/control-mutate` and the built archive; the mutated fit-check prints `geometry=255x240` and the checker's geometry-first check fails before any digest comparison.
- The README control uses the real withheld word `compatible`, so the control proves the expression, not a synthetic token.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None. The full gate ran green on the first attempt; the two new stages add 3 s and 5 s.

## Known Stubs

None. Every README statement is enforced by a literal, every control is built from the real log or a real compile, and no placeholder data flows to a result.

## Threat Flags

None beyond the plan's threat model. `libfuturo_readme_ok` and the negatives stage implement T-15-10, T-15-11 and T-15-SC.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- LF-04 is documented and gate-enforced, and the new stages are demonstrably able to fail.
- Phase 15 is complete at the plan level; no LibFuturo adoption, contract change, or compatibility claim is made, and all results remain E0 repeatability/integration.

---
*Phase: 15-libfuturo-adapter-fit*
*Completed: 2026-12-10*

## Self-Check: PASSED
