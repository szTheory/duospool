---
phase: 13-adapter-ready-hygiene
reviewed: 2026-12-09T22:27:13Z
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
  critical: 1
  warning: 3
  info: 5
  total: 9
  necessity: 0
status: issues_found
---

# Phase 13: Code Review Report

**Reviewed:** 2026-12-09T22:27:13Z
**Depth:** standard
**Files Reviewed:** 18
**Status:** issues_found

## Summary

Reviewed the Phase 13 hygiene slice: gate coverage (`scripts/consumer-proof`, `scripts/native-host-check`, `scripts/check`, `consumer/macos/UITests.m`), the IN-01..IN-05 host fixes (`PlayerHost.h`, `HostMedia.m`, `AudioRender.c`, `MachineSession.m`, `MediaTests.m`, `FixtureTests.m`), and the LibFuturo local-contract record (`scripts/docs-check` grammar/cap, the TSV/README, three fixture roots).

The IN-01..IN-05 fixes are sound: the dead `DSVideoCursor`/`DSFrameAssembler` fields are fully removed with no dangling references; `staleCallbacks` is now initialized; the `audio-channel-guard` and its `MediaTests` case correctly zero only the declared buffer byte size and leave canaries intact; `ds_write_proof_observation` is now temp+rename atomic; the fixture case count is measured instead of hard-coded. I independently executed `sh scripts/docs-check` on the real root (`INTG rows=11 five_with_reproducer=5`, `STATUS docs ok`), all three LibFuturo mini-roots (`LFM_VERIFIED_NO_REF`, `LFM_SHAPE`, and clean), and `sh scripts/native-host-check --sample`, and all behave as intended.

The one blocking defect is the new all-mode native step total: Phase 13 sets `steps=45`, but only 44 `CONSUMER_PROOF … ok` step markers are emitted, because `ui-shell` reports `steps=8` while emitting seven steps. The remaining findings concern an exactly-once gap for the media result lines and two small atomicity/temp-file consistency issues.

`necessity-review.md` was read; no finding in this phase falls into the necessity category (the reviewed guards operate on genuinely untrusted sink/`AudioBufferList` input, which is a trust boundary, not an impossible-state guard), so `necessity:` is 0.

## Critical Issues

### BL-01: All-mode native step total is off by one (45 claimed, 44 emitted)

