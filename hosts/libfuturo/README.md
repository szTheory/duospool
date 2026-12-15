<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# DuoSpool LibFuturo adapter

The LibFuturo host adapter under `hosts/libfuturo/` implements the pinned
LibFuturo basic profile over the public C API only. It starts the owned 0BSD
`consumer_io` HuCard fixture from an in-memory copy and presents one fixed frame
per `lf_advance`. It is a host layer over the public C API only; it does no file
I/O, never blocks, and spawns no thread.

## Fixed contract

- Profile: `duospool-pce-hucard-2btn-v1`, configuration
  `duospool-hucard-default`.
- Geometry: 256x240, RGB24, three bytes per pixel.
- Timing: 59826/1000 fps and 111862/1 Hz native audio, both declared to the
  host. One `lf_advance(work_units = 1)` advances exactly one frame boundary,
  358995 master clocks. The master-clock frequency in Hz is not a repository
  constant.
- Audio: s16 native interleaved stereo; one PCM sample per 192 master clocks.
- Input: one logical 8-bit mask sampled at each `lf_advance` start.
- Not provided: media import and snapshots report `LF_UNSUPPORTED`.

## Limits

### frame-boundary input limit

One logical mask is sampled at each `lf_advance` start. An input change inside a
frame is not representable; this is the first recorded contract gap and is
stated here rather than hidden by narrowing the evidence.

### HuCard-only content limit

One content span up to 1 MiB (1048576 bytes), profile `pce-hucard-2btn` revision
1. No disc, CD-ROM², SuperGrafx, firmware, or persistent media. Media import and
snapshots report `LF_UNSUPPORTED`.

## Console default

Since v1.8 the adapter binds bit 6 of the input-port read to 0, the TurboGrafx-16
choice, as the default (decision 0011); it was 1 before. The adapter offers no
console option and always uses this default. The value is a modelling assumption
(ledger entry LED-IO-0007, assumed, E0), and no region, compatibility or accuracy
claim is made. A guest that reads that bit sees 0.

## Allocator

When `lf_create_options.allocate` is supplied, every adapter allocation is
taken through it: the instance, the content copy, the machine block, the RGB24
surface, the PCM scratch, and the two sink buffers. The machine block and the
sink buffers are aligned inside an over-allocated caller block so the core's
alignment requirement is met while the caller keeps control of the memory.
With no allocator supplied, the adapter uses the C library allocator.

## No stable ABI (local/unpushed pin)

The vendored header `hosts/libfuturo/libfuturo.h` is the local/unpushed pin
`f13f3a8`. The pinned LibFuturo source API has no stable ABI. The pin is not
durable and must be re-verified before reliance; the adapter must be rebuilt
against the matching header after any pin change.

- Header `include/libfuturo/libfuturo.h` SHA-256:
  `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`
- `docs/contract.md` SHA-256:
  `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc`

This adapter is a fit-check, not adoption.

## Build and gate

The gate preset turns the target on:

```
sh scripts/check --stage libfuturo
```

That stage builds the static adapter and its fit-check, re-verifies the
vendored body hash, runs the fixture for 60 frames under a clean environment,
and judges the log with `scripts/libfuturo-check`.

## Fit-check CLI

```
build/gate/hosts/libfuturo/libfuturo_fitcheck \
  --rom build/gate/fixtures/consumer-io.pce --frames 60
```

Exit 0 is a pass, 1 a failed check, 2 a usage or missing-artifact error.

## Evidence limit

Every result here is E0 repeatability and integration evidence only. The gate
shows that a fresh, deterministic, headless run loads the adapter, presents the
fixed frame, and produces the same frame and audio digests as a direct DuoSpool
run on the same fixture and machine time. It does not state accuracy,
compatibility, or a support claim.
