# The baseline corpus: a maintainer's guide

All evidence in the baseline corpus is tier E0: repeatability of one build on one input. The corpus
proves that a fresh, deterministic, headless run reproduces the committed observations and digests on
named inputs. That is repeatability, not accuracy: a green row says the same build reproduced the same
record, not that any behaviour matches hardware.

This guide covers how the corpus works, how to add an authored game, how to add a homebrew game, what
the aggregate reports, the rights rules, the release exclusion and the limits.

## How the corpus works

Three scripts split the work, so the classifier stays a pure function of one record:

| Stage | Script | What it does |
| --- | --- | --- |
| observe | `scripts/baseline-observe` | runs one image once and writes one record per entry, every line a `TOKEN key=value ... evidence=none` |
| classify | `scripts/lib/baseline-ladder.awk` | reads one record and prints the six observations in their declared order and one headline, the first gap in that order |
| judge | `scripts/baseline-check` | compares the record with the committed tables and owns every verdict (exit 0 pass, 1 violation, 2 harness error) |

The six observations, in the declared order, are `admitted`, `vdc_programmed`, `first_scene`,
`responds`, `audio_enabled` and `bounded_deterministic`. The headline is the first observation an
entry did not reach; it is not a rank, a percentage or a count.

The stage ends with `BASELINE_STAGE ok entries=<n> rows=<n> judged=<n> seconds=<n>`. `entries` is the
corpus row count, `rows` is the data-row count of `baseline.tsv` and `judged` is the number of corpus
entries compared with an existing row. The stage derives the expected counts from the tables, so a
legitimate re-record does not turn it red.

## Adding an authored game

An authored image is assembled at gate time and is never committed:

1. Add the source under `fixtures/src/` and the ca65/ld65 recipe to the build.
2. Add the twelve-key manifest under `fixtures/manifest/<stem>.toml`: `id`, `kind = "authored"`,
   `source`, `recipe`, `toolchain`, `size`, `sha256`, `licence`, `notices`, `redistribution`,
   `meaning`, `verdict_source`. `redistribution` is `generated-not-committed`.
3. Add one row to `tests/baseline/corpus.tsv` with the six observations, `bound_mclk`, the press
   script and `budget_mclk`.
4. Add the id to `tests/baseline/REQUIRED`. This is the closed judged set; a listed id with no
   corpus row is `BASELINE_CORPUS_UNLISTED` and a corpus row not listed is
   `BASELINE_CORPUS_UNDECLARED`.
5. Add one row to `tests/baseline/floors.tsv` with all six observations named explicitly. There is
   no wildcard and no default.
6. Run `sh scripts/check --stage baseline`; a new key reports `BASELINE_ROW_MISSING`.
7. Record the row with `sh scripts/baseline-check record` (the one explicit re-record command). It
   appends an initial row with `previous=-` and `reason=none`; a changed key appends only with
   `--reason TOKEN`, naming the prior row's `source_rev`. A committed row is never changed or
   removed.

The gate cross-checks every row against the manifest and the `NAME SIZE SHA256` used list.
`licence=unknown` and a missing hash or provenance are refused.

## Adding a homebrew game

A homebrew title is admitted only through a recorded per-title exception; record 0014 is the one
recorded exception. The record must name:

- the SPDX licence and the holder;
- the source URL and the exact upstream commit;
- every generated part, including any HuC startup and library code whose terms are not an SPDX
  licence;
- the exact size and SHA-256;
- the redistribution terms;
- the owner sign-off;
- the release exclusion.

The bytes are committed under `tests/baseline/homebrew/`, outside `fixtures/`, because
`scripts/licence-check` requires the 0BSD holder line and id on every file under `fixtures/`, which a
binary cannot carry. The manifest is `fixtures/manifest/<stem>.toml` with `kind = "homebrew"`,
`decision = "0014"` and `redistribution = "committed"`, plus the source path, size, SHA-256 and a
`notices` field naming the generated parts. The `decision` key names the recorded per-title exception
that admits the entry; the gate resolves it to `docs/decisions/0014-*.md` and refuses the entry with
`RIGHTS_HOMEBREW_RECORD` unless that record carries the manifest's exact size and SHA-256.
`.gitignore` gains exactly one negation for the one admitted path; every other ROM-like path stays
ignored.

Four gate owners read the same manifest and bind the same path, size and hash:

- `scripts/rights-check` accepts the committed bytes only while the path, size and SHA-256 match the
  entry; a mismatch is its own violation, never a silent excuse.
- `scripts/audit-history` derives its ROM-size allowance from the manifest entry, not from the static
  allow file.
- `scripts/fixture-check` checks a homebrew entry against the committed file's identity instead of a
  used-list line and does not apply `FIX_STALE` to it.
- `scripts/baseline-check` judges the committed image with the same producer and classifier as the
  authored corpus.

The corpus, `REQUIRED`, floors and baseline rows follow the authored procedure. The homebrew row is
recorded from the committed, identity-checked image, not from a gate-time build.

## What the aggregate reports

The judged set is the six entries in `corpus.tsv` and `REQUIRED`: the authored `spr-basic`,
`psg-tone`, `consumer-io`, `black-twin` and `io-probe`, plus the one admitted homebrew title. The
aggregate names the six observations and the first-gap headline for each entry; it is not a score.

A count or a percentage can never pass a comparison. The corpus has no total, no pass rate and no
threshold: each row is judged against its own committed observations and digests.

## Rights rules

- Fixture rights are default-deny. A third-party fixture is admitted only through a recorded
  exception that lists SPDX, source URL and commit, every generated part, hash, redistribution terms
  and owner sign-off.
- The exception is per title and hash-bound: a size or hash change without a new exception is refused
  by the gate.
- GPL or unclear-licence material is never committed, and no such material is admitted without a
  further owner decision. The one recorded exception is the MIT homebrew title of decision 0014, whose
  linked HuC startup and library code are named in that record and admitted only by it.
- `scripts/audit-history.allow` is not extended for a homebrew image; the allowance comes from the
  manifest entry.
- The static audit allowlist stays default-deny, and every rule that refused a path before still
  refuses it.

## Release exclusion

The release file list is explicit. `scripts/release-preview` and `scripts/deck-session` each carry
the `packed=` list of files that ship. A check reads both lists, derives every homebrew manifest path
and committed source, and refuses either the repo-relative path or its basename. Nothing from a
homebrew admission can reach a release, a CI artifact or a package.

## Limits

Only the images named in `corpus.tsv`, in the console each row declares, are covered. A change to a
behaviour these images do not reach passes the stage: the developer has to notice it and record
deliberately. The corpus is E0 repeatability only; it makes no accuracy or compatibility claim, and
one homebrew title is admitted. The rows prove that this build reproduced this record on this input,
which is repeatability and nothing more.

## Related

- `tests/baseline/README.md` — the corpus tables, the one documented command and the recording procedure.
- `docs/evidence/v1.21/baseline.md` — the authored corpus's E0 record.
- `docs/evidence/v1.21/homebrew.md` — the one admitted homebrew title, under decision 0014.
- `docs/evidence/v1.21/library-aggregate.md` — the counts-only owner-library aggregate.
- `docs/evidence/v1.21/reference-diff.md` — the E4 reference differential and its pre-registered divergences.
- `docs/evidence/v1.21/triage.md` — the failure classification and the platform horizons.
