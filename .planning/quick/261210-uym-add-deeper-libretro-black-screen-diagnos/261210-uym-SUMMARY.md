---
phase: 261210-uym
plan: 01
subsystem: hosts
tags: [libretro, diagnostics, black-screen, digest, gate]
status: complete
requires:
  - phase: 261210-txp
    provides: libretro first-frame/frame-60 status lines, record-rejection lines, libretro-check marker inventory
provides:
  - one `duospool: first record` line per load/reset naming the first valid DSVR record (frame, line, active_w, active_k, record_bytes) or `none`
  - one `duospool: first display record` line naming the first valid record whose active_k is not the 0xFFFF sentinel, or `none`
  - a 16-hex machine-state digest (first 8 bytes of the SHA-256) appended to the first-frame and frame-60 status lines, or `unavailable`
  - harness first-record and first-display assertions and two new required gate markers
affects:
  - hosts/libretro
  - scripts
tech-stack:
  added: []
  patterns:
    - first-fault classification from the log alone (no record, non-display-only, black display records, stuck CPU via an unchanged digest)
    - harness asserts an adapter log line through the frontend log callback
key-files:
  created: []
  modified:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c
    - scripts/libretro-check
key-decisions:
  - "The first record is captured in the video-sink loop after ds_record_valid, so it is the first validated record the adapter saw, even a non-display (active_k 0xFFFF) or next-frame record"
  - "A second capture names the first display record (active_k != 0xFFFF) because the owned fixture's first record is the 0xFFFF sentinel, so the first-record line alone cannot tell 'only non-display lines' from 'display lines programmed but black'"
  - "The digest is the first 8 bytes of duospool_digest rendered as 16 lowercase hex characters; `unavailable` when duospool_digest does not return DUOSPOOL_OK, never raw RAM or ROM bytes"
  - "The first-record and first-display lines use the same one-shot level as the first-frame line (ERROR when the frame is black, INFO otherwise) and need no new persistent state field"
metrics:
  duration: "~25 min"
  completed: "2026-12-11"
  tasks: 4
  commits: 3
  files: 3
  plan_head_before: 74426a5c8aea5035ffd8642a6f89eb142a6324f7
  plan_head_after: 029a41c
actuals:
  tokens: 2900
  tasks: 4
  commits: 3
---

# Quick Task 261210-uym: Deeper libretro black-screen diagnostics Summary

Added the minimum extra evidence to classify a black libretro frame from the log alone: one `duospool: first record` line and one `duospool: first display record` line per load/reset (or `none`), and a 16-hex machine-state digest appended to the first-frame and frame-60 status lines so the log shows whether the CPU advances.

## Objective

The v1.5-preview.3 probe fired `duospool: black screen frame=61 time=21898752 nonblack=0 status=0 reason=1 video=present`, which proves the adapter is healthy and the core frame is black but says nothing about why. This host-boundary change distinguishes four causes: the guest emits no video records, only non-display records (`active_k == 0xFFFF`), black display records (in-range `active_k`, `active_w > 0`), or a stuck CPU (an unchanged digest between the first frame and frame 60). No core, fixture, DSVR format, palette, profile, ledger, evidence-tier, dependency or release-mechanics change.

## What Was Done

### Task 1: First-record capture and state digest (`86931a3`)

- `hosts/libretro/libretro.c`: added `ds_hex16`, which renders the first 8 bytes of a 32-byte digest as 16 lowercase hex characters into a 17-byte buffer.
- `retro_run` gained `digest[32]`, `digest_hex[17]`, `digest_text`, `have_first_record` and five captured record fields. The capture runs in the video-sink loop after `ds_record_valid` and after `record_bytes`/`frame_field`/`line` are computed, before the frame-index branch, so it records the first validated record the adapter saw in the run, including a non-display or next-frame record.
- The first-frame line gained a ` digest=%s` suffix from `duospool_digest` + `ds_hex16` (or `unavailable`), and the same one-shot block now logs `duospool: first record frame=%u line=%u active_w=%u active_k=%u record_bytes=%u` or `duospool: first record none` at the same level as the first-frame line.
- The frame-60 line gained the same ` digest=%s` suffix; no second first-record line was added there.
- Every other diagnostic, level and marker is byte-for-byte unchanged; the 256-byte `ds_logf` buffer was not touched.

