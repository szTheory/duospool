<!-- SPDX-License-Identifier: Apache-2.0 -->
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
- Timing: 59826/1000 fps, declared to the host. One
  `lf_advance(work_units = 1)` advances exactly one frame boundary, 358995 master
  clocks. The master-clock frequency in Hz is not a repository constant.
- Audio: s16 native interleaved stereo at 48000/1 Hz, 801 to 803 stereo frames
  per advance (at most 1606 values). The native stream stays inside the adapter:
  one PCM sample per 192 master clocks, about 111862 Hz.
- Input: one logical 8-bit mask sampled at each `lf_advance` start.
- Save states: both console configurations report snapshot support (see
  [Save states](#save-states)).
- Not provided: media copy and media import report `LF_UNSUPPORTED`.

## Audio conversion

`ds_lf_resample.h` converts the native stream to 48000 Hz with integer
arithmetic only, in two stages:

1. A fixed 63-tap low-pass FIR per channel at the native rate (windowed sinc,
   Hamming window, 20000 Hz cutoff). The step down is about 2.33 to 1, and a
   plain box average would leave aliases only about 4 to 6 dB down.
2. Linear interpolation between consecutive filtered values at exact rational
   output instants.

The ratio is 9216000000 / 21477234870, derived from the declared 59826/1000
frame rate and 358995 master clocks per frame. N native samples give exactly the
floor of N times that ratio, so a host that paces at the declared frame rate
does not drift. Filter history and output phase carry across advances; a
successful load resets them and a refused load keeps them.

The adapter applies no DC removal. The native mix is unipolar, so the output
keeps its offset.

## Build identifier

The profile's `build_id` is the `LF_BUILD_ID` compile definition. A native build
reports `duospool-libfuturo-unstamped`. An Emscripten build without the
definition does not compile. The provider build sets
`duospool-libfuturo-VERSION+REVISION` (the first 12 characters of the DuoSpool
commit), and the same definition stamps LibFuturo's `bridge.c`.

## Browser provider

`web/build-provider.sh` builds the FuturoPlayer provider offline in the pinned
Emscripten 7.0.0 image, which must already be present:

```
sh hosts/libfuturo/web/build-provider.sh VERSION LIBFUTURO_CHECKOUT NEW_OUTPUT [DUOSPOOL_REV]
```

`VERSION` has the form `vX.Y` or `vX.Y-suffix`. The script builds a committed
revision (default `HEAD`), never the working tree, and refuses a working tree
with uncommitted or untracked files under `src/core`, `src/api`,
`include/duospool` or `hosts/libfuturo` (ignored files do not count). It reads
LibFuturo at `c4bf4345b3b0099f2d3da23cff1f46b856c0ac28`, which the checkout must
hold, checks the header and bridge hashes, compares the header with the vendored
one (a difference stops the build), and builds with the unpatched bridge. The
output is `pce-module.mjs`, `facade.mjs`, `candidate.mjs`, `candidate.wasm`,
`provider.json` and `PROVIDER-SHA256SUMS`. The module needs WebAssembly
memory64.

The headless proof drives the built files through LibFuturo's `fp run` at
48000 Hz in both console configurations, requires its save-state check to pass,
and compares the module's audio with a native build of the same adapter. It also
checks continuation and refusals on the module itself. It needs `node`, `ca65`,
`ld65` and `cc` and, because it builds a second provider, what the build script
needs: Docker with the pinned image and a clean source tree. It refuses a
provider whose files differ from its own records, or a `web/` directory that
differs from the provider's `sourceRevision`:

```
sh hosts/libfuturo/web/proof.sh PROVIDER_DIR LIBFUTURO_CHECKOUT
```

The patches under `player-candidate/` still target the older contract that
declared the native rate.

## Limits

### frame-boundary input limit

One logical mask is sampled at each `lf_advance` start. An input change inside a
frame is not representable; this is the first recorded contract gap and is
stated here rather than hidden by narrowing the evidence.

### HuCard-only content limit

One content span up to 1 MiB (1048576 bytes), profile `pce-hucard-2btn` revision
1. No disc, CD-ROM², SuperGrafx, firmware, or persistent media. Media copy and
media import report `LF_UNSUPPORTED`.

## Save states

The adapter provides the three snapshot operations. A state is taken between
`lf_advance` calls, also right after `lf_load` and after `lf_set_input`.

| Operation | Result |
|-----------|--------|
| `lf_get_snapshot_size` | `LF_OK` with one constant size. `LF_INVALID_ARGUMENT` for a NULL pointer or before a load. |
| `lf_capture_snapshot` | `LF_OK` writes exactly that size. `LF_BUFFER_TOO_SMALL` for less capacity, with nothing written. `LF_INVALID_ARGUMENT` for a NULL pointer, before a load, after a failed run, or when the pending video record does not belong to the next frame. |
| `lf_restore_snapshot` | `LF_OK` continues the saved session. `LF_LIMIT_EXCEEDED` for more bytes than the size. `LF_INVALID_ARGUMENT` for anything else: fewer bytes, damage, other content, another console configuration, another build or target, a machine that is not at a frame boundary, or a field out of range. A refused restore changes nothing. |

**What a state carries.** The whole machine, as a core checkpoint, and the
adapter's own continuation: input set but not yet applied, the pending video
record, the audio filter history and output phase, and the session counter.

**Which states are accepted.** A state is bound to the content, the console
configuration, the exact build identifier and the compile target. There is no
migration: a state from any other build or target is refused. Native builds
without `-DLF_BUILD_ID` all share one identifier and accept each other's states,
so the exact-build statement holds for stamped builds only.

**Session counter.** A restore keeps the larger of the live and the saved
`cumulative_units`, so the 1,000,000-frame session stop stays in force and the
count accumulates toward it across saving and resuming. `lf_load` starts a new
session at 0.

**Host duties.** A restore brings back the pad levels held at capture, so the
host sends its current pad with `lf_set_input` afterwards. The SHA-256 at the
end of a state detects damage only; it is not authentication.

**What was observed.** The gate saves a session of the authored `lf_resume`
fixture at four points (right after load, with input set and not yet applied,
with a button held, and later), on both console configurations. Each state
continued for 28 frames with the same pictures, audio and sampled buttons as a
session that was never saved: in a fresh instance, in instances that had counted
more or fewer frames, and in a second process reading the state files. A build
with another build identifier refused all of those files.

**Not covered.** Save media is not provided, so a player that quits without
taking a state loses its progress. The evidence is E0; nothing here is shown
for a state moved between hosts or targets.

**The wasm64 provider.** The `saveStates` value in `provider.json` is what a
probe of the built module finds. `web/proof.sh`, which no gate job runs,
observed on the built module, in Node on one host: the same continuation of
`lf_resume` in a new module and in a second process, and refusals of damaged,
cut, extended, wrong-console, wrong-content, other-build and native-build
states. Browser and worker behaviour is not shown. The bytes handed to
LibFuturo and their limits are in the
[provider hand-off](../../docs/integration/libfuturo/PROVIDER-HANDOFF.md).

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

A loaded instance holds two machine blocks of about 1.1 MiB each: the live
machine and the spare a restore lands in. A reload holds four for the length of
the call. Capture and restore allocate nothing.

## No stable ABI (public pin)

The vendored header `hosts/libfuturo/libfuturo.h` is taken from the public
LibFuturo revision `c4bf4345b3b0099f2d3da23cff1f46b856c0ac28`. The pinned
LibFuturo source API has no stable ABI. It must be re-verified before reliance,
and the adapter must be rebuilt against the matching header after any pin
change.

- Header `include/libfuturo/libfuturo.h` SHA-256:
  `a022b5e3b1ae6a17548f900f408688a32c1279e7825a484180e5b6e5e127c76c`
- `docs/contract.md` SHA-256:
  `f5af2e4326dda51540c3f678cf6fe15d1e9e158f51bddb56317dad13c56f8bf3`

This adapter is a fit-check, not adoption.

The gate, the provider build and `proof.sh` compile this one header and fail on
a difference. The adapter leaves the pixel-aspect profile fields zero, which the
header defines as undeclared.

## Build and gate

The gate preset turns the target on:

```
sh scripts/check --stage libfuturo
```

That stage builds the static adapter and its fit-check, re-verifies the
vendored body hash, runs the fixture for 60 frames under a clean environment,
and judges the log with `scripts/libfuturo-check`. It also checks the audio
conversion alone on synthetic input (`libfuturo_fitcheck --check-resampler`).
The gate does not build the browser provider.

## Fit-check CLI

```
build/gate/hosts/libfuturo/libfuturo_fitcheck \
  --rom build/gate/fixtures/consumer-io.pce --frames 60
```

`--check-resampler` needs no ROM. `--check-state-refusals` tries states that
must be refused and checks that the session is unchanged, that after a reload
only a state of the new load restores, and that a restore never lowers the
session counter. `--dump-pcm FILE` writes the adapter's raw audio for 60 frames
with no input. Exit 0 is a pass, 1 a failed check, 2 a usage or
missing-artifact error.

The save-state modes take `--rom build/gate/fixtures/lf-resume.pce`:

| Mode | What it does |
|------|--------------|
| `--continuation` | Restores the states of four points of both console configurations into fresh and used instances and compares each with a session that was never saved. |
| `--continuation-quick` | The same for the default configuration only. |
| `--continuation-write DIR` | Saves those states as files in `DIR` and prints what followed each. |
| `--continuation-read DIR` | Restores the files in another process and prints the same lines. |
| `--continuation-refuse DIR` | Requires every file to be refused, which is the expected result for a build with another identifier only. |

## Evidence limit

Every result here is E0 repeatability and integration evidence only. The gate
shows that a fresh, deterministic, headless run loads the adapter, presents the
fixed frame, and produces the same frame and audio digests as a direct DuoSpool
run on the same fixture and machine time. It does not state accuracy,
compatibility, or a support claim.
