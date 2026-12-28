# DC removal: filter, state and envelope 2

This note records the adapter's DC-removal high-pass, its saved state, the measured residual and the Linux regeneration of the
platform audio digests (DC-01 to DC-06). All evidence is tier E0: repeatability and integration of one build on one input. It is
not a hardware measurement, and no ledger entry moves to `supported`. The cutoff, the coefficient and the residual are properties
of the model, not of the hardware; no accuracy, compatibility or support claim is made.

## Identity

| Input or artifact | Identity |
| --- | --- |
| DuoSpool source revision | `8ae15a8ef2bdd6249870626e2a1f085b82c59021` |
| Host | Darwin arm64, macOS 26.6.2 |
| Date | 2026-12-18 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| Linux digest image | `ubuntu:24.04@sha256:2cdbdced2e493da98397988c0b9d4da21e8d4e4294a9bda51ee17d2df95e246a` (linux/amd64) |

## The filter

An integer first-order high-pass, applied per channel after the unipolar-to-s16 map (`ds_pcm_s16`) in the adapter's delivered
batch path. The structure is differentiator-first with a Q16 accumulator, the fraction retained in the feedback path, and an
output rounded half away from zero. It never shifts a signed value right: a shift floors, is implementation-defined for a
negative value, and leaves a truncation bias near 46% of the input offset at steady state.

| Constant | Value |
| --- | --- |
| `DS_DC_K` | K=37 |
| `DS_DC_R` | R=65499 (65536 − 37) |
| Accumulator | Q16, `int64_t` product |
| Output rounding | half away from zero, then an int16 clamp |
| Post-quantization cutoff | `(37/65536) * 111862 / (2*pi)` = 10.05 Hz |
| Response at the 27.3 Hz bottom tone | about −0.55 dB |
| Time constant | tau = 65536 / 37 ≈ 1,771 samples |
| Settle | 5 tau ≈ 8,855 samples ≈ 4.7 frames at 59.826 fps |

The cutoff and coefficient are an E0 modelling choice. They are not a measurement of any hardware filter, and the note does not
claim that hardware behaves this way.

## Measured residual

The standalone unit test (`build/gate/dc-block.out`, run by `--stage state`) feeds a step from zero, not a primed first sample:

```
DC_BLOCK_PASS constant_tail_mean=0 constant_bound=1 settle_index=1771 settle_band=1417-2125 step_peak=971 residual=-885
```

The 60-frame delivered stream (`--stage libretro`) and the state stage record the same filter in the adapter:

```
LIBRETRO_AUDIO_DUMP_STAGE ok bytes=448744 frames=112186 bipolar=1 post_settle_mean=0.23 mapping=ok evidence=none
STATE_STAGE ok bytes=95493 refusals=18 cases=149 members=98 regions=24/24 ranges=27 dc=ok dc_tail_mean=0 dc_settle=1771 dc_residual=-885
```

The Q16 residual freezes at −885, inside the test's ±1,024 bound (the plan's illustrative value was −884; both are inside the
bound and the marker records the measured one). The post-settle mean over the 60-frame `consumer-io` window is 0.23. No test was
weakened to fit a measurement; a floor-rounding mutant (`product >> 16`) freezes at −1,771 and fails the residual case.

## Two pre-change baselines, kept apart

These are different measurements and are not interchangeable.

**1. The fixture baseline (measured with `--dump-audio` on `consumer-io` before the change).** 224,372 samples, raw mean 485.73,
min 0, max 971, and zero negative samples. This is the authored fixture's own unipolar stream, and it is the reason the filter was
expected to move the audio digest at all.

**2. The owner's Deck QA report (2026-12-17).** Title A on DuoSpool v1.19-preview.3 was reported as very quiet on a
Steam Deck. Headless comparison against Beetle PCE Fast, both reaching the first stage with scripted Start and fire, measured
DC-removed PCM RMS of about -35 dBFS on DuoSpool and -32 dBFS on Beetle during the four-second firing window, a sampled gameplay
difference of about 1 to 4 dB, and a positive DC offset of about +880 to +900 S16 counts during firing where Beetle was near zero.
RetroArch was at 0 dB and unmuted, the Deck output was at 53%, and the comparison was core output on a fresh boot; the live
session the owner heard resumed a save state, so its exact scene and speaker output remain unmeasured.

The report is tracked in `.planning/todos/pending/2026-12-17-psg-level-and-dc-vs-beetle.md`. It is evidence about level and
offset, not a verdict, and it does not authorise a gain change. The post-change re-measure against Beetle is that todo's
obligation and may land after this phase: matched scenes and an authored tone, PSG scaling checked separately from DC, and raw PCM
compared against RetroArch's resampled output, with Beetle treated as a software reference. No gain, level scaling or resampling
changed in this phase; the post-settle mean above is the only audio level change recorded.

## State layout

The filter state is saved and restored in a named region after the carry. It is not a reuse of `reserved` and does not enlarge the
carry, so the `fields` golden row and the save comparison can see it.

