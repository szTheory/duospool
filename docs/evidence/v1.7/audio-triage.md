# v1.7 audio triage: the matched raw capture and the weak/garbled split

**Reviewed:** 2026-12-14 by `gsd-executor` (plan 26-04)
**Scope:** the matched capture under `pce-hucard-2btn@r1`, `mapper=plain`, `byte_order=pce`, `header=none`, the seven OPEN-field bindings (`io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=263`, `psg_tick_divisor=6`, `powerup_policy=zero`, `content_byte_order=pce`, `content_copier_header=refuse`), at 300,000,000 mclk, with one deterministic scripted input (`audio-scene.dsin`) from boot through title/attract into the first SFX. Rights-clean summary only; no commercial content, content checksum or owner-local path is named or included.

## Matched capture

Four titles are captured at the same scene, input script, seven bindings and 300,000,000 mclk bound: the two failing titles (Title E and Title F) and the two working 512K controls (Title D and Title B). Each directory is complete and digest-consistent through the runner's `--summary` verify gate; because only `progress,time,psg,pcm` are requested, the audio-only run reports the `dsvr_absent` result after that gate, and every artifact has `lost=0`.

The scene reaches the first-SFX window: both failing titles emit PSG register writes and non-zero PCM samples well past the last scripted event (the press and release at 120,000,000 and 120,500,000 mclk), so the 300,000,000 mclk bound is used for all four runs of every comparison with no extension.

The audio-stream values only (not input content values):

| run | pcm.dspa bytes | pcm records | pcm lost | pcm sha256 | psg.dspe bytes | psg records | psg lost | psg sha256 |
|-----|---------------:|------------:|---------:|------------|---------------:|------------:|---------:|------------|
| failing-title-e | 12500041 | 1562501 | 0 | `e3734bc1cd8c82b8b88f4d02d180b27382beb1a72768aa443ff2e0bcc4de965a` | 4720913 | 196704 | 0 | `4b224e1d94bc6f69f0389e1d80da1716fe38c6cc334a12c787a174cceab41a26` |
| failing-title-f | 12500041 | 1562501 | 0 | `82f37084528466b41318c56580f34b2fc28b84683782db375511a35047f1acc0` | 597353 | 24889 | 0 | `2386ef10b1f6e7c38b277280a78355aed57e484521480d1dba111c702dfcb23d` |
| control-title-d | 12500033 | 1562500 | 0 | `f6c810785916842946790963be3715867a62f1eb9455642805811213c6a6bc14` | 3140273 | 130844 | 0 | `91b938546db42f28211e70116e0e5ba1c76e0a3c56a6e51622282a202770b24f` |
| control-title-b | 12500041 | 1562501 | 0 | `9eb18269b569b989d41b297bf8f9315436f06916ca1f5c8e52da0f697de357c0` | 17 | 0 | 0 | `24b122cf835a79aba29384576523cd1b20c4d239d8890044a47d6a0f90baa78e` |

The DSPA capture window is identical across the four runs: `sample_mclk=192` and `first=0`. The runner's byte budget was raised above its default (the runner's pre-run worst-case PSG estimate at one record per 6 mclk exceeds the 256 MiB default before 300,000,000 mclk), so the budget is not a truncation of the captured streams: every stream is whole-record framed and `lost=0`.

## Reports

Each failing title is compared against each working control with `scripts/pcm-diff`, side a the failing title and side b the control. The differ asserts the identical profile, mapper, byte order, header, seven bindings, input and capture window before decoding, so a mismatch would be a typed refusal, not a divergence. Only the first-diff, metric, event and class rows are quoted; the differ's input content hashes are withheld.

**Title E (side a) versus Title D (side b):**

```
PCM_FIRST_DIFF frame=130585 mclk=25072320 side=L a=46508 b=0 evidence=none
PCM_METRIC side=L scale=u32 peak=2700354 dc=601401 clip=0 crossings=1664 diffmag=9416691025 evidence=none
PCM_METRIC side=R scale=u32 peak=2700354 dc=611004 clip=0 crossings=1751 diffmag=9484077553 evidence=none
PCM_METRIC side=L scale=s16 rms=4090 evidence=none
PCM_METRIC side=R scale=s16 rms=4145 evidence=none
PCM_EVENTS a=196704 b=130844 same=no evidence=none
PCM_CLASS garbled reason=events evidence=none
```

