# v1.7 bounded sweep: the staged black titles by first divergence and non-black count

**Reviewed:** 2026-12-14 by `gsd-executor` (plan 27-02)
**Scope:** the four staged titles under `pce-hucard-2btn@r1`, `mapper=plain`, `byte_order=pce`, `header=none`, the seven OPEN-field bindings (`io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=263`, `psg_tick_divisor=6`, `powerup_policy=zero`, `content_byte_order=pce`, `content_copier_header=refuse`), at 22,000,000 mclk. Rights-clean summary only; no commercial content, content checksum or owner-local path is named or included.

## Inventory

The roadmap names twelve black titles. Four images are staged: the two black titles Title A and Title B, and the two working controls Title C and Title D. The other ten named black titles are listed below and are not staged.

| title | size class | staged | role |
|-------|-----------|--------|------|
| Title A | 128 KiB | staged | black |
| Title G | 256 KiB | not staged | black |
| Title H | 256 KiB | not staged | black |
| Title I | 256 KiB | not staged | black |
| Title J | 384 KiB | not staged | black |
| Title K | 384 KiB | not staged | black |
| Title L | 384 KiB | not staged | black |
| Title M | 384 KiB | not staged | black |
| Title B | 512 KiB | staged | black |
| Title N | 512 KiB | not staged | black |
| Title O | 512 KiB | not staged | black |
| Title P | 512 KiB | not staged | black |
| Title C | 128 KiB | staged | control |
| Title D | 512 KiB | staged | control |

The counts are stated separately so the named list is not confused with the coverage. The inventory holds twelve named black titles; ten probe-reproduced and two unprobed. Four staged images are swept here: two black titles and two working controls. Eight probed black titles are named but not staged. The identity of the two unprobed titles is not recorded in committed evidence; this note does not infer which two they are.

## Reports

Only the four staged `SWEEP_TITLE` rows are quoted, grouped by size class, with metrics only. No hash, path or input content value is quoted.

128 KiB class:

```
SWEEP_TITLE title=title-a role=black class=write_ledger frames_nonblack=0 nonblack_max=0 evidence=none
SWEEP_TITLE title=title-c role=control class=none frames_nonblack=44 nonblack_max=125 evidence=none
```

512 KiB class:

```
SWEEP_TITLE title=title-b role=black class=write_ledger frames_nonblack=0 nonblack_max=0 evidence=none
SWEEP_TITLE title=title-d role=control class=none frames_nonblack=45 nonblack_max=256 evidence=none
```

## Classification

Each staged title carries one class. Title A and Title B are `write_ledger` with `frames_nonblack=0`; Title C and Title D are `none` with a positive non-black count. This matches the Phase 23/24 finding in [root-cause.md](root-cause.md): the first divergence is the `vdc_vce` write-ledger layer, the frame-0 line-2 eight-wide record is the shared power-on default and is not the classifier, and the mechanism is the boot-time `$1000` bit-6 probe under `io_1000_d6_value=1`. The sweep confirms the class for the staged titles; it does not claim a fix and does not attribute the class to a core defect.

## Audio cross-reference

Title E and Title F are the two Phase 26 audio titles. Their result is recorded in [audio-triage.md](audio-triage.md) as no core defect; a frontend/content finding. They are not black titles and are not classified by this sweep; the sweep classifies video only.

## Deck retest

Recorded by plan 27-03 after the owner checkpoint; the Deck is an integration observation, not the evidence.

## Branch

**Branch:** no core defect; the boot-time $1000 bit-6 modelling assumption

The branch mirrors [root-cause.md](root-cause.md) and [no-core-change.md](no-core-change.md). No core, profile or binding-default change follows from the sweep.

## No core or profile change

`DS_BEHAVIOUR_EPOCH` remains `6u`. No `src/core` or `profiles` file changed, no title special-case was added, and no binding default changed.

## Evidence tier

The evidence is E0 repeatability only. It is not a hardware measurement, and no support status, accuracy or compatibility claim is made. Every observation is `evidence: none`.
