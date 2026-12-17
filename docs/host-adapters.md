<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# Host adapters

This page describes the two layers that connect DuoSpool to a frontend: the libretro core and the LibFuturo fit check.

Two host adapters sit over the public C API, both under `hosts/`. Each is a host
layer: it does no file I/O, never blocks, and spawns no thread.

- `hosts/libretro/` is a loadable libretro core that presents one complete video
  frame per `retro_run` and declares its geometry, frame rate and audio rate to
  the frontend. Its fixed contract, harness and evidence limit are in
  [the libretro core README](../hosts/libretro/README.md). It has one core option,
  Console, with TurboGrafx-16 (the default) and PC Engine. The choice
  applies after a restart, and images must be in PC Engine byte order, because
  bit-reversed dumps are not detected or converted.
- `hosts/libfuturo/` is a fit-check adapter for the local/unpushed LibFuturo pin
  `f13f3a8`, presenting one fixed frame per `lf_advance`. It is not adoption and
  it has no stable ABI. Its contract, limits and evidence limit are in
  [the LibFuturo adapter README](../hosts/libfuturo/README.md).

Both adapters run the owned 0BSD `consumer_io` fixture for the fixed 60-frame
integration path, and the deterministic synthetic `plain-128k` and `plain-512k`
images for a two-load size-class repeatability check of those two sizes. The
plain mapper accepts six HuCard sizes: 128 KiB, 256 KiB, 384 KiB, 512 KiB,
768 KiB and 1 MiB. The 768 KiB mapping is a modelling assumption (ledger entry
LED-LOAD-0008, assumed, E0), exercised by synthetic conformance images only.
The synthetic images are determinism-only; they are not
required to draw a meaningful picture. Every adapter result is E0 repeatability
and integration evidence only. A matching digest, a complete frame or a gate
PASS does not establish accuracy, compatibility or a support claim. Adapter
results gain no ledger entry and no claim inventory row of their own, because an
E0 result cannot qualify an entry for `supported` and an adapter result is host
integration, not a named hardware behaviour. The one entry added with the
console option, LED-IO-0007, is about the modelled value of bit 6 of the
input-port read; it is assumed, it is not an adapter result, and that omission
for adapter results is deliberate.
