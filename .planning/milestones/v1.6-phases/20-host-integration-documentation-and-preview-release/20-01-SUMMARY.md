---
phase: 20-host-integration-documentation-and-preview-release
plan: 01
subsystem: host-integration
tags: [libretro, libfuturo, size-class, docs, release-preview, e0]

# Dependency graph
requires:
  - phase: 18-loader-and-mapper-size-classes
    provides: DS_SIZE_128K (b mod 16) and DS_SIZE_512K (b mod 64) mapper rules and the acceptance rows
  - phase: 19-synthetic-fixtures-and-conformance
    provides: the tagged plain-128k/plain-512k recipes, banksig oracle cases and red-capable controls
provides:
  - libretro --check-sizes two-load frame/audio digest check and LIBRETRO_SIZE markers
  - LibFuturo --check-sizes two-run frame/audio digest check and LF_SIZE markers
  - scripts/libretro-check --sizes and scripts/libfuturo-check --sizes
  - docs/integration/v1.6-integration-report.md and docs-check coverage
  - five-size E0 scope text in README, ROLLING-ROADMAP, release-preview and docs/releases
affects: [phase-20-verification, v1.6-preview.1]

tech-stack:
  added: []
  patterns:
    - two independent adapter sessions compared by frame and audio digests
    - a separate size log keeps the existing 60-frame marker inventories unchanged

key-files:
  created:
    - docs/integration/v1.6-integration-report.md
  modified:
    - hosts/libretro/libretro_harness.c
    - scripts/libretro-check
    - hosts/libfuturo/fitcheck.c
    - scripts/libfuturo-check
    - scripts/check
    - scripts/docs-check
    - README.md
    - .planning/ROLLING-ROADMAP.md
    - scripts/release-preview
    - docs/releases.md

key-decisions:
  - "The libretro size check performs a fresh frontend session for the second load (callbacks re-installed, then retro_init after unload and deinit), so the compared digests are two independent sessions rather than one run hashed twice."
  - "The LibFuturo size check performs two independent lf_create/lf_load/advance/destroy sequences per image, hashing the full RGB24 frame and the produced s16 audio."
  - "The size logs are separate files (build/gate/libretro-sizes.out and libfuturo-sizes.out), so the existing 60-frame marker inventories are unaffected."
  - "docs-check was refactored to one per-path report_rules function; the claim and E0 rules stay on single tagged shell lines so the mutation-docs-claim-word selftest still deletes and flips them."
  - "Both negatives stages report controls=14 after the removed-512K and wrong-summary mutations were added."

metrics:
  duration: 16m
  completed: 2026-12-11

actuals:
  tokens: 12684
  tasks: 3
  commits: 3
  plan_head_before: dd20a589efd8416e17e98a7bcb7234038f3af634
  plan_head_after: d986f714aaf0ded62b73e4e9d4575a13a2ea20bb

status: complete
requirements-completed: [INT-01, INT-02, DOC-01, DOC-02]
---

# Phase 20 Plan 01: Host Integration, Documentation, and Preview Release Summary

Both host adapters now load the Phase 19 `plain-128k` and `plain-512k` bytes twice, compare two independent frame and audio digests (E0), and the v1.6 five-size scope is recorded under E0 in the report, README, rolling roadmap and release text, with the full gate green.

## What Was Built

### Task 1 — libretro size-class check

- `hosts/libretro/libretro_harness.c`: added `--check-sizes ROM_A ROM_B`. Each image is read with `read_rom`, loaded through the real `retro_load_game`, run for 8 frames, unloaded, deinit'd, then loaded again in a fresh session (callbacks re-installed, `retro_init`) and run for 8 frames. The two loads' SHA-256 frame digests and s16 audio digests are compared with `memcmp`. Success prints one `LIBRETRO_SIZE ok size=131072|524288 frames=8 loads=2 frame_digest=... audio_digest=...` per image and `LIBRETRO_SIZE_RESULT ok sizes=2 frames=8 evidence=E0-repeatability-only`; a failure prints a typed `LIBRETRO_RESULT FAIL reason=size_*` and exits nonzero. The size mode emits no main-run marker.
- `scripts/libretro-check`: added `--sizes FILE` and `--sizes --sample`. The size mode requires exactly two `LIBRETRO_SIZE` lines (one 131072 and one 524288, both `frames=8 loads=2` with 64-hex digests) and exactly one summary line.
- `scripts/check`: `stage_libretro` emits `plain-128k`/`plain-512k` with `ds_runner --emit`, runs the harness under the same `env -i` scratch, writes `build/gate/libretro-sizes.out`, and judges it with `--sizes`. `stage_libretro_negatives` adds the removed-512K and wrong-summary mutations and reports `controls=14`.

