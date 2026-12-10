---
phase: 15-libfuturo-adapter-fit
plan: 01
subsystem: host-adapter
tags: [libfuturo, c, cmake, dsvr, rgb24, pcm, s16, sha256, provenance, e0]

# Dependency graph
requires:
  - phase: 14-libretro-core
    provides: the DSVR frame-slicing, RGB24 colour rule, PCM-to-S16 map and boot-frame skip proven in hosts/libretro
provides:
  - hosts/libfuturo/libfuturo.h vendored from the pinned LibFuturo contract f13f3a8 (PROV-0002)
  - a static duospool_libfuturo adapter implementing the 12 pinned lf_* functions over the public DuoSpool API
  - a libfuturo_fitcheck harness proving one adapter frame and audio batch equal an independent direct duospool_* run
affects: [15-libfuturo-adapter-fit, 16+]

actuals:
  tokens: 19770
  tasks: 3
  commits: 3
  plan_head_before: a53453cb4a889d46804ef00c37af5111f1416e56
  plan_head_after: 5044868fab0e1dd554afe2cbf883bf1679455eba

tech-stack:
  added: []
  patterns:
    - per-instance adapter state with no writable global
    - duplicate DSVR/PCM conversion copies per path so a shared bug cannot mask an adapter bug
    - vendored third-party header with a fixed three-line notice and a body hash check

key-files:
  created:
    - hosts/libfuturo/libfuturo.h
    - hosts/libfuturo/ds_libfuturo_limits.h
    - hosts/libfuturo/CMakeLists.txt
    - hosts/libfuturo/libfuturo_adapter.c
    - hosts/libfuturo/fitcheck.c
  modified:
    - CMakeLists.txt
    - CMakePresets.json
    - PROVENANCE.md

key-decisions:
  - "Vendored the exact 16,264-byte upstream header body after a fixed three-line notice; the body hash f02dfea3... is re-checked in the gate."
  - "The adapter keeps every mutable byte in the lf_instance it allocates; the profile and capability tables are static const."
  - "The fit-check keeps independent adapter and direct conversion paths; no conversion helper is shared."
  - "Media and snapshot operations return LF_UNSUPPORTED; the tracer does not exercise them (LF-02 is a later plan)."

patterns-established:
  - "Host adapter over the public API: include only include/duospool/duospool.h, never a private src/core header."
  - "Frame slicing with a carry-over of the next frame's line-0 record, copied from the phase-14 libretro behavior."
  - "Fixed three-line provenance prepend: marker, Apache-2.0 SPDX, pin pointer; remainder byte-identical to upstream."

requirements-completed: [LF-01, LF-03]

coverage:
  - id: D1
    description: "The pinned LibFuturo header is re-verified and vendored with a complete PROV-0002 provenance entry."
    requirement: LF-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage provenance"
        status: pass
    human_judgment: false
  - id: D2
    description: "A static adapter exports exactly the 12 pinned lf_* functions with no writable data symbol and builds under the gate warning set."
    requirement: LF-01
    verification:
      - kind: integration
        ref: "cmake --build --preset gate --target duospool_libfuturo libfuturo_fitcheck"
        status: pass
    human_judgment: false
  - id: D3
    description: "The fit-check proves one adapter RGB24 frame and S16 audio batch equal an independent direct duospool_* run."
    requirement: LF-03
    verification:
      - kind: e2e
        ref: "build/gate/hosts/libfuturo/libfuturo_fitcheck --rom build/gate/fixtures/consumer-io.pce --frames 1"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-12-10
status: complete
---

# Phase 15 Plan 01: LibFuturo Adapter Fit Summary

**Pinned LibFuturo header vendored and a 12-function `lf_*` adapter proven by a one-frame RGB24/S16 fit-check against an independent direct `duospool_*` run.**

## Performance

- **Duration:** 8 min
- **Started:** 2026-12-10T05:32:00Z
- **Completed:** 2026-12-10T05:39:47Z
- **Tasks:** 3
- **Files modified:** 8

## Accomplishments

- Re-verified the local/unpushed pin `f13f3a8` (commit, ancestor of HEAD, no remotes) and both SHA-256 values read-only, then vendored the 16,264-byte Apache-2.0 header body behind a fixed three-line notice; `tail -n +4 | shasum -a 256` reproduces `f02dfea3...`.
- Added `PROV-0002` with all 15 register keys and measured both the upstream and local hashes; `sh scripts/check --stage provenance` prints `CHECK provenance PASS`.
- Added `duospool_libfuturo` (STATIC) and `libfuturo_fitcheck`, behind `DUOSPOOL_BUILD_LIBFUTURO`/`DUOSPOOL_LIBFUTURO_TEST` enabled in the gate and sanitize presets only. The archive exports exactly 12 `lf_*` text symbols and the adapter object has no writable data symbol.
- Implemented the 12 pinned functions with per-instance state, bounded content copy, atomic boot-and-skip load, frame-boundary input quantization, RGB24 presentation, S16 interleaving, and `LF_UNSUPPORTED` media/snapshot operations.
- The fit-check runs the adapter path and an independent direct `duospool_*` path on the same 262,144-byte `consumer_io` fixture and machine time; both per-frame and audio SHA-256 digests match, and the run prints `LF_RESULT ok frames=1 evidence=E0-repeatability-only`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Re-verify the pin, vendor libfuturo.h, register PROV-0002** - `93e54da` (feat)
2. **Task 2: Add the build target and the 12-function adapter** - `87d5ad4` (feat)
3. **Task 3: End-to-end one-frame comparison through the fit-check** - `5044868` (feat)

