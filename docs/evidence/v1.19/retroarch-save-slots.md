# Save slots and auto states in RetroArch

In a pinned, headless RetroArch, the shipped preview module and the shipped
`.info` file saved a state in one process and resumed it in a new one, from a
slot and from an auto state. Rewind and run-ahead were not offered. Each file
the core refused left video and PCM equal to a run with no load attempt.

The result is E0 integration and repeatability evidence: the authored
`consumer-io` and `io-probe` HuCards, a linux/arm64 container, SDL dummy video
and audio with the software renderer, the frontend's test input driver and its
lossless FFV1 and PCM recorder. No workstation display, physical controller or
Deck was used.

## Run it

From a DuoSpool checkout with Docker (linux/arm64) and network access:

```sh
sh scripts/retroarch-state-container
```

The [wrapper](../../../scripts/retroarch-state-container) builds DuoSpool from
`HEAD` with the two proof scripts from the working tree, builds RetroArch,
disconnects the network and runs the
[proof runner](../../../scripts/retroarch-state-proof.py). It stops its
container and prints the scratch directory. Each run writes its logs,
recordings and state files into a new `run.*` directory there. Pass the scratch
directory as an argument to reuse the RetroArch build. It is not a CI job.

## Identity

| Input or artifact | Identity |
| --- | --- |
| DuoSpool source of the module | `4820e71cccd02ca96c41ec0593afd1c0466ee7a5` |
| Optimized libretro module | `duospool-build id=preview opt=1 test=0`, SHA-256 `c7d0cf7cbd259e8ddb89388430b9613f83f627239525fa4e4fbb408c4eb36c15` |
| Shipped [duospool_libretro.info](../../../hosts/libretro/duospool_libretro.info) | SHA-256 `6a6f790a9d34fcd69a24323e8edacb4826c0e42f0d3817d4b8e79d4c174a6bfb` |
| RetroArch source | v1.22.2, `69a4f0ea1e8aaf442ae4858f2e7f2b31a1776576` |
| RetroArch executable | SHA-256 `a5e896f73c165975caa208fddf3074b06f003e1791a8b1f4545082d51387a814` |
| Proof runner | SHA-256 `3891a6ff7359c68eb1f292f92d3461f7103d52a993aefe8bbc8390f6a71617f6` |
| Container wrapper | SHA-256 `469181389896e16aab9f75fe5158e4a24f5fba108659f0239b9db3d17911eba2` |
| Shared [fixture runner](../../../scripts/retroarch-fixture.py) | SHA-256 `5b0d3b5625b0d61aa02600116045d6b395d390fd0985b8daf57eb55fd2fcb2fc` |

The observed tool versions were CMake 3.28.3, cc65 2.19, FFmpeg 6.1.1 and
Python 3.12.3 on Ubuntu 24.04. The Ubuntu package repository can change between
runs, and with it the binary digests.

## Observations