### Task 2: Harness and gate assertion (`625960e`)

- `hosts/libretro/libretro_harness.c`: `struct harness` gained `first_record_logged`; `harness_log` sets it on a `duospool: first record` line; `check_input` clears it before load and, after the first-frame assertion, prints `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` or fails with `reason=first_record_log`.
- `scripts/libretro-check`: the exact marker is a required line (must appear once) directly after `LIBRETRO_DIAGNOSTIC_FRAME ok first_frame=1`, and `--sample` echoes it directly after the first-frame echo. No other check changed.

### Task 3: First display record (`029a41c`, coordinator follow-up)

- `hosts/libretro/libretro.c`: `retro_run` gained `have_first_display` and five captured fields. The video-sink loop captures the first valid record whose `active_k` is not the `0xFFFF` non-display sentinel; the existing first-record capture is unchanged.
- The `frames_run == 1` block now logs `duospool: first display record frame=%u line=%u active_w=%u active_k=%u record_bytes=%u` after the first-record line, or `duospool: first display record none`, at the same level.
- `hosts/libretro/libretro_harness.c`: `first_display_logged` is set on a `duospool: first display record` line, reset with the other flags, required after the first-record assertion, and printed as `LIBRETRO_DIAGNOSTIC_DISPLAY ok first_display=1` (or `reason=first_display_log`).
- `scripts/libretro-check`: `LIBRETRO_DIAGNOSTIC_DISPLAY ok first_display=1` is a required exact-once line and is echoed by `--sample`.

### Task 4: Verification only (no commit)

- `sh scripts/check --stage libretro` exit 0.
- Full `sh scripts/check` exit 0, all 75 stages PASS, including libretro and libretro-negatives.
- `build/gate/libretro.out` carries `LIBRETRO_DIAGNOSTIC_RECORD ok first_record=1` and `LIBRETRO_DIAGNOSTIC_DISPLAY ok first_display=1` exactly once each and no repository, scratch HOME or TMPDIR path.

## Observed Evidence (E0)

- `duospool: first frame frame=2 nonblack=61440 records=263 bytes=262592 time=717999 status=0 reason=1 video=present digest=acbb793bce627f94`
- `duospool: first record frame=1 line=1 active_w=0 active_k=65535 record_bytes=64`
- `duospool: first display record frame=1 line=17 active_w=256 active_k=0 record_bytes=1088`
- The digest is identical across all five loads/resets of the gate log, so the owned fixture is repeatable and its CPU advances to the same state at the first completed run. The owned fixture's first record is the `0xFFFF` sentinel while its first display record is `frame=1 line=17 active_k=0 active_w=256`, which is exactly the distinction the two lines exist to show.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None.

## Threat Flags

None. The new lines carry only record fields, sizes, frame index, machine time and a 16-hex hash; the gate's path-leak grep over `build/gate/libretro.out` found no repository, scratch HOME or TMPDIR path (T-UYM-01).

## Issues Encountered

- The gate's main run is 60 frames over 2 cycles (30 runs per load), so the frame-60 status line does not fire inside the gate; it is exercised by any frontend or harness run of 60+ frames on one load. The first-frame and first-record lines are gate-asserted. The plan did not ask to change the gate's frame split, so it was left unchanged.
- The first validated record of the owned fixture is `frame=1 line=1 active_k=65535` because frame 1 line 0 is held as the adapter's carry and presented before the sink loop; the line describes the first record the loop validated, as the plan specifies.

## Verification

- `sh scripts/check --stage libretro` exit 0 (after each change).
- Full `sh scripts/check` exit 0 (75 stages) twice: `/tmp/uym-full-gate.log` before the follow-up, `/tmp/uym-full-gate2.log` after it.
- `scripts/libretro-check --sample` round-trips through the checker and holds the new markers once.

## Commits

- `86931a3` feat(261210-uym-01): log the first DSVR record and a state digest
- `625960e` test(261210-uym-01): assert the first-record diagnostic in the gate
- `029a41c` feat(261210-uym-01): log the first display record separately

## Self-Check: PASSED
