---
phase: 18-loader-and-mapper-size-classes
plan: 01
subsystem: core-loader-mapper
tags: [size-class, plain-mapper, conformance, negative-controls]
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
    - hosts/libretro/libretro_harness.c
    - scripts/libretro-check
    - tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml
    - tests/gate/wrong-literal/tests/conformance/cases/wrong_literal.toml
decisions:
  - "Appended DS_SIZE_128K = 4 and DS_SIZE_512K = 5 after DS_SIZE_1M = 3 so existing 256K/384K/1M serialized values, digests and snapshots are unchanged"
  - "Retained the ids ref_size_128k and ref_size_512k when flipping them to acceptance rows so tests/conformance/REQUIRED does not churn"
  - "Moved the libretro contract and gate refusal probes from 512K to 768K (786432), which remains load.size_unsupported, after 512K acceptance invalidated their old expectations"
metrics:
  duration: "33m 46s"
  completed: 2026-12-11
  tasks_completed: 3
  tasks_total: 3
status: complete
actuals:
  tokens: 7354
  tasks: 3
  commits: 4
  plan_head_before: 85d1a26a91d1afff0bba4d3e80f378f8dda15019
  plan_head_after: 201cf72e17e7ca7e3dc20960ca5d03d16beaef87
---

# Phase 18 Plan 01: Loader and Mapper Size Classes Summary

128 KiB and 512 KiB plain HuCard images now boot and record their own size class and content size, with `b mod 16` and `b mod 64` mirror rules, while every unsupported size and boundary stays a typed refusal and the full gate is green.

## What Was Built

### Task 1 — size classes end-to-end (commit `ea9e843`)
- `src/core/ds_mapper.h`: appended `DS_SIZE_128K = 4` and `DS_SIZE_512K = 5` after `DS_SIZE_1M = 3` (values 1/2/3 unchanged); header comment names LED-LOAD-0003/0005/0006/0007.
- `src/core/mapper.c`: `mirror_128k` (`return b % 16u;`) and `mirror_512k` (`return b % 64u;`), one line each; rows `[DS_SIZE_128K] = {131072u, mirror_128k}` and `[DS_SIZE_512K] = {524288u, mirror_512k}`; header comment names LED-LOAD-0003/0006/0007. `ds_size_classify`, `ds_size_bytes` and `ds_mapper_read` are unchanged and table-driven, so the new rows are classified and bounds-checked with no loader change.
- `tests/conformance/cases/ref_size_128k.toml` / `ref_size_512k.toml`: flipped to `kind = "accept"` with `expect = "accept;size=131072"` / `"accept;size=524288"`; ids retained.
- Result: `RESULT ref_size_128k pass`, `RESULT ref_size_512k pass`; the 256K/384K/1M banksig, unmapped, digest and record rows unchanged and passing.

### Task 2 — boundary negative controls (commit `5b8cd12`)
- `tests/controls/size-lenient`: mutates the live `ds_size_classify` exact match to `<=`; `ref_size_8192`, `ref_size_192k`, `ref_size_768k` go `guest_failure` → `CONTROL size-lenient RED_OK`.
- `tests/controls/size-cap`: mutates the live `check_cap` return to `return DS_OK;`; `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain`, `ref_too_large_size_max` go `guest_failure` → `CONTROL size-cap RED_OK`.
- The seven boundary refusals remain `pass` in the real run.

### Task 3 — full gate (verification plus authorized probe fix, commit `201cf72`)
The first full-gate run was red because the correct 512K acceptance invalidated two stale 512K-refusal probes outside the plan's original file list:
- `hosts/libretro/libretro_harness.c` contract mode required a 524288-byte image to be refused (failed `libretro`, `libretro-negatives`, `sanitizers`);
- `tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml` requested `len=524288` expecting a refusal (failed `named-controls`).

Authorized fix: move both probes to 786432 (768 KiB), a bank multiple within the cap that is not in the size enum and still refuses as `load.size_unsupported` (LED-LOAD-0004); update `scripts/libretro-check`'s required/sample diagnostic line, and the semantically stale `tests/gate/wrong-literal` case meaning. Plan `files_modified` and the Task 3 allowlist record the move.

Final `sh scripts/check`: exit 0, last line `CHECK RESULT PASS`, no stage `FAIL` or `ERROR`; both controls `RED_OK`; both acceptance rows and `ref_too_large_2_5m_plain` `pass`.

## Deviations from Plan

**1. [Rule 4 - Authorized scope expansion] Moved stale 512K refusal probes to 768K**
- **Found during:** Task 3 full gate (initially blocked).
- **Issue:** Two tests outside the plan's file list hard-coded the old "512K is refused" behavior; the phase's correct 512K acceptance made them fail (`libretro`, `libretro-negatives`, `sanitizers`, `named-controls`).
- **Fix:** Coordinator authorized pointing the probes at 786432 (768K), still `load.size_unsupported`; updated `hosts/libretro/libretro_harness.c`, `scripts/libretro-check`, `tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml`, and the stale meaning in `tests/gate/wrong-literal/tests/conformance/cases/wrong_literal.toml`.
- **Files modified:** the four probe files above; plan `files_modified` and Task 3 allowlist.
- **Commit:** `201cf72`.

No core behavior, ledger, fixture, oracle, generator, or CI change beyond the plan.

## Verification

- `sh scripts/check --stage conformance` — `CHECK conformance PASS`; both acceptance rows and the seven boundary rows pass; both new controls `RED_OK`.
- `sh scripts/check --stage libretro|libretro-negatives|sanitizers|named-controls` — all `PASS` after the probe fix.
- `sh scripts/check` — `CHECK RESULT PASS`, exit 0.
- Changed-path allowlist from the plan base: only the twelve intended files and `.planning/*`.

## Self-Check: PASSED

- Created files exist: `tests/controls/size-lenient/{RULE,EXPECT}`, `tests/controls/size-cap/{RULE,EXPECT}`.
- Commits exist: `ea9e843`, `5b8cd12`, `201cf72`.
- Full gate `CHECK RESULT PASS`.
