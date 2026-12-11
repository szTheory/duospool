---
phase: 17-evidence-and-mirror-rule-research
reviewed: 2026-12-11T12:22:48Z
depth: standard
files_reviewed: 10
files_reviewed_list:
  - ledger/entries/LED-LOAD-0006.toml
  - ledger/entries/LED-LOAD-0007.toml
  - ledger/entries/LED-LOAD-0004.toml
  - ledger/REQUIRED
  - tests/conformance/mirror-oracle.awk
  - scripts/conformance-run
  - tests/conformance/cases/ref_size_128k.toml
  - tests/conformance/cases/ref_size_512k.toml
  - tests/conformance/cases/ref_size_768k.toml
  - docs/claim-inventory/pce-hucard-2btn-r1.md
findings:
  critical: 0
  warning: 1
  info: 5
  total: 6
  necessity: 0
status: issues_found
---

# Phase 17: Code Review Report

**Reviewed:** 2026-12-11T12:22:48Z
**Depth:** standard
**Files Reviewed:** 10
**Status:** issues_found

## Summary

Reviewed the ten files named for the 128 KiB / 512 KiB plain-mapper rule work: the two new ledger entries, the narrowed open size entry, `ledger/REQUIRED`, the independent awk bank-signature oracle, the `conformance-run` harness, the three `ref_size_*` conformance rows, and the rendered claim inventory.

No correctness, security, or data-loss defect was found. The core/oracle arithmetic was checked against `src/core/mapper.c` and matches for all five sizes (128K `b % 16`, 256K `b % 32`, 384K `b & 0x1F` / `0x20 + (b & 0x0F)`, 512K `b % 64`, 1M `b`). I ran the oracle directly: it emits 128 rows for each of 128/256/384/512/1024 (640 total) and exits 0; a reworded `512K file bank = b mod 64` clause makes it exit 1 with `ORACLE_RULE_TEXT_DRIFT`, as documented. `scripts/ledger-check --required ledger/REQUIRED ledger/entries` passes (open=3 assumed=57 supported=15 deferred=2), and `scripts/profile-inventory --check` confirms the claim inventory is in sync with the ledger. Pin directions resolve both ways (`LED-LOAD-0006`↔`accept_128k_banksig`, `LED-LOAD-0007`↔`accept_512k_banksig`, `LED-LOAD-0004`↔`ref_size_768k`).

The findings below are one evidence-provenance warning and five quality/robustness observations. `necessity:` is reported as 0: the guards present in these files defend against reachable states (missing files, drifted rule text, malformed TSV, bad CLI arguments), not impossible ones, and the rubric's "trust boundary" negative space covers the input-validation checks.

## Warnings

### WR-01: Evidence-provenance inconsistencies in the 128K/512K ledger entries

**File:** `ledger/entries/LED-LOAD-0006.toml:8`, `ledger/entries/LED-LOAD-0007.toml:8,10`
**Issue:** Two source attributions in the new entries do not match the recorded evidence, which weakens the traceability that is the point of the ledger.

1. `LED-LOAD-0006` cites na6ko as `REPORT|na6ko|type 1 (2/4 Mbit): ROM #0 only, upper half mirrors ROM #0`. The 128 KiB image is 1 Mbit, so the stated scope "(2/4 Mbit)" excludes the very size this entry is about. The research record states the correct scope: "Type 1 (2 Mbit or less, and 4 Mbit) is ROM #0 only; an undersized ROM is mirrored" (`.planning/phases/17-evidence-and-mirror-rule-research/17-RESEARCH.md:201`). As written, a reader cannot tell that na6ko covers a 1 Mbit card.
2. `LED-LOAD-0007`'s `disagreement` says "MAME, na6ko and pcetech give the full mirror b mod 64", but `pcetech` is not in the `sources` array (which lists MAME, na6ko, skaman, Beetle, Geargrafx, Mesen2). The same source is recorded for the 128K entry, so the 512K position it is cited for has no traceable source line.
3. Related: `LED-LOAD-0006`'s `assumption` cites "documented (H8-1, H8-7)" while only H8-7 appears in `sources`; H8-1 is not listed.

`ledger-check` enforces structure only, so none of these is caught by the gate.

**Fix:** In `LED-LOAD-0006`, change the na6ko annotation to `type 1 (2 Mbit or less, and 4 Mbit)` and add an `FACT|H8-1|...` source (or drop `H8-1` from the assumption). In `LED-LOAD-0007`, add a pcetech source line, e.g. `REPORT|pcetech.txt|ROMs under 1MB may be mirrored in 0x00-0x7F`, so the disagreement's attribution is traceable. Re-run `scripts/profile-inventory --render` so the inventory stays in sync.

