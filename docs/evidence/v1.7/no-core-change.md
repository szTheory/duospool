# v1.7 no core change: the divergence is a bound $1000 bit-6 modelling assumption

**Reviewed:** 2026-12-12 by `gsd-executor` (plan 24-01)
**Scope:** the same-size pairs under `pce-hucard-2btn@r1`, `mapper=plain`, all seven OPEN-field bindings (`io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=263`, `psg_tick_divisor=6`, `powerup_policy=zero`, `content_byte_order=pce`, `content_copier_header=refuse`), at 22,000,000 mclk. Rights-clean summary only; no commercial content is named or included.

## What the finding says

Phase 23 concluded that the first divergence in both size classes is not a core defect in CPU/MPR/TAM/mapper/timing. The mechanism is generic: the bound boot-time `$1000` bit-6 probe (the profile field `io_1000_d6_value=1`) makes the guest read bit 6 as set, so it takes an alternate boot path that sets MPR2 to the out-of-window bank `$90` and jumps to `$4000`, where the plain mapper returns the unmapped constant `$FF`, decoded as BBS7. The working side takes the normal boot path and programs the VDC/VCE. See [root-cause.md](root-cause.md) for the observed divergence by size class.

## Why no core change is warranted

The shared CPU behaviours (TAM/MPR, the reset mapping-register defaults, CSL/CSH, the `$FF`/BBS7 opcode and the SEI-masked timer/IRQ path) and the plain mapper all match the documented HuCard machine and the project's ledger assumptions. The selected bank `$90` is `$80` and above, so the bank-class gate returns the unmapped constant before any size-class mirror applies, in both the 512 KiB and 128 KiB classes. The divergence is therefore a modelling assumption, not a core defect. The assumption is recorded in [ledger/entries/LED-IO-0001.toml](../../../ledger/entries/LED-IO-0001.toml): what bit 6 of a `$1000` read means is not established.

## No core change

No core change was made. The behaviour epoch is unchanged (`DS_BEHAVIOUR_EPOCH` remains `6u`), no title special-case was added, and no file under the core, fixture, conformance, ledger or profile paths changed. Proof method: the diff from the pinned public base `0befd1a` to HEAD and `git status --porcelain` over `src/core fixtures tests/conformance ledger profiles` are both empty, and the full `sh scripts/check` gate is run before this note is committed. In this environment the only non-passing stage is the environment-limited `native-host` stage (the pre-existing headless GUI/automation proof), recorded as such and unrelated to this finding. This statement is point-in-time: it records the gate as observed when this note was committed. The Phase 25 regression control and its E0 evidence are recorded in [regression-control.md](regression-control.md); Phase 25 adds fixture, conformance, control and ledger data while still changing no core or profile file.

## Owner decision: recorded, not applied

Changing the `io_1000_d6_value` default, or binding a per-title value, is an owner/profile decision and is not applied here. The recommendation is recorded only: an owner may later choose a different default or a per-title binding. The frozen `pce-hucard-2btn` r1 profile ([profiles/pce-hucard-2btn/r1.toml](../../../profiles/pce-hucard-2btn/r1.toml)) and the gate's canonical seven-binding set stay unchanged in this phase.

## Evidence tier

The evidence is E0/E4 repeatability and differential-triage only. It is not a hardware measurement, and no accuracy or compatibility claim is made. `evidence: none`.
