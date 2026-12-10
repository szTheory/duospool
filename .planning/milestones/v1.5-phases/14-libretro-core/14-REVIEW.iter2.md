---
phase: 14-libretro-core
reviewed: 2026-12-10T02:52:34Z
depth: standard
files_reviewed: 12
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
  - scripts/check
  - scripts/libretro-check
  - tests/gate/libretro/source-mutation.rule
findings:
  critical: 0
  warning: 3
  info: 7
  total: 10
  necessity: 0
status: issues_found
---

# Phase 14: Code Review Report

**Reviewed:** 2026-12-10T02:52:34Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Summary

The libretro adapter is a thin, well-structured host layer over the public C API. The DSVR parser validates version, record size, `active_w`, the record bounds and the reserved word before any payload read; the frame boundary + carry slicing is consistent with the documented `+1` fold rule; the XRGB8888 and PCM conversions are integer-only; the harness resolves all 25 entry points and exercises load/run/unload/deinit, reset, input and the contract refusals; and the gate stage is genuinely fail-closed (marker inventory, exact counts, cross-checks, and a compiled source mutation that fails on `reason=geometry`). The vendored `libretro.h` hash and size in `PROVENANCE.md` match the checked-in file (`4abe7890…`, 384,355 bytes), and no new dependency is added.

No crash, out-of-bounds read, or data-loss defect was found in the reviewed code. The findings below are one real input-mapping correctness bug, one lifecycle state-consistency defect, a sanitizer-coverage gap, and several maintainability/quality items.

**Necessity:** no necessity finding is recorded (`necessity: 0`). The DSVR record and sink-counter validation, and the load-refusal checks, are deliberate defense-in-depth on the adapter's documented binary/API contract (threat T-14-04) and on frontend-owned memory, not guards against a state the stack rules out. The redundant-looking `bytes <= capacity` / `count <= capacity` checks are cheap contract checks at a module boundary, and removing them is a scope decision rather than a defect.

## Warnings

### WR-01: Contradictory D-pad directions make the core refuse the whole pad mask

**File:** `hosts/libretro/libretro.c:285-331` (mask build 305-316, push 320-331)
**Issue:** `ds_poll_input` copies the eight libretro joypad bits straight into the r1 mask. The core refuses any mask that presses UP and DOWN together (`0x50`) or LEFT and RIGHT together (`0xA0`) with `input.bits` (`src/core/io.c:114`, `src/core/input_refusals.def:13`). Libretro joypad bits are independent, so a frontend can legitimately report both (keyboard, analog stick, a controller hat). When it does, `duospool_input_push` returns a refusal, `g.last_mask`/`g.have_last_mask` are not updated, and the whole mask — including any valid button in it — is dropped. Because the adapter keeps retrying the same refused mask, a button held from the previous accepted mask stays held in the core after the user releases it, and a newly pressed valid button is never registered while the contradictory pair is held.
**Fix:** Sanitize the mask into a state the core accepts before pushing (and cover it in the input probe):

```c
/* the core refuses opposite directions; resolve each pair before the push */
if ((mask & 0x50u) == 0x50u) mask &= ~0x50u;
if ((mask & 0xA0u) == 0xA0u) mask &= ~0xA0u;
```

Add a harness case that holds UP+DOWN+B for one frame and asserts the pushed mask is `0x01` (or the chosen resolution), so the regression is gated.

### WR-02: A failed reset leaves the singleton's frame state stale

**File:** `hosts/libretro/libretro.c:441-453`
**Issue:** `retro_reset` returns early if `ds_boot_machine()` or `ds_skip_boot_frame()` fails, without touching `g.frame_index`, `g.machine_time` or `g.carry_len`. The machine has nonetheless been re-booted (and possibly advanced to `FRAME_MCLK + 1` by the failed skip). The next `retro_run` then computes `boundary = (stale_frame_index + 1) * FRAME_MCLK` and runs the fresh machine forward by that many frames in one call: the 1 MiB video sink overflows (`lost != 0`), `video_ok` is false (one black frame), the PCM sink overflows, and audio is lost for that frame. The frame index only resynchronises after that one oversized call. The load path is fail-closed; the reset path is not.
**Fix:** On any reset failure, either fail closed (release and clear `g.loaded`, so the frontend must reload) or restore a consistent state before returning:

```c
if (!ds_boot_machine() || !ds_skip_boot_frame()) {
    g.frame_index = 0u;
    g.machine_time = 0u;
    g.carry_len = 0u;
    return;
}
```

### WR-03: The new adapter and harness are never built or run under the sanitizers

**File:** `CMakePresets.json:28-36`, `CMakeLists.txt:273-276`
**Issue:** `DUOSPOOL_BUILD_LIBRETRO` is set only in the `gate` preset. The `sanitize` preset (ASan/UBSan, no recover) leaves it OFF, and `stage_sanitizers` builds only the sanitize preset. The phase adds a new binary-format parser (`ds_record_valid`/`ds_present_record`), a content copy bounded by a hardcoded cap, and pointer-heavy harness code, and none of it is exercised under a sanitizer. The gate's own evidence culture treats sanitizer coverage as a failure class the fast gate should not silently skip.
**Fix:** Add `"DUOSPOOL_BUILD_LIBRETRO": "ON"` to the `sanitize` preset and run the libretro stage (or at least the 60-frame harness) in the sanitize configuration; alternatively add a dedicated sanitize invocation of `libretro_harness` to `stage_sanitizers`.

## Info

### IN-01: `retro_init` discards the singleton without releasing it

