---
phase: 12-native-macos-local-play
plan: "05"
subsystem: host
tags: [macos, objective-c, xctest, ui-lifecycle, input-focus, reset-refusal, teardown, fail-closed-gate]
status: complete

# Dependency graph
requires:
  - phase: 12-native-macos-local-play
    provides: Installed AppKit host, fixture input oracle, DSVR/audio media oracle and relocated proof
provides:
  - Integrated fixture-only XCTest lifecycle for real keyboard masks, held-key focus release, reset, refusal/recovery, startup failure, quit phases and repeat cycles
  - Proof-only ownership counters that prove fd, scope, temp buffer, machine, worker, frame, audio and callback teardown before process exit
  - Fail-closed native-host and native-host-negatives gate stages with a combined marker checker and a mutation selftest
  - Installed-only native build, controls, prerequisites and evidence limits in README
affects: [native-host, consumer-proof, scripts-check, 12-VALIDATION]

# Actuals (#2632), measured from the plan ledger at summary authoring time.
actuals:
  tokens: 24382
  tasks: 3
  commits: 3
  plan_head_before: d8b02c1f9e7896e8a993add878da5ba9e39e2c78
  plan_head_after: 351a24d7c83acaffe54a7c376ae5f70104a6c42b

tech-stack:
  added: []
  patterns:
    - A proof-only command-file channel drives held keys, focus loss, failure injection and quit without changing the production path.
    - The proof quit stops the session, publishes the final zeroed observation and exits, so teardown is judged by explicit counters, not process survival.
    - The native gate judges one combined log with a dedicated checker; a separate negatives stage mutates the log and a source copy and requires each control to fail.

key-files:
  created:
    - scripts/native-host-check
  modified:
    - consumer/macos/UITests.m
    - consumer/macos/PlayerApp.m
    - consumer/macos/MachineSession.m
    - consumer/macos/PlayerHost.h
    - consumer/macos/HostMedia.m
    - consumer/macos/AudioRender.c
    - consumer/macos/AudioRender.h
    - consumer/macos/ui-proof.sh
    - consumer/build-macos.sh
    - scripts/consumer-proof
    - scripts/check
    - README.md
    - .planning/phases/12-native-macos-local-play/12-VALIDATION.md

key-decisions:
  - "The UI lifecycle uses the production app-side picker configuration and completion path; the rendered system NSOpenPanel window remains explicitly unverified on this host."
  - "A proof-only command channel dispatches one real keyDown with no keyUp, then real window focus loss clears it; ordinary keys still come through XCUIAutomation."
  - "The proof quit stops the session, writes the final zeroed observation and exits; XCTest observes the recorded PID because exit(0) does not update its app-state proxy."
  - "native-host runs tracer, fixture, media-video, media and ui from one relocated install through consumer-proof all; native-host-negatives mutates the combined log and a source copy."
  - "A non-Darwin host records explicit SKIP for both native stages and establishes no native runtime coverage."

patterns-established:
  - "Per-mode consumer-proof scratch roots keep the all dispatcher's sub-modes isolated."
  - "Proof state is written atomically through a temp file and rename so the XCTest reader never sees a truncated record."
  - "Forced draws are throttled to frame changes so the main queue and proof timer stay responsive."

requirements-completed: [HOST-02, FILE-01, HOST-03, INPUT-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02]

coverage:
  - id: D1
    description: "The real keyboard path, a held key and window focus loss produce distinct public logical masks and fixture guest outcomes."
    requirement: INPUT-03
    verification:
      - kind: automated_ui
        ref: "sh consumer/build-macos.sh --proof-local ui (NATIVE_UI_LIFECYCLE_KEYBOARD/FOCUS)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Reset rereads the same selected URL into a fresh generation with neutral input and no stale publication or callback; a deleted selection refuses with no residual guest and recovers."
    requirement: HOST-04
    verification:
      - kind: automated_ui
        ref: "sh consumer/build-macos.sh --proof-local ui (NATIVE_UI_LIFECYCLE_RESET/REFUSAL)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Quit during selection, boot, reset, running and startup failure releases the session; the final zeroed state proves fd, scope, temp buffer, machine, worker, frame, audio and callback teardown."
    requirement: HOST-05
    verification:
      - kind: automated_ui
        ref: "sh consumer/build-macos.sh --proof-local ui (NATIVE_UI_LIFECYCLE_QUIT/QUIT_PHASES/STARTUP_FAILURE/REPEAT)"
        status: pass
    human_judgment: false
  - id: D4
    description: "The native gate rejects absent, silent, duplicate, wrong-fixture, broken-media and planted-callback results; the selftest proves each checker rule flips."
    requirement: GATE-02
    verification:
      - kind: integration
        ref: "sh scripts/check --selftest native-host-results; sh scripts/check --stage native-host-negatives --timing"
        status: pass
    human_judgment: false
  - id: D5
    description: "The full local gate runs the tracer, fixture, media and UI modes and the negatives, and is green."
    requirement: EVID-03
    verification:
      - kind: integration
        ref: "sh scripts/check --timing (CHECK RESULT PASS)"
        status: pass
    human_judgment: false

