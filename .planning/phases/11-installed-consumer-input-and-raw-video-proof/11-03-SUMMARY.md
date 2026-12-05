---
phase: 11-installed-consumer-input-and-raw-video-proof
plan: "03"
subsystem: core
tags: [c, snapshot, canonical-digest, held-input, conformance]

requires:
  - phase: 11-02
    provides:
      - Caller-declared input identity stays separate from mutable machine state.
      - Independent digest and snapshot layout checks are maintained by conformance.
provides:
  - Version 10 SCHD encodes per-port held levels and explicit reserved bytes.
  - Snapshot restore validates held masks, empty ports and reserved bytes before commit.
  - Independent stream and record digests cover the expanded SCHD region.
affects: [phase-11, input-queue, snapshot, canonical-digest]

actuals:
  tokens: 7825
  tasks: 2
  commits: 2
plan_head_before: cef6c2970a7d6583fbedfe1b563c86fe1efb489d
plan_head_after: 723426e1a63988721c57557ee2a84eaff8647b1b

tech-stack:
  added: []
  patterns:
    - Keep canonical state encoding field-wise and versioned.
    - Verify snapshot offsets independently from the serializer's region table.
    - Restore snapshots into a fresh poisoned twin and compare machine members.

key-files:
  created: []
  modified:
    - src/core/ds_core.h
    - src/core/ds_serial.h
    - src/core/serial.c
    - src/core/snapshot.c
    - tests/conformance/snapkinds.c
    - tests/conformance/digkinds.c
    - tests/conformance/cases/snapshot_refusal_schedule.toml
    - tests/bench/workloads.toml
    - tests/bench/golden/fake-clock.toml

key-decisions:
  - "SCHD version 10 appends five held-level bytes and three explicit reserved zeros after the pending queue."
  - "Keep independently derived stream and record pins; update only the benchmark final-state digests that changed with the canonical format."
  - "Leave event folding and run-boundary semantics for plan 11-04."

requirements-completed: [INPUT-01, INPUT-02, EVID-02]
coverage:
  - id: D1
    description: "Version 10 canonical state includes held levels and its independent stream and record pins agree."
    requirement: EVID-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D2
    description: "A nonzero held level round-trips into a fresh destination, while malformed masks and reserved bytes are refused without changing the target."
    requirement: INPUT-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D3
    description: "Caller-declared input identity remains separate from mutable held machine state."
    requirement: INPUT-02
    verification:
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false

duration: 52min
completed: 2026-12-04
status: complete
---

# Phase 11 Plan 03: Held Input Snapshot Summary

**Version 10 SCHD now includes five held input levels, validates malformed values, and round-trips a nonzero level into a fresh instance.**

## Performance

- **Duration:** 52 min (earliest preserved plan artifact at 2026-12-04T19:55:25-05:00; execution began earlier)
- **Started:** Before 2026-12-04T19:55:25-05:00
- **Completed:** 2026-12-04T20:47:11-05:00
- **Tasks:** 2
- **Files modified:** 16

## Accomplishments

- Added five held-level bytes and three explicit reserved bytes to `ds_instance`, bumped the canonical stream to version 10, and expanded SCHD to 16,400 bytes.
- Updated both snapshot decode passes to validate held masks, opposite directions, empty ports, and the trailing reserved bytes before committing restored state.
- Updated the independent layout checks, five stream hashes, two boot-record hashes, and directly affected benchmark final-state digests. The authored snapshot fixture now verifies the held byte's fixed offset and restores it into a fresh twin.
- Added three malformed held-state refusals and retained the poisoned-target byte-for-byte checks.

## Task Commits

Each task was committed atomically:

1. **Task 1: Version held input levels in canonical snapshots and digests** — `cd53bf5` (`fix(11-03): version held input levels in snapshots`)
2. **Task 2: Exercise held level encoding and malformed restore fields** — `723426e` (`test(11-03): validate held input snapshot state`)

Plan metadata was committed separately through the GSD commit command after this summary and the required state updates.

## Files Created/Modified

- `src/core/ds_core.h`, `src/core/ds_serial.h` — held-level state, reserved bytes, and version 10 layout accounting.
- `src/core/serial.c`, `src/core/snapshot.c` — field-wise SCHD writing and validate-before-commit restore checks.
- `tests/conformance/digkinds.c`, `tests/conformance/snapkinds.c` — independent frame offsets, nonzero round-trip, and refusal coverage.
- `tests/conformance/cases/digest_stream_*.toml` — five updated authored-stream digest pins.
- `tests/conformance/golden/accept_256k_zero.record.toml`, `tests/conformance/golden/accept_384k_seeded.record.toml` — two updated boot-record digests.
- `tests/conformance/cases/snapshot_refusal_schedule.toml` — malformed held-level and reserved-byte controls.
- `tests/bench/workloads.toml`, `tests/bench/golden/fake-clock.toml` — directly affected final-state digest pins.

## Decisions Made

- Kept SCHD serialization field-wise and versioned; snapshots from version 9 are rejected by the existing version check.
- Kept the pending-event run semantics for plan 11-04, so this plan only changes canonical state and restore validation.
- Kept timing, sink hashes, frame expectations, and guest-output expectations unchanged.

## Verification

- `sh scripts/check --stage conformance` passed for both tasks.
- The full `sh scripts/check` gate passed before each task commit. It covered conformance, sanitizers, fuzz replay, benchmark checks, determinism, public API checks, and the installed consumer proof.
- The stream pins were derived from verified version 9 streams by applying the documented version, SCHD-length, and eight-byte additions, then hashing with host tools. The snapshot host-file hash also passed.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Updated benchmark final-state digests affected by the SCHD version change**
- **Found during:** Task 1 full gate
- **Issue:** The benchmark gate identified three workload digests and one canned-clock digest that include the canonical snapshot stream and therefore changed with version 10.
- **Fix:** Updated only those four final-state digest pins; sink, timing, and workload expectations were left intact.
- **Files modified:** `tests/bench/workloads.toml`, `tests/bench/golden/fake-clock.toml`
- **Verification:** Full `sh scripts/check` passed before task 1 commit.
- **Committed in:** `cd53bf5`

**2. [Rule 3 - Blocking issue] Wrapped snapshot case metadata to satisfy the enforced TOML line limit**
- **Found during:** Task 2 focused conformance check
- **Issue:** The longer explanatory comment exceeded the case-file line-length limit.
- **Fix:** Wrapped the comment without changing the case semantics.
- **Files modified:** `tests/conformance/cases/snapshot_refusal_schedule.toml`
- **Verification:** Focused conformance and the full gate passed before task 2 commit.
- **Committed in:** `723426e`

**Total deviations:** 2 auto-fixed issues (2 blocking check issues)
**Impact on plan:** The additional benchmark pins were direct dependents of the canonical format change; no broad rebaselining was performed.

## Issues Encountered

- The first full-gate runs exposed the directly affected benchmark digest pins. After updating them, the complete gate passed.
- An initial task 2 metadata draft exceeded the TOML line-length limit; it was wrapped before commit.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Ready for plan 11-04 to consume pending input events into held levels at the run boundary. This plan establishes the canonical snapshot representation and restore invariants without enabling that runtime transition.

---
*Phase: 11-installed-consumer-input-and-raw-video-proof*
*Completed: 2026-12-04*

## Self-Check: PASSED

- Summary file exists.
- Both task commits are ancestors of HEAD.
- Measured task-commit count is 2, and `plan_head_after` matches the pre-metadata HEAD.
