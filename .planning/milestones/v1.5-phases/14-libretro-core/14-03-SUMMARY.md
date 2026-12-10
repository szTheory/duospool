---
phase: 14-libretro-core
plan: 03
subsystem: host-adapter
tags: [libretro, input, pad-mapping, push-on-change, reset, unload, deinit, lifecycle]

# Dependency graph
requires:
  - phase: 14-libretro-core
    plan: 02
    provides: the validated carry-over frame contract, the boot-frame skip, and the PCM batch audio path
provides:
  - one input poll per retro_run with the exact r1 2-button pad map (B=I, A=II, SELECT, START=RUN, D-pad bits 4-7)
  - push-on-change at the last returned machine_time, with a zero-mask release and success-only last-mask update
  - a harness-only duospool_libretro_last_input_mask accessor with default visibility
  - reset by re-boot from the saved content copy with a matching first-frame digest
  - unload/deinit teardown that frees each buffer once, clears the callbacks, and is idempotent
  - LIBRETRO_INPUT, LIBRETRO_RESET, and LIBRETRO_UNLOAD markers on separate probe paths
affects: [14-04]

# Actuals (#2632). The plan carried no estimate; tokens are chars/4 over the realized diff.
actuals:
  tokens: 3966
  tasks: 2
  commits: 2
  plan_head_before: 3186b16b7bc04c2e5b7c351d7e34cdfbc53f5f94
  plan_head_after: 6f5fbbcfba6bd8dbc2226785dd24561b0a0e5106

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Push an absolute pad level only when it changes, at the last returned machine_time; advance the last mask and have-mask flag only on DUOSPOOL_OK"
    - "A quiet probe mode in the harness: the input check and reset probe capture pixels/digests and count their own polls/runs, so the main run/refresh/batch counters stay 60/60/60"
    - "Deinit clears the stored callbacks; the harness re-installs them and calls init for the second lifecycle cycle"

key-files:
  created: []
  modified:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c

key-decisions:
  - "No event is pushed while the pad is unknown and still released: the first push happens on the first nonzero mask, and every later change (including back to zero) is pushed at the current machine_time"
  - "The input check counts polls and runs across both its phases (9 colour frames plus 16 button frames = 25/25) and prints the summary before the eight per-button lines"
  - "The fixture's palette path is the guest-side proof: 0166 neutral, 0038 while I is held, 01C0 after release; the eight button masks are host-side integration evidence from the adapter's accessor"
  - "retro_deinit clears the callbacks as well as the buffers; the harness re-installs callbacks and calls init between the two main cycles, proving a full teardown is repeatable"

patterns-established:
  - "Separate load/run/unload probe paths keep lifecycle evidence from perturbing the 60-frame determinism counts"
  - "Idempotence is exercised, not asserted: unload twice, deinit twice, then a fresh load and an equal-digest cycle"

requirements-completed: [LR-04, LR-05]

coverage:
  - id: D1
    description: "Input is polled once per run and the eight libretro buttons map to the exact r1 masks; releasing pushes a zero mask"
    requirement: LR-04
    verification:
      - kind: integration
        ref: "libretro_harness --frames 60: LIBRETRO_INPUT ok polls=25 runs=25 outcome_color=0038 released_color=01C0 plus eight button lines (UP=10 DOWN=40 LEFT=80 RIGHT=20 II=02 I=01 RUN=08 SELECT=04)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The fixture palette changes to 0038 while I is held and to 01C0 after release, proving the input path drives the guest"
    requirement: LR-04
    verification:
      - kind: integration
        ref: "LIBRETRO_INPUT ok ... outcome_color=0038 released_color=01C0"
        status: pass
    human_judgment: false
  - id: D3
    description: "Reset re-boots from the saved content and the first post-reset frame digest equals the first post-load digest"
    requirement: LR-05
    verification:
      - kind: integration
        ref: "LIBRETRO_RESET ok digest_match=1"
        status: pass
    human_judgment: false
  - id: D4
    description: "Unload and deinit free all state and a second cycle after a double unload/deinit is deterministic"
    requirement: LR-05
    verification:
      - kind: integration
        ref: "LIBRETRO_UNLOAD ok; LIBRETRO_CYCLE index=1/2 equal frame (cbc3e2a3...) and audio (80747e9f...) digests; LIBRETRO_SERIALIZE ok size=0"
        status: pass
    human_judgment: false

# Metrics
duration: 3 min
completed: 2026-12-10
status: complete
---

# Phase 14 Plan 03: Libretro Input and Lifecycle Summary

**One poll per run with the exact r1 2-button pad map proven by the fixture palette, plus reset-by-reboot and an idempotent unload/deinit lifecycle that repeats a deterministic 60-frame run.**

## Performance

