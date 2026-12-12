# v1.7 root cause: the 512 KiB and 128 KiB pairs' first divergence

**Reviewed:** 2026-12-12 by `gsd-executor` (plans 23-01 and 23-02)
**Scope:** the 512 KiB pair and the 128 KiB pair under `pce-hucard-2btn@r1`, `mapper=plain`, `lines_per_frame=263`, `psg_tick_divisor=6`, `powerup_policy=zero`, `content_byte_order=pce`, `content_copier_header=refuse`, `io_1000_d6_value=1`, `io_1000_d7_value=1`, at 22,000,000 mclk. Owner-local only.

## Observed first divergence

Under the locked lane the failing title issues no VDC/VCE write before the 22,000,000 mclk bound, while the working title's first write is a `VCE:CTA_LO` at its measured machine time (159858 mclk). The pair-trace differ classifies this as `layer=vdc_vce kind=write_ledger`: the failing side's normalized write ledger is empty and the working side's begins at sequence 0. The first display record is the zeroed power-on default and is identical on both sides, so it is not the classifier.

The 128 KiB pair diverges the same way by size class, with its own machine times: the failing title issues no VDC/VCE write before the 22,000,000 mclk bound, while the working title's first write is a `VCE:CTA_LO=00` at 76164 mclk. The differ classifies it as `layer=vdc_vce kind=write_ledger`, with a normalized write-ledger count of 0 on the failing side and 137964 on the working side. Its first display record is likewise the zeroed power-on default and is identical on both sides.

## Method

The pair was run through `scripts/diagnose-black` under the locked lane: the same profile, mapper, byte order and header on both sides, all seven OPEN-field bindings (`io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=263`, `psg_tick_divisor=6`, `powerup_policy=zero`, `content_byte_order=pce`, `content_copier_header=refuse`), and `--until-mclk 22000000` with `--expect progress,time,video,trace`. The differ runs both inputs into a `mktemp -d`, gates each directory with `--summary`, and applies its fixed decision table in order: the first display record, the normalized VDC/VCE write ledger, a bounded instruction window with no register-write divergence, then mapper/content, else none. The first display record is the zeroed power-on default explained in [first-display.md](first-display.md); it is identical on both sides.

The direct reset-window decode re-ran each title with `duospool-run` into a preserved gitignored owner-local directory (never committed), chosen deliberately over the differ's deleted temporary directory so the trace could be decoded after the run. The 128 KiB pair was run the same way: both titles directly with `duospool-run` into a preserved gitignored owner-local directory (never committed) so the reset window and the dev records could be decoded after the run. The dev sink logs hardware-page accesses only: `log_dev` in `src/core/bus.c` writes `HW_PAGE_PHYS | offset`, and `hw_write` logs writes to windows 0-5 in `src/core/bus.c`. It does not log HuCard fetch addresses, so the `$4000` physical address is computed from the reconstructed MPR state, not read from the trace; the logged hardware-page accesses are cross-checked against the instruction window.

Every observation is `evidence: none`. No accuracy, compatibility or hardware claim is made.

## Classification

- 512 KiB: layer=vdc_vce; mechanism=the failing title's reset code reads the `$1000` I/O port, tests bit 6, and under the bound value 1 takes an alternate path that sets MPR2 to `$90`, an unmapped bank, and jumps to `$4000`, where the core returns the unmapped constant `$FF` (decoded as BBS7) and the guest never programs the VDC/VCE, while the shared CPU behaviours match the documented HuC6280 and clearing the bit-6 binding makes the same title take the normal boot path and write the VDC/VCE; machine time=failing side none before 22,000,000 mclk, working side `VCE:CTA_LO` at 159858 mclk; PC/opcode=`E011:4C` then `4000:FF` on the failing side; registers=MPR2=`$90` (failing side), MPR2=`$05` (working side); VDC/VCE none: no access reaches `$1FE000-$1FE7FF` on the failing side; fold stage=pre-fold: no access to `$1FE000-$1FE7FF` reaches `hw_write`.
- 128 KiB: layer=vdc_vce; mechanism=the failing title's reset code reads the `$1000` I/O port, tests bit 6, and under the bound value 1 takes an alternate path that sets MPR2 to `$90`, an unmapped bank, and jumps to `$4000`, where the core returns the unmapped constant `$FF` (decoded as BBS7) and the guest never programs the VDC/VCE, while the 128 KiB file-bank mirror (`bank mod 16`, LED-LOAD-0006) would place bank `$90` at file bank 0, which holds real code, but the bank-class gate treats `$80` and above as unmapped before the mirror applies; machine time=failing side none before 22,000,000 mclk, working side `VCE:CTA_LO=00` at 76164 mclk; PC/opcode=`E3D7:4C` then `4000:FF` on the failing side; registers=MPR2=`$90` (failing side), and MPR0=`$FF`, MPR1=`$F8`, MPR4=`$01`, MPR5=`$02` (working side); VDC/VCE none: no VDC/VCE write reaches `$1FE000-$1FE7FF` on the failing side (only reads of the VDC window at PC 6008 and PC 00FD, which program no register); fold stage=pre-fold: no access to `$1FE000-$1FE7FF` reaches `hw_write` on the failing side.

None of the shared CPU behaviours (TAM/MPR, the reset mapping-register defaults, CSL/CSH, the `$FF`/BBS7 opcode, and the SEI-masked timer/IRQ path) explains the divergence: each matches the documented HuC6280 behaviour and the project's stated modelling constants. The mapper is plain and correctly returns the unmapped constant for a bank index outside `$00-$7F`, so the mapper is not the mechanism either.

## Cross-size comparison

Both size classes share a mechanism. In the 512 KiB pair and in the 128 KiB pair, the failing title's boot-time `$1000` bit-6 probe under the bound `io_1000_d6_value=1` sets MPR2 to `$90`, an out-of-window bank, and jumps to `$4000`, where the core returns the unmapped constant `$FF` (decoded as BBS7) and the guest never programs the VDC/VCE. The two pairs differ only in the size-class file-bank mirror the plain mapper applies (`b mod 64` for 512 KiB, `b mod 16` for 128 KiB) and in the byte at the mirrored physical address; in both classes the selected bank is `$80` and above and is unmapped before the mirror applies, so the mirror never reaches the real code. Neither pair is a mapper or core defect, so the two pairs share a cause: the bound `$1000` bit-6 value.

## LED-VID-0019 revisit

`LED-VID-0019` is confirmed as recorded. The frame-1 line-2 eight-wide record is the zeroed power-on VDC default explained in [first-display.md](first-display.md); it is identical on both sides of each pair, so it is not the diagnosis. The real first divergence is the `vdc_vce` write-ledger layer named above: the failing side issues no VDC/VCE write before the 22,000,000 mclk bound while the working side begins its write ledger. The assumed default is unchanged, and its phase-23 revisit is complete.

## Branch

**Branch:** no core defect in CPU/MPR/TAM/mapper/timing for either size class. The mechanism is the boot-time `$1000` bit-6 probe under the bound `io_1000_d6_value=1`, a documented modelling assumption, so Phase 24 consumes this branch as a documented evidence finding rather than a core fix.

## No core change

No core change was made and the behaviour epoch is unchanged. See [no-core-change.md](no-core-change.md) for the rights-clean finding and the no-core-change proof.
