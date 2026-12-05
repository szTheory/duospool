---
phase: 11-installed-consumer-input-and-raw-video-proof
plan: "05"
subsystem: testing
tags: [conformance, snapshots, input, schedule-identity]

# Dependency graph
requires:
  - phase: 11-04
    provides: [post-step input scheduling, held-level folding, pending-event compaction]
provides:
  - Held-plus-pending snapshot restore evidence through continued guest reads
  - Caller-declared input identity evidence across real pending-queue compaction
affects: [11-06 installed consumer proof]

# Actuals — measured on the plan's estimateTokens scale (chars/4 over realized diff).
actuals:
  tokens: 3352
  tasks: 2
  commits: 2
plan_head_before: 4e9081fd9b1a81ae82a840da9ee708002b4368ef
plan_head_after: b3f841f9a37fe86c4306a03a0ddd6ceea973c736

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Independent raw pad-read oracle over a saved held-level and pending-event view
    - Caller schedule identity checked after the live queue has compacted

key-files:
  created: []
  modified:
    - tests/conformance/snapkinds.c
    - tests/conformance/cases/snapshot_restore_pad.toml
    - tests/conformance/reckinds.c

key-decisions:
  - "Capture the restore checkpoint after mask 33 is held and before the 320000 and 510000 events."
  - "Compare the original declared schedule count and hash after a bounded run reduces the machine queue."

patterns-established:
  - "Snapshot input evidence keeps its expected raw-read calculation independent from the core I/O reader."
  - "Schedule provenance tests require an observed pending-count change, not just a manually emptied queue."

requirements-completed: [INPUT-01, INPUT-02, EVID-02]
coverage:
  - id: D1
    description: A poisoned restore preserves a held level and later event, produces the expected guest-visible pad bytes, and preserves a still-future event after compaction.
    requirement: INPUT-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance: snapshot_restore_pad"
        status: pass
      - kind: integration
        ref: "sh scripts/check: full project gate"
        status: pass
    human_judgment: false
  - id: D2
    description: The original caller schedule count and hash remain unchanged after a bounded run consumes events and reduces the pending queue.
    requirement: EVID-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance: record_input_shown"
        status: pass
      - kind: integration
        ref: "sh scripts/check: full project gate"
        status: pass
    human_judgment: false

commits: 2
duration: 42min
completed: 2026-12-05
status: complete
---

# Phase 11 Plan 05: Restore Input and Preserve Schedule Identity Summary

**Poisoned snapshot restores now prove held and future input reads, while caller schedule identity survives real queue compaction.**

## Performance

- **Duration:** 42 min
- **Started:** 2026-12-05T03:07:36Z
- **Completed:** 2026-12-05T03:49:39Z
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- Added a fixture-specific restore checkpoint after mask 33 is folded into the held level and before the 320000 and 510000 events.
- Verified independently derived raw pad bytes for the held and later masks on both source and restored continuations; confirmed the 510000 event remains pending after the 320000 event is consumed.
- Ran `record_input_shown` through a bounded execution that reduces the pending count, then verified the caller-provided schedule count and literal hash remain unchanged.
- Kept the existing chunk-equivalence case in the conformance and full project gates; it compares final machine time, digest, guest bytes, and step observations across chunk schedules.

## Task Commits

1. **11-05-01 Prove restored held levels and later events** — `30f7bd3` (test)
2. **11-05-02 Prove declared schedule identity survives actual compaction** — `b3f841f` (test)

## Files Created/Modified

- `tests/conformance/snapkinds.c` — fixture-specific held-plus-pending restore checkpoint, independent pad-read oracle, and continuation comparison.
- `tests/conformance/cases/snapshot_restore_pad.toml` — describes the held and pending restore evidence.
- `tests/conformance/reckinds.c` — bounded compaction before checking the caller's original schedule identity.

## Decisions Made

- Kept the extended restore check specific to `snapshot_restore_pad`; the generic snapshot trace remains unchanged for other fixtures.
- Reused the existing `record_input_shown` case and its literal count/hash instead of creating a second schedule identity case.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Declared the record helper before its new call site**
- **Found during:** Task 2 (declared schedule identity)
- **Issue:** The first conformance build found `print_rows` was defined below the new call site.
- **Fix:** Added the matching static forward declaration.
- **Files modified:** `tests/conformance/reckinds.c`
- **Verification:** `sh scripts/check --stage conformance` and `sh scripts/check` passed.
- **Committed in:** `b3f841f`

**2. [Rule 1 - Bug] Limited live-compaction assertions to the schedule identity case**
- **Found during:** Task 2 (declared schedule identity)
- **Issue:** Applying the pending-count assertion to unrelated record cases with no input schedule made those cases fail.
- **Fix:** Run the added bounded compaction check only for `record_input_shown`.
- **Files modified:** `tests/conformance/reckinds.c`
- **Verification:** Conformance passed for all 413 cases.
- **Committed in:** `b3f841f`

**3. [Rule 1 - Bug] Kept the emitted record separate from the compacted-run scratch record**
- **Found during:** Task 2 (declared schedule identity)
- **Issue:** Reusing the primary output buffer changed its machine-time text length while the case still emitted it with the original length, truncating the final digest.
- **Fix:** Print the compacted-run record into the existing scratch buffer and leave the case's primary record unchanged.
- **Files modified:** `tests/conformance/reckinds.c`
- **Verification:** Record lint, determinism, conformance, and the full gate passed.
- **Committed in:** `b3f841f`

**Total deviations:** 3 auto-fixed (2 Rule 1 bugs, 1 Rule 3 blocking issue).
**Impact on plan:** Corrections were limited to the planned conformance evidence and were needed for accurate, fixture-specific checks.

## Issues Encountered

The first full gate caught a truncated emitted record after the new test reused its output buffer. The scratch-buffer fix restored the original record and the subsequent full gates passed.

## User Setup Required

None.

## Next Phase Readiness

Plan 11-05 is complete. Plan 11-06 can proceed with the installed consumer fixture proof; no owner action is needed.

## Self-Check: PASSED

- Summary and all three modified test files exist.
- Task commits `30f7bd3` and `b3f841f` are present on the pinned branch.
- The realized diff and two task commits match the recorded plan ledger.

---
*Phase: 11-installed-consumer-input-and-raw-video-proof*
*Completed: 2026-12-05*
