# Reference differential: a matched-scene instrument and its first run

This note records an on-demand differential between DuoSpool and a pinned Beetle PCE Fast inside one
pinned RetroArch build, and the result of its first run. All evidence is tier E4: differential triage
only. It describes what two emulators produced on one matched scene at two recorded revisions. It is not
a hardware comparison, it prints no percentage and no match rate, and it is not a support claim. No
ledger entry moves to supported because of it.

## Method

One pinned RetroArch build (`69a4f0ea`) and one recorder produce both captures. The two cores are the
DuoSpool core at `e6742b314068bfd7981789b234f415cc9b296fbd` and Beetle PCE Fast at
`2e08e70fdb558ad865b738d48ffab5b03c4716e7`. The console value is TG-16 for DuoSpool and the core default
for the reference. A mismatch in the frontend build, either core revision, the console value or the core
option set refuses the comparison instead of reporting a divergence.

Alignment is anchor-based: the first non-black frame, or the first sustained audio, anchors both
captures, and the comparison point is the 120-frame window after the anchor, with a one-frame tolerance
and re-anchoring at scene changes. The comparison uses derived features only: non-black fraction, a 32x30
luminance grid mean absolute delta over a common 240-row space, RMS in dBFS, DC mean, zero crossings and
stereo balance. It never compares pixels, hashes or frame indices.

DuoSpool's native runner is the machine-time ground truth; the frontend's machine-time delta is recorded
on its own line and never folded into a core comparison. Input is one logical event list rendered per
core, because the two cores map the pad's I and II to opposite buttons.

## The ten pre-registered classes

Ten divergences were recorded before the first comparison, so a difference in this table can never be
reported as a finding. Every result is one of these classes; only an `unlisted` result is a triage lead.

| # | Class token | Divergence | DuoSpool | Beetle (pinned) | Observable feature | Established by |
|---|-------------|-----------|----------|-----------------|-------------------|----------------|
| 1 | `mapper_512k` | 512K banks at or above 0x40 | `b mod 64` | `0x20 + (b and 0x1F)` | a bank-read probe painting the byte read from a bank at or above 0x40 | `src/core/mapper.c`; the pinned `libretro.c` 0x80000 branch |
| 2 | `mapper_768k` | 768K banks 0x60 to 0x7F | `0x40 + (b and 0x1F)` | 0xFF, a flat copy into a 0xFF-filled space | a bank-read probe at bank 0x60 | `src/core/mapper.c`; the pinned `libretro.c` generic branch |
| 3 | `mapper_above_file` | 128K and 256K banks past the file | mirror, `b mod 16` and `b mod 32` | 0xFF, a flat copy | a bank-read probe at bank 0x10 (128K) and 0x20 (256K) | `src/core/mapper.c`; the pinned `libretro.c` generic branch |
| 4 | `console_value` | 0x1000 bit 6 | TG-16 gives 0, PCE gives 1 | always 0 | the io-probe paint or black outcome; a refusal when DuoSpool is not TG-16 | `scripts/retroarch-fixture.py`; the pinned input source |
| 5 | `frame_length` | frame length | profile-bound 263 lines | guest-selected 262 or 263 | derived frame period and audio samples per frame | `src/core/beam.c`; the pinned `vdc.c` |
| 6 | `audio_rate_synthesis` | audio rate and synthesis | 111,862 Hz, direct PSG | 44,100 Hz, a band buffer | the decoded sample rate and the RMS and crossing gap | `hosts/libretro/libretro.c`; the pinned `libretro.c` |
| 7 | `recorded_geometry` | recorded geometry | 256x240, no scaling | 256x240 delivered, 256x243 recorded | the decoded width and height | `hosts/libretro/libretro.c`; the pinned `libretro.c`; the recorder |
| 8 | `hires_blind_spot` | hires 320 and 512 | clipped to 256 | 320 and 512, downscaled by the recorder | active width against capture width | `hosts/libretro/libretro.c`; the pinned `vdc.c`; the recorder |
| 9 | `input_mapping` | RetroPad A and B | I=B, II=A | I=A, II=B | the same joypad event pressing opposite buttons; a press-response probe | `hosts/libretro/libretro.c`; the pinned `libretro.c` |
| 10 | `header_handling` | content header | declared, refused | a 512-byte strip when the size has that bit set | identical unheadered bytes passed to both; a headered file shifts the reset vector | `scripts/sweep-library`; the pinned `libretro.c` |

