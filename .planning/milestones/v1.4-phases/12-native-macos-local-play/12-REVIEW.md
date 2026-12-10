---
phase: 12-native-macos-local-play
reviewed: 2026-12-09T06:39:15Z
depth: standard
files_reviewed: 18
files_reviewed_list:
  - README.md
  - consumer/build-macos.sh
  - consumer/macos/AudioRender.c
  - consumer/macos/AudioRender.h
  - consumer/macos/FixtureTests.m
  - consumer/macos/HostMedia.m
  - consumer/macos/MachineSession.m
  - consumer/macos/MediaTests.m
  - consumer/macos/PlayerApp.m
  - consumer/macos/PlayerHost.h
  - consumer/macos/UITests.m
  - consumer/macos/ui-proof.sh
  - fixtures/manifest/consumer_io.toml
  - fixtures/src/consumer_io.checks
  - fixtures/src/consumer_io.s
  - scripts/check
  - scripts/consumer-proof
  - scripts/native-host-check
findings:
  critical: 1
  warning: 2
  info: 5
  total: 8
  necessity: 0
status: issues_found
---

# Phase 12: Code Review Report

**Reviewed:** 2026-12-09T06:39:15Z
**Depth:** standard
**Files Reviewed:** 18
**Status:** issues_found

## Summary

This review covers the native macOS AppKit host, its C audio-render boundary, the installed-package build script, the fixture, and the gate wiring for `native-host` / `native-host-negatives`. The overall shape is sound and fail-closed: the proof channel is scratch-scoped, the marker checker requires every positive exactly once, the negative stage mutates the log and a source copy, the media oracle runs under ASan/UBSan, and the fixture identity is checked before and after. The audio leaf genuinely avoids locks/allocation/ObjC, and the DSVR parser is bounds-checked and refuses malformed batches atomically.

The most important defect is that the **documented normal (non-proof) app build does not compile**: `MachineSession.m` references a proof-only ivar outside its `#if defined(DS_HOST_PROOF)` guard. The gate only ever builds with `DS_HOST_PROOF=1`, so the production build path is untested and has rotted. Two further warnings cover a proof mode that cannot pass its own inventory check and a producer/stop data race on the audio ring. The remaining items are low-impact dead code and robustness notes.

`scripts/check` is 5,611 lines; I reviewed the phase-relevant regions (`stage_native_host`, `stage_native_host_negatives`, the `native-host-results` selftest, and the trap/`run_stage` plumbing) rather than the entire file. The `necessity` rubric was read (`~/.claude/gsd-core/references/necessity-review.md`); no necessity findings were provable — the defensive checks here sit on real trust boundaries (untrusted HuCard bytes, the C sink ABI, the real-time callback), so `necessity: 0`.

## Critical Issues

### CR-01: Non-proof production build of `MachineSession.m` does not compile

**File:** `consumer/macos/MachineSession.m:839` (declaration `:158`; proof block `:781-815`; signature `:766-768`)
**Issue:** `drainObservationMailbox` unconditionally calls `atomic_fetch_add_explicit(&_proofStalePublications, ...)`, but `_proofStalePublications` is declared only inside `#if defined(DS_HOST_PROOF)` (`:147-161`). With `DS_HOST_PROOF` undefined this is an undeclared identifier and the translation unit fails to compile. The same build also hits `-Wunused-parameter` (promoted to an error by `-Wall -Wextra -Werror` in `consumer/build-macos.sh:70-72`): `publishGeneration:...proofRefusalCode:machineActive:` only references `proofRefusalCode`/`machineActive` inside the `#if defined(DS_HOST_PROOF)` block (`:781-815`). The README's documented normal use, `PKG_CONFIG_LIBDIR=... sh consumer/build-macos.sh --build OUT` (README:113-119), builds without `DS_HOST_PROOF`, so the shipped, documented path is broken. It escapes CI because `scripts/consumer-proof` always builds the app with `DS_HOST_PROOF=1` (`scripts/consumer-proof:350-352`), and `stage_native_host` goes through `consumer-proof native ... all`.
**Fix:**
```c
/* drainObservationMailbox */
} else if (observation != nil) {
#if defined(DS_HOST_PROOF)
    atomic_fetch_add_explicit(&_proofStalePublications, 1u, memory_order_relaxed);
#endif
}

/* publishGeneration: keep non-proof builds warning-clean */
#if !defined(DS_HOST_PROOF)
    (void)proofRefusalCode;
    (void)machineActive;
#endif
```
Add a gate stage that compiles the app **without** `DS_HOST_PROOF` (and links it) so the production path cannot rot again.

## Warnings

### WR-01: `ui-proof.sh --run` can never satisfy its own marker inventory

