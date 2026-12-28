<!-- SPDX-License-Identifier: Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# DuoSpool libretro core

The libretro host adapter under `hosts/libretro/` loads as a shared library,
starts the owned 0BSD `consumer_io` HuCard fixture from an in-memory copy, and
presents one fixed frame per `retro_run`. It is a host layer over the public C
API, except for save states, which also use private core headers; it does no
file I/O, never blocks, and spawns no thread.

## Fixed frontend contract

- Geometry: 256x240, XRGB8888.
- Timing: 59.826 fps and 111,862 Hz native audio, both declared to the frontend.
- Audio: s16 interleaved stereo through the batch callback; resampling is the
  frontend's job. The adapter removes DC with an integer high-pass at about
  10 Hz (K=37, Q16 accumulator) after the unipolar-to-s16 map. The cutoff and
  coefficient are an E0 modelling choice, not a hardware measurement, and no
  accuracy claim is made.
- Input: a 2-button pad. D-pad, I, II, RUN, and SELECT map to the r1 pad; the
  pad is polled once per run and an absolute mask is pushed only when it
  changes, releasing to a zero mask.
- Reset: re-starts from the saved content copy and re-reads the console option.
- Save slots and auto states in RetroArch. `retro_serialize_size` returns a
  fixed size while content is loaded and 0 otherwise. A state loads only in a
  build with the same state format and emulator behaviour, with the same console
  setting and the same content.
- Not provided: rewind, run-ahead and netplay. The `.info` declares `savestate_features = "basic"`, so install the module and the `.info` together.
- Supported core options: one, `duospool_console`, described below.

## Save states

- A state saved before this version is refused as an older-format file, so
  start a new slot.
- A refused load leaves play unchanged and shows a message. RetroArch may still
  say that the slot was loaded; the core message is the answer.
- With auto load and auto save both on, a refused auto state is replaced when
  RetroArch quits (for example after changing Console). Manual slots are not
  touched. This is accepted behaviour, and the core does not work around it.
- RetroArch rejects some damaged files itself, before the core sees them, so no
  DuoSpool message appears for those.
- No cross-platform claim is made: a state is not promised to load on another
  platform.
- Save states are not in-game saves: a save that a game makes itself is not kept.
- Install the module and the `.info` together. When upgrading over a build
  without save states, delete `core_info.cache` in the info directory, or
  RetroArch keeps the old capability.

## Console option

The core declares one option, Console (key `duospool_console`), with the choices
TurboGrafx-16 (the default) and PC Engine. The choice sets what a guest reads
from bit 6 of the input-port read: 0 for TurboGrafx-16 and 1 for PC Engine. It
is read only when content loads or resets, so the choice
applies when content loads or resets and never changes a running guest. An
unknown value falls back to TurboGrafx-16. The
module logs one line per boot,
`duospool: console=... io_1000_d6_value=... source=...`.

The two values are a modelling assumption (ledger entry LED-IO-0007, status
assumed), not a statement about what hardware does. No region, compatibility or
accuracy claim is made. Images must be in PC Engine byte order; bit-reversed
dumps are not detected or converted.

## Build and gate

The gate preset turns the target on:

```
sh scripts/check --stage libretro
```

That stage builds the module and the harness, runs the fixture for 60 frames in
two cycles plus the contract mode, and judges the combined log with
`scripts/libretro-check`.

## Headless harness

The project-owned harness loads the built module with `dlopen`, resolves all 25
`retro_*` entry points by name, and prints one typed marker per check:

```
build/gate/hosts/libretro/libretro_harness \
  --core build/gate/hosts/libretro/duospool_libretro.dylib \
  --rom build/gate/fixtures/consumer-io.pce \
  --frames 60 --cycles 2
```

Add `--check-contract` to run the load-refusal, save-state refusal, and region
checks instead of the frame run. Exit 0 is a pass, 1 a failed check, 2 a usage
or missing-artifact error.

`--state-save` and `--state-resume` check a save state across two processes,
through public entry points only. Both take `--core`, `--rom`, `--state FILE`
and `--ref FILE`, and optionally `--option duospool_console=MODE`. The first
writes the state and the digests of what follows it. The second starts fresh,
loads the state and requires equal video and audio, also after later input.
`--no-load` skips the load and must fail.

### Fixture input delay

After building the gate artifacts, run the fixture check from the repo root.
Use the module's `.so` suffix on Linux.

```sh
sh scripts/latency-check \
  build/gate/hosts/libretro/libretro_harness \
  build/gate/hosts/libretro/duospool_libretro.dylib \
  build/gate/fixtures/consumer-io.pce
```

The check compares neutral input with Button I at call 30, Button I delayed
to call 31, and Button II at call 30 in both console modes. Each scenario runs
twice in fresh processes. Button II changes the fixture's color without
triggering its Button I signal.

For one measurement, use `--latency CALL none|I|II` with `--core`, `--rom`,
and optionally `--frames N` (at most 600) and `--option duospool_console=MODE`.
The button stays held from the specified one-based call onward.
`first_call` and `first_row` report the earliest video difference from
the neutral run. `first_lower_call` and `first_lower_row` restrict the
comparison to visible rows 1–239. A call of zero means unchanged. The
adapter carries raster line zero across calls, and the fixture's first
visible row starts at raster line 17.

These are headless frame measurements for the authored fixture. They cover
neither sub-frame polling delay nor retail gameplay or physical
button-to-screen latency.

## Optional RetroArch smoke

Loading the module in RetroArch is an optional manual smoke. It is not a gate
result and the headless harness is the gate.

## Concurrency

One process-wide core instance. The module is a singleton and is not reentrant;
a frontend must drive it from one thread.

## Evidence limit

Every result here is E0 repeatability and integration evidence only. The gate
shows that a fresh, deterministic, headless run loads the module, presents the
fixed frame, and produces the same frame and audio digests across two cycles. It
does not state accuracy, compatibility, or a support claim.
