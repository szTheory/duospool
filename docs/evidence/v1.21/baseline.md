# Baseline record: the tier-1 authored corpus and its E0 rows

This note records the tier-1 baseline corpus and the committed baseline rows (CORP-01 to CORP-04, REC-01 to REC-04). All evidence is tier E0: repeatability of one build on one input. The property proved is that this build reproduces the committed observation set and the committed digests on the six-entry corpus (the authored diagnostics plus the one admitted MIT homebrew title) at one revision. It describes what this checkout did, not hardware behaviour. No hardware oracle is used, and no accuracy, compatibility or playability claim is made. A green result is repeatability, not accuracy: it says the same build reproduced the same record, not that any behaviour matches hardware. The corpus holds the authored diagnostics plus the one admitted MIT homebrew title under decision 0014.

## Identity

| Input or artifact | Identity |
| --- | --- |
| DuoSpool source revision | `8b63818268c6e7907eb62fe1fd2aac5ecd030fe3` |
| Host | Darwin arm64 |
| Date | 2026-12-19 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| ca65 / ld65 | V2.18 |

The machine sources (core and runner) are this revision. The phase changes the corpus tables, the gate stages and this documentation; no core or runner C source changes. The last core or runner C source change before this note is `74c1af16`, so the machine behaviour measured here is the same as at that revision.

## Method

The authored corpus is built at gate time from `fixtures/src` by the ca65/ld65 recipe and no authored image is committed; the one homebrew image is committed under `tests/baseline/homebrew/` and checked by size and SHA-256, and nothing is downloaded. The `baseline` stage runs the Phase 56 producer (`scripts/baseline-observe`) once per entry, then judges the records with `scripts/baseline-check`. The classifier (`scripts/lib/baseline-ladder.awk`) is a pure function of one record: it prints the six observations in the declared order (`admitted`, `vdc_programmed`, `first_scene`, `responds`, `audio_enabled`, `bounded_deterministic`) and one headline, the first gap in that order, never a rank, a percentage or a count.

`scripts/baseline-check` owns every verdict and exits 0 pass, 1 violation, 2 harness error. A missing record, a missing press script, a git failure, a shallow repository and a classifier exit 2 are harness errors, never a verdict. Every stdout line ends `evidence=none`.

`baseline.tsv` is append-only, keyed on `id + console + content_sha256 + bound_mclk + epoch`; the newest matching row wins. A committed row is never changed or removed: the checker reads every committed copy of the table, so a rewrite or a removal is red, and a re-record appends a new row with `previous` and `reason`. `known-failures.tsv` suppresses a declared failure and still prints it; when the observation starts passing it prints a fixed marker and the gate fails until the row is removed.

From a fresh clone, with ca65 and ld65 on `PATH`, the one documented command is `sh scripts/check --stage baseline`. The corpus manifest `tests/baseline/corpus.tsv` is cross-checked against `fixtures/manifest/<stem>.toml` and, for an authored entry, the gate's `NAME SIZE SHA256` used list; a homebrew row is cross-checked against the committed file's identity instead. `licence=unknown` and a missing hash or provenance are refused.

## The aggregate

The judged set is six entries, all in the corpus and in `REQUIRED`: the five authored `spr-basic`, `psg-tone`, `consumer-io`, `black-twin` and `io-probe`, plus the one admitted homebrew title `kaiju-siege-manhattan`. Together they cover each observation boundary:

- `first_scene=1`: `spr-basic`.
- `audio_enabled=1`: `psg-tone`, `consumer-io` and `kaiju-siege-manhattan`.
- `responds=1` under the declared press script: `consumer-io` and `kaiju-siege-manhattan`.
- `vdc_programmed=1`: `spr-basic` and `consumer-io`.
- entries that reach none of those: `black-twin` and `io-probe`.

The homebrew entry's committed observations are `admitted=1`, `vdc_programmed=0`, `first_scene=0`, `responds=1`, `audio_enabled=1` and `bounded_deterministic=1`, read from `tests/baseline/corpus.tsv` and `floors.tsv`.

The headline is the first gap in the declared order. Across the six entries it is `vdc_programmed` for `psg-tone`, `black-twin`, `io-probe` and `kaiju-siege-manhattan`; `first_scene` for `consumer-io`; and `responds` for `spr-basic`. The headline names the first observation the entry did not reach; it is not a score.

## Measured cost

On a warm tree the two new stages add:

| Stage | Marker | Added seconds |
| --- | --- | --- |
| `baseline` | `BASELINE_STAGE ok entries=6 rows=6 judged=6` | 5 |
| `baseline-negatives` | `BASELINE_NEG_RESULT ok controls=53` | 208 |

The full local gate is 93 stages and took 23:49.94 wall time (978.13 s user). The stage
measurements above are from the post-review code; the row set and the gate verdicts are unchanged
by the review fixes.

## Limits

Only the images named in `corpus.tsv`, in the console each row declares, are covered: the authored diagnostics and the one admitted homebrew title. One homebrew title is admitted. A change to a behaviour these images do not reach passes this stage: the developer has to notice it and record deliberately. The corpus does not reach a real machine, a broad matrix of titles, or any analogue path. The rows prove that this build reproduced this record on this input, which is repeatability and nothing more.

## Related

- `docs/compatibility-baseline.md` — the maintainer guide that covers adding a game.