- **Duration:** ~3 min
- **Started:** 2026-12-10T01:44:05Z
- **Completed:** 2026-12-10T01:46:57Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Mapped the eight libretro joypad IDs to the r1 pad (B=I, A=II, SELECT, START=RUN, UP/RIGHT/DOWN/LEFT to bits 4-7), polled once per `retro_run`, and pushed an absolute mask only on change at the last returned `machine_time`; a release pushes a zero mask.
- Added the harness-only `duospool_libretro_last_input_mask` accessor with default visibility and resolved it by `dlsym`; the input check holds each of the eight buttons alone and requires the exact masks UP=10, DOWN=40, LEFT=80, RIGHT=20, II=02, I=01, RUN=08, SELECT=04.
- Proved the guest path: the fixture palette reads 0166 neutral, 0038 while I is held, and 01C0 after release; the input check counts 25 polls and 25 runs across its colour and button phases.
- Added the reset probe (post-load and post-reset first-frame digests match) and the two-cycle lifecycle with a double unload and double deinit between cycles; the frame digest `cbc3e2a3…` and audio digest `80747e9f…` are equal across cycles, matching 14-02.
- Kept save states explicitly unsupported: `retro_serialize_size` returns 0 and serialize/unserialize refuse.

## Task Commits

Each task was committed atomically:

1. **Task 1: Poll once per run, map the 2-button pad, and push only on mask change** - `968d215` (feat)
2. **Task 2: Reset from the saved content, unload and deinit teardown, and save-state refusal** - `6f5fbbc` (feat)

**Plan metadata:** see the final docs commit (SUMMARY, STATE, ROADMAP, REQUIREMENTS).

## Files Created/Modified

- `hosts/libretro/libretro.c` - push-on-change input mapping, the exported last-mask accessor, reset re-boot from the saved content, and callback-clearing idempotent deinit.
- `hosts/libretro/libretro_harness.c` - quiet probe mode, the input colour/mask check, the reset digest probe, the eight `LIBRETRO_INPUT` button lines, and the double unload/deinit lifecycle with `LIBRETRO_UNLOAD ok`.

## Decisions Made

- **First push only on a nonzero mask.** The plan allows a push when there is no previous mask or the mask changed. A zero mask while the pad is already released carries no information, so the adapter starts pushing at the first held mask and pushes every later change, including the release to zero. The last mask and have-mask flag advance only after `duospool_input_push` returns `DUOSPOOL_OK`.
- **The input check counts both of its phases.** The summary line reports polls and runs over the 9 colour frames and the 16 button frames (25/25), then the eight per-button lines print the observed masks.
- **The harness re-initialises after deinit.** Because `retro_deinit` clears the stored callbacks, the second main cycle re-installs them and calls `retro_init` before `retro_load_game`, modelling a fresh frontend session and proving the teardown leaves no stale state.
- **Probe isolation over shared counters.** The input check and reset probe run in a quiet mode that captures the row-120 column-0 pixel and one frame digest without printing `LIBRETRO_FRAME` or touching the main run/refresh/batch counters, so the 60-frame determinism counts stay exact.

## Deviations from Plan

None - plan executed exactly as written. The harness reset and lifecycle scaffolding landed in the Task 1 commit because the input check, reset probe, and main cycles share the same quiet-counter infrastructure; Task 2's commit carries the core teardown change (deinit clears the callbacks) and its verification.

## Issues Encountered

- None. Both task verifies passed on the first build; the two cycle digests match 14-02's recorded values exactly, confirming the frame and audio contract was preserved.

## User Setup Required

None - no external service configuration required. No package manager ran and no dependency was added.

## Known Stubs

None. The save-state entry points remain intentional fixed stubs (`serialize_size` 0, serialize/unserialize false) required by LR-05, not placeholders.

## Threat Flags

None. T-14-06 (push-on-change at the last returned time, status-checked, zero-mask release) and T-14-07 (reset from the saved copy, free-once teardown, equal second-cycle digests) are implemented as planned; no new trust-boundary surface was introduced.

## Next Phase Readiness

- Ready for plan 14-04: the harness now emits the full `LIBRETRO_*` marker set (`API`, `AV_INFO`, `INPUT`, `RESET`, `FRAME`, `FRAME_MIN`, `FRAMES`, `CYCLE`, `AUDIO`, `UNLOAD`, `SERIALIZE`, `GEOMETRY`, `INPUT_DESCRIPTORS`, `RESULT`), so the `libretro`/`libretro-negatives` gate stages and `scripts/libretro-check` can consume it.
- The contract mode (`--check-contract`) still passes its refusals and region checks.

---
*Phase: 14-libretro-core*
*Completed: 2026-12-10*

## Self-Check: PASSED

Both modified artifacts exist and both task commits (`968d215`, `6f5fbbc`) are ancestors of HEAD.
