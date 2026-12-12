# v1.7 regression control: the bound $1000 bit-6 probe and the work_twin reference

**Reviewed:** 2026-12-12 by `gsd-executor` (plan 25-02)
**Scope:** the authored 0BSD fixtures under `pce-hucard-2btn@r1`, `mapper=plain`, the seven OPEN-field bindings, and the committed regression controls. Rights-clean summary only; no commercial content is named or included.

## What the regression load is

Phase 25 adds an authored io-probe twin that reproduces the Phase 23 boot-time `$1000` bit-6 mechanism without any commercial content. Two REQUIRED guest cases, `io_probe_d6_1` and `io_probe_d6_0`, run the same fixture under `bind.io_1000_d6_value=1` and `=0` and are judged from the DSV1 verdict block. The regression load is carried by these two cases plus the existing `io-1000-d6` control, the `vid-active-width` control and the four `pair-trace` controls. The authored `work_twin` (256-wide/non-black) is the committed non-regression reference; the working titles are compared owner-locally only and are not named here.

## The mechanism the probe locks in

The guest maps MPR0 to `$FF`, reads the `$1000` I/O window and tests bit 6. Under `io_1000_d6_value=1` the read has bit 6 set: the guest takes the alternate boot path, maps MPR2 to the out-of-window bank `$90`, reads the unmapped constant `$FF` at logical `$4000` and writes no VDC/VCE register. Under `io_1000_d6_value=0` the read has bit 6 clear: the guest writes HSR `$0202` and HDR `$031F`, writes VCE palette entry `$100` = `$1FF` and reads its low byte `$FF` back. Both paths then map MPR2 to `$90` and read the unmapped `$FF` at `$4000`. The four observe rows carry the mechanism: the masked bit-6 byte, the path marker, the untouched VCE scratch cell or the palette read-back, and the unmapped read.

The bit-6 field is the assumed entry [ledger/entries/LED-IO-0001.toml](../../../ledger/entries/LED-IO-0001.toml), and the unmapped read is [LED-CPU-0012](../../../ledger/entries/LED-CPU-0012.toml). What bit 6 means on hardware is not established; the probe records what DuoSpool does under each bound value, not what the console does.

## Controls and the non-regression reference

The `io-1000-d6` toy inverts the single live `ds_io_read` bit-6 read in `src/core/io.c`. Under the toy both `io_probe_d6_1` and `io_probe_d6_0` come out `guest_failure`; on the live core both pass. That proves the two REQUIRED cases are live against the bound value. The `vid-active-width` control stays red on both twins, and the `pair-trace` stage keeps its four controls. The non-regression reference is the authored `work_twin`: its 256-wide, non-black first record and its palette entry `$100` read-back stay green.

## Evidence tier

The evidence is E0 repeatability only: the same fixture and binding produce the same verdict. The differential triage of the owner-local pairs is E4 only. Neither tier supports a claim, and no `supported` status is asserted. No accuracy or compatibility claim is made. `evidence: none`.

## No core or profile change

`DS_BEHAVIOUR_EPOCH` remains `6u`. No `src/core` or `profiles` file changed, no title special-case was added, and no binding was changed. Phase 25 adds fixture, conformance, control and ledger data only; the io-probe fixture, its manifest, the two REQUIRED cases, the `io-1000-d6` control and the ledger text are the intended regression data.

## Fresh observations

The focused stages are `sh scripts/check --stage ledger-entries`, `--stage inventory`, `--stage profile-inventory`, `--stage docs-claims` and `--stage conformance`. The full gate is `sh scripts/check`; in this environment it ran 77 stages, with 76 passing and only the pre-existing environment-limited `native-host` stage reporting ERROR (the headless GUI/automation proof), and no stage recorded as not run. The no-core proof was re-run after the gate: the `src/core` and `profiles` diff from the pinned base and the working-tree status over both paths are empty, and `DS_BEHAVIOUR_EPOCH` is `6u`.
