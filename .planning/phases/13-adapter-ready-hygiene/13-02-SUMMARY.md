---
phase: 13-adapter-ready-hygiene
plan: 02
subsystem: native-macos-host
tags: [objc, c, audio, gate, atomic-write, evidence]

requires:
  - phase: 12-native-macos-local-play
    provides: native macOS AppKit host, media/fixture proof suites, native-host gate checker
provides:
  - Dead frame-assembler state removed and the ring staleCallbacks atomic initialized on every init path
  - Explicit multi-buffer single-channel guard in the lock-free audio leaf, negative-tested
  - native-ui-observation written via sibling temp + rename
  - Fixture case count computed and shape-checked instead of a drifting literal
affects: [14-libretro-core, 15-libfuturo-fit-check]

actuals:
  tokens: 5473
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "Computed case counter (increment in a case-start helper, print in the RESULT line)"
    - "Exactly-once shape regex in a fail-closed marker checker"
    - "Lock-free zero-fill guard mirroring an existing buffer-validation guard"

key-files:
  created: []
  modified:
    - consumer/macos/PlayerHost.h
    - consumer/macos/HostMedia.m
    - consumer/macos/AudioRender.c
    - consumer/macos/MachineSession.m
    - consumer/macos/FixtureTests.m
    - consumer/macos/MediaTests.m
    - scripts/native-host-check
    - scripts/check
    - scripts/consumer-proof

key-decisions:
  - "The multi-buffer channel guard is an explicit channels != 1u zero-fill placed at buffer scope so it skips the buffer cleanly and stays inside the callback-safety whitelist (memset)."
  - "The fixture result count is computed by ds_fixture_case and shape-checked, never pinned; consumer-proof needed the same shape change for the gate to pass."

patterns-established:
  - "A proof result whose value is data-dependent is checked by an exactly-once shape regex, not a literal."

requirements-completed: [CODE-01]

coverage:
  - id: D1
    description: "IN-01 dead frame-assembler symbols removed; IN-02 staleCallbacks atomic initialized and partial allocation freed"
    requirement: CODE-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage native-production-build"
        status: pass
      - kind: integration
        ref: "sh scripts/check --stage native-host"
        status: pass
    human_judgment: false
  - id: D2
    description: "IN-03 explicit channels != 1u zero-fill guard in the audio leaf, negative-tested with canaries"
    requirement: CODE-01
    verification:
      - kind: unit
        ref: "consumer/macos/MediaTests.m#audio-channel-guard"
        status: pass
      - kind: integration
        ref: "sh consumer/build-macos.sh --check-callback-safety consumer/macos/AudioRender.c"
        status: pass
    human_judgment: false
  - id: D3
    description: "IN-04 native-ui-observation written to a sibling .tmp then renamed into place"
    requirement: CODE-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage native-production-build"
        status: pass
    human_judgment: false
  - id: D4
    description: "IN-05 fixture case count computed and shape-checked with a load-bearing selftest mutation"
    requirement: CODE-01
    verification:
      - kind: integration
        ref: "sh scripts/check --selftest native-host-results"
        status: pass
      - kind: integration
        ref: "sh scripts/check --stage native-host"
        status: pass
    human_judgment: false

duration: 26min
completed: 2026-12-09
status: complete
plan_head_before: ac98c7264542766044fbfc70c35f7544cb74a574
plan_head_after: 367b8877c1ced6a731baaf6b08572147f4076d91
---

# Phase 13 Plan 02: Adapter-Ready Hygiene (CODE-01) Summary

**Removed dead frame-assembler state, initialized the ring's stale atomics, guarded multi-buffer channels, made the observation record atomic, and replaced the fixture case literal with a computed, shape-checked count.**

## Performance

- **Duration:** 26 min
- **Started:** 2026-12-09T21:33:45Z
- **Completed:** 2026-12-09T22:00:07Z
- **Tasks:** 3
- **Files modified:** 9

## Accomplishments

