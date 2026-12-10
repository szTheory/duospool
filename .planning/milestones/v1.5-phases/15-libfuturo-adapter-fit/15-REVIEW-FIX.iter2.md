---
phase: 15-libfuturo-adapter-fit
fixed_at: 2026-12-10T06:47:04Z
review_path: .planning/phases/15-libfuturo-adapter-fit/15-REVIEW.md
iteration: 1
findings_in_scope: 8
fixed: 8
skipped: 0
status: all_fixed
---

# Phase 15: Code Review Fix Report

**Fixed at:** 2026-12-10T06:47:04Z
**Source review:** `.planning/phases/15-libfuturo-adapter-fit/15-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope: 8 (CR-01, WR-01, WR-02, IN-02, IN-03, IN-05, IN-07, IN-09)
- Fixed: 8
- Skipped: 0

Out of scope for this pass (`fix_scope: critical_warning` plus the selected
Infos) and left in REVIEW.md: IN-01 (necessity), IN-04 (rate rationals), IN-06
(stale carry on a skipped presentation), IN-08 (audio-silence digest check).

Verification ran in the main checkout (the project config has
`workflow.use_worktrees: false`, so no isolated worktree was created).

## Fixed Issues

### CR-01: Unchecked stride multiplication in `lf_advance`

**Files modified:** `hosts/libfuturo/libfuturo_adapter.c`, `hosts/libfuturo/fitcheck.c`
**Commits:** `6947108`, `6de048f`
**Applied fix:** `lf_advance` now refuses a host stride greater than
`SIZE_MAX / DS_LF_HEIGHT` before multiplying, computes the row extent once and
uses that single value for the capacity preflight, the `memset`, the row-copy
bound and `video_extent_bytes`. A regression control was added in the fitcheck
contract mode (`--check-contract`): a stride of `SIZE_MAX / 240 + 1` with a
`SIZE_MAX` capacity and a small buffer must return `LF_LIMIT_EXCEEDED`, never
crash. The contract mode also proves the refusal left guest work untouched
(`cumulative_units == 1` after the first valid advance).
**Status:** fixed (regression control `LF_CONTRACT huge_stride=refused`).

### WR-01: The declared `max_guest_units` session bound is never enforced

**Files modified:** `hosts/libfuturo/libfuturo_adapter.c`
**Commit:** `6947108`
**Applied fix:** Added `DS_LF_MAX_GUEST_UNITS` (1,000,000) as the single
constant used by both `ds_lf_fill_profile` and `lf_advance`; `lf_advance`
returns `LF_LIMIT_EXCEEDED` once `cumulative_units` reaches the bound, before
any guest work.
**Status:** fixed: requires human verification. Reaching the bound takes
1,000,000 advances (~4.6 h of emulated time), so no practical gate control runs
it; the constant and the preflight comparison are compile- and review-checked.

### WR-02: The caller allocator is bypassed for the machine block and the two sinks

**Files modified:** `hosts/libfuturo/libfuturo_adapter.c`, `hosts/libfuturo/README.md`
**Commit:** `6947108`
**Applied fix:** Added `ds_lf_alloc_aligned`, which allocates through
`ds_lf_alloc` with `align - 1` extra bytes and aligns the pointer inside the
block, retaining the allocation base for the matching deallocation. The machine
block (through the new `ds_lf_alloc_machine` signature), the 1 MiB video sink
and the 16 KiB PCM sink now all use the caller allocator. `ds_lf_release` and
the `lf_load` failure/commit paths free the stored bases. The adapter README
gained an "Allocator" section stating that every allocation is taken through
`lf_create_options.allocate` when supplied.
**Status:** fixed: requires human verification. The fitcheck passes no custom
allocator, so the custom-allocator path is compiled but not exercised by the
gate; the alignment arithmetic is the standard over-allocate-and-align pattern.

### IN-02: `lf_get_profile` ignores the caller-declared output `struct_size`

**Files modified:** `hosts/libfuturo/libfuturo_adapter.c`, `hosts/libfuturo/fitcheck.c`
**Commits:** `6947108`, `6de048f`
**Applied fix:** `lf_get_profile` now returns `LF_INVALID_ARGUMENT` when
`out->struct_size != sizeof(lf_profile)`, matching the other request-struct
checks. The fitcheck initializes `profile.struct_size = sizeof profile` before
the call, and the contract mode checks that a zero `struct_size` is refused and
a correct one succeeds.
**Status:** fixed (contract control `profile_struct_size=refused`).

### IN-03: No stage builds or runs the adapter under ASan/UBSan

**Files modified:** `scripts/check`
**Commit:** `1294d9f`
**Applied fix:** Added `libfuturo_sanitize_smoke` to `stage_sanitizers`,
mirroring `libretro_sanitize_smoke`: it builds `libfuturo_fitcheck` with
`pa_sanitize_build` and runs `--check-contract` under `env -i`, failing closed
if the run exits nonzero or prints no `LF_CONTRACT ok` line. This exercises the
content copy, the DSVR parser, the sink handling and the span preflight under
ASan and UBSan.
**Status:** fixed (stage `sanitizers` passes with the new smoke).

### IN-05: `--frames` accepts negative or oversized values

**Files modified:** `hosts/libfuturo/fitcheck.c`
**Commit:** `6de048f`
**Applied fix:** `--frames` is parsed with an `endptr`, a leading `-` and empty
values are rejected, trailing text is rejected, and any value other than the
fixed 60-frame contract exits 2. An unsupported count can no longer exit 0 with
a log the gate checker rejects.
**Status:** fixed (verified directly: `12abc`, `-1`, and `10` exit 2; `60` exits 0).

### IN-07: The fitcheck's out-of-memory path leaks the sink buffers

**Files modified:** `hosts/libfuturo/fitcheck.c`
**Commit:** `6de048f`
**Applied fix:** The out-of-memory branch now calls `lf_direct_release(&direct)`
before `free(rom)` and the return, so the sink that did allocate is freed
(`lf_direct_release` frees NULL safely).
**Status:** fixed.

### IN-09: `PROVENANCE.md` records an absolute local path

**Files modified:** `PROVENANCE.md`
**Commit:** `1d5f947`
**Applied fix:** PROV-0002 `source-url` is now
`local clone of libfuturo (no remotes, unpushed; read 2026-12-09)`; the pinned
commit remains in `upstream-ref: f13f3a8`.
**Status:** fixed.

## Verification

| Command | Result |
|---------|--------|
| `sh scripts/check --stage libfuturo` | `CHECK libfuturo PASS` |
| `sh scripts/check --stage libfuturo-negatives` | `CHECK libfuturo-negatives PASS` (`controls=9`) |
| `sh scripts/libfuturo-check --sample` | exit 0 |
| `sh scripts/check --stage provenance` | `CHECK provenance PASS` |
| `sh scripts/check --stage docs-claims` | `CHECK docs-claims PASS` |
| `sh scripts/check --stage sanitizers` | `CHECK sanitizers PASS` (includes the new libfuturo ASan/UBSan smoke) |
| `libfuturo_fitcheck --check-contract` | `LF_CONTRACT ok ... huge_stride=refused ... valid_advance=1` |
| `--frames 12abc / -1 / 10` | exit 2 each; `--frames 60` exit 0 |

No new dependency, no core API change, and no adoption or compatibility claim
was added. The gate stays fail-closed and the 60-frame contract is unchanged.

---

_Fixed: 2026-12-10T06:47:04Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
