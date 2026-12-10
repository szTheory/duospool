---
phase: 14-libretro-core
plan: 02
subsystem: host-adapter
tags: [libretro, dsvr, frame-slicing, xrgb8888, pcm, s16, sha256, carry-over]

# Dependency graph
requires:
  - phase: 14-libretro-core
    plan: 01
    provides: the loadable module, singleton state, carry-over slicing, and the DSVR-to-XRGB8888 path
provides:
  - validated DSVR v1 record parsing with a black-frame fallback that never reads past the sink
  - a boot-frame skip so every retro_run advances exactly one complete 263-line frame
  - 60-frame, two-cycle harness run with per-frame non-black markers and equal per-cycle frame digests
  - integer PCM-to-s16 interleaved stereo through one audio batch call per run, with equal per-cycle audio digests
affects: [14-03, 14-04]

# Actuals (#2632). The plan carried no estimate; tokens are chars/4 over the realized diff.
actuals:
  tokens: 6317
  tasks: 2
  commits: 2
  plan_head_before: 0d870a4728e28d0aaf53865987d68b2eefd55535
  plan_head_after: 92bf1b682c6708d17d438bc01434e4c014bdb0be

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "DSVR v1 validation before any payload read: version 1, rec_bytes == 64 + 8-rounded 4*active_w, reserved zero, record inside the sink, active_w <= 682"
    - "A silent boot-frame advance at load/reset that carries frame 1 line 0 so every retro_run is one complete frame"
    - "Integer unipolar PCM map (sample * 32767) / 6094848 into a fixed int16_t[2*2048] buffer, one batch call per run"

key-files:
  created: []
  modified:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c

key-decisions:
  - "The boot frame (DSVR frame 0) is skipped by one silent run to 358995+1 at load/reset; frame 1 line 0 becomes the first carry, so every retro_run consumes exactly one frame of machine time and emits one frame of audio"
  - "A malformed or lost DSVR record presents an all-black frame rather than reading past the sink; the harness then fails on nonblack, so a parser fault is never a silent out-of-bounds read"
  - "The s16 map is unipolar with no core-side high-pass or floating point; DC removal stays with the frontend"

patterns-established:
  - "Per-cycle SHA-256 digests over the concatenated frame bytes and over the raw s16 stream prove repeatability across two load/run/unload cycles"

requirements-completed: [LR-02, LR-03]

coverage:
  - id: D1
    description: "Every retro_run emits one complete 263-line frame; malformed DSVR records present black and never read past the sink"
    requirement: LR-02
    verification:
      - kind: integration
        ref: "libretro_harness --frames 60 --cycles 2: 60 LIBRETRO_FRAME lines, every nonblack=61440; LIBRETRO_FRAME_MIN nonblack=61440"
        status: pass
    human_judgment: false
  - id: D2
    description: "Two cycles produce equal per-cycle frame digests"
    requirement: LR-02
    verification:
      - kind: integration
        ref: "LIBRETRO_CYCLE index=1/2 frame_digest equality (cbc3e2a3...)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Each run delivers one s16 interleaved stereo batch with 1862..1872 frames and equal per-cycle audio digests"
    requirement: LR-03
    verification:
      - kind: integration
        ref: "LIBRETRO_AUDIO ok batches=60 frames=112186 min=1869 max=1870; cycle audio_digest equality (80747e9f...)"
        status: pass
    human_judgment: false

# Metrics
duration: 5 min
completed: 2026-12-10
status: complete
---

# Phase 14 Plan 02: Libretro Frame Contract and PCM Audio Summary

**Carry-over frame slicing hardened with DSVR validation and a boot-frame skip, plus integer PCM to s16 interleaved stereo delivered one batch per run, with equal per-cycle frame and audio digests over 60 frames.**

## Performance

- **Duration:** ~5 min
- **Started:** 2026-12-10T01:34:38Z
- **Completed:** 2026-12-10T01:39:00Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Hardened `retro_run` to validate every DSVR v1 record (version 1, `rec_bytes`, reserved zero, sink bounds, `active_w <= 682`) before touching its payload, with an all-black fallback that never reads past the sink.
- Added a silent boot-frame advance at load/reset: DSVR frame 0 (incomplete, black) is skipped once and its frame 1 line 0 is carried, so every `retro_run` now advances exactly one complete 263-line frame and emits exactly one frame of audio.
- Reworked the harness for `--cycles` (default 2): 60 total frames as two cycles of 30, 60 `LIBRETRO_FRAME` markers all `nonblack=61440`, one `LIBRETRO_FRAME_MIN nonblack=61440`, and two `LIBRETRO_CYCLE` lines with equal frame digests.
- Added the PCM sink and integer conversion: one `audio_batch_cb` call per run, per-run frame counts 1869/1870, 60 batches over two cycles, and equal per-cycle audio digests.
- Verified the pre-existing contract mode still passes (`LIBRETRO_REFUSAL`, `LIBRETRO_REGION`).

## Task Commits

Each task was committed atomically:

