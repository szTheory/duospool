---
phase: 14-libretro-core
fixed_at: 2026-12-10T03:08:55Z
review_path: .planning/phases/14-libretro-core/14-REVIEW.md
iteration: 1
findings_in_scope: 10
fixed: 10
skipped: 0
status: all_fixed
---

# Phase 14: Code Review Fix Report

**Fixed at:** 2026-12-10T03:08:55Z
**Source review:** `.planning/phases/14-libretro-core/14-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope: 10 (3 Warning, 7 Info)
- Fixed: 10
- Skipped: 0

All ten fixes were committed atomically as `fix(14)` commits. The
`workflow.use_worktrees` setting is `false`, so the fixes were applied and
committed directly in the main checkout. One unrelated planning commit
(`c0c4c34 docs(planning): record verified cross-project advice`) was already
present in the branch range; it is not part of this fix set.

## Fixed Issues

### WR-01: Contradictory D-pad directions make the core refuse the whole pad mask

**Files modified:** `hosts/libretro/libretro.c`, `hosts/libretro/libretro_harness.c`, `scripts/libretro-check`
**Commit:** 8b1ac39
**Applied fix:** `ds_poll_input` now clears both members of a contradictory pair
(`UP+DOWN` = `0x50`, `LEFT+RIGHT` = `0xA0`) before `duospool_input_push`, so the
core never refuses the mask with `input.bits` and the valid buttons survive. The
existing push-on-change logic updates `g.last_mask`/`g.have_last_mask` only after
an accepted push, so the sanitized level is recorded consistently. The input
probe holds `UP+DOWN+I` for three frames and asserts the pushed mask is `0x01`
and the guest paints the I-only colour `0038`; the result is printed as
`LIBRETRO_INPUT_CONTRADICTORY ok mask=01 color=0038` and required exactly once by
`scripts/libretro-check`.

### WR-02: A failed reset leaves the singleton's frame state stale

**Files modified:** `hosts/libretro/libretro.c`
**Commit:** 59abb43
**Applied fix:** a failed `ds_boot_machine()`/`ds_skip_boot_frame()` now calls
`ds_release()` instead of returning with stale state. That frees every buffer and
clears `frame_index`, `machine_time`, `carry_len` and `loaded`, so the next
`retro_run` is a no-op and a stale frame index cannot drive a huge catch-up run.
This mirrors the load path's fail-closed rule. A direct negative case is not
practical without fault injection (the failure requires an allocation/boot or
sink failure the harness cannot induce), so this path is **fixed: requires human
verification** of the fail-closed behavior.

### WR-03: The new adapter and harness are never built or run under the sanitizers

**Files modified:** `CMakePresets.json`, `scripts/check`
**Commit:** ffd150f
**Applied fix:** the `sanitize` preset now sets `DUOSPOOL_BUILD_LIBRETRO=ON`, and
`stage_sanitizers` calls a new `libretro_sanitize_smoke` helper (deliberately not
named `stage_*`, so the stage inventory does not require a `run_stage` line). The
helper builds `duospool_libretro` and `libretro_harness` under ASan/UBSan and runs
a short 10-frame/1-cycle harness plus the contract mode, requiring exit 0. The
full 60/2 contract remains in `stage_libretro`.

### IN-01: `retro_init` discards the singleton without releasing it

**Files modified:** `hosts/libretro/libretro.c`
**Commit:** 875fcce
**Applied fix:** `retro_init` calls the existing idempotent `ds_release()` instead
of `memset(&g, 0, sizeof g)`, so a second init (or an init after a load without
unload) frees the four heap buffers before clearing the state.

### IN-02: The AV info declares a 4:3 aspect ratio that the claim inventory withholds

**Files modified:** `hosts/libretro/libretro.c`, `hosts/libretro/libretro_harness.c`, `scripts/libretro-check`
**Commit:** a07e966
**Applied fix:** `info->geometry.aspect_ratio` is now `0.0f` (the frontend applies
its own presentation default), consistent with LED-VID-0018's "Withheld: aspect".
The harness prints `aspect=0.000` in `LIBRETRO_AV_INFO` and the checker requires
the exact line, so a future 4:3 value cannot return silently. The `.info` does
not name an aspect, so it needed no change.

### IN-03: Dead state and dead code

**Files modified:** `hosts/libretro/libretro.c`, `hosts/libretro/libretro_harness.c`
**Commit:** 51b5ad2
**Applied fix:** removed `g.can_dupe` and the `GET_CAN_DUPE`/`GET_LOG_INTERFACE`
retrieval that only fed it; removed the stored single-sample `ds_audio` callback
(`retro_set_audio_sample` is now an accepted no-op, the batch callback is the only
one used); removed the unused `log` local; removed the unused `null_game` local in
`check_contract` (the refusal still passes the literal `NULL`). `h.poll_count` was
wired rather than removed: `run_frames` now asserts `poll_count == frames`, proving
the adapter polls exactly once per `retro_run`. The harness `GET_LOG_INTERFACE`
handler is retained for frontend compatibility.

### IN-04: The 1 MiB content cap is duplicated and not tied to the core constant

**Files modified:** `hosts/libretro/ds_libretro_limits.h` (new), `hosts/libretro/libretro.c`, `hosts/libretro/libretro_harness.c`
**Commit:** f45cb1c
**Applied fix:** added `hosts/libretro/ds_libretro_limits.h`, a shared
`DS_LIBRETRO_MAX_CONTENT` used by both the adapter and the harness. The adapter
keeps its public-API-only boundary (it does not include the private core header).
The harness includes `src/core/ds_core.h` and compile-time asserts
`DS_LIBRETRO_MAX_CONTENT == DS_ROM_CAP`, so a core cap change that is not mirrored
breaks the build instead of silently drifting. The two former literals are gone.

### IN-05: `libretro-check` documents exit 2 for a file error but exits 1

**Files modified:** `scripts/libretro-check`
**Commit:** ba503e1
**Applied fix:** added a `file_error()` path that prints
`LIBRETRO_RESULTS FAIL reason=...` and exits 2; the missing-file and empty-file
cases now use it. Marker violations still exit 1 through `fail()`, so the
negatives stage's `reason=` checks are unchanged.

### IN-06: The gate does not verify the `.info` `input_descriptors` claim

**Files modified:** `scripts/check`
**Commit:** 2167f7e
**Applied fix:** the `stage_libretro` `.info` contract loop now also requires
`input_descriptors = "true"`, `libretro_saves = "false"` and
`memory_descriptors = "false"`, alongside the existing `savestate`,
`core_options` and `needs_fullpath` lines. The harness's
`LIBRETRO_INPUT_DESCRIPTORS ok count=8` marker remains required by the checker,
so the advertised capability and the observed call are both gated.

### IN-07: The shipped module always exports the harness-only diagnostic

**Files modified:** `CMakeLists.txt`, `CMakePresets.json`, `hosts/libretro/CMakeLists.txt`, `hosts/libretro/libretro.c`, `scripts/check`
**Commit:** 953ac29
**Applied fix:** added the `DUOSPOOL_LIBRETRO_TEST` cache option (off by default;
on in the `gate` and `sanitize` presets). The module compiles
`duospool_libretro_last_input_mask` only under `DS_LIBRETRO_TEST`, and the harness
target is built only when the option is on. The `libretro-negatives` source-mutation
compile now passes `-DDS_LIBRETRO_TEST` so the mutated module still exports the
diagnostic the harness resolves. The file comment now states the actual exported
surface: the 25 `retro_*` entry points, the nine `duospool_*` public API functions,
and (test build only) the input diagnostic; every other symbol is hidden. A
product-style configure (`DUOSPOOL_BUILD_LIBRETRO=ON`, `DUOSPOOL_LIBRETRO_TEST=OFF`)
was built and checked with `nm`: the module exports `_retro_init` and not
`duospool_libretro_last_input_mask`.

## Verification

All gates were run in the main checkout (the fixer ran with
`workflow.use_worktrees=false`).

| Command | Result |
|---------|--------|
| `sh -n scripts/check && sh -n scripts/libretro-check` | syntax OK |
| `sh scripts/check --stage libretro` | `CHECK libretro PASS`; `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only` |
| `sh scripts/check --stage libretro-negatives` | `CHECK libretro-negatives PASS`; `LIBRETRO_NEG_RESULT ok controls=8 evidence=E0-repeatability-only` |
| `sh scripts/libretro-check --sample` | exit 0; prints the canonical log ending `LIBRETRO_RESULTS ok` |
| `sh scripts/check --stage rights-tree` | `CHECK rights-tree PASS` |
| `sh scripts/check --stage sanitizers` | `CHECK sanitizers PASS` (conformance matrix plus `libretro_sanitize_smoke`) |
| `CC=/usr/bin/clang cmake --preset sanitize` + `--target duospool_libretro libretro_harness` | exit 0 |
| sanitize harness `--frames 10 --cycles 1` and `--check-contract` | both exit 0 under ASan/UBSan |
| product-style build with `DUOSPOOL_LIBRETRO_TEST=OFF` | module exports `_retro_init`, not the diagnostic |

The 60-frame/2-cycle contract and the fail-closed gate are unchanged.

---

_Fixed: 2026-12-10T03:08:55Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
