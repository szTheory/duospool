---
phase: 11-installed-consumer-input-and-raw-video-proof
plan: "04"
subsystem: core
tags: [c, input, snapshots, api, conformance]

requires:
  - phase: 11-03
    provides: Version 10 SCHD held-level state and validate-before-commit snapshot restore.
provides:
  - Transactional merging of bounded future input events with held-level compaction on every accepted run return.
  - ABI 3 input documentation and post-step timestamp compatibility pins.
  - Snapshot validation that rejects pending events before TIME and accepts an event exactly at TIME.
affects: [11-05, 11-06, input-queue, snapshots, public-api]

actuals:
  tokens: 11338.25
  tasks: 2
  commits: 2
commits: 2
plan_head_before: 9bab3f9196d9729db40319bb5aa62dccb4edbe08
plan_head_after: b42e4ea8a67911571b4e7abdb1eca7def6e626f0

tech-stack:
  added: []
  patterns:
    - Preflight a fixed-capacity merge before an allocation-free backwards commit pass.
    - Fold due input keys at accepted run boundaries while preserving future keys.

key-files:
  created: []
  modified:
    - api/duospool.api
    - consumer/main.c
    - include/duospool/duospool.h
    - src/core/ds_core.h
    - src/core/input_refusals.def
    - src/core/io.c
    - src/core/run.c
    - src/core/snapshot.c
    - tests/api/api_test.c
    - tests/conformance/cases/input_refusal_rows.toml
    - tests/conformance/cases/snapshot_refusal_schedule.toml
    - tests/conformance/inputkinds.c
    - tests/conformance/snapkinds.c

key-decisions:
  - "Use returned machine_time as the input boundary: equality is accepted and an earlier timestamp is refused."
  - "Compact all events through machine_time on every accepted run return, including accepted zero-step runs."
  - "Reject a pending snapshot timestamp earlier than TIME while allowing equality at TIME."
  - "Classify stale timestamps before batch ordering so input.late remains precise for stale members in a malformed batch."

patterns-established:
  - "Input queue updates validate the whole batch and merged capacity before writing any instance byte."
  - "Held levels and strictly ordered future keys form the canonical live input state."

requirements-completed: [INPUT-01, INPUT-02, EVID-02]

coverage:
  - id: D1
    description: "Inputs at the actual returned machine_time are accepted after runs with and without video; one-clock-earlier inputs are refused unchanged."
    requirement: INPUT-01
    verification:
      - kind: unit
        ref: "sh scripts/check --stage public-api"
        status: pass
      - kind: unit
        ref: "sh scripts/check --stage conformance"
        status: pass
    human_judgment: false
  - id: D2
    description: "Earlier future events merge ahead of later keys, due events compact, held levels persist, and a zero mask releases the pad."
    requirement: INPUT-01
    verification:
      - kind: unit
        ref: "sh scripts/check --stage conformance"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D3
    description: "Malformed, stale, duplicate, and over-capacity batches plus a refused run preserve machine state."
    requirement: INPUT-02
    verification:
      - kind: unit
        ref: "sh scripts/check --stage public-api"
        status: pass
      - kind: unit
        ref: "sh scripts/check --stage conformance"
        status: pass
    human_judgment: false
  - id: D4
    description: "Snapshot restore rejects a pending event before TIME and accepts an event at TIME."
    requirement: EVID-02
    verification:
      - kind: unit
        ref: "sh scripts/check --stage conformance"
        status: pass
    human_judgment: false

duration: 42min34s
completed: 2026-12-05
status: complete
---

# Phase 11 Plan 04: Transactional Input Queue Summary

**Live input batches now merge transactionally at returned machine time, compact consumed events, release through zero masks, and restore only valid pending timestamps.**

## Performance

- **Duration:** 42 min 34 sec
- **Started:** 2026-12-05T02:03:35Z
- **Completed:** 2026-12-05T02:46:09Z
- **Tasks:** 2
- **Files modified:** 13

## Accomplishments

- Added bounded transactional merging into the pending input queue, preserving strict `(at, port)` order and leaving state unchanged on refusal.
- Compacted due events into per-port held levels at every accepted `ds_run` return, including accepted zero-step and callback returns, then reused freed slots.
- Updated the public input contract and exact ABI pins to version 3; snapshot restore now rejects pending input earlier than decoded TIME.
- Extended public API and conformance checks for returned-time boundaries, insertion, release, compaction, queue capacity, duplicate/stale/bad-bit atomicity, and refused-run preservation.

## Task Commits

