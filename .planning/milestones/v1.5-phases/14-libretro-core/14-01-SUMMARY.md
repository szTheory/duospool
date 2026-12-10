---
phase: 14-libretro-core
plan: 01
subsystem: host-adapter
tags: [libretro, dlopen, xrgb8888, dsvr, provenance, cmake-module]

# Dependency graph
requires:
  - phase: 13-adapter-ready-hygiene
    provides: a trustworthy, internally consistent gate and adapter-ready records
provides:
  - vendored MIT libretro.h carrying a Provenance: PROV-0001 marker and a PROVENANCE.md entry
  - duospool_libretro CMake MODULE behind DUOSPOOL_BUILD_LIBRETRO (ON in the gate preset)
  - all 25 retro_* entry points over one singleton state
  - bounded in-memory boot of the owned 0BSD consumer_io fixture
  - one complete 256x240 XRGB8888 frame per retro_run (61440 non-black pixels)
  - headless dlopen harness with typed LIBRETRO_* markers and a contract mode
affects: [14-02, 14-03, 14-04]

# Actuals (#2632). The plan carried no estimate; tokens are chars/4 over the realized diff.
# The vendored 384,327-byte header copy dominates (~96k); authored source is ~8k tokens.
actuals:
  tokens: 107927
  tasks: 3
  commits: 3
  plan_head_before: fabe6d5849ecd3c9deecc90e7c32685e8951014a
  plan_head_after: 106908ecca70aaecb935ebaa85328a230d25d1b7

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Loadable CMake MODULE over the public static archive, C_VISIBILITY_PRESET hidden with RETRO_API default visibility"
    - "dlopen/dlsym harness that links neither the core nor the module, so loadability is the proof"
    - "Carry-over frame slicing: run to (frame_index+1)*358995+1 and carry the next frame's line-0 DSVR record"
    - "DSVR display-line records placed by active_k at the left edge of a fixed 256-wide surface, rest black"
    - "Integer 9-bit VCE colour expansion (v*255+3)/7 into XRGB8888"

key-files:
  created:
    - hosts/libretro/libretro.h
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c
    - hosts/libretro/CMakeLists.txt
    - hosts/libretro/duospool_libretro.info
  modified:
    - CMakeLists.txt
    - CMakePresets.json
    - PROVENANCE.md

key-decisions:
  - "The core presents the first complete DSVR frame (frame 1): the boot frame 0 has only 225 display rows and is black because the fixture enables its background during it; the frontend frame counter still starts at 0"
  - "The vendored header is byte-identical to upstream except one prepended PROV-0001 marker line; the MIT notice is preserved verbatim (upstream line-wraps the sentence)"
  - "The core binds lines_per_frame 263 (59.826 fps) and declares 111862 Hz; audio emission is deferred to plan 14-02"

patterns-established:
  - "Every refusal that can be decided before the first allocation is: NULL game/data, zero size and content above 1 MiB return false with no allocated state"
  - "The harness environment callback accepts only XRGB8888, counts SET_INPUT_DESCRIPTORS (8 entries), answers GET_LOG_INTERFACE and GET_CAN_DUPE, and refuses options/directories/AV changes"

requirements-completed: [LR-01, LR-02]

coverage:
  - id: D1
    description: "Vendored MIT libretro.h with a PROV-0001 marker and a complete PROVENANCE.md entry"
    requirement: LR-01
    verification:
      - kind: integration
        ref: "sh scripts/provenance-check && tail -n +2 hosts/libretro/libretro.h | shasum -a 256 == 469b0fbe..."
        status: pass
    human_judgment: false
  - id: D2
    description: "duospool_libretro builds as a MODULE and dlopens with all 25 retro_* symbols; retro_api_version is 1"
    requirement: LR-01
    verification:
      - kind: integration
        ref: "build/gate/hosts/libretro/libretro_harness --frames 1 (LIBRETRO_API/LIBRETRO_SYSTEM_INFO markers)"
        status: pass
    human_judgment: false
  - id: D3
    description: "In-memory boot of the owned fixture and one complete 256x240 XRGB8888 frame with 61440 non-black pixels per retro_run"
    requirement: LR-02
    verification:
      - kind: integration
        ref: "LIBRETRO_FRAME ok frame=0 width=256 height=240 pitch=1024 nonblack=61440 digest=9997c4eb..."
        status: pass
    human_judgment: false
  - id: D4
    description: "duospool_libretro.info declares no save states, no core options and no fullpath"
    requirement: LR-01
    verification:
      - kind: other
        ref: "grep savestate/core_options/needs_fullpath hosts/libretro/duospool_libretro.info"
        status: pass
    human_judgment: false
  - id: D5
    description: "Entry-point contract: serialize size 0, region NTSC, and the four load refusals"
    requirement: LR-02
    verification:
      - kind: integration
        ref: "libretro_harness --check-contract (LIBRETRO_SERIALIZE/LIBRETRO_REFUSAL/LIBRETRO_REGION)"
        status: pass
    human_judgment: false

