---
phase: 16-evidence-and-documentation
plan: 01
subsystem: docs-and-gate-rules
tags: [docs-check, rights-check, evidence-tier, e0, libretro, libfuturo, negative-controls]

# Dependency graph
requires:
  - phase: 14-libretro-core
    provides: the libretro adapter, its README contract and its gate stages
  - phase: 15-libfuturo-adapter-fit
    provides: the LibFuturo fit-check adapter, its README and the mismatch record
provides:
  - the durable v1.5 integration report under docs/integration/
  - DOCS_REPORT_CLAIM_WORD and DOCS_REPORT_E0_LABEL rules with controls and selftest pairs
  - a UTF-8 false-positive fix in scripts/rights-check and its regression control
affects: [16-02, 16-03, 16-04, verify-work]

actuals:
  tokens: 6278
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - one-line tagged docs-check rule guarded by a file-existence test
    - negative mini-root plus positive mini-root plus mutation selftest per rule

key-files:
  created:
    - docs/integration/v1.5-integration-report.md
    - tests/docs/report-claim-word/
    - tests/docs/report-no-e0/
    - tests/docs/ok-report/
  modified:
    - scripts/docs-check
    - scripts/check
    - scripts/rights-check
    - tests/rights/synthetic.sh

key-decisions:
  - "The report indexes the gate-enforced adapter READMEs instead of restating contract constants, declared rates or 64-hex hashes."
  - "Every evidence row carries Tier E0 and a Does not prove cell; no bare PASS row."
  - "The E0-only label is gate-checked by a presence rule (Tier header, Does not prove cell, one E0 row), not prose only."
  - "A host iconv false positive was fixed in rights-check by confirming a failed iconv with a strict perl decode."

patterns-established:
  - "One rule, one tag, one control: each docs-check rule is one shell line a mutation selftest can delete alone."
  - "Optional artifact rules are guarded by [ -f ] so every docs mini-root keeps passing."

requirements-completed: [EVID-05]

coverage:
  - id: D1
    description: "The v1.5 integration report exists with the fixed section structure, SPDX pair, E0 definition quote, and E0/Does not prove evidence rows."
    requirement: EVID-05
    verification:
      - kind: unit
        ref: "sh scripts/docs-check (STATUS docs ok) and the plan 16-01 Task 1 verify block"
        status: pass
    human_judgment: false
  - id: D2
    description: "A withheld claim word in the report is caught by DOCS_REPORT_CLAIM_WORD, proven by a negative control and a selftest mutation."
    requirement: EVID-05
    verification:
      - kind: unit
        ref: "sh scripts/docs-check --root tests/docs/report-claim-word --expect DOCS_REPORT_CLAIM_WORD; sh scripts/check --selftest mutation-docs-claim-word"
        status: pass
    human_judgment: false
  - id: D3
    description: "A report lacking the E0 label is caught by DOCS_REPORT_E0_LABEL, proven by a negative control and a selftest mutation."
    requirement: EVID-05
    verification:
      - kind: unit
        ref: "sh scripts/docs-check --root tests/docs/report-no-e0 --expect DOCS_REPORT_E0_LABEL; sh scripts/check --selftest mutation-docs-claim-word"
        status: pass
    human_judgment: false
  - id: D4
    description: "The report's rights, dependency and CI facts are confirmed against the live checkers and commands."
    verification:
      - kind: integration
        ref: "sh scripts/check --stage provenance|licences|rights-tree|core-boundary|public-api|workflow; git grep GPL; nm -u; otool -L; git log gate.yml"
        status: pass
    human_judgment: false

duration: 13min
completed: 2026-12-10
status: complete
plan_head_before: ec6e27e2d2af601ad877d54f84452c188cfbfb1f
plan_head_after: 55c48aa40bf4aa3fd9f4fa16c3df276b6f25b274
---

# Phase 16 Plan 01: v1.5 integration report and gate-checked E0 label

**One durable v1.5 report records both host adapters' E0 evidence, limits and owner gates, and docs-check now fails a report that carries a withheld claim word or lacks the E0 label.**

## Performance

- **Duration:** 13 min
- **Started:** 2026-12-10T16:59:20Z
- **Completed:** 2026-12-10T17:12:13Z
- **Tasks:** 3
- **Files modified:** 19 (17 created, 4 modified; 2 shared)

## Accomplishments

- Added `docs/integration/v1.5-integration-report.md`: scope and E0 label, the verbatim decision-0008 E0 definition, an adapter summary, one section per adapter (gate and artifacts, evidence, limits, owner gates), milestone owner gates, a measured gate-cost snapshot, a rights and dependency audit snapshot, and linked records. Every evidence row carries Tier E0 and a Does not prove cell.
- Added two one-line, file-guarded `scripts/docs-check` rules, `# rule-report-claim` (`DOCS_REPORT_CLAIM_WORD`) and `# rule-report-e0` (`DOCS_REPORT_E0_LABEL`), each with a negative mini-root, a positive mini-root, and a `mutation-docs-claim-word` selftest pair that proves the rule is what turns its control red.
- Confirmed the report's rights and dependency facts against the live checkers: the scoped GPL grep is empty, six stages pass, the archive's undefined symbols are the allowed libc and stack-protector set, both modules link only `/usr/lib/libSystem.B.dylib`, and `gate.yml` is unchanged at `4f5ab92`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Write the v1.5 integration report end-to-end** - `2f7b37f` (docs)
2. **Task 2: Add the report claim-word and E0-presence rules, controls, and selftest pairs** - `4381c92` (feat)
3. **Task 3: Confirm the report's rights and dependency citations against the live checkers** - `55c48aa` (fix; see Deviations)

