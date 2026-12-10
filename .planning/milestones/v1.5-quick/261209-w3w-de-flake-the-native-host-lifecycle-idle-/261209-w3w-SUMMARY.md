---
phase: quick-261209-w3w
plan: 01
subsystem: testing
tags: [xctest, macos, native-host, gate, flake, idle-state]

requires:
  - phase: 13-adapter-ready-hygiene
    provides: bounded waitForStatePredicate pattern for live proof-state records
provides:
  - deterministic post-launch idle wait that clears one stale non-idle native-ui-state record
  - in-test idle predicate control proving the rule rejects a running record
  - native-host-check --selftest-idle contract mode with a load-bearing mutation control
affects: [native-host, native-host-negatives, macos-ui-proof]

actuals:
  tokens: 3632
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - "Clear one stale proof-state record before polling, then require both UI status and an idle-or-absent live record"
    - "Gate checker selftest mode whose tagged rejection line is removed by a mutation control"

key-files:
  created: []
  modified:
    - consumer/macos/UITests.m
    - scripts/native-host-check
    - scripts/check

key-decisions:
  - "Treat an absent native-ui-state record as idle; a fresh idle app publishes no observation"
  - "Preserve the typed idle_status_timeout diagnostic by never overwriting an existing lifecycle-diagnostic in require:"
  - "Keep the idle rule in two places (XCTest behaviorally, checker as a contract selftest) with a mutation proving the checker rule is load-bearing"

requirements-completed: [GATE-03]

status: complete
---

# Phase quick-261209-w3w Plan 01: De-flake the native-host lifecycle idle Summary

The native-host UI lifecycle now waits for a fresh idle state (UI status plus an idle-or-absent proof record) after clearing one stale record, and both the XCTest predicate and the gate checker idle rule are proven able to fail.

## Performance

- **Duration:** ~35 min
- **Tasks:** 2
- **Commits:** 2
- **Verification runs:** 3 (native-host-negatives once, native-host twice)

## Accomplishments

- Added `stateRecordIsIdle:` as the single idle acceptance rule: an empty record is idle; otherwise `running=0`, `machine_active=0`, `result=idle`.
- Added `waitForFreshIdleState:timeout:`, which clears one stale non-idle `native-ui-state` record (preserving it as `stale=` in `lifecycle-diagnostic`), then polls the live status field and record on a monotonic clock within the caller's existing 8 s bound. On timeout it writes `reason=idle_status_timeout` with the last status and record.
- Added `requireIdlePredicateLive:` and called it as `lifecycle_idle_control` at the top of `testNativeLocalPlayLifecycle`; it rejects a synthetic running record and accepts idle and absent records.
- Replaced the six lifecycle idle assertions (`lifecycle_idle`, `lifecycle_fail_idle`, `quit_idle`, `quit_barrier_idle`, `quit_reset_idle`, `cycle_idle`) and `seam_idle_status` with the new helper. Case names, boolean chains, timeouts, and the nine `case-lifecycle-*` markers are unchanged.
- Changed `require:` so it only writes `lifecycle-diagnostic` when none exists, preserving the helper's typed timeout reason.
- Added `native-host-check --selftest-idle FILE`, which applies the same idle contract to one record; exits 0 on empty/idle, 1 on a running record, 2 on a missing file or bad arguments.
- Extended `stage_native_host_negatives` with three controls (running rejected with `NATIVE_HOST_IDLE FAIL`, idle accepted, empty accepted) and one mutation (delete the `rule-idle-reject-running` line; the mutated checker must wrongly accept the running record). Updated the count to `controls=11`.

## Verification

| Command | Result |
|---------|--------|
| `sh consumer/macos/ui-proof.sh --build-only /private/tmp` | `NATIVE_UI_BUILD ok target=NativeHostProof` |
| `sh scripts/check --stage native-host-negatives` | `CHECK native-host-negatives PASS`; `NATIVE_HOST_NEG_RESULT ok controls=11 evidence=E0-repeatability-only`; exit 0 |
| `sh scripts/check --stage native-host` (run 1) | `CHECK native-host PASS`; exit 0 |
| `sh scripts/check --stage native-host` (run 2) | `CHECK native-host PASS`; exit 0 |

The combined native log carried all nine `NATIVE_UI_LIFECYCLE_*` markers and `NATIVE_UI_RESULT ok cases=9`; no `NATIVE_UI_ASSERTION_FAIL` appeared. `consumer/macos/PlayerApp.m` and `consumer/macos/MachineSession.m` are untouched; only the three planned files changed.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None.

## Threat Flags

None. The plan's T-261209-01 and T-261209-02 mitigations were implemented: the in-test control rejects a running record, and the negatives stage proves the checker rule is load-bearing via mutation.

## Self-Check: PASSED

- `consumer/macos/UITests.m` contains `stateRecordIsIdle:`, `waitForFreshIdleState:`, and `requireIdlePredicateLive:`; all seven idle call sites use the helper.
- `scripts/native-host-check` supports `--selftest-idle` and rejects a running record.
- `scripts/check` prints `controls=11` and passes the negatives stage.
- Commits `8376884` and `647b35f` are ancestors of HEAD.