metrics:
  duration: "not captured across the continuation"
  completed: 2026-12-09
  tasks: 3
  files: 14
---

# Phase 12 Plan 05: Native macOS Local Play Summary

**Complete fixture-only macOS local-play acceptance: real keyboard and held-key focus release, fresh reset/refusal/quit lifecycles, and a fail-closed native gate with mutation controls**

## Performance

- **Duration:** not captured across the continuation; the focused `ui` proof took about 2 minutes and the full gate about 9 minutes.
- **Completed:** 2026-12-09.
- **Tasks:** 3.
- **Files modified:** 14 (1 created, 13 modified).

## Accomplishments

- Extended the proof observation and the XCTest runner to drive the production app-side selection path, real keyboard masks, a proof-only held key released by real window focus loss, and the fixture's literal guest outcomes. The `ui` lifecycle now covers boot, keyboard, held/focus, reset, deleted-selection refusal and recovery, startup failure, quit phases and three launch/open/reset/quit cycles.
- Added explicit ownership counters (file descriptor, scoped access, temporary buffer, machine, worker, published frame, audio queue, callback in-flight, stale callback and old-generation delivery) and a stop/publish/exit quit that writes the final zeroed state before the process exits, so teardown is judged by counters rather than process survival.
- Switched the gate's `native-host` stage to the `consumer-proof all` dispatcher and added `scripts/native-host-check`, which requires every tracer, fixture, media and UI marker exactly once. Added `native-host-negatives` for absent, silent, duplicate, wrong-fixture, broken-media and planted-callback controls, and `--selftest native-host-results` to prove each checker rule flips.
- Documented the installed-only native build, controls, prerequisites and evidence limits in `README.md`, and recorded the measured timings, platform status and teardown evidence in `12-VALIDATION.md`.

## Task Commits

1. **Task 12-05-01: Prove the complete native local-play and lifecycle path** — `9a42805` (feat).
2. **Task 12-05-02: Enforce native host results and negative controls at the local gate** — `e528c16` (feat).
3. **Task 12-05-03: Record the macOS measurements and complete local verification** — `351a24d` (docs).

## Files Created/Modified

- `consumer/macos/UITests.m` — the nine-case lifecycle: boot/media, keyboard, held/focus, reset, refusal/recovery, quit running, startup failure, quit phases, repeat cycles.
- `consumer/macos/PlayerApp.m` — proof command timer, held-key dispatch, focus-loss path, atomic proof state, throttled draw and stop/publish/exit quit.
- `consumer/macos/MachineSession.m` — machine-time/raw/frame/ownership proof observations, ack log, stale publication and old-generation counters, atomic state writer and command consumer.
- `consumer/macos/PlayerHost.h` — the extended proof observation, audio callback counters and proof writer declarations.
- `consumer/macos/HostMedia.m`, `AudioRender.c`, `AudioRender.h` — stale-callback counter for a stopped generation.
- `consumer/macos/ui-proof.sh` — `--run-ui` selector, bounded desktop lock, lifecycle marker inventory and diagnostic output.
- `consumer/build-macos.sh` — `ui`/`all` watchdog and `--check-callback-safety` source mode.
- `scripts/consumer-proof` — `ui` and `all` dispatch, per-mode scratch roots and marker checks.
- `scripts/check` — native-host `all`, native-host-negatives stage, native-host-results selftest and timing.
- `scripts/native-host-check` — the combined marker checker and `--sample` canonical inventory.
- `README.md` — installed-only native build, controls, prerequisites and evidence limits.
- `.planning/phases/12-native-macos-local-play/12-VALIDATION.md` — measured run, platform limits, teardown and sign-off.

## Decisions Made

- The rendered system `NSOpenPanel` window remains unverified on this host; the production app-side panel configuration and completion path are exercised, consistent with the 12-02 decision.
- The proof quit stops the session, writes the final zeroed observation and exits; XCTest observes the recorded PID because `exit(0)` does not update its app-state proxy.
- A held key is proven with a proof-only real keyDown and no keyUp, then real window focus loss; ordinary keys still come through XCUIAutomation and are proven by the cumulative acknowledgement log.
- The native gate uses one combined log and one checker; the negatives stage mutates the log and a source copy rather than rerunning the UI suite.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Arrow keys carried the Function modifier and were ignored**
- **Found during:** Task 12-05-01.
- **Issue:** `DSGuestView keyDown:` rejected any event with `NSEventModifierFlagFunction`, which arrow keys set, so directions never reached the guest.
- **Fix:** Removed the Function flag from the rejection mask; shift, option and control still reject.
- **Files modified:** `consumer/macos/PlayerApp.m`.
- **Verification:** The UI lifecycle asserted the public direction masks.
- **Committed in:** `9a42805`.

