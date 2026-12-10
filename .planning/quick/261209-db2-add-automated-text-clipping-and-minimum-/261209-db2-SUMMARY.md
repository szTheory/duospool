---
phase: 12-native-macos-local-play
plan: 06
subsystem: native-ui-testing
tags: [xctest, appkit, nstextfield, text-clipping, ui-proof, gate]
type: execute
status: complete

# Dependency graph
requires:
  - phase: 12-native-macos-local-play
    provides: the native lifecycle UI proof (testNativeLocalPlayLifecycle) and the picker refusal-display test
provides:
  - a text-clipping detector that measures the refusal copy at the live field width with the production attributes
  - the clipping assertion enforced on the gate-run lifecycle refusal path, folded into case-lifecycle-reset-refusal
  - a narrow-width negative control proving the detector is not vacuous
affects: [12-native-macos-local-play verification]

# Actuals (#2632) — same estimateTokens scale (chars/4 over the realized diff)
actuals:
  tokens: 1992
  tasks: 2
  commits: 1

tech-stack:
  added: []
  patterns:
    - "Mirror production NSTextField attributes in the measurement helper and anchor the source lines in a comment"

key-files:
  created: []
  modified:
    - consumer/macos/UITests.m

key-decisions:
  - "No clipping defect exists: the longest refusal copy renders unclipped at the measured minimum field width, so PlayerApp.m stays untouched."
  - "The strengthened assertion folds into the existing case-lifecycle-reset-refusal marker, keeping the 9-marker NATIVE_UI_LIFECYCLE_* inventory unchanged."

requirements-completed: [HOST-03]

coverage:
  - id: D1
    description: "Status/refusal copy renders unclipped (full accessibility value, wrapped rect fits field height, <=4 lines) at the 560x420 minimum window, proven on the gate-run lifecycle path."
    requirement: HOST-03
    verification:
      - kind: automated_ui
        ref: "sh consumer/build-macos.sh --proof-local ui"
        status: pass
      - kind: automated_ui
        ref: "sh scripts/check --stage native-host --timing"
        status: pass
    human_judgment: false
  - id: D2
    description: "The clipping detector is non-vacuous: a 200pt-wide measurement of the same refusal string strictly exceeds the live field height."
    requirement: HOST-03
    verification:
      - kind: automated_ui
        ref: "sh consumer/build-macos.sh --proof-local ui (case lifecycle_refusal_clipping_detector)"
        status: pass
    human_judgment: false

duration: ~15min
completed: 2026-12-09
plan_head_before: 22a28873436d27fbda02c0c123b9c2a7d3588822
plan_head_after: 91187aadd0bb8d209701ddf5967135800c7c6238
---

# Quick Task 261209-db2: Automated text-clipping and minimum-window assertion

**Replaced the frame-containment-only status check with a real text-clipping detector, enforced it on the gated lifecycle refusal path, and proved no clipping defect exists at 560x420.**

## Performance

- **Duration:** ~15 min
- **Completed:** 2026-12-09
- **Tasks:** 2
- **Files modified:** 1 (`consumer/macos/UITests.m`)

## Accomplishments

- Added `statusTextAttributes`, `measureStatusText:width:`, and `statusCopyRendersUnclipped:caseName:app:` to `NativeHostUITests`. The helper keeps `statusFitsWindow:` as its containment precondition, then requires the live accessibility value to equal the full expected string, the wrapped bounding rect (measured at the live field width with the production font/paragraph attributes) to fit the field height within 1.0 pt, and the wrapped line count to stay at most 4 (matching `maximumNumberOfLines`).
- Replaced the four `statusFitsWindow:` call sites in `testPickerStatusRefusalAndUnsupportedRecovery` with the strengthened helper, passing the exact status/refusal constant each site already waits for.
- Enforced the helper on the gate-run `testNativeLocalPlayLifecycle` refusal path: resize to minimum, assert the refusal copy renders unclipped, and run a 200pt-width negative control that proves the detector flags clipping. Folded into `case-lifecycle-reset-refusal`; the `NATIVE_UI_LIFECYCLE_*` inventory stays at nine markers.

## Task Commits

1. **Task 1: Add clipping detector and enforce on the gated lifecycle refusal path** - `91187aa` (test)

Task 2 was triage-only: the strengthened assertion passed, so no production change was made and `consumer/macos/PlayerApp.m` is untouched. There is no Task 2 code commit.

**Plan metadata:** handled by the orchestrator's docs commit (SUMMARY/STATE not committed here).

## Files Created/Modified

- `consumer/macos/UITests.m` - Added the measurement/clipping helpers, replaced four picker call sites, added the gated lifecycle refusal checks plus a negative control.

## Decisions Made

- No clipping defect exists at the minimum window. The live status field height at 560x420 comfortably fits the one-line wrap of the longest refusal copy at the ~512 pt field width, and the 200 pt negative control confirms the detector is not vacuous. `PlayerApp.m` (`preferredMaxLayoutWidth = 720.0`) was therefore left unchanged.
- The assertion folds into the existing `case-lifecycle-reset-refusal` marker rather than adding a new `markCasePassed`, keeping `scripts/native-host-check`'s nine-marker `NATIVE_UI_LIFECYCLE_*` inventory and `ui-proof.sh`'s `case_count -eq 9` check unchanged.

## Deviations from Plan

None - plan executed exactly as written. Task 2's conditional production fix was correctly not applied because the assertion passed.

## Issues Encountered

None. `sh scripts/check --stage native-host --timing` reported `TIMING native-host 107` with `TIMING_WARN native-host`; per the gate contract, timing is a record and a warning, never a failure.

## Verification

- `sh consumer/macos/ui-proof.sh --build-only /private/tmp` -> `NATIVE_UI_BUILD ok target=NativeHostProof` (compile).
- `sh consumer/build-macos.sh --proof-local ui` -> exit 0; `NATIVE_UI_LIFECYCLE_REFUSAL ok`, `NATIVE_UI_RESULT ok cases=9`.
- `sh scripts/check --stage native-host --timing` -> `CHECK native-host PASS`, exit 0.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

The verification gap "status/refusal copy wraps without clipping at 560x420" is now behaviorally proven inside the gate's `--run-ui` selector, not only in the non-gated picker test. No blockers.

---

*Phase: 12-native-macos-local-play*
*Completed: 2026-12-09*

## Self-Check: PASSED

- SUMMARY exists: `.planning/quick/261209-db2-add-automated-text-clipping-and-minimum-/261209-db2-SUMMARY.md`
- Task commit present: `91187aa` (ancestor of HEAD)
- Working tree clean for `consumer/macos/UITests.m` and `consumer/macos/PlayerApp.m`