**Plan metadata:** committed with the SUMMARY/STATE/ROADMAP update.

## Files Created/Modified

- `hosts/libfuturo/libfuturo.h` - vendored pinned LibFuturo header (Apache-2.0, `Provenance: PROV-0002`)
- `hosts/libfuturo/ds_libfuturo_limits.h` - 1,048,576-byte content cap for the host layer
- `hosts/libfuturo/CMakeLists.txt` - static adapter target and fit-check executable behind the two options
- `hosts/libfuturo/libfuturo_adapter.c` - the 12 `lf_*` functions with per-instance state and conversion/refusal behavior
- `hosts/libfuturo/fitcheck.c` - adapter-vs-direct comparison with SHA-256 and typed markers
- `CMakeLists.txt` - `DUOSPOOL_BUILD_LIBFUTURO`/`DUOSPOOL_LIBFUTURO_TEST` options and subdirectory guard
- `CMakePresets.json` - both options on in the gate and sanitize presets only
- `PROVENANCE.md` - the `PROV-0002` entry

## Decisions Made

- Fixed three-line vendored notice (marker, Apache-2.0 SPDX, pin pointer) so the body after line 3 is byte-identical to upstream and hash-checkable.
- The machine block and the two core sink buffers use `aligned_alloc` because the public API declares alignment; the caller allocator (when supplied) is used for the instance and the plain scratch buffers.
- Kept the DSVR field offsets and the RGB24/PCM rules duplicated in the adapter and the direct path, with a comment naming `hosts/libretro/libretro.c`, so a shared-helper bug cannot mask an adapter bug.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Created a minimal `fitcheck.c` placeholder in Task 2**
- **Found during:** Task 2 (build target and adapter)
- **Issue:** Task 2's verification builds the `libfuturo_fitcheck` target, but the real harness source is Task 3's artifact; CMake cannot configure an executable whose source is absent.
- **Fix:** Wrote a minimal placeholder that prints its usage and exits 2, so the target links; Task 3 replaced it with the full harness.
- **Files modified:** `hosts/libfuturo/fitcheck.c`
- **Verification:** Task 2 build succeeds; Task 3 verification passes against the real harness.
- **Committed in:** `87d5ad4` (Task 2), replaced in `5044868` (Task 3)

**2. [Rule 1 - Bug] The direct path did not set `frame_index = 1` after the boot-frame skip**
- **Found during:** Task 3 (tracer digest comparison)
- **Issue:** The direct path's first advance used boundary `(0 + 1) * 358995 + 1`, so it presented a black frame and the frame digests differed.
- **Fix:** Set `d->frame_index = 1u` in `lf_direct_skip_boot_frame`, mirroring the adapter's load path.
- **Files modified:** `hosts/libfuturo/fitcheck.c`
- **Verification:** Adapter and direct frame digests now match; `LF_COMPARE ok frames=1 frame_digest_match=1 audio_digest_match=1`.
- **Committed in:** `5044868` (Task 3)

---

**Total deviations:** 2 auto-fixed (1 blocking, 1 bug)
**Impact on plan:** Both were necessary for the task verifications to pass; no scope creep.

## Issues Encountered

- **macOS `nm` symbol prefix:** Task 2's verification counts exported `lf_*` text symbols with `nm -g ... | grep " T lf_"`. Mach-O prefixes global symbols with an underscore, so the literal count is 0 on this platform. The intent — exactly 12 exported `lf_*` text symbols — was verified with `grep -E " T _?lf_"`, which counts 12; the writable-symbol check (`[BbDd]`) is empty. This is a platform-specific verification string, not a code defect.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The tracer is committed before expansion: the adapter architecture is proven end-to-end against the pinned contract.
- Ready for the next plan to expand frame counts, exercise the media/snapshot refusals (LF-02), add the gate stage/negatives, and add the adapter README (LF-04).
- No LibFuturo adoption, contract change, or compatibility claim is made; all results are E0 repeatability/integration.

---
*Phase: 15-libfuturo-adapter-fit*
*Completed: 2026-12-10*

## Self-Check: PASSED
