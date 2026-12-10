# Phase 14: Libretro Core - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 14-libretro-core
**Areas discussed:** Video Contract, Audio Contract, Frame Advance

---

## Video Contract

| Option | Description | Selected |
|--------|-------------|----------|
| 256×240 | Matches the r1 base profile and owned fixture; 512 mode not claimed | ✓ |
| 512×240 | Max width; black bars for 256-wide content | |
| 256×224 | NTSC visible height | |

| Option | Description | Selected |
|--------|-------------|----------|
| 59.826 fps | 263-line NTSC standard; advance to the next frame boundary | ✓ |
| 60.054 fps | 262-line | |
| 60.000 fps | Rounded | |

**User's choice:** Accept all
**Notes:** The fixed geometry and fps are a frontend-visible `.info` contract.

---

## Audio Contract

| Option | Description | Selected |
|--------|-------------|----------|
| 111,862 Hz native | Frontend owns resampling; core boundary stays clean | ✓ |
| In-core 48,000 Hz | Linear resample in the core | |
| In-core 44,100 Hz | Linear resample in the core | |

**User's choice:** Accept all
**Notes:** No resampler or new dependency; the declared rate is part of the core contract.

---

## Frame Advance

| Option | Description | Selected |
|--------|-------------|----------|
| Next frame boundary | 262 or 263 lines; exactly one complete frame per `retro_run` | ✓ |
| Fixed 357,630 mclk | 262 lines every call; can cut/duplicate a 263-line frame | |

**User's choice:** Accept all
**Notes:** Frame semantics are frontend-visible and evidence-bearing.

---

## Claude's Discretion

- The exact pinned libretro-common commit and `.info` wording.
- The harness CLI shape (fixture path, frame count, digest output).
- The internal per-frame run strategy, provided exactly one complete frame is emitted per `retro_run`.

## Deferred Ideas

- In-core audio resampling; 512-dot geometry; core options/multitap/turbo (v2).
