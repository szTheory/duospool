---
phase: 17-evidence-and-mirror-rule-research
plan: 01
subsystem: evidence-ledger
tags: [ledger, oracle, conformance, mirror-rule, hucard, e0, pins]

# Dependency graph
requires: []
provides:
  - "LED-LOAD-0006: 128K plain-mapper rule (file bank = b mod 16), assumed/E0, PENDING:19"
  - "LED-LOAD-0007: 512K plain-mapper rule (file bank = b mod 64), assumed/E0, PENDING:19, with the three-emulator partial-mirror disagreement"
  - "Narrowed open LED-LOAD-0004 (768K/192K only), pinned to ref_size_768k"
  - "mirror-oracle.awk guards both new clauses and computes b % 16 / b % 64 for five sizes"
  - "scripts/conformance-run runs five sizes and asserts 640 oracle rows"
affects:
  - "Phase 18: appends DS_SIZE_128K/DS_SIZE_512K and mirror_128k/mirror_512k from these recorded rules"
  - "Phase 19: adds plain-128k/plain-512k fixtures, banksig cases, and red-capable controls"

actuals:
  tokens: 3630
  tasks: 3
  commits: 2
plan_head_before: 7d104bacab73a21cee20279db4c9a2929d509195
plan_head_after: 621434bca9dc13e51075dbe5e9bb5534f0fd1f27

tech-stack:
  added: []
  patterns:
    - "Ledger clause <-> literal oracle guard <-> independent arithmetic: the rule is stated once, guarded verbatim, and re-derived in awk"

key-files:
  created:
    - ledger/entries/LED-LOAD-0006.toml
    - ledger/entries/LED-LOAD-0007.toml
  modified:
    - ledger/entries/LED-LOAD-0004.toml
    - ledger/REQUIRED
    - tests/conformance/mirror-oracle.awk
    - scripts/conformance-run
    - tests/conformance/cases/ref_size_512k.toml
    - tests/conformance/cases/ref_size_768k.toml
    - tests/conformance/cases/ref_size_128k.toml
    - docs/claim-inventory/pce-hucard-2btn-r1.md

key-decisions:
  - "Both new rules stay assumed at E0 (repeatability only); emulator agreement is E4 triage, never a hardware oracle"
  - "The 512K rule is b mod 64 (single-ROM mirror model, MAME/na6ko/pcetech) with the Beetle/Geargrafx/Mesen2 partial-mirror disagreement recorded, not voted away"
  - "Two entries, one pin each, so each rule carries its own source and disagreement"
  - "PENDING:19 pins in Phase 17; Phase 19 changes them to TEST: when the banksig cases land"

patterns-established:
  - "A new size-class rule changes the ledger entry, the oracle guard and the oracle arithmetic in one commit"
  - "The claim inventory is regenerated with profile-inventory --render, never hand-edited"

requirements-completed: [EVID-01, EVID-02]

coverage:
  - id: D1
    description: "128K and 512K mirror rules recorded as assumed/E0 ledger entries with sources, disagreements and PENDING:19 pins"
    requirement: EVID-01
    verification:
      - kind: unit
        ref: "sh scripts/check --stage ledger-entries"
        status: pass
    human_judgment: false
  - id: D2
    description: "Independent oracle guards both clauses and computes b % 16 / b % 64; the harness asserts 640 rows over five sizes"
    requirement: EVID-01
    verification:
      - kind: unit
        ref: "sh scripts/check --stage conformance"
        status: pass
    human_judgment: false
  - id: D3
    description: "Open LED-LOAD-0004 narrowed to 768K/192K, pins reconciled both ways, claim inventory regenerated to 77/15/57/3/2/0/0 with no new supported entry"
    requirement: EVID-02
    verification:
      - kind: unit
        ref: "sh scripts/check --stage inventory && sh scripts/check --stage profile-inventory && sh scripts/check --stage docs-claims"
        status: pass
    human_judgment: false

duration: 17min
completed: 2026-12-11
status: complete
---

# Phase 17 Plan 01: Evidence and Mirror-Rule Research Summary

**Recorded the 128 KiB (`b mod 16`) and 512 KiB (`b mod 64`) plain-mapper mirror rules as assumed/E0 ledger entries, guarded both clauses in the independent oracle, and narrowed the open size conflict to 768K/192K.**

## Performance

- **Duration:** ~17 min (the full gate is the dominant cost, ~11 min)
- **Started:** 2026-12-11T04:54:05Z
- **Completed:** 2026-12-11T05:10:55Z
- **Tasks:** 3
- **Files modified:** 10

