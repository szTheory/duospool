<!-- SPDX-License-Identifier: 0BSD -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# LibFuturo mismatch record

`MISMATCHES.tsv` is a mismatch record. It is not an adapter, not a contract and not a ledger entry. It holds one row for each place where the shape of the DuoSpool
public header may differ from the shape of an outside C interface that is described in this repository only by one secondhand paragraph
(`.planning/bootstrap/EMULATOR-DNA.md`, section LibFuturo integration assessment).

## What the file states

- The DuoSpool side of a row is derived from this repository and pinned to a header function, a conformance case id, a constant or a stated calculation.
  `sh scripts/docs-check` resolves every pin against `api/duospool.api`, `tests/conformance/REQUIRED` and the private sources, and recomputes every stated
  calculation with integers. A pin that resolves to nothing, a constant that drifted or a false calculation turns the gate red.
- The other side of every row is `assumed`. No LibFuturo text, header, symbol or dependency is in this repository, no sibling repository was read, and no
  adapter exists. The `reproducer` column names a conformance case or a script that runs on the DuoSpool side alone, or says why none can exist.
- The verdict (`fits-r1`, `candidate-mismatch`, `unknown`) is a reading of the arithmetic and the pins. Every row says that fit is not accuracy, compatibility or
  qualification. All figures here are evidence tier E0 (repeatability).

## If a contract path is supplied later

No contract access is granted (decision 7 is deferred). If the owner supplies one, a row flips to `verified` one at a time, and only with a `contract_ref`
of the form `REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ`. Record the commit or version, the file names, the SHA-256 and the date read, and short cited
facts; copy no text. Without that `contract_ref` the row stays `assumed` and the gate refuses it.

## Columns

`id`, `area`, `ds_side`, `ds_ref` (a semicolon list of `header:NAME`, `case:ID`, `const:NAME=VALUE`, `calc:A*B=C` or `calc:A/B=Q rR`), `lf_side`, `lf_source`
(`secondhand:FILE#SECTION`), `verdict`, `status` (`assumed`, `verified`, `refuted`, `deferred`), `contract_ref`, `reproducer` (`case:ID`, `script:PATH` or
`none:REASON`), `revisit`.
