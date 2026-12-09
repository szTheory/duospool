---
phase: "12"
slug: "native-macos-local-play"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-05"
---

# Phase 12 — Validation Strategy

> Automate the fixture path from native file selection through guest progress, input, presentation, audio, reset, and quit. Keep raw guest observations separate from host presentation.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing shell gate and package consumer proof; macOS XCTest/XCUIAutomation for native UI automation; no third-party test dependency |
| **Config file** | `scripts/check` |
| **Quick run command** | `sh scripts/check --stage native-host --timing` (Wave 1 tracer; Wave 5 enables the complete suite) |
| **Full suite command** | `sh scripts/check` |
| **Observed native-host runtime** | 19 s for the Wave 1 tracer; 122 s for the complete `native-host` stage at Wave 5 (measured 2026-12-09). |

---

## Sampling Rate

- **After every task:** Run the exact focused verification from its plan, then the full `sh scripts/check` on the changes to be committed. A failed gate blocks the commit.
- **Between tasks and waves:** Finish verification and the current commit before starting the next task. The five plans run in serial waves because the full gate writes shared results and consumer outputs.
- **Before `$gsd-verify-work`:** Full `sh scripts/check` must be green.
- **Max feedback latency:** Record measured stage timing with `sh scripts/check --timing`; keep parser/ring checks independently callable when that is faster than the native UI stage.

---

## Per-Task Verification Map

The plans execute serially in five waves: 12-01, 12-02, 12-03, 12-04, then 12-05. Each task runs its focused command(s), followed by the full gate, and commits before the next task begins. No human UAT is planned.

| Task ID | Plan / wave | Requirement IDs | Threat refs | Test type and secure behavior | Runnable files, mode or stage | Status and observed result |
|---------|-------------|-----------------|-------------|------------------------------|-----------------------------|---------------------------|
| 12-01-01 | 12-01 / 1 | HOST-02, FILE-01, HOST-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-01, T-12-02, T-12-03 | Integrated tracer; bounded read-only boot, sole machine owner, validated complete frame, bounded audio ring, sanitized fixture-only evidence. | Creates `consumer/macos/*` and `consumer/build-macos.sh --trace`; task 12-01-02 later registers the gate stage. | PASS observed: tracer 6.4 s; full gate passed. |
| 12-01-02 | 12-01 / 1 | HOST-02, FILE-01, HOST-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-02, T-12-03 | Relocated package and copied-source build; exact fixture identity, dependency allow-list, unique observations, explicit non-macOS SKIP, and fail-closed reserved modes. | Creates `consumer-proof native`, `--proof-local MODE`, and `native-host` in `scripts/check`; consumes task 12-01-01 app/tracer. | PASS observed: focused `native-host` 19 s; local tracer wrapper and full gate passed. |
| 12-01-03 | 12-01 / 1 | HOST-02, FILE-01, HOST-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-01, T-12-02, T-12-03 (coverage map) | Validation-map audit; records the threat-to-evidence path without introducing a runtime boundary. | Creates this task matrix; its row-count check depends on all 12 approved plan tasks. | Focused row-count PASS; full-gate result recorded with this task. |
| 12-02-01 | 12-02 / 2 | FILE-01, HOST-03, HOST-04, HOST-05, EVID-03 | T-12-04, T-12-05 | AppKit controls and async state; no path persistence, disabled duplicate actions, focus-loss release, and ordered stop. | Extends `PlayerApp.m`, `PlayerHost.h`, and `MachineSession.m`; preserves the task 12-01 tracer. | PASS: native-host tracer and full gate passed after the implementation. |
| 12-02-02 | 12-02 / 2 | FILE-01, HOST-03, HOST-04, HOST-05, EVID-03 | T-12-04, T-12-05, T-12-06 | App-side picker seam checks production panel configuration plus selected/cancelled/refused URL handling. Rendered system-panel interaction is unverified; unavailable automation is not counted as coverage. | Creates `UITests.m`, the Xcode project, `ui-proof.sh`, and opt-in `ui-shell` proof route. | PARTIAL: app-side seam passed five cases. The actual NSOpenPanel window exposed no controllable XCUI descendants, so rendered-panel selection remains unverified. |
| 12-03-01 | 12-03 / 3 | INPUT-03, HOST-04, EVID-03, RIGHTS-02 | T-12-08 | Authored 0BSD guest cues; manifest-pinned fixture identity and independent input/video/audio literals. | Extends `consumer_io.s`, its checks and manifest; enables fixture identity checks. | PASS observed: focused `consumer-proof` and `fixtures` stages; full gate passed. |
| 12-03-02 | 12-03 / 3 | INPUT-03, HOST-04, EVID-03, RIGHTS-02 | T-12-07, T-12-08 | Bounded generation-scoped input FIFO; preserve order, prioritize release, and verify public guest observations. | Creates `FixtureTests.m` and the installed `fixture` proof mode. | PASS observed: `--proof-local fixture` (steps=7); full gate passed. |
| 12-04-01 | 12-04 / 4 | VIDEO-02, EVID-03 | T-12-09 | Strict DSVR bounds and whole-frame publication; malformed or lost frames never publish partial output. | Creates `MediaTests.m` parser cases and `media-video` proof mode. | PASS observed: `--proof-local media-video` (steps=8); full gate passed. |
| 12-04-02 | 12-04 / 4 | AUD-04, HOST-05, EVID-03 | T-12-10, T-12-11 | Lock-free bounded callback, independent underrun/overflow evidence, and callback quiescence before release. | Adds `AudioRender.c`, callback checks and the `media` proof mode. | PASS observed: `--proof-local media` (steps=8); full gate passed. |
| 12-05-01 | 12-05 / 5 | HOST-02, FILE-01, HOST-03, INPUT-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-12, T-12-13, T-12-15 | Integrated picker/input/reset/audio/quit lifecycle; proof-only faults and counters prove cleanup and fresh generations. | Extends `UITests.m`, `PlayerApp.m`, `MachineSession.m` and `ui-proof.sh`; creates the integrated `ui` proof mode with a bounded desktop lock. | PASS observed: focused `--proof-local ui` lifecycle; full gate recorded with task 12-05-02. |
| 12-05-02 | 12-05 / 5 | HOST-02, FILE-01, HOST-03, INPUT-03, VIDEO-02, AUD-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-13, T-12-14 | Fail-closed positive and negative evidence; distinguish guest refusal, harness error and non-macOS skip. | Expands `native-host` to `all`; adds `native-host-negatives`, `scripts/native-host-check` and the `native-host-results` selftest. | PASS observed: `--selftest native-host-results`, `--stage native-host-negatives --timing`, and the full gate. |
| 12-05-03 | 12-05 / 5 | HOST-02, FILE-01, HOST-03, INPUT-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-12, T-12-13, T-12-14, T-12-15 | Evidence and timing report; separate machine, guest, draw, software render and device callback results. | Updates this file from the runnable stages created by tasks 12-01-02 through 12-05-02. | PASS observed: `sh scripts/check --timing` and the full gate; measured values recorded below. |