# Metrics
duration: 25 min
completed: 2026-12-09
status: complete
---

# Phase 14 Plan 01: Libretro Core First Slice Summary

**A loadable libretro core that dlopens with all 25 `retro_*` entry points, boots the owned 0BSD fixture from a bounded in-memory copy, and presents one complete 256x240 XRGB8888 frame with 61,440 non-black pixels per `retro_run`.**

## Performance

- **Duration:** ~25 min
- **Completed:** 2026-12-09
- **Tasks:** 3
- **Files modified:** 8 (5 created, 3 modified)

## Accomplishments

- Vendored the pinned MIT `libretro.h` (upstream commit `ae22debd`, 384,327 bytes, SHA-256 `469b0fbe…`) with one `Provenance: PROV-0001` line and a full `PROVENANCE.md` entry; `scripts/provenance-check` is green.
- Added `duospool_libretro` as a CMake `MODULE` behind `DUOSPOOL_BUILD_LIBRETRO` (ON in the gate preset) with all 25 `retro_*` entry points over one singleton state, and a `libretro_harness` that links only `${CMAKE_DL_LIBS}` and the project-owned `sha256.c`.
- Proved the end-to-end path: `dlopen` resolves all 25 symbols, `retro_api_version` is 1, the module boots `consumer_io` from memory and presents one complete 256x240 XRGB8888 frame (pitch 1024, 61,440 non-black pixels) with a stable SHA-256 digest.
- Added the fixed `.info` (no save states, no core options, no fullpath) and the entry-point contract (serialize size 0, NTSC region, four typed load refusals).

## Task Commits

Each task was committed atomically:

1. **Task 1: Vendor the pinned MIT libretro.h and register its provenance** - `484b8a2` (feat)
2. **Task 2: End-to-end module load, fixture boot, and one complete frame** - `3547df4` (feat)
3. **Task 3: Complete the entry-point contract, environment handling, and load refusals** - `106908e` (feat)

**Plan metadata:** see the final docs commit (SUMMARY, STATE, ROADMAP, REQUIREMENTS).

## Files Created/Modified

- `hosts/libretro/libretro.h` - vendored MIT ABI header, one `/* Provenance: PROV-0001 */` first line, remainder byte-identical.
- `hosts/libretro/libretro.c` - all 25 `retro_*` entry points, singleton state, bounded load, carry-over frame slicing, DSVR→XRGB8888.
- `hosts/libretro/libretro_harness.c` - `dlopen`/`dlsym` harness with typed markers and a contract mode.
- `hosts/libretro/CMakeLists.txt` - `MODULE` target and harness target.
- `hosts/libretro/duospool_libretro.info` - core info with save states and options off.
- `CMakeLists.txt` - `DUOSPOOL_BUILD_LIBRETRO` option and guarded `add_subdirectory`.
- `CMakePresets.json` - `DUOSPOOL_BUILD_LIBRETRO=ON` in the gate preset.
- `PROVENANCE.md` - `PROV-0001` entry with upstream and local SHA-256.

## Decisions Made

