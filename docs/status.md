<!-- SPDX-License-Identifier: Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# What has been checked

This page records what each part of DuoSpool has been tested against, and what each result does not show.
For the list of supported entries and the evidence tiers, see [Status in the README](../README.md#status).

## Evidence tiers

E0 means a run repeats with the same result. E1 means the behaviour equals what a cited manual page says.
E2 is a verdict from a test program written for this project, E3 a measurement on real hardware,
and E4 a comparison with another emulator.

## Core and fixtures (phases 1 to 3)

Phases 1 to 3 are complete locally. The core is a deterministic machine shell that accepts or refuses plain HuCard bytes under a named
profile, and it executes the authored fixture suite through a bounded run measured in master clocks. Every outcome comes from a
fresh, headless, repeatable run, and a matching hash proves repeatability only.

## Video (phase 4)

Phase 4 (raw video from the VDC and the VCE) is complete locally for its background, interrupt, DMA, palette and dot-clock scope. Sprites
were split off at the cut line into Phase 4.1, described in the next section. DuoSpool now executes the authored VDC/VCE diagnostic fixtures and emits a per-scanline raw video record (9-bit values and indices,
dot-clock divisor, active window, line start in master clocks, frame line count) before any colour conversion or scaling. A hash of that record is repeatability evidence (E0) and never a verdict; every expected literal in a video case
comes from a manual page, from an in-guest computation or from a named ledger entry, and each literal group is turned red by a fault
sweep, a mutation sweep or a toy control.

## Sprites (phase 4.1)

Phase 4.1 (sprites) is complete locally for the authored sprite fixtures. DuoSpool draws sprites from the sprite attribute table into the
same per-scanline raw record: both widths, three heights, flips, the palette bank, priority against the background and against other
sprites, clipping, a per-line limit of 16 sprites (the entries searched follow the display width and the slot count follows the
horizontal blanking fields HDS, HSW and HDE), and the overflow and collision flags, which are written into the record and, through the
status register, into guest RAM. Every sprite check is E0 repeatability and no sprite entry is supported: the sprite statements are
labelled assumptions in LED-VID-0011 (decode, addressing and slots, level R2) and LED-VID-0012 (overflow and collision, level R1), each
with its page disagreement recorded. Rows taken from manual pages are tagged as such in the fixtures: origin, index, plane offsets,
priority, the 16 and 18 sprite lines, and the collision rows that read the CR status bit with its enable set and its clear on read (`spr_limit` check 7, `vdc_stat` checks 26 and 27) or the COLLISION flag of the 18 sprite lines. The
leftmost-pixel bit order, flips, the CGY field value 2, the 12-slot and 17th sprite rows, the two-slot count, the narrow-display counts, a
flag that stays clear while its enable is clear and every other collision row are assumptions. Withheld for sprites: overflow timing,
collision timing, collision of transparent pixels, the sprite width modes (SM and VM other than 0) and sprite pattern addressing for CGY 2.

## Sprite attribute table copy

The authored SATB fixtures show the final documented word through sprite
63's palette and preserve the pre-write scene after a low-byte-only DVSSR
write. The earlier internal checks compare all 256 words under three
power-on policies. See the [raw video evidence](evidence/v1.15/satb-visible.md) and the
[internal checks](evidence/v1.11/satb-count-and-trigger.md).

The repeat-on SATB fixture rewrites sprite 63's source attribute after its
initial copy. Under zero power-on state, the settled raw index changes from
305 to 321 with DCR bit 4 set and stays 305 with it clear. This is a scoped
model observation, not a hardware claim. See the [repeat evidence](evidence/v1.16/satb-repeat.md) and the
[claim disposition](../ledger/entries/LED-VID-0022.toml).

## Audio (phases 5 and 5.1)

Phase 5 (PSG raw audio) covers the tone, attenuation, DDA and noise paths; LFO modulation was split off at the cut line into Phase 5.1, which adds it.
DuoSpool executes the authored PSG diagnostic fixtures and emits a timestamped PSG register-event log (DSPE v1) and PCM (DSPA v1: one
point sample per 192 master clocks, 2 x u32 unsigned) before any host resampling. The supported PSG entries (listed in the [README](../README.md#status)) are E1
documentary: they equal the cited PSG manual page, not a hardware measurement. The channel period rows equal the manual formula under the
bound psg_tick_divisor 6; the PSG clock stays an open profile field, so no pitch or timing claim is made. Noise output repeats across
fresh runs under the same power-on policy (E0). Select 1 modulates select 0 through the LFO (P8-6): the manual-literal (MAN) LFO rows (lfo_static,
lfo_ctl1, lfo_needs_sel1 and lfo_dynamic) equal the P8-6 to P8-9 formulas under the bound psg_tick_divisor 6, the PSG clock staying an open profile
field, and the sign extension of w - 16 is the P8-7 reading (P8-8 draws 4 added bits, DX-4 of LED-AUD-0011). The restart after a TRG release
and the 12-bit wrap of the modulated value are labelled assumptions, LED-AUD-0011 is a labelled assumption, and no LFO rate, depth or
timing claim is made. A hash of either stream is repeatability evidence (E0) only, never a verdict. Withheld for
audio: any pitch in Hz, the PSG clock, any absolute period or frequency ratio as a hardware fact, the sample rate as the hardware's, the
noise sequence or spectrum, the volume curve or dB values, DC level or centring, the HuC6280A, leak, filtering, F = 0, NFc = 0 or FLF = 0
behaviour, R6 writes while playing, the key-on phase, LFO timing, an LFO rate or depth, the sum-15 boundary, PSG read values, and how any commercial software sounds.

## Runner, consumer proof and CI (phase 6)

Phase 6 (headless runner, installed-consumer proof and staged verification) is complete locally, and every result in it is E0 repeatability.
`include/duospool/duospool.h` is a provisional 0.x public header with twelve functions and an exact-version pin; nothing in it is frozen.
A C host can capture and restore a sealed checkpoint of a machine; the evidence is E0 only and a checkpoint is not bound to the build that wrote it
([record 0015](decisions/0015-checkpoint-seam.md)). The standalone LibFuturo provider saves and restores a session on top of that checkpoint and binds it to its build
identifier and compile target ([limits](../hosts/libfuturo/README.md#save-states)). Continuation in a fresh instance, in a used instance and in a second process was
observed natively on an authored fixture for both console configurations, at E0 only. The built wasm64 provider showed the same continuation in a new module and in a
second process, and refused damaged and foreign states, in Node on one host, at E0 only ([hand-off](integration/libfuturo/PROVIDER-HANDOFF.md)); browser behaviour is
not shown. The libretro save slots are unchanged. `duospool-run` is a
headless runner that writes raw video, the PSG log and raw audio as separate hashed artifacts with a manifest written last, and an absent, short, long or altered
artifact is the outcome `missing_artifact`, never a pass. A separate C consumer, built against an installed prefix after the source and build trees were
deleted, links the static archive (no shared library) and prints the same machine time and digest as the in-tree runner; that proof runs on Linux and macOS and nothing
is published. The fast gate replays the fuzz seeds and crash inputs under AddressSanitizer and UndefinedBehaviorSanitizer, and `ds_bench` asserts the output of three named workloads
while it times them (the fast gate runs it without timing). A staged weekly workflow runs fuzzing and benchmarks on a hosted Linux runner.
The same workflow, and `sh scripts/vector-check` locally, run the CPU against third-party MIT test vectors generated by another emulator (record 0012; fetched at a pinned commit,
never committed or released). That is differential evidence only: it finds disagreements and says nothing about accuracy.
`docs/integration/libfuturo/MISMATCHES.tsv` records where the public header may differ from an outside C interface that is known here only from one secondhand paragraph,
as reproducible cases on the DuoSpool side: every statement about the outside interface is assumed, nothing from it is in this repository, and a fit is not accuracy,
compatibility or qualification.

## What each supported entry covers

Each Phase 4 entry is scoped by its statement to the page-stated part only: LED-VID-0008 covers the RR, DV and VD flags, their
enables and the clear on read (the OR and CR flags are raised by the sprite model, a labelled assumption outside the E1 statement), LED-VID-0009 the next-line statements for BXR and
BYR, LED-VID-0014 the trigger, the length and the DCR bits of the VRAM copy (the cancel at a display start is a modelling reading),
LED-VID-0017 exactly the control register contents 00h and 01h, and LED-VID-0022 the repeat-on/off settled effect in the authored
zero-policy HuCards after one source rewrite. LED-AUD-0005 covers the wave RAM modes with the D/A load stated for
chON 1 and DDA 1 only (a latch load with chON 0 is a labelled assumption), and LED-AUD-0008 covers silence at chON 0, at R1 or R5 $00 and at a P8-10 sum of
16 or more, and a strictly lower level per register step only while that sum stays at most 4.

Guest-recorded interrupt positions agree with the model's position for the profile's line count (E2 self-consistency); the position
is a labelled modelling assumption.

The block-transfer cost entry, LED-CPU-0007, stays assumed. The inventory preserves each other entry's actual status, rather than classifying all of them as assumptions. The gate makes no second-assembler claim (the optional WLA-DX cross-check is a local one-off recorded in `docs/ci-timings.md`).

Withheld claim words: "accurate", "cycle-accurate", "interrupt-accurate", "pad-accurate", "hardware-verified", "compatible", "supports TG-16/PC Engine", "boots", "passes the CPU tests". None of them is used here without an evidence class, and the gate rejects each one anywhere else in this file.

Withheld claim words: "pixel-accurate", "raster-accurate", "scanline-accurate", "dot-accurate", "sprite-accurate", "scroll-accurate", "colour-accurate", "timing-accurate", "DMA-accurate", "VRAM-timing-accurate", "renders correctly", "displays correctly", "plays games", "video-compatible". None of them is used here without an evidence class.

Withheld claim words: "pitch-accurate", "sound-accurate", "audio-accurate", "sample-accurate", "noise-accurate", "LFO-accurate", "volume-accurate", "band-limited", "sounds correct", "plays music", "authentic sound", "audio-compatible". None of them is used here without an evidence class.

## Words this project does not use without evidence

Each word below needs a named evidence class. The gate rejects them in the [README](../README.md).

Withheld claim words: "accurate", "cycle-accurate", "interrupt-accurate", "pad-accurate", "hardware-verified", "compatible", "supports TG-16/PC Engine", "boots", "passes the CPU tests". None of them is used here without an evidence class, and the gate rejects each one anywhere else in this file.

Withheld claim words: "pixel-accurate", "raster-accurate", "scanline-accurate", "dot-accurate", "sprite-accurate", "scroll-accurate", "colour-accurate", "timing-accurate", "DMA-accurate", "VRAM-timing-accurate", "renders correctly", "displays correctly", "plays games", "video-compatible". None of them is used here without an evidence class.

Withheld claim words: "pitch-accurate", "sound-accurate", "audio-accurate", "sample-accurate", "noise-accurate", "LFO-accurate", "volume-accurate", "band-limited", "sounds correct", "plays music", "authentic sound", "audio-compatible". None of them is used here without an evidence class.

