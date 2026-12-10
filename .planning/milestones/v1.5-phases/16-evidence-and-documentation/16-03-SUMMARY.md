---
phase: 16-evidence-and-documentation
plan: 03
subsystem: gate/testing
tags: [shell-gate, vendored-notice, provenance, sha256, negative-controls, libretro, libfuturo]

requires:
  - phase: 16-evidence-and-documentation
    plan: 16-01
    provides: the v1.5 integration report and the docs-check E0-label/claim-word rules
provides:
  - libretro_notice_ok and libfuturo_notice_ok top-level helpers in scripts/check
  - call sites in stage_libretro and stage_libfuturo
  - four failing notice controls across the two negatives stages (controls=10, controls=12)
affects: [RIGHTS-03, integration-report-rights-section, gate-cost-record]

actuals:
  tokens: 1754
  tasks: 2
  commits: 2
  plan_head_before: 3f4c0399ccf03f925f587d4b67708070887d3c63
  plan_head_after: e0eaec59f2e50042f1e93c4935c5dad93a5128df

tech-stack:
  added: []
  patterns:
    - "Fail-closed notice helper: one top-level function taking a file path, returning 2 on any missing/drift case"
    - "Baseline-then-mutate control: assert the unmutated copy passes, then require each mutated copy to be rejected"

key-files:
  created: []
  modified:
    - scripts/check

key-decisions:
  - "The body hash after the fixed notice lines is the load-bearing drift detector; the marker/SPDX/pin-pointer/grant/copyright assertions give a typed reason and state why the hash is pinned."
  - "Each notice assertion is proved able to fail with two controls per header (one notice-line mutation, one body-byte mutation); the baseline guard is not counted, so the summary counts become 10 and 12."
  - "The inline libfuturo body-hash and marker block was replaced by the shared helper call, not duplicated; licence-check was left unchanged because the vendored headers carry MIT/Apache-2.0 notices, not the project dual-licence header."

patterns-established:
  - "Vendored-notice enforcement lives in the existing adapter stages; no new stage, checker, dependency, or CI job."

requirements-completed: [RIGHTS-03]

coverage:
  - id: D1
    description: "libretro_notice_ok enforces the PROV-0001 marker, the upstream body hash, the MIT grant sentence, and the upstream copyright line; stage_libretro calls it."
    requirement: RIGHTS-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libretro (CHECK libretro PASS; LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only)"
        status: pass
    human_judgment: false
  - id: D2
    description: "libfuturo_notice_ok enforces the PROV-0002 marker, the Apache-2.0 SPDX line, the pin-pointer line, and the upstream body hash; stage_libfuturo calls it in place of the inline block."
    requirement: RIGHTS-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libfuturo (CHECK libfuturo PASS; LIBFUTURO_STAGE ok frames=60 evidence=E0-repeatability-only)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Each notice assertion is proved able to fail on a mutated header copy; the negatives stages report controls=10 and controls=12."
    requirement: RIGHTS-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage libretro-negatives (controls=10) and --stage libfuturo-negatives (controls=12)"
        status: pass
    human_judgment: false

duration: 3 min
completed: 2026-12-10
status: complete
---

# Phase 16 Plan 03: Vendored Notice Enforcement Summary

**The vendored libretro.h MIT notice and libfuturo.h Apache-2.0 notice are now enforced fail-closed inside the existing adapter gate stages, with four negative controls proving each assertion can reject a mutated header.**

## Performance

- **Duration:** 3 min
- **Started:** 2026-12-10T17:21:03Z
- **Completed:** 2026-12-10T17:24:28Z
- **Tasks:** 2
- **Files modified:** 1 (`scripts/check`)

## Accomplishments
- Added `libretro_notice_ok FILE`: requires the line-1 `/* Provenance: PROV-0001 */` marker, the body hash after line 1 equal to `469b0fbe…`, the MIT grant sentence, and the upstream copyright line; any missing file or drift returns 2.
- Added `libfuturo_notice_ok FILE`: requires the `PROV-0002` marker, the `/* SPDX-License-Identifier: Apache-2.0 */` line, the exact pin-pointer line naming `f13f3a8` and `PROVENANCE.md`, and the body hash after line 3 equal to `f02dfea3…`; any missing file or drift returns 2.
- Wired `stage_libretro` and `stage_libfuturo` to the helpers; the inline libfuturo body-hash/marker block was replaced, not duplicated.
- Added a baseline-pass guard plus two mutation controls per header in the negatives stages, proving the marker/SPDX/pin-pointer assertions and the body-hash assertion each reject a tampered copy. Summary counts moved to `controls=10` (libretro) and `controls=12` (libfuturo).

## Task Commits

Each task was committed atomically:

1. **Task 1: Add the two notice helpers and call them from the stages** - `8e47c6c` (feat)
2. **Task 2: Prove each notice assertion can fail in the negatives stages** - `e0eaec5` (test)

**Plan metadata:** committed with this SUMMARY (docs).

## Files Created/Modified
- `scripts/check` - added `libretro_notice_ok` and `libfuturo_notice_ok`, their stage call sites, and four notice controls in the two negatives stages.

## Decisions Made
- The body hash after the fixed notice lines is the load-bearing drift detector; the marker/SPDX/pin-pointer/grant/copyright assertions give a typed reason and state why the hash is pinned.
- Two controls per header (one notice-line mutation, one body-byte mutation); the baseline guard is not counted, so the summary counts are 10 and 12.
- The libfuturo body-byte control mutates a non-notice body line (line 34, `#include <stdint.h>`), so the rejection is attributable to the body hash rather than to the grant grep; the SPDX and pin-pointer mutations leave the body hash intact, so each notice-line assertion is proved independently.
- `scripts/licence-check` was not widened to `hosts/`: the vendored headers carry their own MIT/Apache-2.0 notices, not the project dual-licence header.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered
None. The vendored body hashes, marker lines, and notice literals were re-read and re-hashed this session before implementation and matched the plan exactly.

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- The notice enforcement and its controls are in place and green: `libretro`, `libfuturo`, `libretro-negatives`, `libfuturo-negatives`, `licences`, and `rights-tree` all PASS; the scoped GPL grep over `src include hosts consumer api packaging` exits 1 with no output.
- The RIGHTS-03 facts are ready to be cited from the integration report's rights section (plan 16-01/16-04), including the libretro local/body hashes and sizes and the libfuturo marker/SPDX/pin lines.

## Self-Check: PASSED

- `scripts/check` exists.
- Task commits `8e47c6c` and `e0eaec5` are ancestors of HEAD.
- Commits measured from the plan ledger: 2 (base `3f4c0399ccf03f925f587d4b67708070887d3c63`).
