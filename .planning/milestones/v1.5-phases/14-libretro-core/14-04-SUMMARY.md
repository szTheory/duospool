---
phase: 14-libretro-core
plan: 04
subsystem: host-adapter
tags: [libretro, gate, marker-checker, negative-controls, source-mutation, evidence]

# Dependency graph
requires:
  - phase: 14-libretro-core
    plan: 03
    provides: the full LIBRETRO_* marker set from the harness (input, reset, unload, lifecycle)
  - phase: 14-libretro-core
    plan: 02
    provides: the validated 60-frame/2-cycle frame and audio digests and the boot-frame skip
  - phase: 14-libretro-core
    plan: 01
    provides: the core module, the headless harness, and the .info metadata
provides:
  - scripts/libretro-check, a fail-closed marker validator with a canonical --sample
  - the libretro gate stage (build, 60 frames, contract mode, .info and path-leak checks)
  - the libretro-negatives stage (seven log mutations and one source mutation)
  - the control-mutate rule for the fixed DS_LIBRETRO_WIDTH constant
  - hosts/libretro/README.md with the fixed contract and the E0-only limit
affects: [15, 16]

# Actuals (#2632). The plan carried no estimate; tokens are chars/4 over the realized diff.
actuals:
  tokens: 5862
  tasks: 3
  commits: 3
  plan_head_before: 24feff6628d9bb7a774478b768610c2a2ba3ca69
  plan_head_after: 33a96ee5ee0c3dd81b5230f3bdebdbad28559a83

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "A fail-closed marker checker with a canonical --sample; every required marker is counted exactly once and the digests/counters are cross-checked"
    - "Geometry is checked before the unique-marker count so a wrong or absent geometry line is attributed to reason=geometry"
    - "Negative controls mutate the real log (or the canonical sample) and require a typed LIBRETRO_RESULTS FAIL reason= line"
    - "The source mutation compiles a scratch module from the live source with control-mutate and the gate flags against build/gate/libduospool.a"
    - "run_stage surfaces a passing stage's *_STAGE ok / *_NEG_RESULT ok summary line for focused --stage runs"

key-files:
  created:
    - scripts/libretro-check
    - tests/gate/libretro/source-mutation.rule
    - hosts/libretro/README.md
  modified:
    - scripts/check

key-decisions:
  - "Geometry is validated before the unique-marker count: the width-mutated harness stops at the input colour check before it can print any run marker, so the geometry line must be checked first to fail with reason=geometry"
  - "run_stage prints a passing stage's summary marker on success; the plan's verifies read LIBRETRO_STAGE and LIBRETRO_NEG_RESULT from the --stage stdout, which run_stage previously discarded"
  - "The negatives stage builds its own fixture and gate artifacts so --stage libretro-negatives is runnable standalone and the source mutation always has the harness, module, and archive"
  - "The source mutation requires an unmutated main+contract baseline to pass first; a harness exit of 0 or 1 is accepted, while a signal death or exit 2 is CONTROL BROKEN"

patterns-established:
  - "A marker checker's --sample is exercised as a real log by the negatives stage when the gate log is absent"
  - "A source mutation proves the harness observes the real core, not a vacuous log"

requirements-completed: [LR-06]

coverage:
  - id: D1
    description: "scripts/libretro-check validates the complete marker inventory exactly once and cross-checks the cycle digests, frame/audio counts, and input polls"
    requirement: LR-06
    verification:
      - kind: integration
        ref: "sh scripts/libretro-check --sample; sh scripts/libretro-check build/gate/libretro.out"
        status: pass
    human_judgment: false
  - id: D2
    description: "The libretro gate stage builds the module and harness, runs the fixture for 60 frames in two cycles plus the contract mode, and passes"
    requirement: LR-06
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libretro -> CHECK libretro PASS; LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only"
        status: pass
    human_judgment: false
  - id: D3
    description: "The libretro-negatives stage proves seven log mutations and one source mutation fail closed"
    requirement: LR-06
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libretro-negatives -> CHECK libretro-negatives PASS; LIBRETRO_NEG_RESULT ok controls=8 evidence=E0-repeatability-only"
        status: pass
    human_judgment: false
  - id: D4
    description: "hosts/libretro/README.md documents the fixed 256x240/59.826 fps/111862 Hz/2-button contract, the unsupported save states/rewind/run-ahead/core options, the singleton rule, and the E0-only limit, with no claim"
    requirement: LR-06
    verification:
      - kind: other
        ref: "grep -qF SPDX and 'sh scripts/check --stage libretro' hosts/libretro/README.md"
        status: pass
    human_judgment: true
    rationale: "The claim-free prose wording is a judgment call; the SPDX and harness-command greps are automated, but the prohibition on accuracy/compatibility/support claims is not machine-checked for hosts/."