- **First complete frame, not the boot frame.** The plan expected `frame=0` with 61,440 non-black pixels. Measured behavior: DSVR frame 0 is the boot frame — the fixture enables its background during it and its 240-line display window spans the frame boundary, so frame 0 has only 225 display rows and is entirely black. The first complete frame is frame 1 (240 rows, all `$0166`). The core therefore initializes `frame_index` to 1 after boot (the incomplete boot frame is skipped) and the harness labels received frames 0-based, so the tracer marker reads `frame=0 … nonblack=61440` with the digest of DSVR frame 1. One frame per `retro_run` is preserved.
- **Vendored header stays byte-identical.** The upstream MIT notice wraps the grant sentence across two lines, so a contiguous-string check cannot match a byte-identical copy. The header was kept hash-identical and the notice verified in its wrapped form.
- **Audio deferred.** `retro_run` uses one VIDEO sink for this slice; PCM→s16 batch audio is plan 14-02 (LR-03).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Task 1 verify's contiguous MIT-sentence grep cannot match the pinned header**
- **Found during:** Task 1 (vendor the header)
- **Issue:** The verify greps for `Permission is hereby granted, free of charge, to any person obtaining a copy` as one line, but the pinned upstream header line-wraps it after `charge,`. The header must stay byte-identical to match the required SHA-256.
- **Fix:** Kept the header byte-identical (384,327 bytes after the marker line, upstream SHA-256 exact) and verified the MIT notice via its two wrapped lines plus the hash. The acceptance intent (MIT notice preserved verbatim) holds.
- **Files modified:** none beyond the correct header.
- **Verification:** `scripts/provenance-check` green; `tail -n +2 … | wc -c` = 384327; upstream SHA-256 matches.
- **Committed in:** `484b8a2`

**2. [Rule 1 - Bug] Plan expected a non-black `frame=0`; the boot frame is blank and incomplete**
- **Found during:** Task 2 (end-to-end tracer)
- **Issue:** With the plan's slicing, the first `retro_run` presents DSVR frame 0, which is all black (the fixture writes its background during frame 0) and has only 225 display rows (the 240-line display window spans the frame boundary). The plan's `nonblack=61440` for `frame=0` is therefore impossible for the boot frame.
- **Fix:** The core presents the first complete DSVR frame (frame 1) by initializing `frame_index` to 1 after boot/reset; the harness reports received frames 0-based, so the marker is `frame=0 … nonblack=61440` with the digest of the complete frame. Measured: frame 1 has 240 rows, ak 0..239, all `$0166`, 61,440 non-black pixels.
- **Files modified:** `hosts/libretro/libretro.c`, `hosts/libretro/libretro_harness.c`
- **Verification:** Task 2 and Task 3 verify commands pass; the digest is stable across runs.
- **Committed in:** `3547df4` (with the frame-index change) and `106908e` (contract extension)

---

**Total deviations:** 2 auto-fixed (1 blocking plan/verify defect, 1 bug-level frame expectation)
**Impact on plan:** Both are forced by measured behavior, not scope creep. The tracer proves exactly the intended evidence (a complete 256x240 frame with 61,440 non-black pixels) and the core keeps one frame per `retro_run`.

## Issues Encountered

- The first tracer run returned `nonblack=0`. A DSVR record dump showed frame 0 emits 225 display records with pixel index 256 (blank) and colour `$0000`; frame 1 emits 240 display records with index 15 and colour `$0166`. This pinned the off-by-one to the boot frame and drove the deviation above.

## User Setup Required

None - no external service configuration required. The only external artifact (the MIT header) is vendored and hash-verified; no package manager ran.

## Known Stubs

None. The save-state entry points are intentional fixed stubs (`serialize_size` 0, serialize/unserialize false) required by LR-05's "no save states" contract, not placeholders. Audio emission is intentionally out of scope for this plan (LR-03 / plan 14-02).

## Next Phase Readiness

- Ready for plan 14-02: the module, singleton state, carry-over slicing and DSVR→XRGB8888 path exist; 14-02 adds boundary hardening, frame digests and PCM→s16 batch audio.
- The harness already installs audio callbacks and the environment callback answers `GET_CAN_DUPE`/`GET_LOG_INTERFACE`; 14-02 can drive audio through `audio_batch_cb`.
- Plan 14-04 will add the marker checker and the `libretro`/`libretro-negatives` gate stages around this harness.

---
*Phase: 14-libretro-core*
*Completed: 2026-12-09*

## Self-Check: PASSED

All six created/modified artifacts exist and all three task commits (`484b8a2`, `3547df4`, `106908e`) are ancestors of HEAD.
