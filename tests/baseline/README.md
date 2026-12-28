# Baseline record tests

All evidence here is tier E0: repeatability of the same build on the same input. It is no
statement about accuracy or compatibility, and no claim is made that a row measured on one host
holds on another. The corpus holds the authored diagnostics plus the one admitted MIT homebrew title
under decision 0014; no other third-party or commercial content is admitted, and no row is a support
claim.

For how the corpus works, how to add a title, the rights rules and the release exclusion, see the
[baseline corpus maintainer's guide](../../docs/compatibility-baseline.md).

## The one documented command

From a fresh clone, with `ca65` and `ld65` on `PATH`:

```sh
sh scripts/check --stage baseline
```

It assembles every authored corpus image from `fixtures/src`, runs the Phase 56 producer
(`scripts/baseline-observe`) once per entry, and judges the records against the committed tables
with `scripts/baseline-check`. The authored images are built at gate time and are never committed;
the one homebrew image is committed under `tests/baseline/homebrew/` and checked by size and
SHA-256. Nothing is downloaded. The stage ends with
`BASELINE_STAGE ok entries=<n> rows=<n> judged=<n> seconds=<n>`.

## The tables

Every table is tab-separated; a `#` line is a comment and a blank line is not a row. The column
order is fixed and is declared in each file's header.

`REQUIRED` holds one id per line. For an authored entry this is the used-list image name
(`build/gate/fixtures/<id>.pce`); the one homebrew entry is a corpus entry whose image is the
committed file. It is the closed judged set: a listed id with no corpus row is
`BASELINE_CORPUS_UNLISTED`, a corpus row not listed is `BASELINE_CORPUS_UNDECLARED`, and an emptied
list is `BASELINE_REQUIRED_EMPTY`; each is red, never a pass.

`corpus.tsv` is the manifest, one row per entry, in this column order:

```
id  licence  provenance  content_sha256  required  console  expected_observations  bound_mclk  script  budget_mclk
```

Every row is cross-checked against `fixtures/manifest/<stem>.toml` and, for an authored entry, the
gate's `NAME SIZE SHA256` used list; a homebrew row is cross-checked against the committed file's
identity instead of the used list. `licence=unknown` and a missing hash or provenance are refused.
`required` is 1 for the judged set and 0 for an admitted-only entry. `bound_mclk` is the producer's
machine time and `budget_mclk` its declared budget (the bound plus a 4096 mclk slack for the last
instruction; a bounded record over it is `BASELINE_BUDGET`).

`floors.tsv` is the declared expected observation set, hand-edited from the measured record:

```
id  console  observations
```

It is one explicit row per id times console, all six observations named, with no wildcard and no
default. A declared 1 requires the observation (`BASELINE_OBS_DROP` when missed); a declared 0 is
the expected absence (`BASELINE_OBS_RISE` when observed).

`baseline.tsv` holds the append-only rows, in this column order:

```
id  console  content_sha256  bound_mclk  epoch  observations  digest_video  digest_pcm  digest_psg  digest_state  source_rev  script_sha256  previous  reason
```

The key is `id + console + content_sha256 + bound_mclk + epoch`; the newest matching row wins. An
authored row is recorded from a gate-time build; the one homebrew row is recorded from the committed,
identity-checked image. A required entry with no row is `BASELINE_ROW_MISSING`; a row whose key names
no corpus entry is `BASELINE_ROW_STALE`. The observations column is the six observations in the declared order,
`name=0|1`, comma separated; the four digests bind the row to the record's video, PCM, PSG and
state artifacts; `source_rev` is the commit the run was built from and `script_sha256` the input
script.

`known-failures.tsv` carries the suppressed failures, in this column order:

```
id  console  observation  reason  owner  since  re-enable
```

A suppressed failure still prints `KNOWN_FAILURE`. When the observation starts passing the check
prints `KNOWN_FAILURE_FIXED` and the gate fails until the row is removed, so a stale suppression
cannot hide a fix. `owner` is a role token (`maintainer`), never a person or a path; `since` is a
date and `re-enable` names the condition under which the row is removed.

The observations are the six of `scripts/lib/baseline-ladder.awk`, in the declared order:
`admitted`, `vdc_programmed`, `first_scene`, `responds`, `audio_enabled`,
`bounded_deterministic`. The headline is the first gap in that order; no count or percentage can
pass a comparison.

`entries=` is the corpus row count, `rows=` is the data-row count of `baseline.tsv` (a comment or
a blank line is not a data row) and `judged=` is the number of corpus entries whose record was
compared with an existing row. The stage derives the expected `entries`, `rows` and `judged` from
the tables, so a legitimate re-record (which appends a row) does not turn it red; it asserts that
every corpus entry is judged and that the reported row count matches the table. A deleted entry is
caught by the `REQUIRED`/corpus inventory and a deleted or changed row by the append-only history
walk, not by a hard-pinned count.

## Verdicts

`scripts/baseline-check` owns every verdict and exits 0 pass, 1 violation, 2 harness error. A
missing record, a missing press script, a git failure, a shallow repository and a classifier exit 2
are harness errors, never a verdict. Every stdout line ends `evidence=none`.

## Recording

An authored row is recorded from a gate-time build; the one homebrew row is recorded from the
committed, identity-checked image. Neither is recorded from a downloaded or stale image:

1. `sh scripts/check --stage baseline` assembles the corpus and reports `BASELINE_ROW_MISSING`
   for a new key.
2. Record the row with the table mode:

   ```sh
   sh scripts/baseline-check record --corpus tests/baseline/corpus.tsv \
     --required tests/baseline/REQUIRED --floors tests/baseline/floors.tsv \
     --baseline tests/baseline/baseline.tsv --known tests/baseline/known-failures.tsv \
     --records build/gate/baseline/records --used build/gate/fixtures-authored.used \
     --press-dir build/gate/baseline/press
   ```

Rows are append-only: `baseline-check record` is the one explicit re-record command. It appends a
missing key as an initial row (`previous=-`, `reason=none`) and appends a changed key only with
`--reason TOKEN`, with `previous` naming the prior row's `source_rev`; a recorded 1 cannot become 0.
A `--reason` re-record whose `previous` does not name the prior row's `source_rev` is a malformed
row. The stage derives its row count from the table, so the appended row does not turn it red.
It never rewrites a line. `check` is read-only and judges every record against the newest row for
its key, printing the exact per-title, per-observation verdict. `check` also reads every committed
copy of the table, so a committed row cannot be changed or removed; a shallow clone is an error.

## The limit

Only the images named in `corpus.tsv`, in the console each row declares, are covered: the authored
diagnostics and the one admitted homebrew title. A change to a behaviour those images do not reach
passes this stage: the developer has to notice it and record deliberately. The rows prove that this
build reproduced this record on this input, which is repeatability and nothing more.
