---
phase: 12-native-macos-local-play
plan: "02"
subsystem: host
tags: [macOS, AppKit, XCTest, XCUIAutomation, native-picker]
status: complete

# Dependency graph
requires:
  - phase: 12-native-macos-local-play
    provides: Relocated AppKit playback host and installed-package tracer
provides:
  - Native player controls and responsive selection, running, reset, refusal, and quit state
  - Scratch-scoped app-side picker proof seam and bounded XCTest runner
  - Explicit evidence limit for rendered NSOpenPanel automation on this host
affects: [native-host, consumer-proof, phase-12-plan-05]

# Actuals (#2632)
actuals:
  tokens: 30155
  tasks: 2
  commits: 2
commits: 2
plan_head_before: 5f2542b8839b02b8da7b1697074c9b87b56bbbcd
plan_head_after: 7d5e79f387be7f6e28972cc964c9223e6b2d3276

# Tech tracking
tech-stack:
  added: [XCTest, XCUIAutomation system frameworks]
  patterns:
    - Proof-only picker responses use the production configuration and completion paths, with selected URLs restricted to owned scratch.
    - The default native-host gate stays headless; the app-side UI seam is explicit local opt-in.

key-files:
  created:
    - consumer/macos/NativeHostProof.xcodeproj/project.pbxproj
    - consumer/macos/NativeHostProof.xcodeproj/xcshareddata/xcschemes/NativeHostProof.xcscheme
    - consumer/macos/UITests.m
    - consumer/macos/ui-proof.sh
  modified:
    - consumer/build-macos.sh
    - consumer/macos/MachineSession.m
    - consumer/macos/PlayerApp.m
    - consumer/macos/PlayerHost.h
    - scripts/consumer-proof
    - .planning/phases/12-native-macos-local-play/12-VALIDATION.md

key-decisions:
  - "The passing ui-shell path proves app-side picker behavior only and labels rendered-panel coverage unsupported."
  - "Keep the full system-panel XCTest separate; this host exposed no controllable XCUI descendants for its open-panel window."
  - "Use the same 180-second watchdog for ui-shell and its XCTest runner."

patterns-established:
  - "Proof-only fake responses are enabled only with the marked per-run scratch channel and cannot select outside that scratch tree."
  - "Native UI proof output uses fixed markers and keeps source, app, fixture, and scratch paths out of retained logs."

requirements-completed: []
requirements-addressed: [FILE-01, HOST-03, HOST-04, HOST-05, EVID-03]

# Metrics
duration: "not captured in delegated continuation"
completed: 2026-12-05
---

# Phase 12 Plan 02: Native Picker State and App-Side Proof Summary

**A responsive AppKit picker lifecycle with bounded app-side cancel, selection, and refusal coverage**

## Performance

- **Duration:** Not captured in this delegated continuation.
- **Started:** Not captured.
- **Completed:** 2026-12-05.
- **Tasks:** 2.
- **Files changed:** 10 implementation and validation files, plus this summary.

## Accomplishments

- Completed the native control and lifecycle work for Open, Reset, guest presentation, status, input release, panel cancellation, and orderly quit.
- Added an isolated XCTest target and an opt-in `ui-shell` proof route. The runner launches the relocated scratch app and confines its write entitlement to that run's scratch directory.
- Added a proof-only picker seam that shares the production panel configuration and selected-URL completion path. Its five passing cases cover panel configuration, cancel from idle, supported selection, cancel while running, and unsupported-image refusal with recovery.
- Fixed guest-readiness validation so the deadline and released-pad checks run once when the fixture first becomes ready. Later guest input no longer re-triggers those startup checks.
- Kept the default `scripts/check` native-host probe headless and fail-closed; it does not run a second UI suite.

## Verification

