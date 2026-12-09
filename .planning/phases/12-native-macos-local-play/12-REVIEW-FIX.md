---
phase: 12-native-macos-local-play
fixed_at: 2026-12-09T06:52:48Z
review_path: <repo-root>/.planning/phases/12-native-macos-local-play/12-REVIEW.md
iteration: 1
findings_in_scope: 3
fixed: 3
skipped: 0
status: all_fixed
---

# Phase 12: Code Review Fix Report

**Fixed at:** 2026-12-09T06:52:48Z
**Source review:** <repo-root>/.planning/phases/12-native-macos-local-play/12-REVIEW.md
**Iteration:** 1

**Summary:**
- Findings in scope: 3 (`critical_warning`; Info findings IN-01..IN-05 are out of scope)
- Fixed: 3
- Skipped: 0

## Fixed Issues

### CR-01: Non-proof production build of `MachineSession.m` does not compile

**Files modified:** `consumer/macos/MachineSession.m`, `scripts/check`, `README.md`
**Commit:** `e3b26f7`
**Applied fix:** Guarded the proof-only `_proofStalePublications` increment and the proof-only `completionBarrierPassed` declaration with `#if defined(DS_HOST_PROOF)`, so the production translation unit compiles cleanly under `-Wall -Wextra -Wconversion -Werror`. Added a fail-closed gate stage `native-production-build` that compiles and links the app with `DS_HOST_PROOF` unset through the documented `consumer/build-macos.sh --build` path and requires its `NATIVE_BUILD ... proof=0` marker; a build that exits 0 without that marker is a harness error, never a pass. Documented the stage in `README.md`. Status: fixed; requires human verification of the full gate result.

### WR-01: `ui-proof.sh --run` can never satisfy its own marker inventory

**Files modified:** `consumer/macos/ui-proof.sh`
**Commit:** `ecd9559`
**Applied fix:** `--run` now selects only the two base test methods that write the four `case-*` markers (`testPickerStatusRefusalAndUnsupportedRecovery` and `testQuitInvalidatesPanelAndPendingLoad`) via explicit `-only-testing:` arguments, so the `cases=4` inventory matches the markers produced. The gate's `--run-ui` and `--run-app-seam` paths are unchanged. The rendered `NSOpenPanel` those two methods drive is not controllable on every host; `--run` is not gate-exercised.

### WR-02: Producer/`DSAudioRingStop` data race on the audio ring

**Files modified:** `consumer/macos/PlayerApp.m`
**Commit:** `133b120`
**Applied fix:** Removed the two main-thread `[_audioOutput stopAndClear]` calls from `acceptSelectedURL:` and `resetGuest:`. The session worker already stops and clears the ring in `runSelectedURL`'s teardown after its producer loop ends, and the serial `_worker` queue guarantees that teardown completes before the next generation's worker starts. With no main-thread stop, `DSAudioRingStop` no longer resets the non-atomic filter and cursor state concurrently with a live `DSAudioPushPCM`. One run chunk is about 1.5 ms, so audio continues at most one chunk longer on open or reset. Status: fixed; requires human verification (concurrency change with no deterministic test).

## Skipped Issues

None. Info findings IN-01 through IN-05 are out of scope for the `critical_warning` fix scope.

## Verification

- Focused production compile: `MachineSession.m`, `PlayerApp.m`, `HostMedia.m` and `AudioRender.c` all compile with `-Wall -Wextra -Wconversion -Werror` and no `DS_HOST_PROOF`; the proof build also compiles.
- `sh scripts/check --stage native-production-build` passed.
- Full `sh scripts/check`: PASS (`CHECK RESULT PASS`, exit 0), including `native-host`, `native-host-negatives` and the new `native-production-build` stage, run in the main checkout on the combined change set.

---

_Fixed: 2026-12-09T06:52:48Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
