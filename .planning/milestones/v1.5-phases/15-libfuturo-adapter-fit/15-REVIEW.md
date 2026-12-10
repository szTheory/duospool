---
phase: 15-libfuturo-adapter-fit
reviewed: 2026-12-10T07:14:07Z
depth: standard
files_reviewed: 13
files_reviewed_list:
  - CMakeLists.txt
  - CMakePresets.json
  - PROVENANCE.md
  - docs/integration/libfuturo/README.md
  - hosts/libfuturo/CMakeLists.txt
  - hosts/libfuturo/README.md
  - hosts/libfuturo/ds_libfuturo_limits.h
  - hosts/libfuturo/fitcheck.c
  - hosts/libfuturo/libfuturo.h
  - hosts/libfuturo/libfuturo_adapter.c
  - scripts/check
  - scripts/libfuturo-check
  - tests/gate/libfuturo/source-mutation.rule
findings:
  critical: 0
  warning: 0
  info: 4
  total: 4
  necessity: 1
status: clean
---

# Phase 15: Code Review Report (iteration 3)

**Reviewed:** 2026-12-10T07:14:07Z
**Depth:** standard
**Files Reviewed:** 13
**Status:** clean (no Critical or Warning findings; four Info items remain)

## Summary

This is the third review pass, after the fixes for iteration 2's CR-01
(`stage_sanitizers` status propagation plus a selftest), WR-01 (audio copy
bounded by the declared per-call maximum, static assert, checker window), and
IN-04/IN-05/IN-06 (non-silent PCM required, write-only fields removed, dead
`--frames` branches removed). I re-read every in-scope file, traced the changed
call paths, and ran the gate artifacts in this tree.

All five fixes are present and behave as claimed:

- **CR-01** — `stage_sanitizers` now guards both smokes with `|| return $?`
  (`scripts/check:825-826`), so the stage reports the first failing smoke's
  status. The new `mutation-sanitizer-smoke-status` selftest
  (`scripts/check:3436-3466`) stubs `libretro_sanitize_smoke` to return 2 and
  `libfuturo_sanitize_smoke` to return 0 and requires the stage to be ERROR
  (exit 2). I ran `sh scripts/check --selftest mutation-sanitizer-smoke-status`:
  `SELFTEST RESULT PASS`.
- **WR-01** — `pcm_ok` now bounds `pcm_frames <= DS_LF_AUDIO_MAX_SAMPLES / 2u`
  (1,871 stereo frames, 3,742 samples), matching the audio-capacity preflight
  (`libfuturo_adapter.c:677`, `:722-723`); the copy at `:772-774` therefore
  never exceeds the caller's declared capacity. The
  `_Static_assert(DS_LF_AUDIO_MAX_SAMPLES <= DS_LF_AUDIO_SAMPLES, ...)` is at
  `:51`; the fitcheck asserts `audio_produced_samples <=
  max_audio_samples_per_call` on every advance (`fitcheck.c:810-815`); the
  checker window is now `(186[2-9]|187[01])` (`libfuturo-check:133`). The real
  60-frame run reports `LF_AUDIO frames=112186 min=1869 max=1870 ... nonzero=1`
  and the checker passes.
- **IN-04** — the fitcheck records a non-zero produced sample and prints
  `nonzero=<0|1>` (`fitcheck.c:887-895`, `:920-921`); the checker requires
  `nonzero=1` (`libfuturo-check:133`) and the `libfuturo-audio-nonzero`
  negative control (`scripts/check:3152-3154`) flips it to 0 and is rejected.
- **IN-05** — `machine_mem`, `machine_mem_size` and `content_len` are gone from
  `struct ds_lf_instance` (`libfuturo_adapter.c:66-88`); deallocation uses
  `machine_alloc` and the live machine is `st->machine`.
- **IN-06** — the unreachable schedule else-branch and the `frames >= 50u`
  guard are gone (`fitcheck.c:776-777`), and every usage string now says
  `[--frames 60]` (`:12`, `:675`, `:680`). `--frames` rejects `10`, `12abc`,
  `-1`, `0` and empty with exit 2 and accepts `60`.

### Verification run in this tree

| Command | Result |
|---------|--------|
| `sh scripts/check --stage libfuturo` | `CHECK libfuturo PASS`; `LIBFUTURO_STAGE ok frames=60` |
| `sh scripts/check --stage libfuturo-negatives` | `CHECK libfuturo-negatives PASS`; `controls=10` |
| `sh scripts/check --selftest mutation-sanitizer-smoke-status` | `SELFTEST RESULT PASS` |
| `libfuturo_fitcheck --check-contract` (gate build) | `LF_CONTRACT ok ... huge_stride=refused ... valid_advance=1` |
| `build/sanitize/.../libfuturo_fitcheck --check-contract` (ASan/UBSan) | `LF_CONTRACT ok`, exit 0 |
| 60-frame fitcheck + `scripts/libfuturo-check` | exit 0; `LF_AUDIO ... nonzero=1` |
| `--frames 10 / 12abc / -1 / 0 / ''` | exit 2 each |
| `sh scripts/provenance-check` | exit 0 (`RECORDS 2`) |
| `sh scripts/docs-check` | exit 0 (`STATUS docs ok`) |

