# Golden floor measurement

This note records the measured floor observations that back `tests/state/floors.tsv` (FLOOR-01, FLOOR-03). All evidence is tier
E0: repeatability of one build on one input. The observations are liveness/structural checks on DuoSpool's own video record
format and PCM sink, following the `first_display` STRUCT precedent. They describe what this build wrote, not hardware
behaviour. No hardware oracle is used, no title is named, and no accuracy or compatibility statement is made. The floors exist so
that a uniform frame or a silent buffer cannot pass as evidence; they are not a claim that a fixture is emulated well.

## Identity

| Input or artifact | Identity |
| --- | --- |
| DuoSpool source revision | `d61f28f0d5c012c65847603719bb5f6501c58bbb` |
| Host | Darwin arm64 |
| Date | 2026-12-17 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| ca65 / ld65 | V2.18 |

## Raw observations

One line per fixture times console, printed by the golden tool in the same pass that hashes the `output` row. Fixture order,
then console order (tg16, then pce):

```
GOLDEN_FLOOR fixture=consumer-io console=tg16 video_nonblack=430080 video_distinct=1 pcm_nonzero=7200 pcm_peak_to_peak=180637
GOLDEN_FLOOR fixture=consumer-io console=pce video_nonblack=430080 video_distinct=1 pcm_nonzero=7200 pcm_peak_to_peak=180637
GOLDEN_FLOOR fixture=spr-basic console=tg16 video_nonblack=428032 video_distinct=6 pcm_nonzero=0 pcm_peak_to_peak=0
GOLDEN_FLOOR fixture=spr-basic console=pce video_nonblack=428032 video_distinct=6 pcm_nonzero=0 pcm_peak_to_peak=0
```

`video_nonblack` counts non-black colour words over all display records in the run; `video_distinct` is the most distinct
colours seen in one display record; `pcm_nonzero` counts 8-byte frames with a non-zero channel; `pcm_peak_to_peak` is the
maximum minus the minimum over both channels. `consumer-io` fills the background with one solid colour, so its records are flat
by design (`video_distinct=1`). `spr-basic` draws sprites and a background stripe but writes no PSG register, so its PCM is
silent.

## Derived table

`tests/state/floors.tsv` is derived from these lines by hand; the tool has no record mode and never writes the table. A flag of 1
requires the property; a flag of 0 means "not required", never "must be false".

| fixture | console | property | flag |
| --- | --- | --- | --- |
| consumer-io | tg16 | nonblank | 1 |
| consumer-io | tg16 | video_varies | 0 |
| consumer-io | tg16 | nonzero | 1 |
| consumer-io | tg16 | audio_varies | 1 |
| consumer-io | pce | nonblank | 1 |
| consumer-io | pce | video_varies | 0 |
| consumer-io | pce | nonzero | 1 |
| consumer-io | pce | audio_varies | 1 |
| spr-basic | tg16 | nonblank | 1 |
| spr-basic | tg16 | video_varies | 1 |
| spr-basic | tg16 | nonzero | 0 |
| spr-basic | tg16 | audio_varies | 0 |
| spr-basic | pce | nonblank | 1 |
| spr-basic | pce | video_varies | 1 |
| spr-basic | pce | nonzero | 0 |
| spr-basic | pce | audio_varies | 0 |

## The nonblank false case

The committed table has no 0 flag for `nonblank`: both fixtures paint, so `video_nonblack` is non-zero for all four pairs. The
false case is supplied by the blank-mutant control in the `state-golden-negatives` stage, which makes the recorded video all
black and must report `GOLDEN_FLOOR_BLIND`. A 0 flag is never set for a painting fixture, because that would contradict the
measurement and weaken the floor.

## Golden rows

All 15 committed golden rows in `tests/state/golden.tsv` are byte-identical before and after the change; no digest was recorded
or edited. The observations are computed from the same buffers the `output` row hashes, so a floor cannot disagree with the row
it protects.
