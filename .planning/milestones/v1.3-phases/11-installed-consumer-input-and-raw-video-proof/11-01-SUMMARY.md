---
phase: 11-installed-consumer-input-and-raw-video-proof
plan: "01"
subsystem: api
tags: [c, installed-package, consumer-proof, raw-video, buffer-bounds]

requires: []
provides:
  - DUOSPOOL_SINK_VIDEO on the installed C API with byte-based capacity.
  - Relocated installed-consumer proof of complete DSVR records and counters.
  - Public API coverage for video capacity limits and atomic refusal behavior.
affects: [phase-11, public-api, video, consumer-proof]

actuals:
  tokens: 9676
  tasks: 2
  commits: 2
  plan_head_before: 6679e7a2157c1d3a01fe82aca5188fc8ff3f4484
  plan_head_after: f0dc1b779ccae022ec8ea4d23779b57bad5de352

tech-stack:
  added: []
  patterns:
    - Translate the public tagged sink into the existing private observer sink.
    - Validate byte extents before dispatch and preserve caller state on refusal.

key-files:
  created: []
  modified:
    - include/duospool/duospool.h
    - api/duospool.api
    - src/api/duospool.c
    - consumer/main.c
    - scripts/consumer-proof
    - tests/api/api_test.c
    - tests/api/CASES

key-decisions:
  - "Video uses the existing tagged sink array and two-descriptor limit; its capacity is measured in bytes."
  - "The installed consumer validates provisional DSVR v1 record framing directly from caller-owned storage."

patterns-established:
  - "Consumer-side bounded parsing checks the DSVR header and complete line-record coverage before reporting output."
  - "Refusal tests compare machine digests and poison caller-owned descriptors and buffers to prove atomicity."

requirements-completed: [PKG-01, VIDEO-01]
coverage:
  - id: D1
    description: "An independent installed consumer reads complete raw video records after the install prefix is relocated."
    requirement: PKG-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage consumer-proof"
        status: pass
      - kind: e2e
        ref: "sh scripts/check --timing (consumer-proof and relocation-video checks)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Video sink byte capacity, whole-record truncation, canaries, and refusal atomicity are covered."
    requirement: VIDEO-01
    verification:
      - kind: unit
        ref: "sh scripts/check --stage public-api"
        status: pass
      - kind: unit
        ref: "sh scripts/check --timing (public-api and sanitizer stages)"
        status: pass
    human_judgment: false

duration: 36min
completed: 2026-12-04
status: complete
---

# Phase 11 Plan 01: Installed Consumer Raw Video Summary

**Raw video is now available through the installed C sink API, with a relocated consumer proof and bounded-buffer refusal coverage.**

## Performance

- **Duration:** 36 min 29 sec
- **Started:** 2026-12-04T23:11:11Z
- **Completed:** 2026-12-04T23:47:40Z
- **Tasks:** 2
- **Files modified:** 7
- **Baseline:** `sh scripts/check --stage consumer-proof --timing` took 5 sec on revision `6679e7a2157c1d3a01fe82aca5188fc8ff3f4484` (Darwin arm64, Apple clang 21.0.0, CMake 4.4.3, Ninja 1.13.2, pkgconf 3.0.9).

## Accomplishments

- Added ABI v2 `DUOSPOOL_SINK_VIDEO`, byte-based capacity validation, and translation to the existing private video observer while preserving the two-descriptor maximum.
- Added `--video` to the independent consumer. The moved-install proof checks DSVR v1 framing, complete records, counters, and nonempty output after the source tree is unavailable.
- Added API cases for adequate and constrained buffers, complete-prefix loss behavior, canaries, zero capacity, simultaneous video/audio sinks, and invalid or overlapping storage refusals.

## Task Commits

1. **Task 1: Deliver one relocated installed raw-video read** — `e43b3ad` (`feat(11-01): expose raw video sink to installed consumer`)
2. **Task 2: Exercise video buffer capacity and atomic refusals** — `f0dc1b7` (`test(11-01): cover video sink capacity and refusals`)

## Files Created/Modified

- `include/duospool/duospool.h` — ABI v2, video sink kind, and provisional DSVR contract.
- `api/duospool.api` — updated ABI pin and public API digest.
- `src/api/duospool.c` — validated video byte extent and private video sink adapter.
- `consumer/main.c` — bounded DSVR record parser and `--video` mode.
- `scripts/consumer-proof` — relocated video transport proof.
- `tests/api/api_test.c` — video bounds and atomic refusal cases.
- `tests/api/CASES` — makes both new API cases required gate inventory.

## Verification

- Baseline consumer-proof stage: passed, 5 sec.
- Task 1 focused stage and tracer rerun: `sh scripts/check --stage consumer-proof --timing` passed, 6 sec.
- Task 2 focused stage: `sh scripts/check --stage public-api --timing` passed, 4 sec.
- Full `sh scripts/check --timing` before each task commit: passed both times. The final run also passed sanitizers (177 sec), conformance (77 sec), determinism (65 sec), public-api (4 sec), headless (14 sec), consumer-proof (2 sec), consumer negatives (2 sec), and all remaining stages. Timing advisories were emitted for conformance, sanitizers, and determinism; each stage passed.
- The relocated consumer proof reported nonempty video output with complete records and matching per-run counters. Public API cases confirmed truncation drops only complete records and invalid requests leave machine state and caller-owned data unchanged.

## Decisions Made

- Kept video within the existing tagged sink array and descriptor limit, with capacity measured in bytes.
- Kept video production, storage, and counters in the existing observer; the public wrapper only validates and adapts the sink.
- Treated DSVR v1 as a provisional byte stream with records only, no file header, as specified by the plan.

## Deviations from Plan

None — implementation and verification followed the plan.

## Issues Encountered

- A sandboxed raw index-reset attempt was denied while correcting an accidental task-2 hunk staged with task 1. The task-scoped GSD commit command restaged only task-1 files and committed normally with hooks; task-2 changes were then restored and committed separately. No user files were changed or staged.
- The requirements readiness check returned 0/2: sibling Phase 11 plans also claim PKG-01 and VIDEO-01 and are not summarized yet. Their global checkboxes remain pending until the last declaring plan is complete.

## Known Stubs

None found in the files changed by this plan.

## Threat Flags

None. The change extends the planned public caller-buffer boundary and applies the plan's alignment, range, overlap, capacity, and refusal-preservation checks.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

The installed package now exposes a raw video path with deterministic framing and bounded-storage evidence. The remaining Phase 11 plans can build their fixture-specific oracle and broader input/evidence checks on this seam.

## Self-Check: PASSED

- Summary file exists at the expected phase path.
- Task commits `e43b3ad` and `f0dc1b7` are ancestors of the plan head recorded above.
- The plan diff contains 38,703 bytes; `actuals.tokens` is the required chars/4 estimate (9,676).

---
*Phase: 11-installed-consumer-input-and-raw-video-proof*
*Completed: 2026-12-04*