I re-traced the two failure classes the earlier passes focused on and found no
regression: the stride preflight still refuses `> SIZE_MAX / 240` before
multiplying and uses one `video_extent` for the `memset`, the row-copy bound
and the result (`:670-676`, `:756-760`, `:797`), and the audio path's preflight
bound, copy bound and scratch size now agree.

**Necessity:** one necessity finding remains (`necessity: 1`): the instance's
content buffer is never read. The create-time 1 MiB preallocation is freed on
the first successful load, and the load-time copy is retained in `st->content`
but never read after `duospool_boot`, because the core already copies the bytes
into the machine block (`src/core/boot.c:363`). See IN-01.

No Critical or Warning findings remain. The four Info items below are three
carried forward by prior scope decisions (IN-01, IN-02, IN-03) and one new,
trivial dead-variable note (IN-04).

## Info

### IN-01: Necessity — the instance's content buffer is never read

**File:** `hosts/libfuturo/libfuturo_adapter.c:454` (create-time allocate), `:560-564` (load-time allocate/copy), `:601-602` (retain), `:307-308` (free); core copy at `src/core/boot.c:363`
**Category:** necessity
**Issue:** (Carried forward from iterations 1 and 2; intentionally out of the
fix scope.) `lf_create` allocates `st->content` at the full
`DS_LIBFUTURO_MAX_CONTENT` cap, and `lf_load` replaces it with a fresh
exact-size copy. Neither buffer is ever read as content data: the only reads of
`st->content` are the NULL check at `:461` and the `ds_lf_free` calls at
`:307`/`:601`. The core copies the caller's bytes into the machine's fixed ROM
array during `duospool_boot` (`__builtin_memcpy(inst->rom, request->content,
request->len)` at `src/core/boot.c:363`), so after a successful load the
retained copy serves no purpose. The net effect is up to ~1 MiB of dead
instance memory (the create-time preallocation is also an undocumented early
memory check that makes `lf_create` fail with `LF_RESOURCE_EXHAUSTED` even when
the eventual content is a few KiB).
**Fix:** Free the load-time copy after `duospool_boot` (and the skip-boot
probe) succeed, since the core already owns its copy, and drop `st->content`
entirely; or, if the create-time preallocation is intended as an early resource
check, keep it but document that reason and remove the redundant post-load
retention.

### IN-02: The declared audio rate and frame rate are not mutually consistent

**File:** `hosts/libfuturo/README.md:17-18`; `hosts/libfuturo/libfuturo_adapter.c:359-368`, `:793-794`
**Issue:** (Carried forward from iterations 1 and 2; intentionally out of the
fix scope.) The contract states 358,995 master clocks per frame, one PCM sample
per 192 master clocks, 59,826/1,000 fps and 111,862/1 Hz audio. The frame rate
implies `358995 * 59826 / 1000 / 192 = 111,860.60` Hz, while the declared audio
rate implies `111862 * 192 = 21,477,504` mclk Hz; the two declarations differ by
about 269 mclk Hz (~1.40 audio Hz, 12.5 ppm). The README already notes the
master-clock frequency in Hz "is not a repository constant", which softens
this, but a host that derives one rate from the other sees a small cadence
drift. This is a contract-precision note, not an observed behavior defect.
**Fix:** Either make the two rationals consistent with the 358,995/192 relation,
or state explicitly that the two rates are independent declared figures the
adapter does not claim are derivable from each other.

### IN-03: A failed video presentation leaves a stale carry record

**File:** `hosts/libfuturo/libfuturo_adapter.c:718`, `:724-754`; `hosts/libfuturo/fitcheck.c:375-409`
**Issue:** (Carried forward from iterations 1 and 2; intentionally out of the
fix scope.) When `video_ok` is false at the top (a lost sink or an
over-capacity sink), the whole `if (video_ok)` block is skipped, so
`st->carry_len` keeps the previous frame's next-frame line-0 record: it is
neither presented nor cleared. The next advance would present that stale record
on top of the new frame, and the frame's own line 0 (which the `+1` mclk fold
captured in the previous run) would never be produced again. The direct path
duplicates the same logic, so the per-frame digest comparison cannot detect it.
The path is unreachable with the current core and the 1 MiB sink (one 263-line
frame is at most 737,088 bytes, so `sinks[0].lost` stays 0), making this a
latent defect in the defensive fallback rather than an observed failure.
**Fix:** Clear `st->carry_len` (and the direct path's `d->carry_len`) whenever
the presentation is skipped, or present and clear the carry unconditionally
before deciding `video_ok`.

### IN-04: `lf_create`'s `machine_size` local is write-only

**File:** `hosts/libfuturo/libfuturo_adapter.c:421`, `:450`
**Issue:** `size_t machine_size = 0u;` is passed to `ds_lf_alloc_machine` as its
`out_size` parameter and written, but never read afterwards (unlike `lf_load`,
which forwards `new_mem_size` to `duospool_boot`). It is the last remnant of the
write-only state the IN-05 fix removed from the struct: a reader must trace it
to discover the value has no effect. It compiles clean because its address is
taken, so the warning gate does not catch it.
**Fix:** Either pass a dummy out-pointer (or allow a NULL `out_size` in
`ds_lf_alloc_machine`) in `lf_create`, or use the returned size in a sanity
check; `lf_load` already has the value it needs.

---

_Reviewed: 2026-12-10T07:14:07Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