| Region | Offset | Bytes |
| --- | --- | --- |
| Header | 0 | 96 |
| Carry | 96 | 2,792 |
| Filter | 2,888 | 12 |
| Core snapshot | 2,900 | 92,561 |
| SHA-256 | 95,461 | 32 |
| Total | | 95,493 |

The filter fields, in file order: `dc_l_acc` (4) at 0, `dc_l_prev` (2) at 4, `dc_r_acc` (4) at 6, `dc_r_prev` (2) at 10. A zeroed
filter is a valid state.

The envelope is 2. It is checked before the full length, hash, serial and epoch checks, so a real pre-milestone file (which is
large) is refused as a format mismatch: an envelope-1 file reports the older direction and an envelope-3 file the newer one, each
with its own player text, and play continues unchanged. A file shorter than the envelope field is refused earlier as `not_state`
(under 8 bytes) or `length` (8 to 11 bytes). Two different pre-reset play lengths give the same post-reset digest, proving the
filter state does not leak across a reset.

## Silent fixture and golden rows

`spr-basic` is the empty-audio case: `--digest` reports `nonzero_samples=0` through the filter, so the filter does not synthesise
a signal from silence.

The golden table grew from 15 to 22 rows: seven appended (the four `adapter` rows, the two `layout` rows and the `fields` row
re-keyed on envelope 2), no old row edited. `rows=` is the table's data-row count (22); `judged=` is the number of rows the tool
prints for the current envelope (15). The two counts differ by design and are reported separately.

## Linux regeneration of the platform audio digests

DC removal changes the delivered audio bytes, so the `consumer-io` and `psg-tone` audio digests moved. They were regenerated in a
pinned `ubuntu:24.04` linux/amd64 container (recorded in commit `6368b743`), not hand-edited. `spr-basic` stayed byte-identical
because it is silent, and all three frame digests are unchanged.

Image digest: `ubuntu:24.04@sha256:2cdbdced2e493da98397988c0b9d4da21e8d4e4294a9bda51ee17d2df95e246a`. This is the amd64
manifest digest; the multi-architecture index digest from `docker buildx imagetools inspect` is rejected by
`docker run --platform`, so the manifest digest is the pin.

The run, with the checkout mounted read-only and the outputs written to `build/linux-digest`:

```sh
docker run --rm --platform linux/amd64 \
  -v "$PWD:/src:ro" -v "$PWD/build/linux-digest:/out" \
  ubuntu:24.04@sha256:2cdbdced2e493da98397988c0b9d4da21e8d4e4294a9bda51ee17d2df95e246a \
  sh -c 'apt-get update &&
    apt-get install -y --no-install-recommends gcc libc6-dev cmake ninja-build make git ca-certificates cc65 &&
    cp -a /src /work && cd /work &&
    sh scripts/fixture-build &&
    cmake --preset gate &&
    cmake --build build/gate --target duospool_libretro libretro_harness &&
    for f in consumer-io spr-basic psg-tone; do
      build/gate/hosts/libretro/libretro_harness --digest \
        --core build/gate/hosts/libretro/duospool_libretro.so \
        --rom build/gate/fixtures/$f.pce --frames 60 > /out/$f.out || exit 1
    done'
```

The three outputs:

```
LIBRETRO_DIGEST ok frames=60 video_frames=60 nonblack=3686400 audio_frames=112186 nonzero_samples=224370 diagnostic=present frame_digest=e632626b14345e6328c2d2422abb794cc9778e20bca1dcf5572ec60ddfe5cbc2 audio_digest=08ef8f434e31bf97bc25f6c159a662a8eaa0df8a9ffdcd4227f420a833aa8e45
LIBRETRO_DIGEST ok frames=60 video_frames=60 nonblack=3684352 audio_frames=112186 nonzero_samples=0 diagnostic=present frame_digest=7089a7f9a823f7f9bb07a58bd404a084f55b9a6ec43c6bee8ff91e5804b45b2d audio_digest=b81b2405b1c71fe5c61b4c50b157c9e73c00210744bbd80a6c0a365aeaa0278a
LIBRETRO_DIGEST ok frames=60 video_frames=60 nonblack=0 audio_frames=112186 nonzero_samples=118232 diagnostic=present frame_digest=defe5059e4a7b5c797a007fa8428d93cf7586359b5d78c6c9c1a4a8586ea7a2a audio_digest=21643687af23aaf6f459d5f13cfcbe0216fb71c179de8ca7065382d0f53163e9
```

On macOS the same table was checked with the host build:

```
PLATFORM_DIGEST ok rows=3 frames=60 evidence=E0-repeatability-only
```

That is an observation only. No macOS or Windows equality is claimed from the Linux digest run; cross-platform equality is
re-established only at the release gate.

## Full gate

`sh scripts/check` on the revision above reaches `CHECK RESULT PASS`, and the state stage reports
`STATE_STAGE ok bytes=95493 … dc=ok`, so the DC-blocker test runs inside the full gate and the state size is the recorded 95,493
bytes.

