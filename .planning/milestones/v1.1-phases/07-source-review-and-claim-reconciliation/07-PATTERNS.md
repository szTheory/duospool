# Phase 7: Source Review and Claim Reconciliation - Pattern Map

**Mapped:** 2026-12-03  
**Files analyzed:** 4 new or modified files  
**Analogs found:** 4 / 4

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `.planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md` | utility (review record) | transform (source evidence to claim reconciliation) | `.planning/milestones/v1-phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-REVIEW-DISPOSITION.md` | role-match |
| `ledger/entries/LED-AUD-0001.toml` | model (claim record) | transform (source evidence to claim wording/status) | `ledger/entries/LED-AUD-0002.toml` | role-match |
| `ledger/entries/LED-AUD-0006.toml` | model (claim record) | transform (source evidence to claim wording/status) | `ledger/entries/LED-AUD-0002.toml` | role-match |
| `fixtures/lib/TOOLS.md` | config (source identity registry) | transform (source bytes to pinned identity/page mapping) | `fixtures/lib/TOOLS.md` | exact |

`fixtures/lib/cites.txt` is a referenced page-fact registry, not an expected edit: its source identity and page mapping are linked by the new review record. The phase decisions and research identify the four files above; they do not require a change to check scripts, fixture cases, or profile inventory.

## Pattern Assignments

### `.planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md` (utility, transform)

**Analogs:** `.planning/milestones/v1-phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-REVIEW-DISPOSITION.md`; clause-level claim reviews in `ledger/entries/LED-AUD-0002.toml`.

**Record header and compact table** (`01-REVIEW-DISPOSITION.md`, lines 1-16):

```markdown
---
phase: 01-owner-decisions-claim-ledger-and-toolchain-spike
reviewed_file: 01-REVIEW.md
recorded: 2026-11-09
---

# Phase 1 review disposition

| ID | Severity | Status | Note |
|----|----------|--------|------|
```

Use the short phase/reviewer/date metadata and a compact row-per-claim matrix. For this source review, the useful columns are claim ID, source, printed page label, PDF page, reconciliation, retained ledger status, and limitation. Link to the canonical ledger entry instead of copying its whole status record.

**Clause coverage and status decision** (`ledger/entries/LED-AUD-0002.toml`, lines 6-12):

```toml
# ER-22 review (plan 05.1-03, 2026-11-14), clause by clause: every clause of the statement now has a MAN group in a guest-fixture case, and the status stays assumed because no promotion edit was made (last line of this block).
# In-page conflicts: none on placement (DX-2 is the naming base only).
# Status kept assumed: the ER-2 promotion step was not taken in plan 05.1-03 (the statement still reads Modelling assumption, there is no E1 evidence row, the README supported list is unchanged). The clause coverage above is the input to that separate decision, which needs those edits and the full gate.
```

Carry this explicit per-clause accounting into `LED-AUD-0006`: channel, noise, and LFO relations all need a disposition. State that the source reading supports documentary formulas and conversions only; do not infer a measured console clock, pitch, or hardware qualification. Identify unknown publisher, edition, scan origin, and redistribution rights as unknown. Do not include page scans or copied manual prose.

### `ledger/entries/LED-AUD-0001.toml` and `ledger/entries/LED-AUD-0006.toml` (model, transform)

**Analog:** `ledger/entries/LED-AUD-0002.toml`, lines 3-12; schema at `ledger/SCHEMA.md`, lines 6-8 and 21-37.

**Comment and status pattern** (`LED-AUD-0002.toml`, lines 6-12):

```toml
status = "assumed"
sources = ["FACT|P8-3|gsd-executor image 2026-11-13: R0 values 0 to 5 select ch1 to ch6, 6 and 7 shaded", "FACT|P8-2 P8-9|same read: noise generator on ch5 and ch6; R7 for ch5 and ch6 only", "FACT|P8-2 P8-6|same read: the LFO uses the ch2 waveform to modulate ch1; R8 with ch2 R2 and R3"]
evidence = []
```

Add a concise backlink/comment to the phase review record and edit only the statement or evidence details needed to align the clock-unit wording with the page evidence. Keep `status = "assumed"`, the open `psg_tick_divisor`, and the existing withheld limits. The schema allows comments but rejects unknown keys; do not add a new review/status field. The ledger remains the canonical claim/status source (`ledger/SCHEMA.md:6-8, 12-15, 21-37`).

