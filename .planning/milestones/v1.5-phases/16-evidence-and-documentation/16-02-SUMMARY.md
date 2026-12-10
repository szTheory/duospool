---
phase: 16-evidence-and-documentation
plan: 02
subsystem: documentation
tags: [readme, host-adapters, libretro, libfuturo, e0, docs-check]

# Dependency graph
requires:
  - phase: 16-evidence-and-documentation
    provides: 16-01 gate-enforced report rules and docs controls
  - phase: 14-libretro-core
    provides: hosts/libretro/README.md gate-enforced contract
  - phase: 15-libfuturo-adapter-fit
    provides: hosts/libfuturo/README.md gate-enforced contract
provides:
  - README `## Host adapters` section describing both adapters and the shared E0 limit
  - `hosts/` bullet and extended `docs/integration/` bullet in `## Where things are`
affects: [16-03, 16-04]

actuals:
  tokens: 434
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - "README prose links gate-enforced adapter READMEs instead of restating contract constants"

key-files:
  created: []
  modified:
    - README.md

key-decisions:
  - "Use the section text verified in research against the exact docs-check claim_re, so the E0-only label is gate-clean"
  - "Link hosts/*/README.md for contract detail rather than duplicating geometry, rates or hashes"
  - "State the ledger and claim-inventory omission as deliberate because an E0 adapter result cannot qualify for supported and is host integration, not a named hardware behaviour"

patterns-established:
  - "Host adapters are described at the entry point by prose plus links to their gate-enforced READMEs"

requirements-completed: [DOC-02]

coverage:
  - id: D1
    description: "README `## Host adapters` section between Native macOS local play and Where things are, linking both adapter READMEs and stating the shared E0 limit and deliberate ledger omission"
    requirement: DOC-02
    verification:
      - kind: other
        ref: "sh scripts/docs-check -> STATUS docs ok; sh scripts/check --stage docs-claims -> PASS"
        status: pass
    human_judgment: false
  - id: D2
    description: "`## Where things are` names the hosts directory and the v1.5 integration report while preserving the mismatch record and ci-timings bullet"
    requirement: DOC-02
    verification:
      - kind: other
        ref: "sh scripts/check --stage docs-claims and --stage docs-claims-negatives -> PASS; grep of hosts/, report path and preflight tool names"
        status: pass
    human_judgment: false

duration: 2 min
completed: 2026-12-10
status: complete
---

# Phase 16 Plan 02: README Host Adapters Summary

**README `## Host adapters` section and updated `Where things are` bullets describe both adapters and the shared E0 limit without adding a support or compatibility claim**

## Performance

- **Duration:** 2 min
- **Started:** 2026-12-10T17:16:04Z
- **Completed:** 2026-12-10T17:17:40Z
- **Tasks:** 2
- **Files modified:** 1

## Accomplishments

- Added `## Host adapters` between `## Native macOS local play (installed-only)` and `## Where things are`, with one paragraph per adapter, a shared E0 limits paragraph, and links to `hosts/libretro/README.md` and `hosts/libfuturo/README.md`.
- Stated that every adapter result is E0 repeatability and integration evidence only, that the ledger gains no entry and the claim inventory gains no row, and that the omission is deliberate.
- Added a `hosts/` bullet and extended the `docs/integration/` bullet to name `docs/integration/v1.5-integration-report.md`, preserving the mismatch record and `docs/ci-timings.md` references.

## Task Commits

Each task was committed atomically:

1. **Task 1: Insert the verified Host adapters section** - `b7e925a` (docs)
2. **Task 2: Update Where things are** - `62777ca` (docs)

**Plan metadata:** committed after this SUMMARY (docs: complete plan)

## Files Created/Modified

- `README.md` - Added the `## Host adapters` section and updated the `## Where things are` bullets; `## Status`, the `## Local gate` block and the tool-prerequisite paragraph are untouched.

## Decisions Made

- Used the research-verified section text so the README passes `scripts/docs-check`'s withheld-claim scan.
- Linked the gate-enforced adapter READMEs rather than restating contract constants, declared rates or SHA-256 values.
- Stated the ledger and claim-inventory omission explicitly as deliberate.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- README now points a reader at both adapters, their limits and the v1.5 integration report; all README rules and their controls are green.
- Ready for the remaining Phase 16 plans (16-03, 16-04).

## Self-Check: PASSED