1. **Task 1: Boundary plus carry-over frame slicing and deterministic frame assembly** - `96dd32f` (feat)
2. **Task 2: PCM to s16 interleaved stereo through the batch audio callback** - `92bf1b6` (feat)

**Plan metadata:** see the final docs commit (SUMMARY, STATE, ROADMAP).

## Files Created/Modified

- `hosts/libretro/libretro.c` - `ds_record_valid`, raw-width-correct `ds_present_record`, `ds_skip_boot_frame`, two-sink `retro_run`, and integer `ds_pcm_s16`.
- `hosts/libretro/libretro_harness.c` - `--cycles`, per-frame non-black markers, per-cycle frame/audio SHA-256 digests, and the `LIBRETRO_FRAMES`/`LIBRETRO_FRAME_MIN`/`LIBRETRO_AUDIO`/`LIBRETRO_CYCLE` markers.

## Decisions Made

- **Boot-frame skip preserves 14-01's deviation and fixes the audio cadence.** 14-01 set `frame_index = 1` so the first `retro_run` presents DSVR frame 1, but that first call ran from machine time 0 to `2*358995+1`, consuming two frames of machine time. That would have made the first audio batch ~3740 frames. The plan's action says to start at `frame_index = 0`; the orchestrator directed that 14-01's `frame_index = 1` behaviour be preserved. The reconciliation is a single silent `duospool_run` to `358995+1` at load/reset that discards frame 0 and carries frame 1 line 0; every `retro_run` afterwards consumes one frame. The frame contract is now 60 total frames, 30 per cycle, every frame `nonblack=61440`.
- **Record validation is fail-closed to black.** A malformed record sets `video_ok = 0`, zeroes the surface, and still calls the video callback; the harness then reports `nonblack=0` and fails. This satisfies T-14-04 without an out-of-bounds read.
- **PCM stays integer-only.** The unipolar map `(sample * 32767) / 6094848` uses `uint64_t` arithmetic into a fixed `int16_t[2*2048]` buffer; no high-pass, no floating point. This satisfies T-14-05 and the "no float/double token" guard.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The plan's float/double guard caught two comments, one pre-existing**
- **Found during:** Task 2 verify
- **Issue:** The Task 2 guard `grep -v "^#" ... | grep -cE "(float|double)"` matches the literal words in C comments. `libretro.c` line 7 (from 14-01) said "holds no float in machine behaviour" and the new PCM comment said "no float and no high-pass".
- **Fix:** Reworded both comments to "keeps machine behaviour integer-only" and "DC removal and the high-pass stay with the frontend (integer-only here)". No code change.
- **Files modified:** `hosts/libretro/libretro.c`
- **Verification:** The guard count is 0; the Task 2 verify passes.
- **Committed in:** `92bf1b6` (Task 2 commit)

**2. [Rule 3 - Blocking] Boot frame consumed two frames of machine time, breaking the audio cadence**
- **Found during:** Task 2 design (before the first audio run)
- **Issue:** With `frame_index = 1` and `boundary = (frame_index+1)*358995`, the first `retro_run` ran from 0 to 717991 — two frames — so its PCM batch would have been ~3740 frames, outside 1862..1872.
- **Fix:** Added `ds_skip_boot_frame`, a silent one-frame advance at load/reset that carries frame 1 line 0. Every subsequent run is one frame. The presented frames and digests are unchanged from 14-01.
- **Files modified:** `hosts/libretro/libretro.c`
- **Verification:** 60 batches, min=1869, max=1870; 60 frames all `nonblack=61440`; equal per-cycle digests.
- **Committed in:** `96dd32f` (Task 1 commit)

---

**Total deviations:** 2 auto-fixed (2 blocking)
**Impact on plan:** Both are forced by measured behaviour and the plan's own verification guards. No scope creep; no core API change.

## Issues Encountered

- None beyond the two deviations above. The first audio run matched the predicted cadence (112186 frames over 60 batches, 1869/1870 per run) on the first build.

## User Setup Required

None - no external service configuration required. No package manager ran; no new dependency was added.

## Known Stubs

None. The save-state entry points remain intentional fixed stubs (`serialize_size` 0, serialize/unserialize false) required by LR-05, not placeholders.

## Threat Flags

None. The DSVR parser (T-14-04) and PCM conversion (T-14-05) mitigations are implemented as planned; no new trust-boundary surface was introduced.

## Next Phase Readiness

- Ready for plan 14-03: reset re-boot, unload/deinit, and the two-cycle lifecycle with a fresh load per cycle. The harness already runs two load/run/unload cycles; 14-03 adds deinit between them and reset digest checks.
- Ready for plan 14-04: the `libretro`/`libretro-negatives` gate stages can consume the `LIBRETRO_FRAME`, `LIBRETRO_FRAME_MIN`, `LIBRETRO_CYCLE`, `LIBRETRO_AUDIO`, `LIBRETRO_FRAMES`, and `LIBRETRO_RESULT` markers.

---
*Phase: 14-libretro-core*
*Completed: 2026-12-10*

## Self-Check: PASSED

Both modified artifacts exist and both task commits (`96dd32f`, `92bf1b6`) are ancestors of HEAD.