Rows 1 to 3 are emitted by the three bank probes and row 4 by the io-probe. A probe's class is the
pre-registered label fixed by the scene, not a classifier output. Rows 4, 9 and 10 are controlled by
construction (TG-16 only, per-core input rendering, unheadered bytes); if one of them appears, the
harness is misconfigured and the comparison should refuse. Rows 5 to 8 are pre-registered but are not
measured by the current run path: the generic scene emits non-black fraction, the grid delta, RMS, DC,
zero crossings and balance, and no run emits a frame-period, audio-rate, recorded-geometry or
active-width feature. Only an `unlisted` result from the generic path is a triage lead.

The measured palette difference on the `consumer-io` scene is recorded as an `unlisted` lead, not a known
class: DuoSpool paints palette entry 0x0166 as (146,182,219) and the pinned reference paints it as
(0,0,248), while the `bg-basic` scene agrees between the two. It is a fixture-specific rendering
divergence, not a systematic palette-table difference.

## The first run

Five scenes ran in the pinned container: the 128K, 256K and 768K bank probes, the io-probe and the
authored `psg-tone`.

- The three bank probes confirm the two ledger discrepancies on both cores: DuoSpool paints the byte read
  from the mirrored file, and the pinned reference paints black because it reads 0xFF above the file. The
  128K and 256K probes classify as `mapper_above_file` and the 768K probe as `mapper_768k`, all
  pre-registered.
- The io-probe records bit-6 = 0 on both sides, with `duo_source=observed-native` and
  `beet_source=source-derived`. The probe paints nothing a capture can read, so the reference value comes
  from its source, and the row never presents a citation as a capture observation.
- The `psg-tone` scene is the one `unlisted` lead. Its RMS delta is 2.65 dB, inside the 6.0 dB tolerance,
  but the video features differ (DuoSpool paints a blank field while the reference shows its power-on
  default) and the zero-crossing counts differ, 1904 against 278. The video difference is a core/render
  difference; the crossing difference is also affected by the instrument, because the two captures carry
  different amounts of the scripted audio (about 0.48 s on DuoSpool and 0.15 s on the reference) even
  under the anchored, rate-derived window. It is a lead for the next phase, not a verdict.