## Accomplishments
- `LED-LOAD-0006` (128K, `128K file bank = b mod 16`) and `LED-LOAD-0007` (512K, `512K file bank = b mod 64`) exist as `assumed`/E0 entries with cited `CODE`/`REPORT`/`FACT` sources, `PENDING:19` pins, and the 512K Beetle/Geargrafx/Mesen2 partial-mirror disagreement recorded.
- `tests/conformance/mirror-oracle.awk` guards both clauses literally (a reworded or removed clause exits 1 with `ORACLE_RULE_TEXT_DRIFT`) and computes the two rules with its own modulo arithmetic (`b % 16`, `b % 64`) across 128/256/384/512/1024.
- `scripts/conformance-run` runs five sizes and asserts exactly 640 rows, so the sizes cannot be added to the ledger without the harness rows.
- `LED-LOAD-0004` stays `open` but is narrowed to the unresolved 768K/192K sizes, pinned to `ref_size_768k`; the three refusal cases point at the recorded rules and their pins resolve both ways.
- The claim inventory is regenerated to `77 total; supported 15; assumed 57; open 3; deferred 2; refuted 0; withdrawn 0`; the README supported list is unchanged and no claim word was added.
- The full gate `sh scripts/check` ends `CHECK RESULT PASS`; the `conformance` stage proves the 640-row oracle.

## Task Commits

Each task was committed atomically:

1. **Task 1: Record both mirror rules and guard them end-to-end** - `b49ddd2` (feat)
2. **Task 2: Narrow the open conflict, reconcile pins, regenerate inventory** - `621434b` (docs)
3. **Task 3: Prove the full gate and the phase boundary** - verification only, no file changes

**Plan metadata:** (final docs commit)

## Files Created/Modified
- `ledger/entries/LED-LOAD-0006.toml` - 128K rule, assumed/E0, PENDING:19
- `ledger/entries/LED-LOAD-0007.toml` - 512K rule, assumed/E0, PENDING:19, disagreement recorded
- `ledger/entries/LED-LOAD-0004.toml` - narrowed to 768K/192K, pin moved to ref_size_768k
- `ledger/REQUIRED` - two new rows after LED-LOAD-0005
- `tests/conformance/mirror-oracle.awk` - two guard clauses, b % 16 / b % 64, five-size validation
- `scripts/conformance-run` - five-size loop and 640-row assertion
- `tests/conformance/cases/ref_size_512k.toml` - pins = [], meaning points at LED-LOAD-0007
- `tests/conformance/cases/ref_size_768k.toml` - pins = ["LED-LOAD-0004"]
- `tests/conformance/cases/ref_size_128k.toml` - pins = [], meaning points at LED-LOAD-0006
- `docs/claim-inventory/pce-hucard-2btn-r1.md` - regenerated projection (77/15/57/3/2/0/0)

## Decisions Made
- Both rules are `assumed` at E0: no primary Hudson document states the card-side decode, and E4 emulator agreement never promotes a claim (decision 0008).
- The 512K candidate is `b mod 64` from the single-ROM mirror model; the three-emulator partial mirror is recorded as a disagreement, not chosen.
- The two rules are separate entries so each carries its own pin, source and disagreement.

## Deviations from Plan

None - plan executed exactly as written, with one scope note: `LED-LOAD-0004`'s statement was worded to name both `LED-LOAD-0006` and `LED-LOAD-0007` (the plan's acceptance requires both ids present; the research prose named only 0007).

## Issues Encountered
- The claim inventory had to be re-rendered after the final `LED-LOAD-0004` statement edit (the projection includes statement text); `profile-inventory --check` then passed.

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- Phase 18 can implement `DS_SIZE_128K`/`DS_SIZE_512K` and `mirror_128k`/`mirror_512k` from the recorded rules; Phase 19 flips the `PENDING:19` pins to `TEST:` and adds the banksig cases.
- No core, fixture, host, workflow, synthetic-generator or `accept_*` banksig case changed in this phase.

---
*Phase: 17-evidence-and-mirror-rule-research*
*Completed: 2026-12-11*

## Self-Check: PASSED

- Files exist: `ledger/entries/LED-LOAD-0006.toml`, `ledger/entries/LED-LOAD-0007.toml`, `ledger/entries/LED-LOAD-0004.toml`, `tests/conformance/mirror-oracle.awk`, `scripts/conformance-run`, `docs/claim-inventory/pce-hucard-2btn-r1.md`
- Commits exist: `b49ddd2` (Task 1), `621434b` (Task 2)
- Full gate: `sh scripts/check` exit 0, last output line `CHECK RESULT PASS`, no `FAIL`/`ERROR`/`SKIP` stage
- Phase boundary: no change under `src/core`, `fixtures`, `hosts`, `.github`, `tests/conformance/synth.c`, or `tests/conformance/cases/accept_*`