### Task 2 — LibFuturo size-class check

- `hosts/libfuturo/fitcheck.c`: added `--check-sizes ROM_A ROM_B`. Each image runs two independent `lf_create`/`lf_load`/8 x `lf_advance`/`lf_destroy` sequences, hashing the full RGB24 frame buffer and the produced s16 audio per advance. The two runs' digests are compared, then one `LF_SIZE` marker per image and `LF_SIZE_RESULT ok sizes=2 frames=8 evidence=E0-repeatability-only` are printed. Failures print a typed `LF_RESULT FAIL reason=size_*`.
- `scripts/libfuturo-check`: added `--sizes FILE` and `--sizes --sample` with the same exact-size/summary rules.
- `scripts/check`: `stage_libfuturo` emits the images, writes `build/gate/libfuturo-sizes.out`, and judges it with `--sizes`; `stage_libfuturo_negatives` adds the two mutations and reports `controls=14`. The 60-frame `LF_COMPARE` adapter-versus-direct comparison is unchanged.

### Task 3 — v1.6 report and scope text

- `docs/integration/v1.6-integration-report.md`: the five plain HuCard size classes (128 KiB, 256 KiB, 384 KiB, 512 KiB, 1 MiB), the plain mapper only, both adapters' two-load verification, an E0 evidence table with a `Tier`/`Does not prove` header and E0 rows, the limits, and links to the adapter READMEs, the v1.5 report, `docs/releases.md` and `PROVENANCE.md`.
- `scripts/docs-check`: the claim-word and visible E0-table rules now apply to the v1.6 report when it exists, via a per-path `report_rules` function; the tagged rules stay on single shell lines so `--selftest mutation-docs-claim-word` still passes.
- `README.md`: the Host adapters section names the synthetic `plain-128k`/`plain-512k` two-load check and all five plain sizes under E0; the Where-things-are bullets link the v1.6 report.
- `.planning/ROLLING-ROADMAP.md`: v1.6 is complete locally, names the five sizes, cites the report, and says `v1.6-preview.1 is prepared for publication from the verified commit`.
- `scripts/release-preview`: the generated `PREVIEW.md` scope bullets and `REVISION` scope line name the five plain sizes and the E0 synthetic two-load check; the test-card colours and input mapping are unchanged.
- `docs/releases.md`: the Scope and limits paragraph names the five plain sizes and the plain mapper; the command examples use `v1.6-preview.1`.

## Verification

- `sh scripts/check --stage libretro` → `CHECK libretro PASS`; `build/gate/libretro-sizes.out` has the exact 131072 and 524288 lines and the summary.
- `sh scripts/check --stage libretro-negatives` → `CHECK libretro-negatives PASS`, `LIBRETRO_NEG_RESULT ok controls=14`.
- `sh scripts/check --stage libfuturo` → `CHECK libfuturo PASS`; the size log and the unchanged `LF_COMPARE` 60-frame line both present.
- `sh scripts/check --stage libfuturo-negatives` → `CHECK libfuturo-negatives PASS`, `LIBFUTURO_NEG_RESULT ok controls=14`.
- `sh scripts/check --stage docs-claims` and `--stage docs-claims-negatives` → both PASS; the scratch v1.6 report without a table yields exactly `DOCS_REPORT_E0_LABEL`; `--selftest mutation-docs-claim-word` → `SELFTEST RESULT PASS`.
- Full `sh scripts/check` → exit 0, `CHECK RESULT PASS`, no stage `FAIL` or `ERROR`.

## Deviations from Plan

None - plan executed exactly as written. The size images were emitted into per-stage subdirectories under the stage scratch `$tmp`, as the plan's "emit to `$tmp`" intended.

## Known Stubs

None.

## Threat Flags

None. The new modes only read the gate-emitted synthetic bytes and the release still packages only the owned 0BSD `consumer_io.pce`.

## Self-Check: PASSED