- IN-01: removed `DSHostFrameAssemblerBytes`, `DSVideoCursor.recordCount`, `DSFrameAssembler.refusedBatches` and `DSFrameAssembler.resyncs` plus every write site and the dead `resyncs` parameter; `publishedFrames` and `lostRecords` remain.
- IN-02: `atomic_init(&_ring->staleCallbacks, 0u)` on every init path, and the partial-init early return now frees its allocation and nulls the pointers under ARC.
- IN-03: the non-interleaved audio leaf zero-fills and skips any buffer whose declared channel count is not 1, before any sample write; stays lock-free/allocation-free (`memset` only) and byte-identical for the host's planar stereo.
- IN-04: `ds_write_proof_observation` writes `native-ui-observation.tmp` then renames, unlinking the temp on failure.
- IN-05: `ds_fixture_case` increments a computed count printed as `cases=%d`; the checker enforces exactly one `NATIVE_FIXTURE_RESULT ok cases=[1-9][0-9]*` line and the selftest proves that rule load-bearing.

## Task Commits

1. **Task 1: IN-01 dead frame-assembler fields + IN-02 partial-init atomic** - `ac78444` (fix)
2. **Task 2: IN-03 channel guard + IN-04 temp+rename observation** - `1adea0c` (fix)
3. **Task 3: IN-05 computed fixture case count + checker shape regex** - `367b887` (fix)

## Files Created/Modified

- `consumer/macos/PlayerHost.h` - four dead symbols removed; publishedFrames/lostRecords kept
- `consumer/macos/HostMedia.m` - dead write sites and resyncs parameter removed; staleCallbacks init; partial-init free
- `consumer/macos/AudioRender.c` - explicit multi-buffer `channels != 1u` zero-fill guard
- `consumer/macos/MediaTests.m` - `audio-channel-guard` case with canaries proving zero-fill without overrun
- `consumer/macos/MachineSession.m` - observation record written via temp + rename
- `consumer/macos/FixtureTests.m` - `g_fixture_cases` counter and `ds_fixture_case` helper; `cases=%d`
- `scripts/native-host-check` - pinned fixture line replaced by exactly-once `fixture_result_shape` rule; sample line added
- `scripts/check` - `dup-fixture-result` control, `fixture_result_shape` rule mutation, `nh_rule` 3 -> 4
- `scripts/consumer-proof` - fixture result shape-checked instead of `cases=10`

## Decisions Made

- Placed the IN-03 guard at buffer scope (`outputData->mNumberBuffers != 1u && channels != 1u`) rather than inside the frame loop, so `continue` skips the buffer correctly and the leaf stays inside the callback-safety whitelist.
- Used the explicit guard (not a trailing-channel zero-fill) as the plan's acceptance grep asserts `channels != 1u`.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] consumer-proof pinned the fixture case literal**
- **Found during:** Task 3 (IN-05 computed fixture case count)
- **Issue:** `scripts/consumer-proof` also hard-coded `NATIVE_FIXTURE_RESULT ok cases=10`; with the computed count (13) the `native-fixture` sub-mode failed the gate ("fixture marker inventory is incomplete"). The plan's artifact list named only `native-host-check` and `scripts/check`.
- **Fix:** Replaced the literal in consumer-proof with the same exactly-once `NATIVE_FIXTURE_RESULT ok cases=[1-9][0-9]*` shape check.
- **Files modified:** `scripts/consumer-proof`
- **Verification:** `sh scripts/check --stage native-host` and `--stage native-host-negatives` both pass.
- **Committed in:** `367b887` (part of Task 3 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** Necessary for the gate to stay green after removing the literal; no behaviour change beyond the listed defects and no scope creep.

## Issues Encountered

None - the only surprise was the second pinned literal in `consumer-proof`, handled as the deviation above.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- CODE-01 is complete; the native host and gate carry no dead frame-assembler state, no uninitialized ring atomic read, and no hand-counted case literal.
- `native-production-build`, `native-host`, `native-host-negatives`, `--selftest native-host-results`, and the callback-safety check are all green.
- Non-Darwin hosts still record `NATIVE_HOST_SKIP` for this plan's focused stages (the pre-existing named platform gap).

---
*Phase: 13-adapter-ready-hygiene*
*Completed: 2026-12-09*

## Self-Check: PASSED

- All three task commits are ancestors of HEAD (`ac78444`, `1adea0c`, `367b887`).
- Every modified file exists on disk.