**Plan metadata:** committed separately after this summary.

## Files Created/Modified

- `docs/integration/v1.5-integration-report.md` - the durable v1.5 integration report.
- `scripts/docs-check` - two new Codes entries and two guarded one-line rules before the sort.
- `scripts/check` - two new `cw_pair` selftest entries and the updated comment.
- `scripts/rights-check` - confirm a failed iconv with a strict perl decode before reporting UTF8.
- `tests/rights/synthetic.sh` - the `ok-utf8-prose-boundary` positive control.
- `tests/docs/report-claim-word/` - README, AGENTS, stub `scripts/check`, EXPECT, and a nested report holding one withheld word plus a valid E0 table.
- `tests/docs/report-no-e0/` - README, AGENTS, stub, EXPECT, and a nested report with no claim word and no E0 table.
- `tests/docs/ok-report/` - README, AGENTS, stub, and a clean nested report with a valid E0 table (no EXPECT).

## Decisions Made

- The report indexes the gate-enforced adapter READMEs and `PROVENANCE.md` rather than restating contract constants, declared rates or 64-hex hashes; a contract change turns the adapter gate red instead of forking prose.
- Evidence rows are grouped by observation; every row carries `Tier = E0` and a `Does not prove` cell, and no row is a bare `PASS`.
- The E0-only label is enforced by a presence rule in addition to the claim-word scan, so CONTEXT's "gate-checked rather than prose only" is literally true.
- The report cites `PROVENANCE.md` for the SHA-256 values and records only the sizes and notice line positions as literals (research Open Question 2).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] rights-check flagged valid UTF-8 as invalid**
- **Found during:** Task 3 (confirm the rights and dependency citations)
- **Issue:** `CHECK rights-tree` failed on `.planning/STATE.md` with `ROMLIKE_BINARY ... UTF8`, although the file is valid UTF-8. The host iconv (macOS libiconv) reports a false failure when a multibyte sequence straddles its 1024-byte read buffer; an em dash moved onto that boundary by the pre-dispatch STATE.md edit triggered it. A synthetic file of 1022 ASCII bytes plus an em dash reproduces it, and Python and perl both decode it cleanly.
- **Fix:** In `scripts/rights-check`, a failed iconv is now confirmed with a strict `perl` `Encode` decode before the file is reported invalid; only a file both tools reject is flagged. This narrows a false positive and never widens the scan. Added `ok-utf8-prose-boundary` to `tests/rights/synthetic.sh`, which fails under the old rule and passes under the fix.
- **Files modified:** `scripts/rights-check`, `tests/rights/synthetic.sh`
- **Verification:** `sh scripts/check --stage rights-tree` PASS; `--stage rights-negatives` PASS; `--stage audit-synthetic` PASS; `--selftest mutation-rights-rule` PASS; the new control FAILs against a copy with the old one-liner restored.
- **Committed in:** `55c48aa` (Task 3 commit)

---

**Total deviations:** 1 auto-fixed (1 bug)
**Impact on plan:** The fix was required to make the plan's Task 3 verify pass and removes a latent false positive for any file with a multibyte character at the 1024-byte boundary. No support claim, ledger entry, dependency, or new stage was added.

## Issues Encountered

- The pre-dispatch `.planning/STATE.md` edit (not this plan's change) shifted a multibyte character onto the iconv buffer boundary and turned `rights-tree` red. Diagnosed with a synthetic reproduction and fixed at the checker, not by editing the planning file.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plans 16-02, 16-03 and 16-04 can now build on the report: the README section, the in-stage vendored-notice assertions, and the `docs/ci-timings.md` section all have a durable record to cite.
- The measured gate-cost snapshot cites the Phase 16 v1.5 adapter stages section of `docs/ci-timings.md`, which plan 16-04 adds; until then the report references it by name only.
- No blocker. The full gate was not re-run end to end in this plan; the focused stages it touches are green, and the phase-level full-gate run remains a verify-work step.

## Self-Check

- Files exist: `docs/integration/v1.5-integration-report.md`, `tests/docs/report-claim-word/EXPECT`, `tests/docs/report-no-e0/EXPECT`, `tests/docs/ok-report/docs/integration/v1.5-integration-report.md` - all present.
- Commits exist: `2f7b37f`, `4381c92`, `55c48aa` - all ancestors of HEAD.
- `sh scripts/docs-check` prints `STATUS docs ok`; the two negative `--expect` runs print `EXPECT_OK`; the two selftest pairs print PASS; `docs-claims-negatives` is PASS.

## Self-Check: PASSED