## 2026-12-20 superseding post-change re-measure

This section supersedes the pre-change comparison in **Two pre-change baselines** above. It is E0: one
build on one machine, measured headlessly, and it authorises no gain change. It names no owner content;
`Title A` is the neutral label of the earlier section.

### Scene and window

| Half | Scene | Window |
| --- | --- | --- |
| Authored tone | `psg-tone`, tracer scene `tone_sel0`: select 0, F = 256, channel control `$1F` (channel on, attenuation 31), `R1 $FF`, `R5 $FF`, balance centred | key-on (`R4 $9F`) to key-off (`R4 $1F`) of that scene: 2,313 native frames, 83,280 to 527,460 master clocks after reset |
| `Title A` | 60 s scripted Start/fire run, `io_1000_d6_value=0` (the only value that produces sound for it) | 0-60 s, the whole run; five-second sub-windows range from -25.9 to -40.3 dBFS DC-removed, so the whole-run figure is an average and not a peak |

The scene and window are named rather than "the first N seconds": the tracer tone is about 21 ms inside a
run whose script player keeps playing other scenes, so a 2 s and a 5 s capture see different audio.

### Measured on the native sink

Raw RMS and the raw DC mean come from the u32 `pcm.dspa` sink on the s16-mapped scale that
`scripts/pcm-diff` uses (`x_s16 = x * 32767 / 6094848`); the DC-removed RMS subtracts the window mean
from the same frames. Two runs of each half gave identical `pcm.dspa` and `psg.dspe` digests.

| Half | Raw RMS | Raw DC mean | DC-removed RMS |
| --- | --- | --- | --- |
| Authored tone (both channels identical) | -20.27 dBFS | +2731.15 S16 counts | -26.10 dBFS |
| `Title A` (60 s run, whole window) | -27.76 dBFS | +811.46 S16 counts | -29.75 dBFS |

The raw DC mean is the PSG offset the filter removes; the delivered streams below carry a near-zero mean.
PSG scaling is the DC-removed (AC) level, kept separate from the offset. On `Title A` the raw DC mean
ranges from about +106 to +1336 S16 counts across five-second play windows, which brackets the pre-change
+880 to +900 firing offset; that pre-change figure was a delivered-stream offset, and the delivered stream
now carries a near-zero mean.

### Reference half (Beetle PCE Fast)

The authored `psg-tone` scene was captured through the pinned Beetle PCE Fast `2e08e70` in the plan-60-01
container (RetroArch `69a4f0ea`), with one recorder for both cores. The container accepts authored scenes
only, so owner content never enters it; the `Title A` half stays on the native runner.

The table below is the first measurement of that pair, taken over a 2.006 s window from capture sample 0
with the window sliced by each capture's own native rate. It was recorded before the window start was
anchored, so it is history and is not comparable with a run of the current instrument: the shipped
instrument now starts the window at the comparison anchor and derives its duration from each capture's own
frame rate and sample rate, which moves both values on a re-run. The two captures are also not sample-
aligned: the DuoSpool capture carries about 0.48 s of the scripted audio and the Beetle capture about
0.15 s, so even an anchored window would not be a matched level comparison.

| Half | DC-removed RMS | DC mean |
| --- | --- | --- |
| DuoSpool delivered capture (111,862 Hz) | -33.33 dBFS | 0.00 |
| Beetle delivered capture (44,100 Hz) | -35.95 dBFS | -0.08 |

Both delivered streams are post-filter, so their raw RMS is already DC-removed and both means are near
zero. The 2.6 dB difference reflects how much of the scene each window holds as much as level. It is E4
triage, not a level verdict; the table is a recorded first measurement, not a current comparison.

### The two filters

- DuoSpool: integer first-order high-pass, K = 37, post-quantization cutoff **10.05 Hz**.
- Beetle PCE Fast: **Blip** high-pass, `bass_freq 10`, cutoff about **10 Hz**.

Both cutoffs are close, so a DC-removed comparison isolates PSG scaling from the offset; a raw comparison
does not.

### Native versus resampled

**Native-versus-resampled:** over the same 2.006 s window the native `pcm.dspa` reads -29.91 dBFS
DC-removed and a 48 kHz decode of the DuoSpool delivered capture reads -33.38 dBFS, a 3.47 dB frontend
delta; decoding the same capture at its native 111,862 Hz reads -33.33 dBFS, so the resampling step itself
accounts for 0.05 dB and the rest is the frontend's window and delivery path. The delta is recorded on
this line and is never folded into a core comparison.

### No gain change

No gain, level scaling or resampling changed in this measurement, and it authorises no gain change. The
Deck's 53 % output is the owner's listening impression, not a measurement. A matched cross-core gameplay
comparison on `Title A` is not part of this re-measure; the authored tone is the matched reference, and
the `Title A` figures are the owner-local half only. All of this is E0 repeatability of one build on one
machine, and no accuracy or support claim follows.
