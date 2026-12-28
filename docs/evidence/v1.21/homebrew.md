# Homebrew baseline entry: one MIT title and its E0 row

This note records the one homebrew HuCard title admitted to the baseline corpus, Kaiju Siege:
Manhattan, under the per-title exception recorded in
`docs/decisions/0014-third-party-homebrew-exception.md`. All evidence is tier E0: repeatability of one
build on one input. The property proved is that this build reproduces the committed observation set
and the committed digests on the committed image at one revision. It describes what this checkout did,
not hardware behaviour. No hardware oracle is used, and no accuracy or compatibility claim is made. A
green result is repeatability, not accuracy: it says the same build reproduced the same record, not
that any behaviour matches hardware.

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

The machine sources (core and runner) are this revision. The phase changes the corpus tables, the
gate stages and this documentation; no core or runner C source changes. The last core or runner C
source change before this note is `74c1af16`, so the machine behaviour measured here is the same as at
that revision.

The exact filename and SHA-256 of the committed image are recorded in decision 0014 and bound by the
manifest entry and the corpus row. This note does not repeat them.

## Method

The committed bytes are bound by `fixtures/manifest/kaiju_siege_manhattan.toml`, which names the
path, the size and the SHA-256. The image is committed and is never rebuilt or fetched by the gate.
The `baseline` stage runs the Phase 56 producer (`scripts/baseline-observe`) once for the entry; the
unchanged classifier (`scripts/lib/baseline-ladder.awk`) reads that one record and prints the six
observations in the declared order and one headline, the first gap in that order; and
`scripts/baseline-check` judges the record against the committed tables.

Three more gate owners admit only the exact path and identity: `scripts/rights-check` accepts the
committed bytes only while the path, size and SHA-256 match the manifest, and a mismatch is its own
violation; `scripts/audit-history` derives its ROM-size allowance from the manifest entry rather than
from the static allow file; and `scripts/fixture-check` compares the manifest with the committed
file's identity and does not apply `FIX_STALE` to it. A text blob at the admitted path, a different
binary, or a size or hash change is refused.

`scripts/baseline-check` owns every verdict and exits 0 pass, 1 violation, 2 harness error. Every
stdout line ends `evidence=none`. A committed row is never changed or removed: the checker reads
every committed copy of the table, so a rewrite or a removal is red.

## The aggregate

The judged set is one homebrew entry, `kaiju-siege-manhattan` on console `tg16`, in the corpus and in
`REQUIRED`. Its committed observations, read from `tests/baseline/corpus.tsv` and `floors.tsv`, are:

- `admitted=1`
- `vdc_programmed=0`
- `first_scene=0`
- `responds=1` under the declared press script
- `audio_enabled=1`
- `bounded_deterministic=1`

The headline is the first gap in the declared order, so it is `vdc_programmed`. The headline names
the first observation the entry did not reach; it is not a score, and no count or percentage can pass
a comparison.

## Measured cost

The full local gate was run once for this phase and is not run again for this note. On that warm tree
the baseline stages reported:

| Stage | Marker | Added seconds |
| --- | --- | --- |
| `baseline` | `BASELINE_STAGE ok entries=6 rows=6 judged=6` | 5 |
| `baseline-negatives` | `BASELINE_NEG_RESULT ok controls=53` | 208 |

The full local gate is 93 stages and took 23:49.94 wall time (978.13 s user). The stage measurements
are from the post-review code; the row set and the gate verdicts are unchanged by the review fixes.

## Limits

Only the images named in `corpus.tsv`, in the console each row declares, are covered: the authored
diagnostics plus this one homebrew title. One homebrew title is admitted. A change to a behaviour
these images do not reach passes the stage: the developer has to notice it and record deliberately.
No owner data is recorded here. The image never appears in a release, a CI artifact or a package: the
explicit packed lists in `scripts/release-preview` and `scripts/deck-session` exclude it, and a check
asserts the exclusion. The row proves that this build reproduced this record on this input, which is
repeatability and nothing more.

## Related

- `docs/compatibility-baseline.md` — the maintainer guide and the rights rules.