# Metrics
duration: 15 min
completed: 2026-12-10
status: complete
---

# Phase 14 Plan 04: Libretro Gate Stage Summary

**A fail-closed libretro gate: a marker checker with a canonical sample, a 60-frame stage that also runs the contract mode, and eight negative controls including a compiled source mutation.**

## Performance

- **Duration:** ~15 min
- **Started:** 2026-12-10T01:47:00Z
- **Completed:** 2026-12-10T02:10:00Z
- **Tasks:** 3
- **Files modified:** 4

## Accomplishments

- Added `scripts/libretro-check`, which requires every `LIBRETRO_*` marker exactly once, validates the 60 frame lines (indices 0..59, every `nonblack=61440`), the frames/audio/input shapes, the eight exact button masks, and the two cycle lines, and cross-checks the cycle frame and audio digests and the input polls/runs. It ships a complete `--sample` that passes its own checker.
- Registered `stage_libretro`: it builds the module and harness, runs `consumer-io.pce` for 60 frames in two cycles and the contract mode under `env -i` with a scratch `HOME`/`TMPDIR`, rejects a log that leaks the repository/scratch/package path, and asserts the `.info` no-save-state, no-core-options, and no-fullpath lines.
- Registered `stage_libretro_negatives`: seven log mutations (remove serialize, wrong width, zero nonblack, duplicate frame, changed cycle digest, digest_match 0, wrong API version) and one source mutation (`DS_LIBRETRO_WIDTH 256u` -> `255u`) each fail closed with a typed reason; the source mutation compiles a scratch module and requires `reason=geometry`.
- Wrote `hosts/libretro/README.md` with the fixed 256x240 / 59.826 fps / 111,862 Hz / 2-button contract, the unsupported save states, rewind, run-ahead, and core options, the single-threaded singleton rule, and the E0-only limit.

## Task Commits

Each task was committed atomically:

1. **Task 1: Add the libretro marker checker with a canonical sample** - `a4b2b4a` (feat)
2. **Task 2: Register the libretro gate stage and run the harness** - `fa33146` (feat)
3. **Task 3: Add the libretro negatives, source mutation, and host README** - `33a96ee` (feat)

**Plan metadata:** see the final docs commit (SUMMARY, STATE, ROADMAP, REQUIREMENTS).

## Verification

- `sh scripts/check --stage libretro` -> `CHECK libretro PASS` and `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only` (2 s in the full run).
- `sh scripts/check --stage libretro-negatives` -> `CHECK libretro-negatives PASS` and `LIBRETRO_NEG_RESULT ok controls=8 evidence=E0-repeatability-only` (4 s in the full run).
- Full `sh scripts/check`: both new stages PASS, no `CHECK_STAGE_NOT_RUN` line, but the run ends `CHECK RESULT FAIL` on the pre-existing `rights-tree` stage (see `deferred-items.md`). That failure is present at the plan base commit `24feff6` and is unrelated to this plan.

## Timing

- `TIMING libretro 2`
- `TIMING libretro-negatives 4`

## Files Created/Modified

- `scripts/libretro-check` - the marker validator, cross-checks, and `--sample`.
- `scripts/check` - `stage_libretro`, `stage_libretro_negatives`, both registrations, and the passing-stage summary-marker surfacing in `run_stage`.
- `tests/gate/libretro/source-mutation.rule` - the four-key `control-mutate` rule for `DS_LIBRETRO_WIDTH`.
- `hosts/libretro/README.md` - the fixed contract, harness command, optional RetroArch smoke, and E0-only limit.

## Decisions Made