**File:** `scripts/consumer-proof:275` (also `scripts/consumer-proof:516`); mirrored by `scripts/native-host-check:45`
**Issue:** Phase 13 puts `ui-shell` into the `all` loop and raises the total from `steps=37` to `steps=45` (37 + the sub-mode's self-reported 8). But `ui-shell` emits only seven `step_ok` markers: the five shared steps (`native-relocated-package`, `native-sources-absent`, `native-fixture-identity`, `native-dependencies-contained`, `native-payload-free`; `scripts/consumer-proof:304,345,346,367,376`) plus `native-source-isolation` and `native-app-picker` (`:513,515`). Its sibling `ui` mode has the same shape (five shared + `native-source-isolation` + `native-ui-lifecycle` at `:568,570`) and correctly prints `steps=7` (`:571`). Summing the actual per-mode step counts gives 7 (tracer) + 7 (fixture) + 8 (media-video) + 8 (media) + 7 (ui-shell) + 7 (ui) = **44**, so the `all` line at `:275` and the required literal at `scripts/native-host-check:45` both record a step count that did not happen. The gate passes anyway because both files pin the same wrong literal, so no checker recomputes it. This is the same class of defect as the IN-05 hard-coded `cases=10` that this phase fixed, just one level up: the evidence count is a label, not a measurement.

**Fix:** Either correct the `ui-shell` result line to `steps=7` and the all total to `steps=44`, or add the genuinely missing third `step_ok` to the `ui-shell` branch if a step was intended:
```sh
echo "CONSUMER_PROOF_NATIVE_RESULT ok mode=ui-shell steps=7 evidence=app-side-only rendered-panel=unsupported"
# ...
echo "CONSUMER_PROOF_NATIVE_RESULT ok mode=all steps=44 evidence=E0-repeatability-only rendered-panel=unsupported"
```
and update the mirrored literal in `scripts/native-host-check:45` to match. Better still, derive the total from the emitted `step_ok` count instead of a literal.

## Warnings

### WR-01: Media result lines are not enforced exactly-once

**File:** `scripts/native-host-check:106-107` (contrast `:108-109` and the `unique_markers`/`required_lines` lists)
**Issue:** The phase's theme is "every positive marker exactly once". `NATIVE_FIXTURE_RESULT` was just given a dedicated exactly-once count (`fixture_result_count`, `:108-109`), and `NATIVE_GUEST_READY`/`NATIVE_RAW_VIDEO`/etc. are count-checked via `unique_markers` (`:89-92`). But `NATIVE_MEDIA_VIDEO_RESULT` and `NATIVE_MEDIA_AUDIO_RESULT` are only shape-checked with `grep -Eq` (`:106-107`), and `scripts/consumer-proof:452,456` likewise uses `grep -Eq`. I verified empirically that a combined log carrying two `NATIVE_MEDIA_VIDEO_RESULT ok cases=1 …` lines still passes `sh scripts/native-host-check` (`NATIVE_HOST_RESULTS ok`, exit 0), whereas duplicating the fixture result correctly fails with `fixture_result_shape`. A duplicated media verdict therefore slips through the exactly-once net.

**Fix:** Count both media result lines, mirroring `fixture_result_count`:
```sh
media_video_count=$(grep -Ec '^NATIVE_MEDIA_VIDEO_RESULT ok cases=[1-9][0-9]* evidence=E0-repeatability-only$' "$file" || true)
[ "$media_video_count" -eq 1 ] || fail media_video_shape
media_audio_count=$(grep -Ec '^NATIVE_MEDIA_AUDIO_RESULT ok cases=[1-9][0-9]* evidence=E0-repeatability-only$' "$file" || true)
[ "$media_audio_count" -eq 1 ] || fail media_audio_shape
```

### WR-02: `DSHostWriteNativeUIState` leaves its temp file behind on a short write

**File:** `consumer/macos/MachineSession.m:329-336`
**Issue:** The new temp+rename path only unlinks `native-ui-state.tmp` when `rename` fails:
```c
ok = written == (ssize_t)length ? YES : NO;
if (ok && rename(tempPath, statePath) != 0) {
    (void)unlink(tempPath);
    return NO;
}
return ok;
```
When `write()` is short (`ok == NO`), the function returns `NO` **without** unlinking the temp file, leaving a stale `native-ui-state.tmp` in the proof channel. The sibling `ds_write_proof_observation` (`:443-452`) does unlink on both the `!ok` and `rename`-failure paths, so the two writers are inconsistent. The destination file itself is correctly left untouched, but the orphan is a residue the teardown proof does not account for.

**Fix:** Unlink on every failure, matching `ds_write_proof_observation`:
```c
if (!ok) {
    (void)unlink(tempPath);
    return NO;
}
if (rename(tempPath, statePath) != 0) {
    (void)unlink(tempPath);
    return NO;
}
return YES;
```

### WR-03: Audio guard can consume frames it never delivers, without counting underflow

**File:** `consumer/macos/AudioRender.c:266-269` (guard) with cursor advance at `:293-296`
**Issue:** Bounds are correct: the new guard fires only after `mDataByteSize >= needed`, and `memset(samples, 0, buffer->mDataByteSize)` stays inside the declared buffer (confirmed by the `audio-channel-guard` case in `MediaTests.m:758-792`, whose canaries at `guarded[8..9]` stay intact). But when **every** buffer of a multi-buffer list is skipped by the guard (`mNumberBuffers != 1 && channels != 1` on all of them), the frames were never copied out, yet `supplied` was computed before the loop and the leaf still advances `readCursor` by `supplied` and adds `supplied` to `consumedFrames` (`:293-294`). If `supplied == frameCount`, no `underflowFrames` is recorded either (`:295-297`). The counters then report frames as consumed-and-delivered when they were zeroed instead. This cannot occur for the engine's real non-interleaved stereo layout (two single-channel buffers), so it is a counter-integrity edge, not a live failure, but it is exactly the kind of accounting the audio proof claims to measure.

**Fix:** Compute `supplied` only for buffers that will actually be written, or, when the guard/`mDataByteSize` branch skips a buffer, decrement the effective delivered count and add the difference to `underflowFrames` (or `overflowFrames`) rather than counting the skipped frames as consumed.

## Info

### IN-01: Local-pin SHA is format-checked only, never compared to the README's recorded SHA

**File:** `scripts/docs-check:298-299`; `docs/integration/libfuturo/README.md:26,30`
**Issue:** The new `local:` grammar validates `cr[3]` only as `length == 64 && /^[0-9a-f]+$/`. It never re-reads the header SHA the README records (`f02dfea378…`) or the `docs/contract.md` SHA, so a `verified` row whose `contract_ref` carries a wrong-but-64-hex SHA (or all zeros) passes. The README already states the pin is "not durable" and "must be re-verified before reliance", so this is consistent with the documented design; flagging so the trust-on-input nature of the SHA is explicit rather than assumed cross-checked.
**Fix:** Optionally add a cross-check that every `local:` row's SHA equals the single SHA recorded in the record README's "Local pin" section, which is the only in-repo source that can catch drift.

### IN-02: The 520-character cap sits one character above the real file's longest row

**File:** `scripts/docs-check:281-282`
**Issue:** The real `docs/integration/libfuturo/MISMATCHES.tsv` has a longest row of 519 characters (`LFM-06`; next `LFM-01` at 518), while the cap is 520 and the over-length control is 521. So there is exactly one free character, and the comment's claim that the cap "leaves headroom for the local:<pin>… rows" overstates the margin — any legitimate one-character widening trips `LFM_SHAPE`. The control at 521 proves `$0 > 520` fails but does not exercise the exact `520 → 521` boundary from the real maximum.
**Fix:** Either widen the cap to leave real headroom (for example 640) and update the control to `cap+1`, or record in the comment that the margin is a deliberate one-character fence; add a positive fixture at exactly the cap so the boundary is exercised in both directions.

### IN-03: `LFM_VERIFIED_NO_REF` message omits the newly accepted `local:` form

**File:** `scripts/docs-check:299`
**Issue:** The rule now accepts two forms (`REPO-OR-DOC@COMMIT-OR-VERSION` or `local:<pin>`), but the violation text still reads "verified without a contract_ref of the form REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ". A malformed `local:` ref therefore reports a message that does not name the form it was checked against, which misdirects the fixer.
**Fix:** Update the message to name both forms.

### IN-04: Fixture case count includes the `wrong-expected` negative control

**File:** `consumer/macos/FixtureTests.m:247` (call) and `:521` (result line)
**Issue:** `cases=` now measures `ds_fixture_case` calls, which is the correct fix for IN-05. But the count includes `wrong-expected`, the fail-first control (`:247`), not a fixture observation. So the reported `cases=13` mixes one negative control with twelve observations; if the intent is "fixture cases exercised", the number overstates by one (and any reader comparing to the enumerated case names will be off by one).
**Fix:** Either count the control under a distinct label or exclude it from `g_fixture_cases` while still printing its `NATIVE_FIXTURE_CONTROL` marker.

### IN-05: `rename()` used in `MachineSession.m` without an explicit `<stdio.h>`

**File:** `consumer/macos/MachineSession.m:332,446`
**Issue:** `rename()` is declared in `<stdio.h>`, which `MachineSession.m` does not include (its includes are `errno.h`, `fcntl.h`, `limits.h`, `stdlib.h`, `string.h`, `sys/stat.h`, `time.h`, `unistd.h`). It compiles today only because a Foundation/AppKit header pulls `<stdio.h>` in transitively; under `-Werror` a future header change that drops the transitive include would turn this into an implicit-declaration error.
**Fix:** Add `#include <stdio.h>` next to the other C includes.

---

_Reviewed: 2026-12-09T22:27:13Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
