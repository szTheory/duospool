---
phase: 13-adapter-ready-hygiene
fixed_at: 2026-12-09T22:51:37Z
review_path: .planning/phases/13-adapter-ready-hygiene/13-REVIEW.md
iteration: 1
findings_in_scope: 4
fixed: 4
skipped: 0
status: all_fixed
---

# Phase 13: Code Review Fix Report

**Fixed at:** 2026-12-09T22:51:37Z
**Source review:** `.planning/phases/13-adapter-ready-hygiene/13-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope: 4 (BL-01, WR-01, WR-02, WR-03)
- Fixed: 4
- Skipped: 0

Scope was critical + warning only. The five Info findings (IN-01..IN-05) remain
open in REVIEW.md by design and were not touched.

All verification ran in the **main checkout** (`workflow.use_worktrees=false`), so
the results below are reproducible from the checked-out tree.

## Fixed Issues

### BL-01: All-mode native step total is off by one

**Files modified:** `scripts/consumer-proof`, `scripts/native-host-check`
**Commit:** `fb5e0c8`
**Applied fix:** Corrected the `ui-shell` self-report to `steps=7` (it emits
seven `step_ok` markers, not eight), the `all` total from `steps=45` to
`steps=44`, and the mirrored literal in `native-host-check`. The real combined
log was regenerated and the emitted total measured: `grep -c '^CONSUMER_PROOF .*
ok$' build/gate/native-host.out` returns exactly **44**, and the per-mode lines
sum to 7+7+8+8+7+7 = 44.

### WR-01: Media result lines are not enforced exactly-once

**Files modified:** `scripts/native-host-check`, `scripts/consumer-proof`, `scripts/check`
**Commit:** `d22903c`
**Applied fix:** Replaced the shape-only `grep -Eq` checks for
`NATIVE_MEDIA_VIDEO_RESULT` / `NATIVE_MEDIA_AUDIO_RESULT` with `grep -Ec` counts
requiring exactly one, mirroring `fixture_result_count`, in both the checker and
`consumer-proof`. Added a `duplicate-media` control to the `native-host-negatives`
stage (count 7 → 8) and duplicate video/audio result controls to the
`native-host-results` selftest. Verified a duplicated media verdict now fails
with `media_video_shape` / `media_audio_shape`, and the unmutated log still
passes.

### WR-02: `DSHostWriteNativeUIState` leaves its temp file behind on a short write

**Files modified:** `consumer/macos/MachineSession.m`
**Commit:** `6c8a5e3`
**Applied fix:** Unlink `native-ui-state.tmp` on the short-write (`!ok`) path as
well as on rename failure, matching `ds_write_proof_observation`. The
destination `native-ui-state` file is still left untouched on failure.

### WR-03: Audio guard can consume frames it never delivers, without counting underflow

**Files modified:** `consumer/macos/AudioRender.c`
**Commit:** `cc914c4`
**Applied fix:** `fixed: requires human verification` (counter-integrity logic).
Track how many buffers actually accept frames; when every buffer of a
multi-buffer list is rejected by the channel guard, count the whole request as
`underflowFrames`, consume nothing, and leave `readCursor`/`consumedFrames`
untouched instead of reporting zero-filled frames as delivered. In the mixed
case (at least one writable buffer) and the engine's real two-buffer
single-channel layout, behaviour is unchanged. The `audio-channel-guard` case in
`MediaTests.m` still passes (one writable buffer, canaries intact).

## Skipped Issues

None.

## Verification

Ran in the main checkout:

- `sh scripts/check --stage native-host` — **PASS** (`CHECK native-host PASS`; combined log judged by `native-host-check`).
- `sh scripts/check --stage native-host-negatives` — **PASS** (`CHECK native-host-negatives PASS`, `controls=8`).
- `sh scripts/check --selftest native-host-results` — **PASS** (`SELFTEST native-host-results PASS`).
- `sh scripts/native-host-check --sample` — **PASS** (`NATIVE_HOST_RESULTS ok`).
- `sh consumer/build-macos.sh --check-callback-safety consumer/macos/AudioRender.c` — **PASS** (`NATIVE_MEDIA_CALLBACK_SAFETY ok`).
- Real combined log `build/gate/native-host.out` emitted exactly 44 `CONSUMER_PROOF … ok` step markers and one each of the media result lines.

---

_Fixed: 2026-12-09T22:51:37Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
