---
phase: 13-adapter-ready-hygiene
plan: 01
subsystem: gate-coverage
tags: [native-host, consumer-proof, ui-shell, negative-control, xctest, determinism]

requires:
  - phase: 12-native-macos-local-play
    provides: consumer-proof native modes, native-host-check marker inventory, UITests lifecycle proof
provides:
  - ui-shell app-seam mode exercised by `consumer-proof native … all`
  - native-host-check enforces the five NATIVE_APP_PICKER markers and steps=45
  - absent-picker negative control proving the app-seam check is load-bearing
  - deterministic 15 s first-callback wait replacing the same-snapshot flake
affects: [14-libretro-core, 15-libfuturo-fit-check]

actuals:
  tokens: 1799
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "Fail-closed exact-line marker inventory for the ui-shell app seam"
    - "Bounded monotonic-clock wait for asynchronous device callbacks in XCTest"

key-files:
  created: []
  modified:
    - scripts/consumer-proof
    - scripts/native-host-check
    - scripts/check
    - consumer/macos/UITests.m

key-decisions:
  - "ui-shell joins the all-mode loop before ui; emitted total becomes steps=45 (7+7+8+8+8+7)"
  - "Picker markers live in required_lines (whole-line grep -Fxc), not unique_markers, because the whitespace-split marker loop cannot match multi-word marker lines"
  - "The absent-picker control mutates a scratch log and requires a typed FAIL, counted in the shared controls loop (6 -> 7)"

patterns-established:
  - "A new required log line is paired with a negative control that drops it so the requirement is proven able to fail"

requirements-completed: [GATE-03]

coverage:
  - id: D1
    description: "`consumer-proof native … all` runs the ui-shell app-seam mode and the checker enforces the five NATIVE_APP_PICKER markers plus type=all steps=45"
    requirement: GATE-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage native-host"
        status: pass
    human_judgment: false
  - id: D2
    description: "A dropped NATIVE_APP_PICKER_CONFIG marker fails the checker; the negative control proves the requirement is load-bearing"
    requirement: GATE-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage native-host-negatives"
        status: pass
    human_judgment: false
  - id: D3
    description: "lifecycle_device_callback waits deterministically for the first device callback (15 s bound) instead of racing a captured snapshot"
    requirement: GATE-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage native-host (3 consecutive runs)"
        status: pass
    human_judgment: false

duration: 20 min
completed: 2026-12-09
status: complete
plan_head_before: 0b9616c865eb89eb56e50c8297c56c1ec4915a12
plan_head_after: 6f53c22e00b91074dfb193a8281fc382a87dfe86
---

# Phase 13 Plan 01: Enforce ui-shell app-seam coverage and a deterministic callback wait Summary

**`consumer-proof native … all` now exercises ui-shell, the native-host checker enforces the five `NATIVE_APP_PICKER_*` markers and `steps=45`, an absent-picker control proves the new requirement can fail, and the lifecycle device callback is asserted by a bounded 15 s monotonic-clock wait.**

## Performance

- **Duration:** 20 min (19 min 50 s wall)
- **Started:** 2026-12-09T20:45:01Z
- **Completed:** 2026-12-09T21:04:51Z
- **Tasks:** 3
- **Files modified:** 4

## Accomplishments

- `scripts/consumer-proof` all-mode dispatch loop gains `ui-shell` (order `tracer fixture media-video media ui-shell ui`); the emitted total moves `steps=37` → `steps=45`.
- `scripts/native-host-check` requires the `native-app-picker` step, the five picker markers, the picker RESULT line and `mode=all steps=45`, all as exact whole lines; `unique_markers` stays bare-token only so its prefix match remains meaningful.
- `scripts/check` `stage_native_host_negatives` gains an `absent-picker` control that strips `NATIVE_APP_PICKER_CONFIG ok` from a scratch log and requires a typed FAIL; the control count moves `6` → `7`.
- `consumer/macos/UITests.m` replaces the same-snapshot `callbacks > 0` assertion with `waitForStatePredicate … timeout:15.0` on the live `native-ui-state` record and drops the now-unused captured `callbacks` local.

## Task Commits

Each task was committed atomically:

1. **Task 1: Enforce ui-shell app-seam coverage in the native gate** - `8708bca` (feat)
2. **Task 2: Negative control — a dropped app-picker marker fails the gate** - `14f7693` (feat)
3. **Task 3: Deterministic first-callback wait in the lifecycle test** - `6f53c22` (fix)

**Plan metadata:** (docs commit follows)

## Verification Evidence

- `sh scripts/check --stage native-host` → `CHECK native-host PASS` (3 consecutive runs all PASS).
- `sh scripts/check --stage native-host-negatives` → `CHECK native-host-negatives PASS` (no `CONTROL BROKEN`).
- `sh scripts/native-host-check build/gate/native-host.out` → `NATIVE_HOST_RESULTS ok` (exit 0).
- `sh scripts/check --selftest native-host-results` → `SELFTEST RESULT PASS` (sample stays self-consistent with the new required lines).
- `build/gate/native-host.out` carries each of the five picker markers exactly once and `CONSUMER_PROOF_NATIVE_RESULT ok mode=all steps=45`.
- Timing: `sh scripts/check --stage native-host --timing` reported `TIMING native-host 249` with `TIMING_WARN native-host`; the ui-shell mode passed within its 1800-tick (180 s) bound, so no bound change was made.

## Files Created/Modified

- `scripts/consumer-proof` — all-mode loop includes `ui-shell`; total `steps=45`.
- `scripts/native-host-check` — `native-app-picker` step; six picker/RESULT required lines; `steps=45` total.
- `scripts/check` — `absent-picker` negative control; controls `6` → `7`.
- `consumer/macos/UITests.m` — bounded `waitForStatePredicate` first-callback assertion.

## Decisions Made

- Picker markers are enforced through `required_lines` (`grep -Fxc`, exact whole line) rather than `unique_markers`, because the whitespace-split marker loop's `grep -c "^$marker "` prefix would split a `NAME ok` marker line and never match an emitted line ending in `ok`.
- The ui-shell bound was left at 180 s after the timed run showed the mode completing inside it; the overall-stage `TIMING_WARN` reflects the whole combined suite, not the ui-shell bound.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- The three-consecutive-run requirement was met by one background chain running the stage three times; all three exited 0 and `lifecycle_device_callback` passed each time.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The native gate now proves the app-seam coverage end to end and no longer flakes on device-callback timing, the foundation Phases 14 and 15 build on.
- No new gate stage, package or marker beyond the planned names was added.

---
*Phase: 13-adapter-ready-hygiene*
*Completed: 2026-12-09*

## Self-Check: PASSED