The generated report stays untracked; this note is the committed record. The instrument changed after
this run (the audio window now starts at the anchor, and the grid reads a common 240-row space); a re-run
of the current instrument on the five named scenes reproduced these six values exactly (the audio anchor
is 0 for `psg-tone`, and the common-row grid leaves this scene's values unchanged).

## Disposition: instrument and render

This section assigns each divergent feature from the first run to either the instrument (the recording
window, where the two captures are not comparable) or the renderer (what the core painted). It also
records the two video palette differences as `real_divergence` candidates at scene level. A candidate is
a lead, not a verdict: it becomes a `real_divergence` only when a probe reproduces it.

| Scene | Divergent feature | Observation | Contribution | Basis |
|-------|-------------------|-------------|--------------|-------|
| `psg-tone` | `nonblack_fraction` and `grid_mean_abs_delta` | DuoSpool paints a blank field (non-black fraction 0.0) where the reference shows its power-on default (1.0); the grid delta of 250 follows from that blank field | render-shaped | the video features read what each core painted |
| `psg-tone` | `crossings` | 1904 against 278 over the same 120-frame window | instrument-shaped | the two captures carry different amounts of the scripted audio (about 0.48 s on DuoSpool and 0.15 s on the reference), and the window holds 224,374 samples at DuoSpool's native rate against 88,456 at the reference's rate, so a raw crossing count is not comparable across the two streams |
| `psg-tone` | video palette | DuoSpool paints a blank field where the reference shows its power-on default | render-shaped candidate | the authored `psg-tone` scene exhibits it; a probe (a register or VRAM write, or a capture) is what would reproduce it |
| `consumer-io` | video palette | DuoSpool paints palette entry 0x0166 as (146,182,219) and the reference as (0,0,248), while `bg-basic` agrees | render-shaped candidate | the authored `consumer-io` scene exhibits it; the observation is carried from the committed record, not re-measured here |

The crossing difference is instrument-shaped because the comparison window is a duration, not a sample
count: each side is decoded at its own rate, so the two streams carry different sample counts and
different amounts of the scripted audio even under the anchored window. The pre-registered
`audio_rate_synthesis` class already names the rate and synthesis difference. The crossing count is
therefore not evidence of a render divergence.

The two video palette differences are render-shaped candidates at scene level. Each is recorded against
the authored scene that exhibits it, and neither is a verdict: no probe has reproduced either one yet.
The `consumer-io` observation is carried from the committed record, not re-measured here. The
regenerated report used for this note holds the `psg-tone` rows; the five-scene first run is recorded
above, and its numbers are reproduced by the regenerated run.

## Measured deltas and the classifier tolerances

Each value below is the largest absolute delta the first run measured for that feature. They are observed
deltas, not the classifier's thresholds. The classifier's tolerances are separate and set in the
instrument, and every feature row prints its own `tolerance=`: nonblack_fraction 0.15, grid_mean_abs_delta
40, rms_db 6, dc_mean 50, crossings 0.5, balance_db 6. A measured delta above its tolerance is what makes
a feature divergent; the measured maxima below are not used as thresholds.

```
nonblack_fraction=1.000000
grid_mean_abs_delta=250.000000
rms_db=2.645607
dc=0.084758
crossings=1626.000000
balance_db=0.140999
```

## Limits

Triage only. Only the five named scenes, at the two recorded core revisions, in the one pinned frontend
build, are covered; a difference on any other scene is outside this note. The features are derived, so a
matching set of features says two captures are alike on those features and nothing more. This note prints
no percentage and no match rate, and it is not a support claim: no entry is promoted, and no hardware
oracle is involved.

## Disposition of the two E4 leads (2026-12-20)

This dated section records the disposition of the two E4 leads — the `psg-tone` lead from the first
run and the carried `consumer-io` observation — and the escalation that follows. It restates the split
above and adds the owner decision path; it changes no core or runner C source.

- The `psg-tone` crossing difference is an instrument contribution: the two captures carry different
  amounts of the scripted audio and different sample counts over the same window, so the crossing count
  is not comparable between the two streams. It is not a render finding.
- The `psg-tone` video difference is a render-shaped `real_divergence` candidate at scene level,
  exhibited by the authored `psg-tone` scene; no probe has reproduced it yet.
- The `consumer-io` video palette difference is a render-shaped `real_divergence` candidate at scene
  level, carried from the committed record and exhibited by the authored `consumer-io` scene; it is
  not re-measured in this run.

Each candidate is escalated to the owner with the authored scene named as the fixture that exhibits
it; no probe has reproduced it yet. No core or runner C
source changes here; the escalation records the lead and stops. A core-behaviour change, if the owner
approves one, is a separate phase: it bumps the epoch and records the old and new digests in its own
commit, so this record survives beside the new one. This section states no percentage, carries no
64-hex input hash and no owner-local path, and makes no support claim.

## Related

- `docs/evidence/v1.21/triage.md` — how the `unlisted` leads are classified.
- `docs/compatibility-baseline.md` — the maintainer guide.
