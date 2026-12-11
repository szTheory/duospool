---
phase: 18-loader-and-mapper-size-classes
plan: 01
subsystem: core-loader-mapper
tags: [size-class, plain-mapper, conformance, negative-controls, blocked]
requires:
  - Phase 17 mirror rules LED-LOAD-0006 (b mod 16) and LED-LOAD-0007 (b mod 64)
provides:
  - DS_SIZE_128K (4) and DS_SIZE_512K (5) enum values and size_row rows
  - mirror_128k (b % 16) and mirror_512k (b % 64)
  - ref_size_128k and ref_size_512k as acceptance rows (size=131072 / 524288)
  - size-lenient and size-cap committed negative controls
affects:
  - src/core/ds_mapper.h
  - src/core/mapper.c
tech-stack:
  added: []
  patterns:
    - append-only enum serialization (no serial version bump)
    - one-line mirror expressions as control anchors
key-files:
  created:
    - tests/controls/size-lenient/RULE
    - tests/controls/size-lenient/EXPECT
    - tests/controls/size-cap/RULE
    - tests/controls/size-cap/EXPECT
  modified:
    - src/core/ds_mapper.h
    - src/core/mapper.c
    - tests/conformance/cases/ref_size_128k.toml
    - tests/conformance/cases/ref_size_512k.toml
decisions:
  - "Appended DS_SIZE_128K = 4 and DS_SIZE_512K = 5 after DS_SIZE_1M = 3 so existing 256K/384K/1M serialized values, digests and snapshots are unchanged"
  - "Retained the ids ref_size_128k and ref_size_512k when flipping them to acceptance rows so tests/conformance/REQUIRED does not churn"
  - "Stopped before writing a complete SUMMARY: the full gate is red for two stale 512K-refusal expectations outside the plan file allowlist"
metrics:
  duration: "17m 25s"
  completed: 2026-12-11
  tasks_completed: 2
  tasks_total: 3
status: blocked
actuals:
  tokens: 2471
  tasks: 2
  commits: 2
  plan_head_before: 85d1a26a91d1afff0bba4d3e80f378f8dda15019
  plan_head_after: 5b8cd12009d23e552cde21841f5c5e6a9a466e7f
---

# Phase 18 Plan 01: Loader and Mapper Size Classes Summary

**Status: BLOCKED at Task 3.** The core change is implemented, committed and its own conformance stage is green. The full `sh scripts/check` is red because two other tests hard-code the old "512 KiB is refused" behavior; both live outside this plan's file allowlist and the explicit "do not change hosts" constraint. No `status: complete` was written.

## What Was Built

Task 1 (commit `ea9e843`):
- `src/core/ds_mapper.h`: appended `DS_SIZE_128K = 4` and `DS_SIZE_512K = 5` after `DS_SIZE_1M = 3` (values 1/2/3 unchanged); header comment now names LED-LOAD-0003/0005/0006/0007.
- `src/core/mapper.c`: added `mirror_128k` (`return b % 16u;`) and `mirror_512k` (`return b % 64u;`), one line each; added `[DS_SIZE_128K] = {131072u, mirror_128k}` and `[DS_SIZE_512K] = {524288u, mirror_512k}`; header comment names LED-LOAD-0003/0006/0007. `ds_size_classify`, `ds_size_bytes` and `ds_mapper_read` are untouched and table-driven.
- `tests/conformance/cases/ref_size_128k.toml` / `ref_size_512k.toml`: flipped to `kind = "accept"` with `expect = "accept;size=131072"` / `"accept;size=524288"`, ids retained.
- `sh scripts/check --stage conformance` is green: `RESULT ref_size_128k pass` and `RESULT ref_size_512k pass`; the 256K/384K/1M banksig, unmapped, digest and record rows still pass.

Task 2 (commit `5b8cd12`):
- `tests/controls/size-lenient`: mutates the live `ds_size_classify` exact match to `<=`; `ref_size_8192`, `ref_size_192k`, `ref_size_768k` go `guest_failure`; `CONTROL size-lenient RED_OK`.
- `tests/controls/size-cap`: mutates the live `check_cap` return to `return DS_OK;`; `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain`, `ref_too_large_size_max` go `guest_failure`; `CONTROL size-cap RED_OK`.
- The seven boundary refusals remain `pass` in the real run.

Task 3 (verification only, no edits): `sh scripts/check` exits **2**, last line `CHECK RESULT FAIL`.

## Failing Stages (verbatim)

```
CHECK libretro FAIL
    LIBRETRO_RESULT FAIL reason=diagnostic
CHECK libretro-negatives ERROR
    LIBRETRO_RESULT FAIL reason=diagnostic
    HARNESS_ERROR the unmutated libretro baseline does not pass
CHECK sanitizers ERROR
    HARNESS_ERROR the sanitize libretro contract run failed (exit 1)
CHECK named-controls FAIL
    NAMED_CONTROL cancelled-spin NOT_RED
      RESULT first_ok guest_failure assertions=5 evidence=build/gate/control/cancel-spin/evidence/first_ok.txt
      EXPECT_MISMATCH wanted 'OUTCOME_CANCELLED' got 'OUTCOME_CANCELLED,OUTCOME_GUEST_FAILURE'
```

All other stages pass.

## Root Cause (plan-scope gap, not a core defect)

The phase correctly makes 524288 an accepted size. Two pre-existing expectations still assert it is refused:

1. `hosts/libretro/libretro_harness.c` (contract mode, ~lines 739-761) loads a 524288-byte image and requires the core to refuse it with `load.size_unsupported` plus `524288` in the log. Now it accepts, so `LIBRETRO_RESULT FAIL reason=diagnostic`. This one file causes `libretro`, `libretro-negatives` and `sanitizers`. `scripts/libretro-check` also hard-codes `LIBRETRO_DIAGNOSTIC ok boot_refusal=load.size_unsupported size=524288`.
2. `tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml` requests `len=524288` expecting `load.size_unsupported`; now `accept`, so `named-controls` cancelled-spin goes `NOT_RED`.

(`tests/gate/wrong-literal/.../wrong_literal.toml` also uses `len=524288`, but it still passes because its deliberately wrong literal fails either way; its meaning is now stale.)

## Proposed Fix (needs authorization)

Point both refusal probes at a size that remains unsupported and is still a bank multiple within the cap, e.g. 786432 (768 KiB → `load.size_unsupported`):
- `hosts/libretro/libretro_harness.c`: change the `calloc`/`size` to 786432 and the diagnostic strings to `load.size_unsupported` / `786432`.
- `scripts/libretro-check`: update the required and sample `LIBRETRO_DIAGNOSTIC` line to `size=786432`.
- `tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml`: `request = "len=786432"` and matching meaning.

These touch `hosts/`, `tests/gate/` and `scripts/libretro-check`, which the plan's Task 3 allowlist and the orchestrator's "do not change hosts" constraint exclude. This is a Rule 4 (scope/architecture) decision, so execution stopped here.

## Deviations from Plan

None in the code that was committed. The plan's assumption that `sh scripts/check` would be green did not hold because it did not enumerate the two stale 512K-refusal expectations.

## Self-Check

- Created files exist: `tests/controls/size-lenient/{RULE,EXPECT}`, `tests/controls/size-cap/{RULE,EXPECT}` — PASSED.
- Commits exist: `ea9e843`, `5b8cd12` — PASSED.
- Full gate `CHECK RESULT PASS` — FAILED (red on the four stages above).
