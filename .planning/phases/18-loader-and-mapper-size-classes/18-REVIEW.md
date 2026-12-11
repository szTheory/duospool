---
phase: 18-loader-and-mapper-size-classes
reviewed: 2026-12-11T12:56:45Z
depth: standard
files_reviewed: 12
files_reviewed_list:
  - src/core/ds_mapper.h
  - src/core/mapper.c
  - tests/conformance/cases/ref_size_128k.toml
  - tests/conformance/cases/ref_size_512k.toml
  - hosts/libretro/libretro_harness.c
  - scripts/libretro-check
  - tests/controls/size-lenient/RULE
  - tests/controls/size-lenient/EXPECT
  - tests/controls/size-cap/RULE
  - tests/controls/size-cap/EXPECT
  - tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml
  - tests/gate/wrong-literal/tests/conformance/cases/wrong_literal.toml
findings:
  critical: 0
  warning: 2
  info: 2
  total: 4
  necessity: 0
status: issues_found
---

# Phase 18: Code Review Report

**Reviewed:** 2026-12-11T12:56:45Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Summary

The phase-18 core change is small and structurally sound. `DS_SIZE_128K = 4` and `DS_SIZE_512K = 5` are appended after `DS_SIZE_1M = 3`, so the serialized `size_class` values 1/2/3 are untouched and the `CONT` digest region, snapshots and records for existing images are byte-identical. The classifier and the mapper stay table-driven: `size_row` gains two rows, `ds_size_classify` and `ds_size_bytes` need no change, and `ds_mapper_read` already bounds the computed index against `size_row[cls].bytes` and `DS_ROM_CAP` before touching `inst->rom`. `mirror_128k` (`b % 16u`) and `mirror_512k` (`b % 64u`) match LED-LOAD-0006/LED-LOAD-0007 and the independent `mirror-oracle.awk`. I compiled `src/core/mapper.c` with `-std=c11 -Wall -Wextra -Wconversion` and it produced no diagnostics. The acceptance rows, the two negative controls and the 768K refusal-probe move are internally consistent: the `size-lenient` mutation (`==` → `<=`) turns 8192/192K/768K red, and the `size-cap` mutation (`return DS_OK;`) turns the four too-large rows red through `size_unsupported`/`size_not_bank_multiple`; both anchors occur exactly once.

No Critical (correctness/security/data-loss) defect was found in the size-class implementation or in the mapper's memory-safety path. The findings below are test-reliability and documentation defects: the only adapter-level test that loads the new 128K/512K sizes can pass without observing any output, and one authoritative precedence comment still states the old three-size set. `necessity-review.md` was read; there are no necessity findings (the mapper's extra bounds/null guards are defense in depth on a content-adjacent boundary, not impossible-state guards, and the unused macro is dead code, category 3).

## Warnings

### WR-01: Size-class two-load check can pass vacuously — no frame/audio assertion

**File:** `hosts/libretro/libretro_harness.c:683-705` (with `video_cb:198-204`, `audio_batch_cb:261-266`)
**Issue:** `check_one_size` compares `frame_digest[0]`/`frame_digest[1]` and `audio_digest[0]`/`audio_digest[1]`, but nothing asserts that any frame or audio batch was actually hashed. In the `h.size_check` branches, `video_cb` hashes only when `data != NULL && width == 256 && height == 240 && pitch == 1024` and `audio_batch_cb` hashes only when `data != NULL && frames > 0`; otherwise they return silently. If the core or adapter emits no video/audio for a 128K/512K image (or pushes a different geometry), both passes hash the empty string, `memcmp` succeeds, and the harness prints `LIBRETRO_SIZE ok ...` — a false pass. This is the only adapter-level test that loads the new 128K and 512K sizes, and `scripts/libretro-check --sizes` only validates the digest shape (`[0-9a-f]{64}`), so it cannot tell a real digest from the empty-input hash. A core regression that accepts 128K/512K but produces no output would not be caught.
**Fix:** Count hashed frames and audio batches per pass in the `h.size_check` branches, reset the counters before each pass, and assert them before comparing digests. For example:
```c
/* in struct harness */
unsigned size_frames;
unsigned size_batches;
/* in video_cb size branch, after ds_sha256_update */
h.size_frames++;
/* in audio_batch_cb size branch */
h.size_batches++;
/* in check_one_size, before the load */
h.size_frames = 0u;
h.size_batches = 0u;
...
if (h.size_frames != frames || h.size_batches == 0u) {
    printf("LIBRETRO_RESULT FAIL reason=size_no_output frames=%u batches=%u\n",
           h.size_frames, h.size_batches);
    return 1;
}
```

### WR-02: Stale "exactly its three members" precedence comment contradicts the five-size set

**File:** `src/core/boot_order.def:9-11` (cross-referenced from `src/core/boot.c` and `src/core/ds_mapper.h`; outside the submitted file set)
**Issue:** The comment still says `size_unsupported` is for lengths "not 256K, 384K or 1M (the size enum of ds_mapper.h: the supported set is exactly its three members)". Phase 18 appended `DS_SIZE_128K` and `DS_SIZE_512K`, so the supported set is now five sizes (128K, 256K, 384K, 512K, 1M), and `ledger/entries/LED-LOAD-0004.toml` already states five. The comment now contradicts both the code and the ledger, and a maintainer reading the precedence file could conclude that 128K/512K should still be refused. The phase updated the same claim in `ds_mapper.h` and `mapper.c` but not here.
**Fix:** Rewrite lines 9-11 to name the five sizes, e.g. "…and `size_unsupported` is only for lengths within the limit that are a multiple of 8 KiB and not 128K, 256K, 384K, 512K or 1M (the size enum of `ds_mapper.h`: the supported set is exactly its five members)."

## Info

### IN-01: Unused `DS_BANK_COUNT` macro

**File:** `src/core/ds_mapper.h:20`
**Issue:** `DS_BANK_COUNT` (`128u`) is defined but never referenced anywhere in the repository; only `DS_BANK_LIMIT` and `DS_BANK_BYTES` are used. It is dead code (pre-existing, but the file is in scope).
**Fix:** Remove it, or make `DS_BANK_LIMIT`/the `bank` check use it (`#define DS_BANK_LIMIT DS_BANK_COUNT`) so the "128 banks" fact has one source.

### IN-02: `--frames`/`--cycles` parsed with unchecked `strtoul`

**File:** `hosts/libretro/libretro_harness.c:917-926`
**Issue:** Both options do `unsigned long value = strtoul(next, NULL, 10); frames = (unsigned)value;` with no `errno`/range check. A value above `UINT_MAX` (for example `--frames 4294967297`) silently truncates to `1`, and a negative string is accepted by `strtoul` as a huge unsigned value. The harness then runs a different frame/cycle count than requested with no diagnostic, which can silently weaken or distort the run.
**Fix:** Validate the parse: reject `errno != 0`, an empty/`-` prefix, a value of `0`, and a value greater than `UINT_MAX`, then exit `2` with the usage message.

---

_Reviewed: 2026-12-11T12:56:45Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
