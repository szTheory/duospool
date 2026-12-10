---
phase: 16-evidence-and-documentation
plan: 04
subsystem: documentation
tags: [ci-timings, integration-report, local-not-ci, adapter-stages, build-01]

requires:
  - phase: 16-01
    provides: the v1.5 integration report skeleton and the report claim-word rule
  - phase: 16-02
    provides: the README host-adapter section
  - phase: 16-03
    provides: the gate-enforced vendored notices in the adapter stages
provides:
  - the Phase 16 v1.5 adapter stages local-not-CI section in docs/ci-timings.md
  - the report's Measured gate-cost snapshot table and the dependency/CI-neutrality facts
affects: [16-verification, milestone-audit]

actuals:
  tokens: 636
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - one warm full sh scripts/check --timing run is the measurement of record
    - local readings are labelled local-not-CI and never become a CI row or projection

key-files:
  created: []
  modified:
    - docs/ci-timings.md
    - docs/integration/v1.5-integration-report.md

key-decisions:
  - "The four adapter stages measured 2/3/3/4 s (sum 12) in one warm full gate at b3789da; the durable record was later refreshed on the final tree at bdd28f9 to 3/3/3/4 (sum 13 of 599 s)."
  - "The report cites the ci-timings Phase 16 section as the measurement of record and repeats the same table."
  - "No hosted run includes the stages; no CI row, projection, cache, dependency or workflow change is added."

patterns-established:
  - "Local measurement of record: append the section after the previous phase, state the run, and cite it from the report."

requirements-completed: [BUILD-01]

coverage:
  - id: D1
    description: "A local-not-CI ci-timings section records one warm full timed gate run and the four adapter stage seconds with their sum."
    requirement: BUILD-01
    verification:
      - kind: integration
        ref: "sh scripts/check --timing -> CHECK RESULT PASS; Task 1 automated verify"
        status: pass
    human_judgment: false
  - id: D2
    description: "The integration report's Measured gate-cost snapshot carries the same readings and cites the ci-timings section."
    requirement: BUILD-01
    verification:
      - kind: integration
        ref: "Task 2 automated verify (snapshot rows, sum, core-boundary, public-api, workflow)"
        status: pass
    human_judgment: false

duration: 16min
completed: 2026-12-10
status: complete
commits: 2
plan_head_before: b3789da4cdd332b61f5a757608ed9eec360137aa
plan_head_after: 6fba93b
---

# Phase 16 Plan 04: Local v1.5 adapter stage cost and the report snapshot Summary

**One warm full `sh scripts/check --timing` run measured the four adapter stages at 2/3/3/4 s (sum 12) at b3789da and recorded it as a local-not-CI measurement; after the review fixes the record was refreshed on the final tree at bdd28f9 to 3/3/3/4 (sum 13 of 599 s), and that refreshed value is the measurement of record cited by the integration report.**

## Performance

- **Duration:** 16 min
- **Started:** 2026-12-10T12:26Z (approx., gate start)
- **Completed:** 2026-12-10
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Ran one full timed gate on a warm tree at `b3789da`; it ended `CHECK RESULT PASS` with 74 stages and 743 summed stage seconds. The final-tree refresh at `bdd28f9` ended `CHECK RESULT PASS` with 74 stages and 599 summed stage seconds.
- Appended `## Phase 16 v1.5 adapter stages (local, not CI)` to `docs/ci-timings.md` with the date, commit, machine, start load, command, whole-second resolution, the four stage rows and the sum row.
- Added the matching `| Stage | Seconds | Note |` table to the report's `## Measured gate-cost snapshot`, citing the ci-timings section as the measurement of record.
- Confirmed `core-boundary`, `public-api` and `workflow` are PASS and `.github/workflows/gate.yml` is unchanged at `4f5ab92`; the report already recorded the `nm -u`/`otool -L` link surface (system C library only).

## Task Commits

Each task was committed atomically:

1. **Task 1: Measure one full timed gate run and append the local-not-CI section** - `9b44974` (docs)
2. **Task 2: Put the measured snapshot in the report and confirm the dependency and CI evidence** - `6fba93b` (docs)

**Plan metadata:** (this SUMMARY commit) (docs: complete plan)

## Files Created/Modified

- `docs/ci-timings.md` - the new Phase 16 local-not-CI section with the four stage readings and their sum.
- `docs/integration/v1.5-integration-report.md` - the Measured gate-cost snapshot table and the local-not-CI statement.

## Decisions Made

- The measurement is one warm full gate run at `b3789da` (load 11.94 / 13.62 / 15.43 at start), later refreshed at `bdd28f9` (load not recorded), not a focused `--stage` run, so no cold build or package install is counted.
- Readings are whole seconds from the gate's own clock. At `b3789da`: `libretro` 2, `libretro-negatives` 3, `libfuturo` 3, `libfuturo-negatives` 4, sum 12. At the final tree `bdd28f9` (measurement of record): `libretro` 3, `libretro-negatives` 3, `libfuturo` 3, `libfuturo-negatives` 4, sum 13 of 599.
- No CI row, projection, cache, dependency or workflow change is added; `native-host` is macOS-only and is not quoted as a CI cost.
- The phase-summary 2/4/3/5 readings are named as not mixed into this run.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- The `native-host` stage was slow on this loaded host but completed and passed; no failure or retry was needed.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- BUILD-01 is measured and recorded; the report cites the same readings and the dependency/CI-neutrality facts.
- Phase 16's four plans are complete; the phase is ready for verification.

---
*Phase: 16-evidence-and-documentation*
*Completed: 2026-12-10*

## Self-Check: PASSED