**Title E (side a) versus Title B (side b):**

```
PCM_FIRST_DIFF frame=130585 mclk=25072320 side=L a=46508 b=0 evidence=none
PCM_METRIC side=L scale=u32 peak=2700354 dc=601401 clip=0 crossings=1664 diffmag=9416691025 evidence=none
PCM_METRIC side=R scale=u32 peak=2700354 dc=611004 clip=0 crossings=1751 diffmag=9484077553 evidence=none
PCM_METRIC side=L scale=s16 rms=4090 evidence=none
PCM_METRIC side=R scale=s16 rms=4145 evidence=none
PCM_EVENTS a=196704 b=0 same=no evidence=none
PCM_CLASS garbled reason=events evidence=none
```

**Title F (side a) versus Title D (side b):**

```
PCM_FIRST_DIFF frame=65606 mclk=12596352 side=L a=295614 b=0 evidence=none
PCM_METRIC side=L scale=u32 peak=764274 dc=119853 clip=0 crossings=1362 diffmag=5609448626 evidence=none
PCM_METRIC side=R scale=u32 peak=764274 dc=119853 clip=0 crossings=1362 diffmag=5609448626 evidence=none
PCM_METRIC side=L scale=s16 rms=855 evidence=none
PCM_METRIC side=R scale=s16 rms=855 evidence=none
PCM_EVENTS a=24889 b=130844 same=no evidence=none
PCM_CLASS garbled reason=events evidence=none
```

**Title F (side a) versus Title B (side b):**

```
PCM_FIRST_DIFF frame=65606 mclk=12596352 side=L a=295614 b=0 evidence=none
PCM_METRIC side=L scale=u32 peak=764274 dc=119853 clip=0 crossings=1362 diffmag=5609448626 evidence=none
PCM_METRIC side=R scale=u32 peak=764274 dc=119853 clip=0 crossings=1362 diffmag=5609448626 evidence=none
PCM_METRIC side=L scale=s16 rms=855 evidence=none
PCM_METRIC side=R scale=s16 rms=855 evidence=none
PCM_EVENTS a=24889 b=0 same=no evidence=none
PCM_CLASS garbled reason=events evidence=none
```

The first differing DSPA frame is 130585 at 25,072,320 mclk for Title E and 65606 at 12,596,352 mclk for Title F (absolute machine time `(first+frame)*192`, `first=0`). Every pairing carries the same failing-side metric family: Title E peak 2,700,354, DC 601,401/611,004, RMS 4090/4145 (s16-mapped), clipping 0; Title F peak 764,274, DC 119,853, RMS 855, clipping 0. The event streams differ in count in every pairing (`a=196704 b=130844`, `a=196704 b=0`, `a=24889 b=130844`, `a=24889 b=0`), so `PCM_EVENTS same=no` and the closed table reports `garbled reason=events` in all four.

## Weak or garbled

Both failing titles report the same class, `garbled reason=events`, and the signal that carries it is the normalized DSPE event-stream difference (reg/value/chan/effect/wave-index/post), which the table checks before discontinuity, period and DC. This is a content difference, not a waveform defect: two distinct titles program different music and effects, so their event streams differ by construction, and the event-equality signal therefore fires on every cross-title pairing. On the metric families that would carry a genuine garbled signature, neither failing title adds clipping (clipping 0 on every side of every run). The classifier's DC signal is not reached in these pairings: `events` fires first for every cross-title pairing, so the recorded class does not exercise the DC check. The failing titles' own unipolar-sum DC-to-peak ratios, from the quoted metric rows, are 601,401/2,700,354 ≈ 22.3% (L) and 611,004/2,700,354 ≈ 22.6% (R) for Title E and 119,853/764,274 ≈ 15.7% for Title F; they are recorded as observations only and are not compared against a control ratio by the differ.

The two failing titles are recorded separately because they differ in level. Title E emits a stronger core stream than Title F (peak 2,700,354 versus 764,274; RMS 4090/4145 versus 855). Title F emits a lower-level but non-silent, unclipped stream (peak 764,274, RMS 855, clipping 0). A lower level alone is not the table's `weak` class here, because `weak` requires an unchanged event stream and the event stream is a different title's; the level difference is recorded as an observation, not attributed to a core fault.