## Info

### IN-01: `flatten_cases` does not verify the END sentinel its comment promises

**File:** `scripts/conformance-run:93-104`
**Issue:** The comment says "a failed or END-less flatten leaves none, so a stale TSV is never read", but `flatten_cases` only checks the exit status of `conformance-flatten`; it never checks that the last row is `END`. The sibling `flatten_inputs` (`scripts/conformance-run:108-118`) does perform that check (`tail -n 1 | cut -c1-3` = `END`). The risk is low today because `conformance-flatten` itself emits `FLAT_NO_SENTINEL` and exits non-zero, and the runner refuses a TSV without END (`tests/conformance/runner.c:833`), so a truncated file fails closed — but the harness no longer provides the second layer its comment claims.
**Fix:** Mirror the `flatten_inputs` check after a successful flatten, e.g. `[ "$(tail -n 1 "$fc_bd/cases.tsv" | cut -c1-3)" = "END" ] || { ... exit 1; }`.

### IN-02: The oracle's rule-text guard does not cover its own arithmetic or the size list

**File:** `tests/conformance/mirror-oracle.awk:42-62`
**Issue:** The guard reads the ledger statements and requires each clause literally, but it never verifies that `mirror()` computes what the clause says. An edit to the arithmetic alone (for example changing `return b % 64` to `return b % 63`) leaves the ledger text intact, so the guard passes and the oracle silently tests a different rule than the ledger. The header's promise that "an oracle that no longer mirrors the ledger rule must not judge anything" holds only for text drift. (A core-vs-oracle mismatch still turns the case red, so this is not a silent pass, but the guard's stated purpose is not met.) The guard likewise does not cover LED-LOAD-0004's supported-size list; the five sizes are hardcoded in the `BEGIN` block and in `conformance-run`'s loop.
**Fix:** Add a small self-check in `BEGIN` that compares `mirror()` against the clause-derived expectation for a handful of probe banks (or a comment that names the downstream case as the arithmetic check), and guard the size list against LED-LOAD-0004 if that list is meant to be ledger-driven.

### IN-03: Artifact checks hardcode `build/gate` while the runner is built per `--preset`

**File:** `scripts/conformance-run:211,332,385,453`
**Issue:** `run_mode` derives `bd=build/$preset` and accepts `run --preset NAME`, but `trace_out_check`, `video_out_check`, and `audio_out_check` (and the stale-artifact cleanup on line 211) hardcode `build/gate/traces`, `build/gate/video`, and `build/gate/audio`, ignoring their `$bd` argument. This is currently consistent because the runner also hardcodes those directories (`tests/conformance/obskinds.c:1889`, `videokinds.c:3615`, `audiokinds.c:4462`), so `run --preset gate-gcc` works. But the artifact directory is now decoupled from the preset: two presets run in one tree would share and delete each other's artifacts, and a future change making the runner's path preset-relative would leave the checks reading a stale directory without any failure.
**Fix:** Thread a single artifact-root variable through the check functions (or document that the runner's artifact paths are intentionally global) so the directory cannot drift from the runner's.

### IN-04: LED-LOAD-0004's 192K clause has no pin backlink

**File:** `ledger/entries/LED-LOAD-0004.toml:5,11`
**Issue:** The statement covers both a 768 KiB and a 192 KiB refusal, but `pinning_test = "TEST:ref_size_768k"` names only the 768K case. The 192K refusal is exercised by `tests/conformance/cases/ref_size_192k.toml`, which exists and is in `REQUIRED` but carries `pins = []`, so the 192K half of the statement has no structural link to the entry. (The `pinning_test` field is singular, so this is a schema limitation as much as an omission.)
**Fix:** Add `pins = ["LED-LOAD-0004"]` to `ref_size_192k.toml` (the inventory-check resolves multiple case pins to one entry), or record in the entry that `ref_size_768k` stands for both refusals.

### IN-05: The open LED-LOAD-0004 has no `revisit_phase`

**File:** `ledger/entries/LED-LOAD-0004.toml`
**Issue:** `status = "open"` but the entry has no `revisit_phase` (and no `assumption`). `ledger-rules.awk:85-88` requires those only for `assumed`, so this is schema-valid, but the other two open entries (`LED-CPU-0006`, `LED-IRQ-0005`) both carry `revisit_phase = 3`. An unresolved 768K/192K conflict with no scheduled revisit phase risks being forgotten; the claim inventory correspondingly has no "Revisit phase" line for it.
**Fix:** Add `revisit_phase` (and a short `assumption` describing the refusal as a deliberate choice) to LED-LOAD-0004, then re-render the inventory.

---

_Reviewed: 2026-12-11T12:22:48Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
