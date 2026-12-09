---
phase: 13-adapter-ready-hygiene
reviewed: 2026-12-09T23:03:44Z
depth: standard
files_reviewed: 18
files_reviewed_list:
  - consumer/macos/AudioRender.c
  - consumer/macos/FixtureTests.m
  - consumer/macos/HostMedia.m
  - consumer/macos/MachineSession.m
  - consumer/macos/MediaTests.m
  - consumer/macos/PlayerHost.h
  - consumer/macos/UITests.m
  - docs/integration/libfuturo/MISMATCHES.tsv
  - docs/integration/libfuturo/README.md
  - scripts/check
  - scripts/consumer-proof
  - scripts/docs-check
  - scripts/native-host-check
  - tests/docs/lfm-malformed-local/EXPECT
  - tests/docs/lfm-over-length/EXPECT
  - tests/docs/ok-lfm-local-verified/docs/integration/libfuturo/MISMATCHES.tsv
  - tests/docs/lfm-over-length/docs/integration/libfuturo/MISMATCHES.tsv
  - tests/docs/lfm-malformed-local/docs/integration/libfuturo/MISMATCHES.tsv
findings:
  critical: 0
  warning: 0
  info: 7
  total: 7
  necessity: 0
status: issues_found
---

# Phase 13: Code Review Report (iteration 2)

**Reviewed:** 2026-12-09T23:03:44Z
**Depth:** standard
**Files Reviewed:** 18
**Status:** issues_found (no Critical or Warning findings; seven Info-level items remain)

## Summary

Iteration 2 re-review after the fixes for BL-01, WR-01, WR-02, and WR-03. **All four fix targets are verified fixed against the current source.** No Critical and no Warning findings remain. The seven remaining findings are all Info-level: five carried forward from iteration 1 (IN-01..IN-05, which the fix pass intentionally left open) and two new observations about residual evidence-counting / coverage that do not affect current behavior.

Fix verification:

- **BL-01 (all-mode step total).** `scripts/consumer-proof:275` now emits `mode=all steps=44` and `:518` emits `mode=ui-shell steps=7`; the mirrored literal at `scripts/native-host-check:45` is `steps=44`. The per-mode `step_ok` counts sum to 7 (tracer) + 7 (fixture) + 8 (media-video) + 8 (media) + 7 (ui-shell) + 7 (ui) = **44**, matching the literal. Confirmed statically by enumerating every `step_ok` call in the native branch (`scripts/consumer-proof:304,345,346,367,376` shared; `416,417,435,468,469,515,517,570,572,620,623` per-mode). Correct.
- **WR-01 (media result exactly-once).** `scripts/native-host-check:106-109` and `scripts/consumer-proof:452-459` now count `NATIVE_MEDIA_VIDEO_RESULT`/`NATIVE_MEDIA_AUDIO_RESULT` with `grep -Ec` and require exactly one. Empirically confirmed: `sh scripts/native-host-check --sample` passes; appending a second video result fails with `media_video_shape`; appending a second audio result fails with `media_audio_shape`. The `duplicate-media` negative control (`scripts/check:2649-2650,2662,2670`, `controls=8`) and the `native-host-results` selftest duplicates (`:5447-5450`) are present, and `sh scripts/check --selftest native-host-results` returns `SELFTEST native-host-results PASS`. Correct.
- **WR-02 (temp unlink on short write).** `consumer/macos/MachineSession.m:331-340` now unlinks `native-ui-state.tmp` on the short-write (`!ok`) path as well as on `rename()` failure, matching `ds_write_proof_observation`. Correct.
- **WR-03 (audio guard-skip accounting).** `consumer/macos/AudioRender.c:246,272,296-305` tracks `writableBuffers`; when zero it adds the whole `frameCount` to `underflowFrames`, decrements `inFlight`, and returns without advancing `readCursor`/`consumedFrames`. The existing `MediaTests` audio cases (`audio-ring`, `audio-block`, `audio-channel-guard`) remain consistent with the new accounting. Correct.

Independent checks run this iteration: `sh scripts/docs-check` on the real root (`INTG rows=11 five_with_reproducer=5`, `STATUS docs ok`) and on all three LibFuturo fixtures (`lfm-malformed-local` → `EXPECT_OK` for `LFM_VERIFIED_NO_REF`, `lfm-over-length` → `EXPECT_OK` for `LFM_SHAPE`, `ok-lfm-local-verified` → `STATUS docs ok`), plus `scripts/native-host-check --sample` and the `native-host-results` selftest. All behave as intended.

`~/.claude/gsd-core/references/necessity-review.md` was read. No finding qualifies as necessity: the reviewed guards (`DSAudioRender` on an OS-provided `AudioBufferList`, `ds_resolve_proof_channel` on an env var, `ds_validate_sink` on engine output) all sit on trust boundaries, which the rubric excludes. `necessity:` is 0.

## Critical Issues

None. The iteration-1 Critical finding (BL-01) is verified fixed.

## Warnings

None. The iteration-1 Warnings (WR-01, WR-02, WR-03) are verified fixed.

## Info