**File:** `hosts/libretro/libretro.c:377`
**Issue:** `retro_init` does `memset(&g, 0, sizeof g)`. If a frontend calls `retro_init` again without a preceding `retro_deinit`/`retro_unload_game` (or calls it after a load without unload), the four heap pointers (`machine_mem`, `content`, `video_sink`, `pcm_sink`) are lost. The libretro contract says init is called once, so this is a robustness item rather than a live leak in the gate.
**Fix:** Call `ds_release()` instead of `memset`; it frees the buffers and then clears `g`, which is exactly the desired idempotent reset.

### IN-02: The AV info declares a 4:3 aspect ratio that the claim inventory withholds

**File:** `hosts/libretro/libretro.c:430`
**Issue:** `info->geometry.aspect_ratio = 4.0f / 3.0f;` is a frontend-visible presentation claim. `docs/claim-inventory/pce-hucard-2btn-r1.md:86` (LED-VID-0018) explicitly lists "Withheld: aspect". The research recorded this as flagged assumption A1, so it is deliberate, but it is the only claim in the phase that is not backed by the evidence tier and not reconciled with the ledger. A future Phase 16 claim update must either adopt it or drop it.
**Fix:** Either set `aspect_ratio = 0.0f` (the frontend then uses 256/240, a presentation-only default) or record the 4:3 choice against LED-VID-0018 and in the `.info` description so the withheld aspect is not contradicted.

### IN-03: Dead state and dead code

**Files:** `hosts/libretro/libretro.c:82,89,379-383`; `hosts/libretro/libretro_harness.c:71,231,573,583`
**Issue:** Several values are written but never read:
- `g.can_dupe` is set from `RETRO_ENVIRONMENT_GET_CAN_DUPE` (`libretro.c:82,385-386`) and never used; the core always supplies a frame.
- `ds_audio` (the single-sample callback) is stored (`libretro.c:353-356`) and never used; only the batch callback is called.
- `struct retro_log_callback log` is filled by `GET_LOG_INTERFACE` and then ignored (`libretro.c:379-383`).
- `h.poll_count` is incremented (`libretro_harness.c:231`) and never read (the quiet probe uses `quiet_polls`).
- `null_game` is declared and memset (`libretro_harness.c:573,583`) but the refusal check passes the literal `NULL` (`libretro_harness.c:594`).

**Fix:** Remove the unused state and calls, or use them (for example, log through the retrieved interface, or assert `poll_count == frames` in `run_frames`).

### IN-04: The 1 MiB content cap is duplicated and not tied to the core constant

**Files:** `hosts/libretro/libretro.c:34`, `hosts/libretro/libretro_harness.c:32`
**Issue:** `DS_LIBRETRO_MAX_CONTENT` and `DS_HARNESS_ROM_CAP` both hardcode 1048576, the private `src/core/ds_core.h` `DS_ROM_CAP`. The comment acknowledges the duplication. If the core cap changes, the adapter silently accepts more than the core can boot (a boot refusal) or refuses valid content, and no test fails because the fixture is far below the cap. The harness cap must stay in sync with the adapter cap for the `oversize` refusal check to remain meaningful.
**Fix:** Expose the cap in the public header (it is a host-facing limit), or add a compile-time/CI check that the three values agree; at minimum assert the relationship in a test that reads `ds_core.h`.

### IN-05: `libretro-check` documents exit 2 for a file error but exits 1

**File:** `scripts/libretro-check:16-17,90-91`
**Issue:** The header contract says "1 a marker is missing, duplicated or wrong | 2 a usage or file error", but `fail missing_file` and `fail empty_file` print `LIBRETRO_RESULTS FAIL reason=...` and exit 1. `stage_libretro` distinguishes a checker exit 1 (stage failure) from 2 (harness error); a missing log is reported as a stage failure instead of a harness error. This mirrors `scripts/native-host-check`, so it is a project-wide pattern rather than a new regression.
**Fix:** Use a separate `usage_error`/`file_error` path that exits 2 for the missing/empty file cases, or change the header to document exit 1 for them.

### IN-06: The gate does not verify the `.info` `input_descriptors` claim

**File:** `scripts/check:2740-2745`
**Issue:** `stage_libretro` asserts only `savestate = "false"`, `core_options = "false"` and `needs_fullpath = "false"`. The `.info` also advertises `input_descriptors = "true"`, `memory_descriptors = "false"` and `libretro_saves = "false"`. The harness's `LIBRETRO_INPUT_DESCRIPTORS ok count=8` proves the core calls `SET_INPUT_DESCRIPTORS`, but the advertised line itself is ungated: a future edit to `input_descriptors = "false"` would pass the stage.
**Fix:** Add `'input_descriptors = "true"'` (and optionally the other no-feature lines) to the `lr_info_line` loop so the advertised contract is checked exactly.

### IN-07: The shipped module always exports the harness-only diagnostic

**File:** `hosts/libretro/libretro.c:21-26,336-339`
**Issue:** `duospool_libretro_last_input_mask` is compiled with default visibility in every build, including a release module. The file comment says "the module hides every symbol", but the archive's nine `duospool_*` functions also keep default visibility (from `DUOSPOOL_API`), so the module exports both the diagnostic and the public API. This is harmless for the gate but is extra exported surface and an inaccurate comment for a shipped core.
**Fix:** Guard the diagnostic with a build definition used only by the gate (for example `#ifdef DS_LIBRETRO_HARNESS`), or state in the comment which symbols are intentionally exported.

---

_Reviewed: 2026-12-10T02:52:34Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
