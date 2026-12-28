# Owner-library baseline placement: counts only

This note records the placement of the owner's private HuCard library on the v1.21
baseline. All evidence is tier E0: repeatability of one build on one input. The property
proved is that this build produced one complete observation record for every content file
in the private library at one revision, and that the counts-only aggregate below is
reproducible from those records. It describes what this checkout did, not hardware
behaviour. No hardware oracle is used, and no accuracy, compatibility or playability claim
is made. A green result is repeatability, not accuracy: it says the same build reproduced
the same record, not that any behaviour matches hardware.

## Identity

| Input or artifact | Identity |
| --- | --- |
| DuoSpool source revision | `52640f15f7d24e55de3e90e388fb6bf9b215f401` |
| Host | Darwin arm64 |
| Date | 2026-12-19 |
| Ladder version | 1 |
| Producer bound | 30 seconds of machine time per observation |
| Aggregate minimum group | 3 |

The machine sources (core and runner) are this revision. This phase changes the private
run scripts, the documentation and the gate fixtures; no core or runner C source changes.
`DS_BEHAVIOUR_EPOCH`, the serial version and the committed state table are unchanged.

## Method

The denominator is a private owner-local manifest built by `scripts/library-manifest`:
one row per content file, with a neutral id, the path relative to the private content
root, and the console value. The manifest is the only place a title-bearing path appears,
and it is never committed. Each content row is run once by `scripts/baseline-observe` at
the declared bound; an archive member is extracted into a fresh private temporary
directory and deleted after the row; the pure classifier `scripts/lib/baseline-ladder.awk`
prints the six observations and one headline from that one record. `scripts/baseline-check
manifest` reconciles the manifest with the records and the content root and fails closed on
an unrecorded row, an unmanifested record, or an unclassified skip. `scripts/sweep-library`
writes the private report, then the counts-only aggregate through
`scripts/lib/aggregate-lint.awk`; the aggregate is published only if the linter exits 0.

The aggregate has a fixed grammar and a minimum group size of 3. A group below the minimum
is suppressed and counted, so the published rows do not sum to the denominator. The rows
are counts by outcome, by observation value and by flag; no title, path, size, hash or
per-title row is published.

## Counts

```
LIBRARY_AGGREGATE format=1 min_group=3 ladder_version=1 evidence=none
GROUP kind=outcome name=refused titles=42 evidence=none
GROUP kind=outcome name=vdc_programmed titles=16 evidence=none
GROUP kind=outcome name=none titles=21 evidence=none
GROUP kind=observation name=admitted value=0 titles=42 evidence=none
GROUP kind=observation name=admitted value=1 titles=39 evidence=none
GROUP kind=observation name=vdc_programmed value=0 titles=58 evidence=none
GROUP kind=observation name=vdc_programmed value=1 titles=23 evidence=none
GROUP kind=observation name=first_scene value=0 titles=60 evidence=none
GROUP kind=observation name=first_scene value=1 titles=21 evidence=none
GROUP kind=observation name=responds value=0 titles=42 evidence=none
GROUP kind=observation name=responds value=1 titles=39 evidence=none
GROUP kind=observation name=audio_enabled value=0 titles=42 evidence=none
GROUP kind=observation name=audio_enabled value=1 titles=39 evidence=none
GROUP kind=observation name=bounded_deterministic value=0 titles=42 evidence=none
GROUP kind=observation name=bounded_deterministic value=1 titles=39 evidence=none
GROUP kind=flag name=silent_without_input value=0 titles=79 evidence=none
LIBRARY_AGGREGATE_COMPLETE groups=16 titles=81 suppressed=2 evidence=none
```

The two suppressed groups are below the minimum of three and are not published.

## Measured cost

The full run took 21038 seconds of wall time on this host. The manifest builder reported
`files=81 content=81 skipped=0`; the reconciliation printed
`OWN_MANIFEST_OK content=81 skipped=0 records=81`; and the sweep printed
`SWEEP_LADDER_COMPLETE titles=81 skipped_files=0 evidence=none`.

## Limits

The owner library is private: it is not redistributed and cannot be reproduced by others.
The aggregate reports placement counts only. A group below the minimum is suppressed, so
the rows do not sum to the denominator and a title cannot be inferred from a singleton.
The aggregate says nothing about whether any title's behaviour matches hardware; it is a
repeatability record for one build on one private input, not a claim about any title.

## Later re-classification

On 2026-12-20 [the triage note](triage.md) re-classified the 42 `refused` rows at the report
revision `52640f15` as a harness extraction defect: at that revision the extraction selected
the first file under its temporary directory, which was the zero-byte helper log rather than
the archive member. The counts above are preserved unchanged; this cross-reference records the
later classification and does not replace the prior record.
