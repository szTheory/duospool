---
phase: 261210-s2j
plan: 01
subsystem: hosts
tags: [libretro, libfuturo, native-macos, video-colour, diagnostics]
status: complete
requires:
  - phase: v1.5
    provides: libretro adapter, LibFuturo fit-check, native macOS host, release-preview script
provides:
  - correct HuC6260 VCE GGGRRRBBB channel order at every host conversion
  - literal colour assertions independent of the adapter conversion
  - libretro load-refusal and black-screen diagnostics through the frontend log callback
affects:
  - hosts/libretro
  - hosts/libfuturo
  - consumer/macos
  - scripts
tech-stack:
  added: []
  patterns:
    - host-boundary colour conversion duplicated per host, proven by hand-written literals
    - frontend log callback with a NULL-guarded variadic helper
key-files:
  created: []
  modified:
    - hosts/libretro/libretro.c
    - hosts/libretro/libretro_harness.c
    - hosts/libfuturo/libfuturo_adapter.c
    - hosts/libfuturo/fitcheck.c
    - consumer/macos/HostMedia.m
    - consumer/macos/MediaTests.m
    - scripts/libretro-check
    - scripts/libfuturo-check
    - scripts/release-preview
key-decisions:
  - "GGGRRRBBB: green = (colour >> 6) & 7, red = (colour >> 3) & 7, blue = colour & 7, expansion (v * 255 + 3) / 7 unchanged"
  - "Literal XRGB/RGB constants in the harnesses do not call the adapter conversion, so a consistent channel swap fails the gate"
  - "Diagnostics log only status names, numbers, field index, size, frame index and machine time; no path, repo root, HOME or TMPDIR"
metrics:
  duration: "~35 min"
  completed: "2026-12-10"
  tasks: 3
  commits: 2
  files: 9
  plan_head_before: 2e1b280867195130494044be75388fc489c4a9ca
  plan_head_after: a0d1c31935ce2dc7a2dc9aeebc372b85639bc223
---

# Quick Task 261210-s2j: Fix v1.5-preview.1 Steam Deck findings Summary

Corrected the HuC6260 VCE colour channel order to GGGRRRBBB at all six host conversion copies, proved the rendered colours with hand-written literal assertions independent of the adapter conversion, and added libretro load-refusal and black-screen diagnostics wired through the frontend log callback.

## Objective

The v1.5-preview.1 Steam Deck smoke test showed red and green swapped in every host, and a 512 KiB HuCard (Dead Moon) plus a black-screen guest stop were refused or silent with no diagnostic. This task fixed the host-boundary conversion and added the missing diagnostics without touching the core, fixture bytes, palette words, profiles, ledger or evidence tiers.

## What Was Done

### Task 1: Correct GGGRRRBBB and add independent literal colour proofs

- Swapped the red/green shift amounts in all six conversion copies: `hosts/libretro/libretro.c` (`ds_xrgb8888`), `hosts/libretro/libretro_harness.c` (`fixture_xrgb`), `hosts/libfuturo/libfuturo_adapter.c` (`ds_lf_rgb24`), `hosts/libfuturo/fitcheck.c` (`lf_direct_rgb24` and `lf_colour_code`) and `consumer/macos/HostMedia.m` (`ds_color_rgba`). The expansion rule `(v * 255 + 3) / 7` and every word value are unchanged.
- The libretro harness now captures the exact presented pixel for neutral, Button I held, a dedicated II hold (0x0007 -> blue) and release-after-held, and asserts the literal XRGB constants `0x0092B6DB`, `0x00FF0000`, `0x000000FF`, `0x0000FF00`. It prints `LIBRETRO_COLOUR ok neutral=92b6db held=ff0000 other=0000ff released=00ff00`.
- The LibFuturo fit-check compares the raw RGB24 bytes at sample frames 29/39/49 to `{0x92,0xB6,0xDB}`, `{0xFF,0x00,0x00}`, `{0x00,0xFF,0x00}` and prints `LF_INPUT_RGB ok neutral=92b6db held=ff0000 released=00ff00`.
- The macOS media tests now expect 0x0038 pure red and 0x01C0 pure green; `blueGreenColors`/`redWhiteColors` were renamed `blueRedColors`/`greenWhiteColors`, and the assertion names follow the corrected colours.
- Both gate checkers require the new markers exactly once, and the PREVIEW test card states the corrected colours.

### Task 2: Libretro load-refusal and black-screen diagnostics

- The adapter queries `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` in `retro_set_environment`, stores the callback and clears it in `retro_deinit`; a NULL-guarded variadic helper forwards formatted lines.
- Every load refusal has a distinct reason token (null_game, null_data, zero_size, oversize with size, already_loaded, content/machine/video/pcm allocation, pixel_format). The boot refusal logs `status`, the core status name, field index and content size. The boot-frame run refusal logs status, name and reason.
- `retro_run` counts non-black pixels, warns once on the first failed run, and warns once after 60 completed runs when the guest never painted a pixel. State resets on load and reset.
- The harness fills `struct retro_log_callback` in `env_cb`, writes each log line to stderr, keeps the last line, and asserts a 512 KiB image is refused with `load.size_unsupported` at size 524288, printing `LIBRETRO_DIAGNOSTIC ok boot_refusal=load.size_unsupported size=524288`.
- `scripts/libretro-check` requires the diagnostic marker exactly once.

### Task 3: Full fail-closed gate

`sh scripts/check` exited 0 with all 75 stages PASS, including libretro, libretro-negatives, libfuturo, libfuturo-negatives and native-host. No file was modified in this task.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None.

## Threat Flags

None. The new diagnostic surface logs only status names, numbers and sizes; the gate's path-leak grep over `build/gate/libretro.out` found no repository, scratch HOME or TMPDIR path.

## Verification

- `sh scripts/check --stage libretro` exit 0; `LIBRETRO_COLOUR` present exactly once.
- `sh scripts/check --stage libfuturo` exit 0; `LF_INPUT_RGB` present exactly once.
- Full `sh scripts/check` exit 0 (75 stages).
- Observed diagnostic lines include `duospool: boot refused status=65556 (load.size_unsupported) field=4294967295 size=524288` with no path leak.

## Commits

- `ef868e8` fix(261210-s2j-01): correct HuC6260 VCE channel order to GGGRRRBBB
- `a0d1c31` fix(261210-s2j-02): log libretro load refusals and black-screen guest stops

## Self-Check: PASSED