- Proof-enabled native app compile — passed (`NATIVE_BUILD ok ... proof=1`).
- XCTest bundle build and signed entitlement inspection — passed. App Sandbox remained enabled, with exactly one writable exception for the per-run UI proof directory.
- `sh consumer/build-macos.sh --proof-local ui-shell` — passed under the 180-second watchdog. All five app-side markers passed and the result explicitly reported `coverage=app-side-only rendered-panel=unsupported`.
- `sh scripts/check` — passed on the implementation changes, including `headless`, `consumer-proof`, `consumer-negatives`, and `native-host`.
- Cleanup checks found no task-owned DuoSpool/XCTest process or proof scratch directory.
- These phase-level requirements remain open until the remaining Phase 12 plans and end-to-end evidence are complete.

## Verification Limitation

The actual NSOpenPanel XCTest was not accepted as passing. On this host, the system `open-panel` window had no controllable XCUI descendants, and the harness classified the result as `gui_or_automation_unavailable`. The proof-only seam never creates NSOpenPanel; it verifies the app's configuration and response handling, not rendered panel controls or real selection. This remains an open verification item and is recorded in `.planning/WINDOWS.md` as an unrun verify. No human UAT was substituted.

## Task Commits

1. **12-02-01: Complete native controls, asynchronous state and accessibility** — `243ad6f`.
2. **12-02-02: Automate real selection, responsive state and refusal recovery** — `7d5e79f` (app-side seam only; rendered system-panel coverage remains unresolved).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Validate guest readiness only on its first transition**
- **Found during:** Task 12-02-02 seam verification.
- **Issue:** The worker rechecked the persistent ready marker on every 32,768-MCLK chunk. After one million MCLK it reported a false late-readiness refusal, even though the guest had already booted, drawn a frame, and queued PCM. It also repeated the neutral-pad assertion after guest input began.
- **Fix:** Run the deadline and neutral-pad checks only before `_guestReady` is first latched.
- **Files modified:** `consumer/macos/MachineSession.m`.
- **Verification:** App-side selection, running-cancel, and refusal-recovery cases passed; full `sh scripts/check` passed.
- **Committed in:** `7d5e79f`.

### Approved Scope Adjustments

**2. Use an app-side picker seam when the system panel is not controllable**
- **Found during:** Task 12-02-02 actual-panel automation.
- **Issue:** The host exposed the system panel as an `open-panel` window without accessible descendants, so XCTest could not drive or inspect Cancel/Open.
- **Adjustment:** Keep the actual-panel test source fail-closed and unresolved. Route the local `ui-shell` proof through deterministic scratch-only responses using the production configuration and completion paths. Emit `rendered-panel=unsupported` rather than claiming picker UI coverage.
- **Files modified:** `consumer/macos/PlayerApp.m`, `consumer/macos/PlayerHost.h`, `consumer/macos/MachineSession.m`, `consumer/macos/UITests.m`, the NativeHostProof project and scheme, `consumer/macos/ui-proof.sh`, and `scripts/consumer-proof`.
- **Verification:** The app-side seam and full local gate passed. The separate actual-panel attempt remained unavailable.

**3. Match the ui-shell outer watchdog to the XCTest runner**
- **Found during:** Task 12-02-02 runner setup.
- **Issue:** A 60-second outer limit could terminate XCTest before its planned deadline.
- **Adjustment:** Set the `ui-shell` outer limit to 180 seconds; other proof modes retain their existing bound.
- **Files modified:** `consumer/build-macos.sh`.
- **Verification:** The seam completed within the 180-second bound.

**Total deviations:** 1 auto-fixed bug and 2 approved scope adjustments. The rendered system-panel verification remains open.

## Issues Encountered

No external service, signing identity, third-party package, commercial ROM, or firmware was used. The only unresolved issue is automated control of the operating system's separate file-panel window on this host.

## User Setup Required

None.

## Next Phase Readiness

App-side selection, cancellation, refusal, and recovery now have deterministic local evidence. Later native UI work must preserve the explicit boundary: this plan does not establish rendered NSOpenPanel interaction. The next phase should not treat the app-side seam as real-panel selection evidence.

---
*Phase: 12-native-macos-local-play*
*Completed: 2026-12-05*

## Self-Check: PASSED

- Summary exists at the planned path.
- Task commits `243ad6f` and `7d5e79f` are ancestors of `HEAD`.
- Validation-map row-count/uniqueness check passed for all 12 plan tasks.