## Exact Automated Commands by Task

Run the focused command(s) first and then `sh scripts/check` for each task, on the exact changes to commit.

- **12-01-01:** Focused `sh consumer/build-macos.sh --trace`; then `sh scripts/check`.
- **12-01-02:** Focused `sh scripts/check --stage native-host --timing`; then `sh scripts/check`.
- **12-01-03:** Run the exact awk command below; then `sh scripts/check`.
- **12-02-01:** Focused `sh consumer/build-macos.sh --trace`; then `sh scripts/check`.
- **12-02-02:** Focused `sh consumer/build-macos.sh --proof-local ui-shell`; then `sh scripts/check`.
- **12-03-01:** Focused `sh scripts/check --stage consumer-proof`, then `sh scripts/check --stage fixtures`; then `sh scripts/check`.
- **12-03-02:** Focused `sh consumer/build-macos.sh --proof-local fixture`; then `sh scripts/check`.
- **12-04-01:** Focused `sh consumer/build-macos.sh --proof-local media-video`; then `sh scripts/check`.
- **12-04-02:** Focused `sh consumer/build-macos.sh --proof-local media`; then `sh scripts/check`.
- **12-05-01:** Focused `sh consumer/build-macos.sh --proof-local ui`; then `sh scripts/check`.
- **12-05-02:** Focused `sh scripts/check --selftest native-host-results`, then `sh scripts/check --stage native-host-negatives --timing`; then `sh scripts/check`.
- **12-05-03:** Focused `sh scripts/check --timing`; then `sh scripts/check`.

The task 12-01-03 row-count command is:

```sh
awk -F '|' '/^\| 12-0[1-5]-0[0-3] \|/ { if (++ids[$2] != 1) exit 1; n++ } END { if (n != 12) exit 1 }' .planning/phases/12-native-macos-local-play/12-VALIDATION.md
```

The native stage is runnable after task 12-01-02 creates it. On non-macOS, both focused and full gate runs record `native-host SKIP` in the gate output and `build/gate/results.tsv`; that status establishes no native runtime coverage. macOS build, LaunchServices, window-server or device-callback failures are harness errors. Later native UI stages may require a bounded foreground XCTest interval; all builds and non-UI checks remain backgrounded.

---

## Measured Local Run

Recorded on macOS (Darwin 25.6.0) on 2026-12-09 from the exact commands above. The native stages ran the owned `consumer_io` fixture from one relocated installed package.

| Command | Result | Evidence |
|---------|--------|----------|
| `sh consumer/build-macos.sh --proof-local ui` | PASS | `NATIVE_UI_RESULT ok cases=9`; nine lifecycle markers |
| `sh scripts/check --selftest native-host-results` | PASS | `SELFTEST RESULT PASS` |
| `sh scripts/check --stage native-host-negatives --timing` | PASS | `NATIVE_HOST_NEG_RESULT ok controls=6` |
| `sh scripts/check --timing` | PASS | `CHECK RESULT PASS`; timings in `build/gate/results.tsv` |
| `sh scripts/check` | PASS | `CHECK RESULT PASS` |

| Stage | Seconds | Evidence |
|-------|---------|----------|
| `native-host` | 122 | `build/gate/native-host.out` (tracer, fixture, media and ui modes from one relocated install) |
| `native-host-negatives` | 1 | six typed control refusals |
| `consumer-proof` | 2 | `build/gate/consumer-proof.out` |
| `consumer-negatives` | 2 | `build/gate/consumer-neg.out` |
| `conformance` | 75 | conformance suite |
| `sanitizers` | 177 | sanitizer suite |
| `headless` | 14 | `build/gate/headless.out` |

The focused `ui` proof took about 2 minutes including the XCTest build; the combined `native-host` stage took 122 s. The slowest full-gate stage was `sanitizers` at 177 s.

Platform status and limits: Darwin ran both native stages. A non-Darwin host records `native-host SKIP` and `native-host-negatives SKIP` and establishes no native runtime coverage. The rendered system `NSOpenPanel` window is unverified; the production app-side panel configuration and completion path are exercised. Device audio is the software render path only. No analog, pitch, timing, hardware, compatibility or rendered-panel claim is made.

Teardown: each proof quit stops the session, publishes the final zeroed observation (`machine_active=0`, `worker_running=0`, `frame_published=0`, `pcm_queued=0`, `temp_buffer=0`, `scoped_access=0`, `fd_open=0`), and exits. The UI interval holds a run-owned `/private/tmp/duospool-macos-ui-lock` and releases it on success, failure and signal; the proof scratch is removed on exit.

Nyquist: the native path has a runnable focused command, a full-suite command and measured stage timing. Wave 0 created the host, the fixture-only input oracle, the isolated media oracle, the UI lifecycle runner and the fail-closed gate stages. No behavior in this phase is manual-only.

---

## Wave 0 Requirements

- [x] Create the Objective-C/AppKit host and build it against a relocated package prefix with source/build trees absent.
- [x] Add deterministic fixture-only host tests for the loader, worker/input path, DSVR parser/frame assembly, and bounded audio ring.
- [x] Add native UI automation that exercises the production single-file selection path and reports a clear harness error if the GUI automation environment cannot run. The rendered system `NSOpenPanel` window is explicitly unverified on this host.
- [x] Complete the native-host positive and negative suites in `scripts/check`: `native-host` runs the tracer, fixture, media and UI modes from one relocated install, `native-host-negatives` proves the marker checker and callback whitelist can fail, and `--selftest native-host-results` proves the checker's own rules.
- [x] Keep Wave 1 package, fixture, app and proof scratch under per-run ownership and remove it on success, failure and interruption.

---

## Manual-Only Verifications

All phase behaviors have automated verification. No owner game acceptance, human UAT, hardware capture, distribution signing, notarization, or publication is in scope.

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verification or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verification
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency recorded from stage timing
- [x] `nyquist_compliant: true` set in frontmatter after validation

**Approval:** automated only; no human UAT, owner game acceptance, signing, notarization, publication or hardware qualification is in scope.

## Validation Audit 2026-12-09

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