The Title B control is not a healthy audio reference at this matched scene: it emits no PSG register writes (`psg.dspe` records 0) and its PCM stream is entirely zero (peak 0, RMS 0), so a pairing against it cannot separate a failing title's signature from simple silence. The healthier control used for the level and waveform reading is Title D, which emits 130,844 PSG records and a non-zero, unclipped PCM stream.

## Core versus host

Three streams are kept separate, each with its own scope.

The core stream is the runner's `pcm.dspa` (u32 left/right stereo sum every 192 mclk) and `psg.dspe` (24-byte PSG write records). This is the stream the Reports and Weak-or-garbled sections above read; it is the raw PSG behaviour before any host mapping.

The adapter stream is the libretro harness `--dump-audio` s16 capture. Its values are the unipolar map of the core values by `ds_pcm_s16` (`0 -> 0`, `6,094,848 -> 32767`), with no DC removal and no high-frequency roll-off, as recorded at `hosts/libretro/libretro.c:165-169` and proven by the Plan 03 mapping check (`0 -> 0`, `1 -> 0`, `32768 -> 176`, `6094848 -> 32767`). It is the exact interleaved s16 batch the adapter delivers before any frontend step.

The frontend/macOS resampling stream is an owner observation only. The macOS host routes the adapter's raw PCM to `AVAudioSourceNode`; no committed resampler exists and no resampling comparison is claimed here.

The core-defect rule is applied exactly: a core defect is named only when the failing title's core `pcm.dspa`/`psg.dspe` shows the weak/garbled signature at the matched scene under identical bindings while a working control is healthy. It does not fire. Both failing titles emit non-zero, unclipped core audio (Title E peak 2,700,354, Title F peak 764,274, clipping 0 both), and the only firing signal, `reason=events`, is the content difference between distinct titles rather than a core-side waveform, clipping, period or DC defect. Against the healthy Title D control, neither failing title's core stream isolates a signature attributable to the core. The Deck symptom (weak/garbled SFX) is therefore not reproduced in the headless core streams; it stays an owner-only frontend observation.

## Branch

**Branch:** no core defect; frontend/content finding

## No twin

The branch is `no core defect; frontend/content finding`, so this plan authors no twin and no control. `fixtures/src/audio_twin.s`, its `.aexp` literals, its checks, its manifest, `tests/conformance/cases/audio_twin.toml`, the `audio_twin` line in `tests/conformance/REQUIRED` and `tests/controls/audio-twin/` are all absent by design, and the frontend/content finding stands.

The no-core proof is re-asserted: `DS_BEHAVIOUR_EPOCH` remains `6u`, and the diff over `src/core` and `profiles` is empty. The existing authored audio cases stay green (`sh scripts/check --stage audio-check` and `sh scripts/check --stage conformance` pass, as do the inventory and licences stages), so no regression load was added and none was lost. The Deck symptom stays an owner-only frontend observation. This record is E0/E4 only; every result is `evidence: none`, no support status is asserted, and no accuracy, compatibility or hardware claim is made.

## No core or profile change

No core or profile change is made. `DS_BEHAVIOUR_EPOCH` remains `6u`, no file under `src/core` or `profiles` changed, and the diff over both paths is empty. The only product-side edit in this plan is the optional `--max-bytes` forwarding added to the owner-local differ `scripts/pcm-diff` so a 300,000,000 mclk capture fits the runner's worst-case budget estimate; it changes no core, profile, adapter or public-API file and the `pcm-diff` gate stage stays green.

## Evidence tier

The evidence is E0 repeatability and E4 differential-triage only. It is not a hardware measurement, and no support status, accuracy or compatibility claim is made. Every observation is `evidence: none`.

## Superseded in part (2026-12-18)

Phase 52 added an adapter DC-removal high-pass, so the sentence above in "Core versus host" that describes the adapter stream as having "no DC removal" now describes v1.7 and is retained as the historical observation it is. From v1.20 the adapter applies an integer first-order high-pass at about 10 Hz after the unipolar-to-s16 map and delivers a bipolar s16 batch. The cutoff, the coefficient, the state layout and the measured residual are recorded in `docs/evidence/v1.20/dc-removal.md` as E0 modelling choices, not hardware measurements. The v1.7 finding itself is unchanged: no core defect was found, and the Deck symptom remains an owner-only frontend observation.