1. **Task 11-04-01: Accept and consume valid post-step input transactionally** — `1bd1cb1` (`feat(11-04): accept transactional live input`)
2. **Task 11-04-02: Prove insertion, equal time, release and refusal atomicity** — `b42e4ea` (`fix(11-04): prove transactional pending input`)

Plan metadata will be committed with the summary, state, and roadmap after the required state updates.

## Files Created/Modified

- `src/core/io.c`, `src/core/run.c`, and `src/core/ds_core.h` — pending queue merge, held-level reads, and accepted-boundary compaction.
- `src/core/snapshot.c` — pending-event timestamp validation against decoded TIME.
- `src/core/input_refusals.def` — live input refusal descriptions and stale-timestamp precedence.
- `include/duospool/duospool.h`, `api/duospool.api`, and `consumer/main.c` — ABI 3 and the public input contract pin.
- `tests/api/api_test.c` and `tests/conformance/inputkinds.c` — post-step, video-sink, ordering, release, capacity, and refusal-atomicity checks.
- `tests/conformance/snapkinds.c` and the two input/snapshot case manifests — compaction-aware expectations and snapshot timestamp controls.

## Decisions Made

- The run result's actual `machine_time` is authoritative for later input. An event at that time is accepted; one clock earlier is refused.
- Consumed keys are folded into held levels at every accepted return boundary. Future keys remain ordered, and a zero mask releases a port.
- Snapshot pending events may equal TIME but cannot precede it.
- When a batch contains a stale timestamp and an ordering error, report `input.late` before `input.order`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Incorrect test expectation] Updated snapshot and input assertions for live queue compaction**
- **Found during:** Task 11-04-01 conformance verification
- **Issue:** Existing tests expected the append-only input history to remain pending after events had been consumed.
- **Fix:** Updated pad snapshot checks to recognize held levels or pending future events, and changed the empty-batch-after-run expectation to the required no-op behavior.
- **Files modified:** `tests/conformance/snapkinds.c`, `tests/conformance/inputkinds.c`, `tests/conformance/cases/input_refusal_rows.toml`
- **Verification:** `sh scripts/check --stage conformance` and the full `sh scripts/check` passed before Task 11-04-01 was committed.
- **Committed in:** `1bd1cb1`

**2. [Rule 1 - Error classification] Prioritized stale timestamps before batch ordering**
- **Found during:** Task 11-04-02 regression design
- **Issue:** A valid batch prefix followed by an earlier-than-machine-time key could be reported as `input.order`, obscuring the specified stale-input refusal.
- **Fix:** Check every timestamp against machine_time before checking batch order; retain `input.order` for non-stale order and duplicate-key errors.
- **Files modified:** `src/core/io.c`, `src/core/input_refusals.def`, `tests/conformance/inputkinds.c`
- **Verification:** Focused public API and conformance stages and the full `sh scripts/check` passed before Task 11-04-02 was committed.
- **Committed in:** `b42e4ea`

---

**Total deviations:** 2 auto-fixed (2 Rule 1)
**Impact on plan:** Both changes keep acceptance and refusal checks aligned with the live queue contract. No dependency, fixture payload, CI job, or external surface was added.

## Verification

- `sh scripts/check --stage public-api` — passed.
- `sh scripts/check --stage conformance` — passed.
- `sh scripts/check` — passed before each task commit; sanitizer, fuzz replay, benchmark, determinism, installed consumer, and other local gate stages all passed.
- `sh scripts/public-api-check --print-pin` — emitted ABI 3 and the header hash recorded in `api/duospool.api`.
- Pad-level reads are model-dependent logical checks and remain fixture-specific; they do not establish hardware behavior or broad compatibility.

## Issues Encountered

- The sandbox initially denied writes to Git's index. The approved GSD commit operation was retried with the repository's indexed lowercase file paths and completed successfully; no user files were staged.
- An early focused conformance run found that the pending-capacity refusal was tested against a fresh queue. The check now follows the exact 1,024-event fill, and the rerun passed.

## User Setup Required

None — no external service or manual setup is required.

## Next Phase Readiness

Plan 11-05 can build on the live input queue and validated snapshot state. No owner-only gate is required for this plan; the wider phase claims remain limited to the authored fixtures and provisional API.

---
*Phase: 11-installed-consumer-input-and-raw-video-proof*
*Completed: 2026-12-05*

## Self-Check: PASSED

- The summary file exists.
- Task commits `1bd1cb1` and `b42e4ea` are ancestors of the current HEAD.