- **Geometry first.** The checker validates `LIBRETRO_GEOMETRY ok width=256 height=240` before the unique-marker count and the AV-info line. The width-mutated harness stops at the input colour check and prints no geometry line; checking geometry first is what makes the source mutation fail with `reason=geometry` rather than a missing-marker reason.
- **Surface passing stage markers.** `run_stage` now prints a passing stage's `*_STAGE ok` / `*_NEG_RESULT ok` line. The plan's verifies read those lines from `--stage` stdout, which `run_stage` discarded on success; a full run still prints one `CHECK` line per stage plus these summary lines.
- **Negatives build their own inputs.** `stage_libretro_negatives` calls `fixture_build_run` and `stage_build` so a focused `--stage libretro-negatives` run has the harness, module, fixture, and archive the source mutation needs.
- **Source-mutation baseline and exit codes.** The stage runs an unmutated main+contract baseline and requires it to pass the checker before judging the mutated module. The mutated harness exits 1 at the input colour check (expected), so exit 0 or 1 proceeds to the checker; a signal death or exit 2 is `CONTROL BROKEN`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] `run_stage` discarded a passing stage's result line**
- **Found during:** Task 2 (register the libretro stage)
- **Issue:** The plan's Task 2 and Task 3 verifies grep `LIBRETRO_STAGE` and `LIBRETRO_NEG_RESULT` from the `--stage` stdout, but `run_stage` only printed a stage's captured output on failure, so the markers never reached stdout.
- **Fix:** On a successful stage, `run_stage` now prints the lines matching `^[A-Z][A-Z0-9_]*_(STAGE|NEG_RESULT) ok ` from the captured output.
- **Files modified:** `scripts/check`
- **Verification:** `sh scripts/check --stage libretro` prints `CHECK libretro PASS` and `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only`.
- **Committed in:** `fa33146` (Task 2 commit)

**2. [Rule 3 - Blocking] The geometry check had to precede the unique-marker count**
- **Found during:** Task 3 (source mutation)
- **Issue:** The plan put the geometry check after the unique-marker count, but the width-mutated harness aborts at `input_colour` and prints no geometry line, so the unique-marker count failed first with a missing-marker reason instead of `reason=geometry`.
- **Fix:** `scripts/libretro-check` validates the exact geometry line before the unique-marker count.
- **Files modified:** `scripts/libretro-check`
- **Verification:** the width-mutated log yields `LIBRETRO_RESULTS FAIL reason=geometry`.
- **Committed in:** `a4b2b4a` (Task 1 commit)

**3. [Rule 3 - Blocking] The negatives stage needed its own build inputs**
- **Found during:** Task 3 (negatives stage)
- **Issue:** A focused `--stage libretro-negatives` run does not run `build` or `fixture-build`, but the source mutation needs the harness, the module, `build/gate/libduospool.a`, and `consumer-io.pce`.
- **Fix:** `stage_libretro_negatives` calls `fixture_build_run` and `stage_build` first.
- **Files modified:** `scripts/check`
- **Verification:** `sh scripts/check --stage libretro-negatives` passes from a focused run.
- **Committed in:** `33a96ee` (Task 3 commit)

---

**Total deviations:** 3 auto-fixed (3 blocking)
**Impact on plan:** All three are necessary for the plan's own verifies to run; none changes the gate's fail-closed behavior or adds a claim.

## Issues Encountered

- The width mutation is caught by the harness's input colour check before the geometry line is printed. This is why the checker validates geometry first and why the negatives stage accepts a harness exit of 1 for the mutated run; the checker's `reason=geometry` is the assertion, not the harness exit status.
- The full gate ends `CHECK RESULT FAIL` on `rights-tree`, which flags `.planning/STATE.md` (invalid UTF-8) and `14-01-PLAN.md` (a 4557-byte line). Both conditions exist at the plan base commit and neither file is touched by this plan; it is logged in `deferred-items.md` and left unfixed per the scope boundary.

## User Setup Required

None - no external service configuration required. No package manager ran and no dependency was added.

## Known Stubs

None. The save-state entry points remain intentional fixed refusals required by LR-05, not placeholders.

## Threat Flags

None. T-14-08 (exactly-once markers, a canonical sample, typed refusals, `CONTROL BROKEN`) and T-14-09 (env -i, scratch HOME/TMPDIR, path-leak rejection) are implemented as planned; no new trust-boundary surface was introduced.

## Next Phase Readiness

- The libretro core is now a fast, fail-closed gate stage with a negative-control matrix. Phase 15 and 16 can rely on `sh scripts/check` to reject a broken adapter or a vacuous marker log.
- The optional RetroArch smoke remains manual and is never a gate result, as planned.

---
*Phase: 14-libretro-core*
*Completed: 2026-12-10*

## Self-Check: PASSED

All four plan artifacts exist (`scripts/libretro-check`, `tests/gate/libretro/source-mutation.rule`, `hosts/libretro/README.md`, and the updated `scripts/check`), and the three task commits (`a4b2b4a`, `fa33146`, `33a96ee`) are ancestors of HEAD.