**2. [Rule 1 - Bug] The proof state reader could see a truncated record**
- **Found during:** Task 12-05-01.
- **Issue:** The state file was written with `O_TRUNC`, so a reader could catch an empty record and misread the reset machine-time assertion.
- **Fix:** Write to `native-ui-state.tmp` and rename into place.
- **Files modified:** `consumer/macos/MachineSession.m`.
- **Verification:** The reset and cycle assertions passed repeatedly.
- **Committed in:** `9a42805`.

**3. [Rule 1 - Bug] A forced draw on every observation starved the main queue**
- **Found during:** Task 12-05-01.
- **Issue:** Calling `displayIfNeeded` on every run observation saturated the main thread and delayed the proof timer, so the quit command was not consumed.
- **Fix:** Draw only when the frame number changes.
- **Files modified:** `consumer/macos/PlayerApp.m`.
- **Verification:** The proof timer consumed commands and the quit phases passed.
- **Committed in:** `9a42805`.

**4. [Rule 1 - Bug] The `all` dispatcher leaked the previous media mode into the ui iteration**
- **Found during:** Task 12-05-02 full gate.
- **Issue:** The global `native_media_mode` stayed set after the media iteration, so the `ui` sub-mode re-ran the media block and never reached the UI lifecycle.
- **Fix:** Reset `native_media_mode` and `native_media_selector` at the start of each `native_proof` call.
- **Files modified:** `scripts/consumer-proof`.
- **Verification:** The combined native-host log carried `native-ui-lifecycle` and passed the checker.
- **Committed in:** `e528c16` (the gate wiring) and `9a42805` (the dispatcher).

**5. [Rule 3 - Blocking] The focused negatives stage needed a canonical log**
- **Found during:** Task 12-05-02.
- **Issue:** `--stage native-host-negatives` required `build/gate/native-host.out`, which a focused run does not produce.
- **Fix:** Use the real log only when it passes the checker; otherwise use `native-host-check --sample`.
- **Files modified:** `scripts/check`.
- **Verification:** The focused stage and the full gate both passed.
- **Committed in:** `e528c16`.

**6. [Rule 2 - Missing Critical] The proof quit needed a PID-based exit check**
- **Found during:** Task 12-05-01.
- **Issue:** After the proof exit, XCTest's `app.state` proxy did not report `NotRunning`.
- **Fix:** Record the launched PID and treat `kill(pid, 0) == ESRCH` as quit.
- **Files modified:** `consumer/macos/UITests.m`.
- **Verification:** The quit phases and cycles passed.
- **Committed in:** `9a42805`.

---

**Total deviations:** 6 auto-fixed (4 bug, 1 blocking, 1 missing critical).
**Impact on plan:** All fixes are required for the planned real keyboard, reset and quit evidence. No core, public API, hardware behavior or evidence scope changed; the native proof remains E0 repeatability for one owned fixture and the software render path.

## Issues Encountered

- The `all` dispatcher initially hid the UI mode because a global leaked across sub-modes; the full gate caught it before any commit, and the reset is now explicit.
- The XCTest `app.state` proxy does not observe an `exit(0)`; the PID check is the reliable quit signal and the final zeroed state is the teardown evidence.
- The rendered system `NSOpenPanel` window remains unverified on this host; this is a recorded limit, not a silent substitution.

## User Setup Required

None — no external service, package installation, owner content, signing, notarization or publication was used.

## Next Phase Readiness

- The local gate now runs the complete fixture-only macOS acceptance suite and its negative controls, with explicit non-macOS SKIP and measured timing.
- Owner-game acceptance, signing, notarization, distribution packaging, publication and hardware qualification remain separate authority gates.

---

*Phase: 12-native-macos-local-play*
*Completed: 2026-12-09*

## Self-Check: PASSED

- Summary file exists at the planned path.
- Task commits `9a42805`, `e528c16` and `351a24d` are ancestors of `HEAD`.
- The focused `sh consumer/build-macos.sh --proof-local ui` exited 0 with `NATIVE_UI_RESULT ok cases=9`.
- The focused `sh scripts/check --selftest native-host-results` and `sh scripts/check --stage native-host-negatives --timing` passed.
- The full `sh scripts/check --timing` and `sh scripts/check` exited 0 with `CHECK RESULT PASS`, including `native-host PASS` and `native-host-negatives PASS`.
