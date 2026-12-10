---
phase: 15-libfuturo-adapter-fit
fixed_at: 2026-12-10T07:05:44Z
review_path: .planning/phases/15-libfuturo-adapter-fit/15-REVIEW.md
iteration: 2
findings_in_scope: 5
fixed: 5
skipped: 0
status: all_fixed
---

# Phase 15: Code Review Fix Report

**Fixed at:** 2026-12-10T07:05:44Z
**Source review:** `.planning/phases/15-libfuturo-adapter-fit/15-REVIEW.md`
**Iteration:** 2

**Summary:**
- Findings in scope: 5 (CR-01, WR-01, IN-04, IN-05, IN-06)
- Fixed: 5
- Skipped: 0

Out of scope for this pass (`fix_scope: critical_warning` plus the selected
Infos) and left in REVIEW.md: IN-01 (necessity: the create-time 1 MiB content
buffer), IN-02 (audio/frame rate rationals), IN-03 (stale carry on a skipped
presentation).

Verification ran in the main checkout. The project config has
`workflow.use_worktrees: false`, so no isolated worktree was created and every
gate result below is reproducible from this tree.

## Fixed Issues

### CR-01: `stage_sanitizers` masked a failing `libretro_sanitize_smoke`

**Files modified:** `scripts/check`
**Commit:** `e173d95`
**Applied fix:** Guarded both smoke calls with `|| return $?` so the stage's
return value is the first failing smoke, not the last command's. Added the
selftest `mutation-sanitizer-smoke-status`: a scratch copy of `scripts/` stubs
the build-heavy prefixes and makes `libretro_sanitize_smoke` return 2 while
`libfuturo_sanitize_smoke` returns 0; `--stage sanitizers` must report `ERROR`
(exit 2), never `PASS`. Proved the control is alive: with the guard removed the
stage reports exit 0 and the selftest fails.
**Status:** fixed: requires human verification (control-flow fix; proven by the
new selftest).

### WR-01: The audio preflight and the audio copy used different bounds

**Files modified:** `hosts/libfuturo/libfuturo_adapter.c`,
`hosts/libfuturo/fitcheck.c`, `scripts/libfuturo-check`
**Commit:** `0ff0270`
**Applied fix:** Bound `pcm_ok` by `DS_LF_AUDIO_MAX_SAMPLES / 2` (1,871 stereo
frames) instead of the 2,048-frame sink capacity, added
`_Static_assert(DS_LF_AUDIO_MAX_SAMPLES <= DS_LF_AUDIO_SAMPLES, ...)`, asserted
`run_result.audio_produced_samples <= profile.max_audio_samples_per_call` on
every advance in the fitcheck, and tightened the checker's audio window from
`187[0-2]` to `187[01]`. The 60-frame run still reports
`LF_AUDIO frames=112186 min=1869 max=1870`.
**Status:** fixed: requires human verification (capacity-bound fix; proven by
the static assert, the per-advance fitcheck assertion and the tightened
checker).

### IN-04: The audio-digest check did not prove the audio was non-silent

**Files modified:** `hosts/libfuturo/fitcheck.c`, `scripts/libfuturo-check`,
`scripts/check`
**Commit:** `6d13e2f`
**Applied fix:** The fitcheck records whether any produced sample is non-zero
and emits `nonzero=<0|1>` on `LF_AUDIO`; the checker requires `nonzero=1`
(the 64-zero digest check is retained). Added the `libfuturo-audio-nonzero`
negative control, which rewrites `nonzero=1` to `nonzero=0` and requires the
checker to fail; `libfuturo-negatives` now reports `controls=10`. The 60-frame
run emits `nonzero=1`.
**Status:** fixed.

### IN-05: The WR-02 fix left three write-only instance fields

**Files modified:** `hosts/libfuturo/libfuturo_adapter.c`
**Commit:** `fa030ce`
**Applied fix:** Removed `machine_mem`, `machine_mem_size` and `content_len`
and their writes. The live machine is reached through `st->machine`;
deallocation uses the caller-allocator base `st->machine_alloc`.
**Status:** fixed.

### IN-06: The exact-60 `--frames` restriction left dead branches

**Files modified:** `hosts/libfuturo/fitcheck.c`
**Commit:** `3c6bf42`
**Applied fix:** Dropped the unreachable `i < LF_SCHEDULE_FRAMES` else-branch
and the `frames >= 50u` input-colour guard, and changed every usage string from
`[--frames N]` to `[--frames 60]`. `--frames` still accepts only 60 and rejects
`10`, `12abc` and `-1` with exit 2.
**Status:** fixed.

## Verification

All commands ran in the main checkout (`workflow.use_worktrees: false`).

| Command | Result |
|---------|--------|
| `sh scripts/check --selftest mutation-sanitizer-smoke-status` | PASS (and FAIL with the guard removed, proving the control is alive) |
| `sh scripts/check --stage libfuturo` | `CHECK libfuturo PASS`; `LIBFUTURO_STAGE ok frames=60` |
| `sh scripts/check --stage libfuturo-negatives` | `CHECK libfuturo-negatives PASS`; `LIBFUTURO_NEG_RESULT ok controls=10` |
| `sh scripts/check --stage sanitizers` | `CHECK sanitizers PASS` (199 s) |
| `sh scripts/libfuturo-check --sample` | exit 0 |
| 60-frame run (`build/gate/libfuturo.out`) | `LF_RESULT ok frames=60`; `LF_AUDIO ... nonzero=1`; `LF_CONTRACT ok` in contract mode |

---

_Fixed: 2026-12-10T07:05:44Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 2_
