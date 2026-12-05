---
phase: 12-native-macos-local-play
plan: "01"
subsystem: host
tags: [macos, appkit, avfoundation, objective-c, installed-consumer, native-host]
status: complete

# Dependency graph
requires:
  - phase: 11-native-consumer-contract
    provides: installed C package and provisional public consumer ABI
provides:
  - Separate Objective-C AppKit host that runs an owned HuCard fixture through the installed package
  - Relocated native tracer with guest, frame, PCM, callback, and teardown observations
  - Focused native-host gate and approved 12-task validation map
affects: [12-native-macos-local-play, consumer-proof, scripts-check]

# Actuals measured from the plan ledger at summary authoring time.
actuals:
  tokens: 28860
  tasks: 3
  commits: 3
plan_head_before: 875f6e5c157b2f40939021485db39b45ce790c4f
plan_head_after: 2e8f9f7f7bdb24267877834afa8ad6fe93a3e376

# Tech tracking
tech-stack:
  added: []
  patterns:
    - One worker owns the machine and reports generation-guarded immutable observations to AppKit.
    - Native proof builds from a relocated installed archive and fixture, with task-owned scratch cleanup.
    - Native proof modes that are not implemented yet fail closed.

key-files:
  created:
    - consumer/macos/PlayerApp.m
    - consumer/macos/MachineSession.m
    - consumer/macos/PlayerHost.h
    - consumer/macos/HostMedia.m
  modified:
    - consumer/build-macos.sh
    - scripts/consumer-proof
    - scripts/check
    - .planning/phases/12-native-macos-local-play/12-VALIDATION.md

key-decisions:
  - "Use the existing provisional C package from a relocated install; no core API or ABI change was needed."
  - "Route the fixture tracer and local proof wrapper through one relocation and build path."
  - "Keep reserved proof modes fail-closed until their planned native test sources and runners exist."

patterns-established:
  - "A single worker owns all machine calls, while AppKit consumes bounded, generation-checked snapshots."
  - "The native-host stage distinguishes platform skip, harness error, guest failure, and observed success."

requirements-completed: [HOST-02, FILE-01, HOST-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02]

coverage:
  - id: D1
    description: "A relocated installed package runs the owned fixture through the native host and reaches guest, complete-frame, PCM, audio-callback, and teardown observations."
    requirement: HOST-02
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --trace; sh scripts/check --stage native-host --timing"
        status: pass
    human_judgment: false
  - id: D2
    description: "The local gate runs the relocated native tracer and validates its named evidence on this macOS host."
    requirement: GATE-02
    verification:
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D3
    description: "The validation strategy maps all twelve approved tasks to runnable checks and their evidence limits."
    verification:
      - kind: other
        ref: "awk task-row uniqueness/count check in 12-01-03; sh scripts/check"
        status: pass
    human_judgment: false

metrics:
  duration: "At least 53 minutes from first task commit through final task commit; start timestamp was not captured in this continuation."
  completed: 2026-12-05

---

# Phase 12 Plan 01: Native macOS Local Play Summary

**Separate AppKit playback host with relocated installed-package proof, raw frame and PCM observation, and a native-host gate**

## Accomplishments

- Added an Objective-C macOS host that loads a project-owned HuCard fixture through the installed package, advances the machine on its worker, presents complete decoded frames, and submits PCM through AVAudioSourceNode.
- Added a relocated native tracer and routed `--trace` and `--proof-local tracer` through the shared package relocation/build proof.
- Registered `native-host` in `scripts/check`, including evidence validation, fail-closed reserved proof modes, and explicit non-macOS skip reporting.
- Recorded the approved task-to-evidence map for all twelve tasks across five serial waves. No human UAT is required by this plan.

## Verification

- `sh consumer/build-macos.sh --trace` — passed in 6.4 seconds with `NATIVE_GUEST_READY`, `RAW_VIDEO`, `FRAME_PRESENTED`, `RAW_PCM`, `AUDIO_CALLBACK`, `TEARDOWN`, `TRACER`, relocation, and dependency-containment markers. The root executor ran this exact build proof with the approved sandbox escalation.
- `sh consumer/build-macos.sh --proof-local tracer` — passed through the same relocated proof entry.
- `sh scripts/check --stage native-host --timing` — passed in 19 seconds on macOS.
- Validation-map awk row-count and uniqueness check — passed for all twelve task IDs.
- `sh scripts/check` — passed after each task's focused verification; final run ended with `headless PASS`, `consumer-proof PASS`, `consumer-negatives PASS`, `native-host PASS`, and `CHECK RESULT PASS`.
- Cleanup check found no task-owned native app process or `.duospool-macos-proof-owned` scratch bundle.

This is repeatability evidence for one owned fixture. It does not claim broad game compatibility or hardware accuracy. The tracer uses the production selected-URL handler but does not establish a verdict for interacting with the native file picker; the next planned UI automation task owns that evidence. This run was on macOS, so it does not establish the non-macOS skip path on another operating system.

## Task Commits

| Task | Commit | Result |
|---|---|---|
| 12-01-01 | `5e3f7bb` | Native AppKit playback tracer and media path |
| 12-01-02 | `2f0afe9` | Relocated native proof and `native-host` gate |
| 12-01-03 | `2e8f9f7` | Approved task-to-evidence validation map |

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking verification issue] Match fixture verification to the single-file native proof**
- **Found during:** Task 12-01-02
- **Issue:** The fixture verifier's complete-manifest mode rejected the expected subset used by the native proof.
- **Fix:** Use its supported partial verification mode while preserving fixture identity checks.
- **Files modified:** `scripts/check`
- **Verification:** Focused native-host stage and the full `sh scripts/check` passed.
- **Committed in:** `2f0afe9`

**2. [Rule 3 - Blocking verification issue] Normalize both temporary-directory path spellings**
- **Found during:** Task 12-01-02
- **Issue:** macOS exposed the same temporary path as both `/tmp` and `/private/tmp`, causing the relocated dependency-origin check to reject a valid copied project path.
- **Fix:** Accept the lexical and canonical copied-project roots while continuing to reject dependencies outside the isolated project and installed package.
- **Files modified:** `scripts/consumer-proof`
- **Verification:** Relocated tracer, focused native-host stage, and full gate passed.
- **Committed in:** `2f0afe9`

**Total deviations:** 2 auto-fixed verification blockers. Both fixes keep the proof fail-closed and within the planned relocation boundary.

## Issues Encountered

- LaunchServices is blocked in the ordinary sandbox. The authorized native proof was run in the background with escalation and a bounded lifetime; no foreground UI activation was needed.
- No package installation, owner ROM, signing, publication, or hardware capture was used.

## User Setup Required

None.

## Next Phase Readiness

Plan 12-01 is complete. The installed-package tracer and gate are ready for the next planned native UI automation work. Later plans still own picker interaction, additional fixture/media assertions, and callback-specific instrumentation.

---
*Phase: 12-native-macos-local-play*
*Completed: 2026-12-05*

## Self-Check: PASSED

- Summary file exists.
- Task commits `5e3f7bb`, `2f0afe9`, and `2e8f9f7` are ancestors of the current checkout.
