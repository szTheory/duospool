---
phase: 14-libretro-core
reviewed: 2026-12-10T03:32:23Z
depth: standard
files_reviewed: 13
files_reviewed_list:
  - CMakeLists.txt
  - CMakePresets.json
  - PROVENANCE.md
  - hosts/libretro/CMakeLists.txt
  - hosts/libretro/README.md
  - hosts/libretro/duospool_libretro.info
  - hosts/libretro/libretro.c
  - hosts/libretro/libretro.h
  - hosts/libretro/libretro_harness.c
  - hosts/libretro/ds_libretro_limits.h
  - scripts/check
  - scripts/libretro-check
  - tests/gate/libretro/source-mutation.rule
findings:
  critical: 0
  warning: 0
  info: 9
  total: 9
  necessity: 0
status: clean
---

# Phase 14: Code Review Report (iteration 2)

**Reviewed:** 2026-12-10T03:32:23Z
**Depth:** standard
**Files Reviewed:** 13
**Status:** clean (no critical or warning findings; 9 advisory Info items)

## Summary

This is the iteration-2 re-review after the fixes for WR-01..03 and IN-01..07. All ten fixes are present in the current source and were verified by reading the code and by running the gate:

- `sh scripts/check --stage libretro` → `CHECK libretro PASS`, `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only`.
- `sh scripts/check --stage libretro-negatives` → `CHECK libretro-negatives PASS`, `LIBRETRO_NEG_RESULT ok controls=8`.
- `sh scripts/check --stage sanitizers` → `CHECK sanitizers PASS` (the stage's last command is the new `libretro_sanitize_smoke`; a direct sanitize-harness run also exited 0).
- `sh scripts/libretro-check` exit codes: missing file → 2, empty file → 2, `--sample` → 0, a marker violation → 1.
- A product-style configure (`DUOSPOOL_BUILD_LIBRETRO=ON`, `DUOSPOOL_LIBRETRO_TEST=OFF`) builds a module exporting exactly the 25 `retro_*` entry points and the 9 `duospool_*` public functions (34 total) and **not** `duospool_libretro_last_input_mask`; the test build does export it.
- The gate harness prints `LIBRETRO_AV_INFO ... aspect=0.000`, `LIBRETRO_INPUT ok polls=31 runs=31`, and `LIBRETRO_INPUT_CONTRADICTORY ok mask=01 color=0038`.

No crash, out-of-bounds read, data-loss defect, or security issue was found. The record parser still validates version, size, `active_w`, bounds and the reserved word before any payload read, and `ds_present_record` re-checks the payload bounds before indexing the fixed surface. The frame-boundary/carry logic is consistent with the `+1` fold rule. The content cap is now shared (`ds_libretro_limits.h`) and compile-time asserted against `DS_ROM_CAP`.

**Necessity:** `necessity: 0`. The DSVR/sink validation is defense-in-depth on the adapter's documented binary contract (threat T-14-04), the libretro NULL/size refusals sit at the frontend trust boundary, and the alignment/capacity checks are cheap public-API contract checks. None is a guard against a state the stack provably rules out, so no necessity finding is recorded.

## Fix Verification (iteration 2)

| Finding | Fix in source | Verification |
|---------|---------------|--------------|
| WR-01 contradictory D-pad | `libretro.c:317-325` clears `0x50` and `0xA0` pairs before `duospool_input_push` | `LIBRETRO_INPUT_CONTRADICTORY ok mask=01 color=0038`; stage passes |
| WR-02 failed reset fails closed | `libretro.c:449-455` calls `ds_release()` on a boot/skip failure | Correct by inspection; the boot zeroes the whole instance (`src/core/boot.c:347`), so the reuse path is deterministic. No automated control (see IN-04) |
| WR-03 sanitizer coverage | `CMakePresets.json:36-37`; `scripts/check:820-867` | `CHECK sanitizers PASS`; direct ASan/UBSan harness run exit 0 |
| IN-01 release on init | `libretro.c:386-391` calls `ds_release()` | Correct by inspection (frees then clears) |
| IN-02 withheld aspect | `libretro.c:433` `aspect_ratio = 0.0f`; checker line requires it | `LIBRETRO_AV_INFO ... aspect=0.000`; stage passes |
| IN-03 dead state | `can_dupe`/`ds_audio`/`log` removed; `poll_count` asserted in `run_frames` | Gate passes; the assertion runs on every run |
| IN-04 shared content cap | `ds_libretro_limits.h`; `libretro_harness.c:32` static assert vs `DS_ROM_CAP` | Harness compiles; gate passes |
| IN-05 checker exit 2 | `libretro-check:85-88,99-100` `file_error()` | Direct runs: missing 2, empty 2, marker violation 1 |
| IN-06 `.info` gating | `scripts/check:2784-2790` now checks `input_descriptors`, `libretro_saves`, `memory_descriptors` | Stage passes against the current `.info` |
| IN-07 test-only diagnostic | `DS_LIBRETRO_TEST` gates the export and the harness target; `scripts/check:2888` passes `-DDS_LIBRETRO_TEST` | Product module exports no diagnostic; test module exports it |

## Narrative Findings (AI reviewer)

No critical or warning findings. The following are advisory quality and test-evidence improvements; none reflects incorrect current behavior.

### Info

#### IN-01: The LEFT+RIGHT sanitization branch has no regression probe

**File:** `hosts/libretro/libretro_harness.c:453-474` (probe), `hosts/libretro/libretro.c:323-325` (branch)
**Issue:** The WR-01 probe holds UP+DOWN+B and asserts the sanitized mask is `0x01`. The symmetric LEFT+RIGHT branch (`mask &= ~0xA0u`) is never exercised: a typo in that branch, or its removal, would pass the gate. The per-button loop tests LEFT and RIGHT only one at a time.
**Fix:** Add a second contradictory case holding LEFT+RIGHT+B for three frames and assert `mask=01 color=0038` (or generalize the probe over both pairs).

#### IN-02: Private core limits are restated with no compile-time check

**File:** `hosts/libretro/libretro.c:34-45`, `hosts/libretro/ds_libretro_limits.h:13`
**Issue:** The adapter hardcodes private core facts: the frame is `358995` mclk (263 x 1365), the longest DSVR record is `2792`, `active_w` is capped at `682`, and the PCM amplitude is `6094848`. The IN-04 fix established the shared-header + `_Static_assert` pattern only for `DS_ROM_CAP`. A core change to `DS_CONST_line_mclk`, `DS_VID_MAX_REC_BYTES`, `DS_VID_MAX_DOTS` or the PSG volume maximum would silently break frame timing, reject valid records, or clip audio, with no build failure.
**Fix:** Extend the `ds_libretro_limits.h` / harness static-assert pattern (the harness already includes `ds_core.h`; include `ds_obs.h` and expose a PSG sample-max constant in `ds_psg.h`) so the adapter's restated values are checked at compile time.

#### IN-03: The sanitizer smoke can be deleted without failing the gate

**File:** `scripts/check:820-867` (`stage_sanitizers`, `libretro_sanitize_smoke`)
**Issue:** The WR-03 smoke is deliberately not a `stage_*` function, so the stage inventory and `--selftest` do not notice if its call at line 823 is removed. `run_stage` also only surfaces `*_STAGE ok` / `*_NEG_RESULT ok` markers, so a full gate run never prints `LIBRETRO_SAN ok`. The sanitizer coverage can regress silently.
**Fix:** Register the smoke as its own stage (`stage_libretro_sanitize` plus a `run_stage` line), or make `stage_sanitizers` require the `LIBRETRO_SAN ok` line from its captured output.

#### IN-04: The fail-closed reset path is unverified by an automated control

**File:** `hosts/libretro/libretro.c:449-455`
**Issue:** WR-02's `ds_release()` on a reset failure is correct by inspection, but the owned fixture cannot make `ds_boot_machine`/`ds_skip_boot_frame` fail, so no gate control exercises the path. The fix report flags it as requiring human verification; a regression back to a stale-state return would still pass the gate.
**Fix:** Add a test seam (a harness mode or build-time fault injection that forces the boot/skip failure) and assert that the next `retro_run` is a no-op and a reload succeeds.

#### IN-05: The sanitizer smoke collapses a failed check into a harness error

**File:** `scripts/check:851-864`
**Issue:** `libretro_sanitize_smoke` returns 2 for any nonzero harness exit, so a failed harness check (exit 1, e.g. a sanitizer-detected defect that aborts a check) is reported as a stage ERROR rather than FAIL. `stage_libretro` distinguishes exit 1 (failure) from 2 (harness error).
**Fix:** Return 1 for a harness exit 1 and 2 only for exit 2 or a missing artifact, matching `stage_libretro`.

#### IN-06: The aspect change leaves the plan's A1 acceptance criterion unmet

**File:** `hosts/libretro/libretro.c:431-433`, `hosts/libretro/README.md:13`
**Issue:** The IN-02 fix sets `aspect_ratio = 0.0f` and the README now states only `Geometry: 256x240, XRGB8888`. That is defensible against `LED-VID-0018` ("Withheld: aspect"), but the phase plan records the resolved decision A1 as `4.0/3.0` with an acceptance criterion that the `.info` and README state it fixed (`14-01-PLAN.md:147,238`), and the research still recommends it. The planning artifacts and the README are now inconsistent with the code.
**Fix:** Reconcile the plan/research and README with the withheld-aspect decision (state that the frontend applies its own presentation default), or record the 4:3 choice against `LED-VID-0018`.

#### IN-07: The checker's canonical sample no longer matches the probe

**File:** `scripts/libretro-check:55`
**Issue:** The `--sample` log prints `LIBRETRO_INPUT ok polls=25 runs=25`, but the WR-01 contradictory case added six runs, so the real gate output is `polls=31 runs=31` (confirmed by a direct harness run). The checker accepts any positive equal pair, so this is not a functional failure, but the sample is stale.
**Fix:** Update the sample to `polls=31 runs=31`, or have the sample state a placeholder that the checker normalizes.

#### IN-08: `library_version` is a hardcoded literal that can drift from the ABI version

**File:** `hosts/libretro/libretro.c:416`
**Issue:** `info->library_version = "0.3.0"` must track the package version `0.${DUOSPOOL_ABI_VERSION}.0` (currently 3 → 0.3.0). A future ABI bump would leave the frontend-visible core version stale; no check ties them.
**Fix:** Derive the string from `DUOSPOOL_ABI_VERSION` (a generated header or compile definition) or add a check that the literal matches the package version.

#### IN-09: The harness retains two now-dead frontend handlers

**File:** `hosts/libretro/libretro_harness.c:126-135`
**Issue:** After IN-03 removed the adapter's `GET_LOG_INTERFACE` and `GET_CAN_DUPE` requests, the harness's `env_cb` still handles both. They are unreachable test-frontend branches.
**Fix:** Remove the two cases (the default already returns false) or comment that they are retained only for a future adapter.

---

_Reviewed: 2026-12-10T03:32:23Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