**File:** `consumer/macos/ui-proof.sh:246-260`, `consumer/macos/ui-proof.sh:353-364`
**Issue:** The default `--run` mode leaves `selector=""`, so `xcodebuild test-without-building` runs every method in `NativeHostUITests` (the scheme's `TestAction` includes the whole target: `consumer/macos/NativeHostProof.xcodeproj/xcshareddata/xcschemes/NativeHostProof.xcscheme:13-17`). All four tests write `case-*` markers (9 lifecycle + 4 base + 5 app-picker = 18), but the default branch asserts `case_count == 4` over `find ... -name 'case-*'` (`:357-358`) and then reports `ui_marker_inventory_mismatch`. On this host it fails even earlier, because the rendered `NSOpenPanel` is not controllable. The gate itself only uses `--run-ui` and `--run-app-seam`, so this is a broken documented mode rather than a gate hole.
**Fix:** Give `--run` an explicit `-only-testing:NativeHostProof/NativeHostUITests/testPickerStatusRefusalAndUnsupportedRecovery -only-testing:.../testQuitInvalidatesPanelAndPendingLoad`, or count only the four expected marker names instead of the broad `case-*` glob, and document that the rendered-panel tests are unsupported on this host.

### WR-02: Producer/`DSAudioRingStop` data race on the audio ring

**File:** `consumer/macos/PlayerApp.m:625`, `consumer/macos/PlayerApp.m:642`; `consumer/macos/HostMedia.m:529-545`; `consumer/macos/AudioRender.c:105-131`, `consumer/macos/AudioRender.c:133-189`
**Issue:** `acceptSelectedURL:` and `resetGuest:` call `[_audioOutput stopAndClear]` on the main thread **before** the session generation is advanced (the session is only re-targeted by the subsequent `openURL:`/`reset`). The previous session's worker can still be inside `DSAudioPushPCM`, writing `ring->stereo[...]` and the plain `highPassX1`/`highPassY1` floats. `DSAudioRingStop` quiesces only the device leaf (`inFlight`) and then writes those same filter fields and cursors; it never waits for the producer. That is a C data race (undefined behavior), and it can leave a torn filter/cursor state until the next `DSAudioRingReset`. The existing tests do not exercise a stop concurrent with a live producer.
**Fix:** Stop the producer before stopping the ring — advance the session generation and let `runSelectedURL` return, or invoke `stopAndClear` from the worker thread as `stopWithCompletion` already does. Alternatively, have `DSAudioPushPCM` no-op for a stopped ring generation and guard the filter state, so a stale producer cannot touch a ring the main thread is clearing.

## Info

### IN-01: Dead/unread fields in the frame assembler

**File:** `consumer/macos/PlayerHost.h:18`; `consumer/macos/HostMedia.m:167`, `:174`, `:193`, `:380`, `:403`, `:409`, `:415`
**Issue:** `DSHostFrameAssemblerBytes` is declared but never referenced. `DSVideoCursor.recordCount` is written (`:167`, `:174`, `:193`) but never read. `DSFrameAssembler.refusedBatches` (`:409`, `:415`) and `.resyncs` (`:380`, `:403`) are incremented but never read by production code or tests. This is harmless but makes the counters look load-bearing when nothing consumes them.
**Fix:** Remove the unused constant/fields, or surface `resyncs`/`refusedBatches` in the proof observation if they are intended as evidence.

### IN-02: `DSAudioOutput` partial-init path uses uninitialized atomics

**File:** `consumer/macos/HostMedia.m:431-464`; `consumer/macos/AudioRender.c:83-103`; `consumer/macos/MediaTests.m:449-457`
**Issue:** `init` allocates `_ring`/`_context` with `calloc`, then returns `nil` if either allocation failed, before the `atomic_init` calls. Under ARC the partially initialized object is released, `dealloc` calls `stopAndClear`/`DSAudioRingStop`, and `DSAudioRingStop` does `atomic_load` on atomics that were never `atomic_init`'d. C11 requires atomic objects to be initialized before use; the test helper `ds_media_ring()` has the same pattern (`calloc` + `DSAudioRingReset`). Impact is limited to an OOM path and test setup, but it is avoidable undefined behavior in a project that treats defined behavior as a requirement.
**Fix:** Initialize the atomics immediately after each successful `calloc` (before the null check), or free the partially allocated pointers and return `nil` without running the stop path; in `ds_media_ring()`, call `atomic_init` for each atomic before `DSAudioRingReset`.

### IN-03: Multi-buffer, multi-channel render leaves trailing channels uninitialized

**File:** `consumer/macos/AudioRender.c:281-283`
**Issue:** The single-buffer path handles `channels >= 2` by interleaving, but the multi-buffer branch writes only `samples[frame]` (channel 0) for each buffer. If a buffer ever had `mNumberChannels > 1` in a multi-buffer layout, the remaining channels would be sent to the device uninitialized. This is unreachable with the `interleaved:NO` format the host creates (`HostMedia.m:486-487`), which yields one channel per buffer, so it is a latent gap rather than an active defect.
**Fix:** Write all `channels` per buffer (and zero-fill the rest) in the multi-buffer branch, or assert `channels == 1` there so the assumption is explicit.

### IN-04: `native-ui-observation` is written non-atomically

**File:** `consumer/macos/MachineSession.m:302-337` (atomic temp+rename for `native-ui-state`) vs `consumer/macos/MachineSession.m:406-436` (`ds_write_proof_observation` direct `O_TRUNC` write)
**Issue:** `DSHostWriteNativeUIState` writes a sibling temp file and renames, so the XCTest reader never sees a truncated record. `ds_write_proof_observation` writes `native-ui-observation` directly with `O_TRUNC`; a reader polling the file can observe a partial record. The reader loops, so this is low impact, but it is the same truncation class the summary says was fixed for `native-ui-state`.
**Fix:** Use the same temp+rename pattern in `ds_write_proof_observation`.

### IN-05: `NATIVE_FIXTURE_RESULT cases=10` undercounts the fixture cases

**File:** `consumer/macos/FixtureTests.m:498`
**Issue:** `ds_run_cases` exercises more distinct cases than the hard-coded `cases=10` label (neutral, neutral palette, i-only, ii-other, released, chord, empty-batch, order, queue, focus, reset, palette/PCM). The gate pins the literal (`scripts/consumer-proof:401`, `scripts/native-host-check:26`), so the count is a fixed label rather than a measured count — misleading as evidence even though it does not affect pass/fail.
**Fix:** Compute the case count (or use a named `cases=fixture-v1`) and update the checker's expected literal together.

---

_Reviewed: 2026-12-09T06:39:15Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