### IN-01: Local-pin SHA is format-checked only, never compared to the README's recorded SHA (carried from iteration 1)

**File:** `scripts/docs-check:298`; `docs/integration/libfuturo/README.md:26,30`
**Issue:** The `local:` grammar validates `cr[3]` only as `length == 64 && /^[0-9a-f]+$/`. It never re-reads the SHA the README records (`f02dfea378…`) or the `docs/contract.md` SHA, so a `verified` row whose `contract_ref` carries a wrong-but-64-hex SHA (or all zeros) passes. The README already states the pin is "not durable" and "must be re-verified before reliance", so this matches the documented design; recorded so the trust-on-input nature of the SHA is explicit.
**Fix:** Optionally cross-check every `local:` row's SHA against the single SHA recorded in the record README's "Local pin" section.

### IN-02: The 520-character cap sits one character above the real file's longest row (carried from iteration 1)

**File:** `scripts/docs-check:281-282`
**Issue:** The real `docs/integration/libfuturo/MISMATCHES.tsv` has a longest row of 519 characters (`LFM-06`; next `LFM-01` at 518), while the cap is 520 and the over-length control is 521. There is exactly one free character, so the comment's "headroom" claim overstates the margin; any legitimate one-character widening trips `LFM_SHAPE`. The 521 control proves `$0 > 520` fails but does not exercise the exact `520 → 521` boundary from the real maximum.
**Fix:** Either widen the cap to leave real headroom (e.g. 640) and set the control to `cap+1`, or record in the comment that the one-character margin is deliberate; add a positive fixture at exactly the cap so the boundary is exercised in both directions.

### IN-03: `LFM_VERIFIED_NO_REF` message omits the newly accepted `local:` form (carried from iteration 1)

**File:** `scripts/docs-check:299`
**Issue:** The rule accepts two forms (`REPO-OR-DOC@COMMIT-OR-VERSION` or `local:<pin>`), but the violation text still reads "verified without a contract_ref of the form REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ". A malformed `local:` ref therefore reports a message that does not name the form it was checked against.
**Fix:** Update the message to name both accepted forms.

### IN-04: Fixture case count includes the `wrong-expected` negative control (carried from iteration 1)

**File:** `consumer/macos/FixtureTests.m:249` (call) and `:521` (result line)
**Issue:** `cases=` now measures `ds_fixture_case` calls (the correct IN-05 fix from the prior phase), but the count includes `wrong-expected`, the fail-first control, not a fixture observation. The reported `cases=13` therefore mixes one negative control with twelve observations.
**Fix:** Either count the control under a distinct label or exclude it from `g_fixture_cases` while still printing its `NATIVE_FIXTURE_CONTROL` marker.

### IN-05: `rename()` used in `MachineSession.m` without an explicit `<stdio.h>` (carried from iteration 1)

**File:** `consumer/macos/MachineSession.m:336,450` (includes at `:5-12`)
**Issue:** `rename()` is declared in `<stdio.h>`, which `MachineSession.m` does not include (its includes are `errno.h`, `fcntl.h`, `limits.h`, `stdlib.h`, `string.h`, `sys/stat.h`, `time.h`, `unistd.h`). It compiles today only because a Foundation/AppKit header pulls `<stdio.h>` in transitively; a future header change that drops the transitive include would turn this into an implicit-declaration error under `-Werror`.
**Fix:** Add `#include <stdio.h>` next to the other C includes.

### IN-06: All-mode step total is a corrected literal, still not derived or independently checked

**File:** `scripts/consumer-proof:275`; `scripts/native-host-check:45`
**Issue:** BL-01's value is now correct (`steps=44`), but the total remains a hard-coded literal that no checker recomputes from the emitted `CONSUMER_PROOF … ok` markers. `native-host-check` only requires each named step to be present; it does not count the emitted steps and compare to `44`. The two literals (emitter and checker) are pinned to each other, so a future addition or removal of a sub-mode step would leave both saying 44 and the gate would still pass while the reported count no longer matches reality. This is the same "label, not measurement" class that BL-01 itself was, now benign because the value happens to be right.
**Fix:** Derive the total from the number of emitted `step_ok` markers (e.g. accumulate a counter in `native_proof`) and emit/check that, rather than a constant.

### IN-07: New `writableBuffers == 0` branch has no `MediaTests` coverage

**File:** `consumer/macos/AudioRender.c:296-305`; contrast `consumer/macos/MediaTests.m:758-792`
**Issue:** The WR-03 fix adds an all-buffers-rejected branch, but the only guard case (`audio-channel-guard`) leaves one writable buffer, so `writableBuffers >= 1` and the new branch is never exercised by the suite. The branch is defensive against a buffer list the engine's real non-interleaved stereo layout does not produce, so this is a coverage gap rather than a live defect; a regression in the new accounting would go unnoticed.
**Fix:** Add a media case that presents a multi-buffer list whose every buffer is rejected (e.g. all buffers declaring `mNumberChannels != 1`, or all `mDataByteSize` too small) and assert `consumedFrames`/`readCursor` are unchanged and `underflowFrames` advances by `frameCount`.

---

_Reviewed: 2026-12-09T23:03:44Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
