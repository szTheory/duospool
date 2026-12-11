---
phase: 261210-txp
plan: 01
subsystem: hosts
tags: [libretro, diagnostics, logging, black-screen, gate]
status: complete
requires:
  - phase: v1.5
    provides: libretro adapter, headless harness, libretro-check marker inventory
provides:
  - failed-run and black-screen one-shot lines at RETRO_LOG_ERROR (survive an Error log level)
  - first-frame and frame-60 status lines naming nonblack, max_nonblack, records, bytes, machine time, status, reason and video presence
  - one-shot ERROR lines for adapter-rejected video records (bounds, malformed, out-of-range display index)
  - harness first-frame assertion and a new required gate marker
affects:
  - hosts/libretro
  - scripts
tech-stack:
  added: []
  patterns:
    - host diagnostics at RETRO_LOG_ERROR for signals a log-level filter must not suppress
    - harness asserts an adapter log line through the frontend log callback
key-files:
  created: []
  modified:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c
    - scripts/libretro-check
key-decisions:
  - "The failed-run and black-screen one-shot lines move from RETRO_LOG_WARN to RETRO_LOG_ERROR so an Error-level frontend cannot suppress them"
  - "The first-frame and frame-60 lines choose ERROR when the current (or best) frame is black, INFO otherwise, and never carry a path, repo root, HOME or TMPDIR"
  - "The active_k record-skip line fires only for a display index past the surface; the documented 0xFFFF non-display sentinel stays silent (Rule 1 deviation)"
metrics:
  duration: "~25 min"
  completed: "2026-12-10"
  tasks: 3
  commits: 1
  files: 3
  plan_head_before: d256c14d8f037616f6325264bdb50de12bb8afcc
  plan_head_after: 722e3f706201c2b04bb65c969bf96822351bf7a9
actuals:
  tokens: 2344
  tasks: 3
  commits: 1
---

# Quick Task 261210-txp: Reliable libretro black-screen diagnostics Summary

Raised the libretro failed-run and black-screen diagnostics to RETRO_LOG_ERROR and added first-frame, frame-60 and record-rejection status lines that name the real video state, with a harness assertion and a new required gate marker.

## Objective

The v1.5-preview.2 Deck retest showed Bonk's Adventure presenting an all-black frame with neither `duospool: black screen` nor `duospool: run failed` in the RetroArch log, because both were RETRO_LOG_WARN while the visible Dead Moon refusal was RETRO_LOG_ERROR. This host-boundary change makes a silent black screen always leave a line that survives an Error log level and states the real video state. No core, fixture, DSVR format, palette, profile, ledger or evidence-tier change.

## What Was Done

### Task 1: Unsuppressable diagnostics naming the video state

- `hosts/libretro/libretro.c`: added five one-shot flags (`first_frame_logged`, `frame60_logged`, `skip_active_k_logged`, `skip_bounds_logged`, `malformed_record_logged`) reset in both `retro_reset` and `retro_load_game`.
- The failed-run and black-screen lines are now `RETRO_LOG_ERROR`, text unchanged.
- Immediately after the `g.frames_run++` increment: a `duospool: first frame frame=... nonblack=... records=... bytes=... time=... status=... reason=... video=...` line at frames_run 1 (ERROR when nonblack is 0, else INFO) and a `duospool: frame 60 ...` line at frames_run 60 carrying `max_nonblack` too (ERROR when the current frame or the running maximum is black).
- `ds_present_record` logs a rejected record once each: `reason=bounds` (now also covering `raw_w == 0`) and `reason=active_k` (a display index past the surface). The `retro_run` video loop logs `duospool: video record malformed offset=... record_bytes=... sink_bytes=...` once before it presents black.
- Every existing diagnostic and marker is preserved.

### Task 2: Harness and gate assertion

- `hosts/libretro/libretro_harness.c`: `struct harness` gained `first_frame_logged`; `harness_log` sets it on a `duospool: first frame` line; `check_input` clears it before load and, after the first three neutral frames, prints `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` or fails with `reason=first_frame_log`.
- `scripts/libretro-check`: the exact marker is a required line (must appear once) and is echoed by `--sample`.

### Task 3: Verification only

- `sh scripts/check --stage libretro` exit 0.
- Full `sh scripts/check` exit 0, all 75 stages PASS (including libretro, libretro-negatives, libfuturo, libfuturo-negatives and native-host).
- `build/gate/libretro.out` carries `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` exactly once, the boot-refusal `LIBRETRO_DIAGNOSTIC` line exactly once, and no repository, scratch HOME or TMPDIR path.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] The active_k skip line fired on the documented non-display sentinel**
- **Found during:** Task 3, inspecting `build/gate/libretro.out` after the first green full gate.
- **Issue:** The plan's action text logs in the whole `active_k == 0xFFFFu || active_k >= DS_LIBRETRO_HEIGHT` branch. `0xFFFF` is the normal "non-display line" of every DSVR frame (`src/core/vid.c`), so a healthy load logged `duospool: video record skipped reason=active_k active_k=65535` at ERROR once per load/reset/cycle. That is a spurious Error-level line on every healthy session, and it dilutes the real black-screen signal the task exists to make trustworthy.
- **Fix:** The log now fires only when `active_k != 0xFFFFu` (a genuinely out-of-range display index); the sentinel is skipped silently. The line's format and one-shot guard are unchanged, and the must-have ("a skipped or malformed video record once each at ERROR, naming the record fields") still holds.
- **Files modified:** `hosts/libretro/libretro.c`
- **Verification:** `sh scripts/check --stage libretro` exit 0; `build/gate/libretro.out` has zero `duospool: video record` lines on the healthy fixture; full `sh scripts/check` exit 0.
- **Committed in:** 722e3f7 (amended into the single task commit).

---

**Total deviations:** 1 auto-fixed (1 bug)
**Impact on plan:** The fix narrows one log call to keep the new diagnostics free of false ERROR lines; no scope change.

## Known Stubs

None.

## Threat Flags

None. The new lines log only status names, numbers, record fields, sizes, frame index and machine time; the gate's path-leak grep over `build/gate/libretro.out` found no repository, scratch HOME or TMPDIR path (T-TXP-01).

## Issues Encountered

- The gate's main run is 60 frames over 2 cycles (30 runs per load), so the frame-60 status line does not fire inside the gate. It is exercised by any frontend or harness run of 60+ frames on one load; the first-frame line is gate-asserted. The plan did not ask to change the gate's frame split, so it was left unchanged.

## Verification

- `sh scripts/check --stage libretro` exit 0 (run twice, before and after the deviation fix).
- Full `sh scripts/check` exit 0 (75 stages), run twice; the second run is on the amended commit.
- Observed lines in `build/gate/libretro.out`: `duospool: first frame frame=2 nonblack=61440 records=263 bytes=262592 time=717999 status=0 reason=1 video=present`; `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1` once.

## Commits

- `722e3f7` fix(261210-txp): make libretro black-screen diagnostics unsuppressable

## Self-Check: PASSED