```text
RETROARCH_STATE_SOURCE revision=4820e71cccd02ca96c41ec0593afd1c0466ee7a5
RETROARCH_STATE_BINARY retroarch_sha256=a5e896f73c165975caa208fddf3074b06f003e1791a8b1f4545082d51387a814 core_sha256=c7d0cf7cbd259e8ddb89388430b9613f83f627239525fa4e4fbb408c4eb36c15 info_sha256=6a6f790a9d34fcd69a24323e8edacb4826c0e42f0d3817d4b8e79d4c174a6bfb
RETROARCH_RECEIPT fixture=consumer-io.pce bytes=262144 sha256=76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb
RETROARCH_RECEIPT fixture=io-probe.pce bytes=262144 sha256=6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b
RETROARCH_STATE_REPEAT ok mode=tg16 video_sha256=9c4c520b5da9a4a6e63e18f16b7b2cfd5cb27c94d137a17cf66e155149c5fed5 pcm_sha256=511707bdf0bf2a2a711971166de3c9dd7c8298a9f2650b3b82af549d3a33def2
RETROARCH_STATE_SLOT ok mode=tg16 frame=33 time=11846850 compressed=yes compared_frames=73 compared_samples=136363 video_sha256=bb7d4f82aa364416b6cf433ce594c4b567bc3b2b2443f5f0ff910c955b51880b pcm_sha256=82624973254161ba9b953bdf6e2e66a5d85ae029e64c200b36977be4d18e3897
RETROARCH_STATE_CONTROL ok name=no-state-file pcm=differs
RETROARCH_STATE_REPEAT ok mode=pce video_sha256=9c4c520b5da9a4a6e63e18f16b7b2cfd5cb27c94d137a17cf66e155149c5fed5 pcm_sha256=511707bdf0bf2a2a711971166de3c9dd7c8298a9f2650b3b82af549d3a33def2
RETROARCH_STATE_SLOT ok mode=pce frame=33 time=11846841 compressed=yes compared_frames=73 compared_samples=136363 video_sha256=bb7d4f82aa364416b6cf433ce594c4b567bc3b2b2443f5f0ff910c955b51880b pcm_sha256=82624973254161ba9b953bdf6e2e66a5d85ae029e64c200b36977be4d18e3897
RETROARCH_STATE_CONTROL ok name=no-state-file pcm=differs
RETROARCH_STATE_AUTO ok frame=41 time=14718801 compressed=yes compared_frames=70 compared_samples=130753 video_sha256=36bb7f5c5ef3f83c6b68f6b8595873db6c6abd44829e7615a17cf30784d81ce3 pcm_sha256=c6c5121399c502e83882e6ad93b70ad46e9b13926c0019d52b111900a91ae22d
RETROARCH_STATE_CONTROL ok name=no-auto-state pcm=differs
RETROARCH_STATE_LEVELS ok rewind=unavailable run_ahead=unavailable
RETROARCH_STATE_CONTROL ok name=deterministic-info
RETROARCH_STATE_CONTROL ok name=raw-restore
RETROARCH_STATE_REFUSAL ok name=damaged reason=damaged
RETROARCH_STATE_REFUSAL ok name=truncated reason=length
RETROARCH_STATE_REFUSAL ok name=not-state reason=not_state
RETROARCH_STATE_REFUSAL ok name=hostile reason=invalid
RETROARCH_STATE_REFUSAL ok name=content reason=content
RETROARCH_STATE_REFUSAL ok name=profile reason=profile
RETROARCH_STATE_AUTO_REFUSED overwritten=yes
RETROARCH_STATE_PROOF_PASS
```

## What each case compares

The frontend runs one frame of a fresh boot before it applies a requested load,
so a loading process is compared from its capture frame 2. Video is compared
byte for byte with the last frames of the uninterrupted run. PCM after the
loading process's first 2000 stereo sample frames must be a suffix of that run's
PCM. The machine time and frame in the core's `state restored` line must equal
those in its `state saved` line. The frontend's own success messages and exit
status are not used as proof.

- **Slot, both console modes.** Process A holds Button I, saves slot 0 at the
  run where the button is released, then takes a later Button II press. Process
  B starts with `--entryslot=0` and receives only the later press. It shows the
  release colour, which a fresh boot with no input does not show, and then
  answers the press. Two runs of the input script without a save gave equal
  video and PCM.
- **Auto state.** One process quits with Button I held and auto save on. The
  next loads it with auto load on. The control is one uninterrupted process.
- **Missing file.** The same loading runs with no slot file, and with no auto
  state file, failed both the video and the PCM comparison and logged no
  restore. The runner requires both failures.
- **Levels.** With rewind and run-ahead turned on, the frontend reported both
  unavailable for the shipped `.info`. A scratch copy declaring
  `deterministic` gave neither line. Both runs set run-ahead to one instance.
- **Refusals.** The unmodified core bytes of a saved state, passed as an
  uncompressed file, restored and differed from the no-load run. Each changed
  or mismatched file logged the core's reason and its on-screen message
  request, restored nothing, and left the whole capture equal to the run
  without a load.

The state files of the success cases were compressed by the frontend, its
default (`compressed=yes`). The refusal files were raw core bytes, so that they
reach the core.

## Limits

- The refusal result covers each load the core refuses. A file that RetroArch
  rejects itself, such as a damaged compressed file, never reaches the core and
  gets no core message.
- A truncated block inside an uncompressed RetroArch container makes the pinned
  frontend hand the core a length beyond the frontend's own buffer. The core
  cannot detect this. It is upstream behaviour, read from the source, not run
  here and not worked around.
- A refused auto state can be replaced at quit when auto save is on. This run
  observed `overwritten=yes`.
- Netplay was not run. At the pinned source it needs the same deterministic
  level as run-ahead.
- The on-screen message was seen only as a request in the frontend log, not on
  a screen. Steam Deck behaviour was not observed.
- Install the module and the `.info` file together, and delete a stale
  `core_info.cache` when replacing a build without save states. The proof turns
  that cache off.
- Loading across builds, platforms or versions, and content other than the two
  authored fixtures, is outside this run.

The earlier [isolated-module result](../v1.18/retroarch-state-proof.md) stays
as history.
