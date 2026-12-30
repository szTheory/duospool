<!-- SPDX-License-Identifier: 0BSD -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# LibFuturo mismatch record

`MISMATCHES.tsv` is a mismatch record. It is not an adapter, not a contract and not a ledger entry. It holds one row for each place where the shape of the DuoSpool
public header may differ from the shape of an outside C interface, recorded here from one historical secondhand paragraph
(`docs/evidence/EMULATOR-DNA.md`, section LibFuturo integration assessment) and, for the current rows, from a read of an earlier local LibFuturo header pin
described below.

The written hand-off of one browser provider build is [PROVIDER-HANDOFF.md](PROVIDER-HANDOFF.md). It is separate from the mismatch record, which it leaves
unchanged.

## What the file states

- The DuoSpool side of a row is derived from this repository and pinned to a header function, a conformance case id, a constant or a stated calculation.
  `sh scripts/docs-check` resolves every pin against `api/duospool.api`, `tests/conformance/REQUIRED` and the private sources, and recomputes every stated
  calculation with integers. A pin that resolves to nothing, a constant that drifted or a false calculation turns the gate red.
- Rows LFM-01 through LFM-11 are `verified` against the local header pin `f13f3a8` (read 2026-12-09). The `lf_source` column keeps the historical secondhand origin
  (`secondhand:FILE#SECTION`) as the record of where the area was first described; no LibFuturo implementation code, symbol or dependency is copied into this
  repository. The header vendored at `hosts/libfuturo/libfuturo.h` under `PROV-0002` is now the public revision `c4bf4345`, and the rows have not been re-read
  against it. A fit-check adapter lives at `hosts/libfuturo/` and is not adoption (see `hosts/libfuturo/README.md`). The `reproducer` column names a conformance case or a script that runs on the DuoSpool side alone, or says why none can exist.
- The verdict (`fits-r1`, `candidate-mismatch`, `unknown`) is a reading of the arithmetic and the pins. Every row says that fit is not accuracy, compatibility or
  qualification. All figures here are evidence tier E0 (repeatability).

## Local pin of the rows (not durable)

When the rows were read there was no durable public ref for LibFuturo. The local clone had no remotes and a sibling repository was read for this record. The pin
of that reading is `f13f3a8`, which was unpushed and subject to rewrite.

- Header `include/libfuturo/libfuturo.h` SHA-256: `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`
- `docs/contract.md` SHA-256: `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc`
- Date read: 2026-12-09.

A row must be re-verified before reliance: read the current pin, recompute both SHA-256 values, and update every `contract_ref` if either differs.

## Contract reference form

A row moves from `assumed` to `verified` only with a `contract_ref` of one of two four-field forms: `local:<pin>|FILE|SHA256|DATE-READ` for the non-durable local pin
described above, or `REPO-OR-DOC@COMMIT-OR-VERSION|FILE|SHA256|DATE-READ` for a durable public ref. Each records the commit or pin, the file name, the SHA-256 and
the date read, and short cited facts only; copy no text. A `local:` ref states that the pin is not durable and must be re-verified before reliance. The gate
refuses a `verified` row whose `contract_ref` is absent or malformed, and it refuses a `local:` ref whose SHA-256 is not 64 lowercase hex characters.

## Columns

`id`, `area`, `ds_side`, `ds_ref` (a semicolon list of `header:NAME`, `case:ID`, `const:NAME=VALUE`, `calc:A*B=C` or `calc:A/B=Q rR`), `lf_side`, `lf_source`
(`secondhand:FILE#SECTION`), `verdict`, `status` (`assumed`, `verified`, `refuted`, `deferred`), `contract_ref`, `reproducer` (`case:ID`, `script:PATH` or
`none:REASON`), `revisit`.