### `fixtures/lib/TOOLS.md` (config, transform)

**Analog:** the existing manual source records in `fixtures/lib/TOOLS.md`, lines 46-69.

**Source identity and rights pattern** (lines 48-51 and 63-69):

```text
The PDFs are read as untrusted data from a scratch directory outside the repository.
Only the URL, the byte count, the SHA-256 and the page label are recorded here;
no text and no image of a page is committed.
- HuC6280 Hardware Manual (label H8-n is PDF page n+3): ... ; 1196754 bytes ; sha256 `40a32e...`
- HuC6280 CMOS Programmable Sound Generator Manual (label P8-n is PDF page n+2): ... ; 934252 bytes ; sha256 `2f463f...`
```

Pin only the Hardware and PSG manual URLs to MiSTer commit `827d45f45799b8ab3a536510847f2108a92e81bd`. Preserve their recorded byte counts and SHA-256 values, page-offset rules, and unknown rights caveat; leave unrelated manual URLs untouched. Keep external bytes and renders in scratch storage.

### Referenced page-citation registry: `fixtures/lib/cites.txt`

**Pattern:** `fixtures/lib/cites.txt`, lines 4-15 and 161-172.

The tab-separated rows carry label, image-read flag, reviewer, date, and a short fact; the registry explicitly excludes manual text and images. Use its existing entries in the review record:

| Printed label | PDF page | Registry evidence |
|---------------|-----------|-------------------|
| H8-23 | 26 (`H8-n` = PDF `n+3`) | `fixtures/lib/cites.txt:37` — CLKP is OSC1 / 3 |
| P8-9 | 11 (`P8-n` = PDF `n+2`) | `fixtures/lib/cites.txt:170` — channel, noise, and LFO formulas and applicability |
| P8-12 | 14 (`P8-n` = PDF `n+2`) | `fixtures/lib/cites.txt:172` — 7.16 MHz note scale cross-check |

The row facts are concise paraphrases, not a substitute for the phase's page-image review.

### Validation conventions

`ledger/SCHEMA.md:6-8` and `scripts/ledger-check:5-12` say the ledger checker validates structure and supported-status policy, not claim truth. `scripts/fixture-lint:5-19` validates fixture/citation structure and classes, not page interpretation. `scripts/check:221, 1550-1557, 5038-5066` wires the ledger and fixture checks into the existing local gate. Use `sh scripts/check` for the required full local gate at execution/commit time; do not add a checker or describe a green gate as proof that the manual was interpreted correctly.

## Shared Patterns

### Keep evidence layers separate

**Sources:** `fixtures/lib/TOOLS.md:46-69`, `fixtures/lib/cites.txt:161-172`, `ledger/SCHEMA.md:37-51`.  
**Apply to:** review record and both ledger entries.

Keep source-byte identity in `TOOLS.md`, page labels and brief facts in `cites.txt`, and canonical claim status in the ledger. The review record connects these records and states the interpretation, date, and limits. Distinguish the PSG `fmaster` basis from OSC1 machine-clock units; H8-23 supplies the documented CLKP = OSC1/3 conversion. Formula agreement and the P8-12 table are documentary cross-checks, not independent hardware measurements.

### Preserve unknowns and rights limits

**Sources:** `fixtures/lib/TOOLS.md:48-69`; ledger examples `LED-AUD-0001.toml:3-16` and `LED-AUD-0006.toml:3-17`.  
**Apply to:** all phase outputs.

Keep publisher, edition, scan origin, and redistribution rights explicitly unknown. Do not copy or commit scans or manual text. Keep both claims assumed and `psg_tick_divisor` open; retain limits against physical pitch, hardware qualification, and clock measurement.

## No Analog Found

No files lack an analog. The phase review matrix is a new artifact, so its closest precedent is the compact review-disposition format plus the existing per-clause ledger review comments.

## Metadata

**Analog search scope:** `.planning/milestones/v1-phases/01`, `05`, `05.1`, `06`; `ledger/entries`, `ledger/SCHEMA.md`; `fixtures/lib`; `scripts/check`, `scripts/ledger-check`, and `scripts/fixture-lint`.  
**Files scanned:** 14 focused records/checkers. All named analogs were verified as git-tracked with `git ls-files`.  
**Pattern extraction date:** 2026-12-03
