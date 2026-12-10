---
phase: 16-evidence-and-documentation
verified: 2026-12-10T20:25:04Z
status: passed
score: 23/23 must-haves verified
covered_files:
  - .planning/phases/16-evidence-and-documentation/16-01-PLAN.md
  - .planning/phases/16-evidence-and-documentation/16-01-SUMMARY.md
  - .planning/phases/16-evidence-and-documentation/16-02-PLAN.md
  - .planning/phases/16-evidence-and-documentation/16-02-SUMMARY.md
  - .planning/phases/16-evidence-and-documentation/16-03-PLAN.md
  - .planning/phases/16-evidence-and-documentation/16-03-SUMMARY.md
  - .planning/phases/16-evidence-and-documentation/16-04-PLAN.md
  - .planning/phases/16-evidence-and-documentation/16-04-SUMMARY.md
  - README.md
  - docs/ci-timings.md
  - docs/integration/v1.5-integration-report.md
  - scripts/check
  - scripts/docs-check
  - scripts/rights-check
  - tests/docs/ok-report/AGENTS.md
  - tests/docs/ok-report/README.md
  - tests/docs/ok-report/docs/integration/v1.5-integration-report.md
  - tests/docs/ok-report/scripts/check
  - tests/docs/report-claim-word/AGENTS.md
  - tests/docs/report-claim-word/EXPECT
  - tests/docs/report-claim-word/README.md
  - tests/docs/report-claim-word/docs/integration/v1.5-integration-report.md
  - tests/docs/report-claim-word/scripts/check
  - tests/docs/report-e0-hidden/AGENTS.md
  - tests/docs/report-e0-hidden/EXPECT
  - tests/docs/report-e0-hidden/README.md
  - tests/docs/report-e0-hidden/docs/integration/v1.5-integration-report.md
  - tests/docs/report-e0-hidden/scripts/check
  - tests/docs/report-e0-split/AGENTS.md
  - tests/docs/report-e0-split/EXPECT
  - tests/docs/report-e0-split/README.md
  - tests/docs/report-e0-split/docs/integration/v1.5-integration-report.md
  - tests/docs/report-e0-split/scripts/check
  - tests/docs/report-no-e0/AGENTS.md
  - tests/docs/report-no-e0/EXPECT
  - tests/docs/report-no-e0/README.md
  - tests/docs/report-no-e0/docs/integration/v1.5-integration-report.md
  - tests/docs/report-no-e0/scripts/check
  - tests/rights/synthetic.sh
covered_digest: "v4:sha256:7b40f16dafb5ced64b361d65be0e8523673f175572468c68075e6dd59734c1fd"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  skipped: true
  reason: "no trackable decisions"
  honored: 0
  total: 0
  not_honored: []
re_verification:
  previous_status: passed
  previous_score: "19/19 (recorded; the previous table listed 23 truths)"
  gaps_closed: []
  gaps_remaining: []
  regressions: []
gaps: []
deferred: []
human_verification: []
---

# Phase 16: Evidence and Documentation Verification Report

**Phase Goal:** The milestone's integration evidence, documentation, and rights/dependency records are complete and honest, without adding claims or recurring CI
**Verified:** 2026-12-10T20:25:04Z
**Status:** passed
**Re-verification:** Yes — final re-verification after the v1.5 close-out commit `206dace`, on the frozen tree at `277b941`

## Goal Achievement

### Observable Truths

The roadmap success criteria (R1–R4) are verified alongside the plan-level must-haves (T1–T19). The previous report scored only the 19 plan truths while also listing the 4 roadmap criteria; this re-verification counts all 23.

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| R1 | A v1.5 integration report records each adapter's evidence, limits, and owner gates, with every result labelled E0 repeatability/integration rather than accuracy | ✓ VERIFIED | `docs/integration/v1.5-integration-report.md` exists; all nine required `##` headings present exactly once; both adapters' `### Gate and artifacts` / `### Evidence` / `### Limits` / `### Owner gates` present; 12 `\| E0 \|` cells; both evidence tables have a `Tier`/`Does not prove` header and 5 E0 rows each; no bare `PASS` row (`grep -E '\|[[:space:]]*PASS[[:space:]]*\|'` → 0) |
| R2 | README and ledger/docs describe the two adapters and their limits without adding a support or compatibility claim | ✓ VERIFIED | README `## Host adapters` at line 159 between `## Native macOS local play (installed-only)` (110) and `## Where things are` (181); `sh scripts/docs-check --require-report` → `STATUS docs ok`; no ledger entry or claim-inventory row added (no phase commit touches `ledger/` or `docs/claim-inventory/`) |
| R3 | The vendored `libretro.h` preserves its MIT notice, no GPL core code is copied, LibFuturo's Apache-2.0 notice is preserved, and only the owned 0BSD fixture is used | ✓ VERIFIED | Body hashes recomputed and match PROV-0001/PROV-0002; `libretro_notice_ok` / `libfuturo_notice_ok` enforce marker, notice lines and body hash; `licences`, `rights-tree`, `provenance` PASS; scoped `git grep GPL\|AGPL\|LGPL` over `src include hosts consumer api packaging` exits 1 with no output; `fixtures/manifest/consumer_io.toml` records `licence = "0BSD"` |
| R4 | The new host targets and gate stages add no third-party dependency to the core and no recurring CI job; the added stage cost is measured and recorded | ✓ VERIFIED | `run_stage` count unchanged at 74; no phase commit touches a dependency file or `.github/`; `git log -1 --format=%h -- .github/workflows/gate.yml` → `4f5ab92`; `core-boundary`, `public-api`, `workflow` PASS; `docs/ci-timings.md` records 3/3/3/4 s = 13 of 599 s, backed by `build/gate/phase16-final-timing.out` (`CHECK RESULT PASS`, 74 stages, sum 599) |
| T1 | The report exists with the project SPDX pair and the CONTEXT-fixed section structure | ✓ VERIFIED | Line 1 `<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->`, line 2 copyright; all nine `##` headings present exactly once; four `###` subsections present twice each |
| T2 | Every evidence table row carries Tier E0 and a non-empty Does not prove cell; no bare PASS row presents a digest or gate pass as accuracy | ✓ VERIFIED | Both `### Evidence` tables: 5 rows each, every row `\| E0 \|` with a `Does not prove` cell; no `\| PASS \|` row; negated forms only (`accuracy, compatibility or support`) |
| T3 | The report holds no withheld claim word, and docs-check reports `DOCS_REPORT_CLAIM_WORD` for a report that does, guarded so an absent report is skipped | ✓ VERIFIED | `scripts/docs-check:378` one-line `# rule-report-claim` guarded by `rpt_regular`; `--root tests/docs/report-claim-word --expect DOCS_REPORT_CLAIM_WORD` → `EXPECT_OK`; selftest `report-claim-word PASS`; real tree `STATUS docs ok` |
| T4 | The report carries the E0-only label as a gate-checked presence: `DOCS_REPORT_E0_LABEL` for an existing report lacking the label, with a negative control and a selftest pair | ✓ VERIFIED | `scripts/docs-check:426` `# rule-report-e0` requires a same-block visible `Tier`/`Does not prove` header table with an E0 row (HTML comments and fenced code skipped); `report-no-e0`, `report-e0-hidden`, `report-e0-split` all `EXPECT_OK`; `ok-report` → `STATUS docs ok`; selftest pairs all PASS; `--require-report` adds `DOCS_REPORT_MISSING` for a missing/symlinked report |
| T5 | The report records the rights and dependency audit facts (notice line positions/sizes, scoped GPL grep and empty result, owned 0BSD citation, core-boundary/public-api, unchanged gate.yml at 4f5ab92, Apache-2.0 no-copyright statement) | ✓ VERIFIED | Report lines 177-231 contain 384355/384327, 16505/16264, notice line positions, `PROV-0001`/`PROV-0002`, the exact scoped `git grep` command and empty-result statement, the named benign out-of-scope hits and residual risk, `consumer_io` 0BSD, `core-boundary`/`public-api`, `.github/workflows/gate.yml` at `4f5ab92`, and `Apache-2.0 notice preserved` + `no copyright` + `LICENSE-APACHE` |
| T6 | README gains a `## Host adapters` section between the two fixed neighbours, one paragraph per adapter, a shared E0 limits sentence, and links to both adapter READMEs | ✓ VERIFIED | Section present at line 159; order verified (110 < 159 < 181); contains `Every adapter result is E0 repeatability and integration evidence only.` and links `hosts/libretro/README.md` and `hosts/libfuturo/README.md` |
| T7 | The section states the ledger gains no entry and the claim inventory gains no row, and that the omission is deliberate | ✓ VERIFIED | README: "The ledger gains no entry and the claim inventory gains no row ... That omission is deliberate." |
| T8 | `## Where things are` gains a `hosts/` bullet and the `docs/integration/` bullet names the v1.5 report | ✓ VERIFIED | `hosts/` bullet present; `docs/integration/` bullet names `docs/integration/v1.5-integration-report.md` and still names the mismatch record and `docs/ci-timings.md` |
| T9 | `## Status`, the `## Local gate` block, and the tool-prerequisite paragraph are unchanged; docs rules stay green | ✓ VERIFIED | Phase README diff only adds the Host adapters section and edits the two Where-things-are bullets; `STATUS docs ok`; `docs-claims` and `docs-claims-negatives` PASS |
| T10 | `libretro_notice_ok` requires the PROV-0001 marker, the body hash `469b0fbe…`, the MIT grant, and the upstream copyright; any drift returns 2 | ✓ VERIFIED | `scripts/check` helper; recomputed body hash `469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da`; missing file / marker / hash / grant / copyright each `return 2`; negative controls `notice-no-marker` and `notice-body` rejected |
| T11 | `libfuturo_notice_ok` requires the PROV-0002 marker, the Apache-2.0 SPDX line, the pin-pointer line naming `f13f3a8` and `PROVENANCE.md`, and the body hash `f02dfea3…`; any drift returns 2 | ✓ VERIFIED | `scripts/check` helper; recomputed body hash `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`; negative controls `notice-spdx` and `notice-pin` rejected; baseline passes |
| T12 | `stage_libretro` and `stage_libfuturo` call the helpers and print their E0 markers and PASS | ✓ VERIFIED | `CHECK libretro PASS` + `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only`; `CHECK libfuturo PASS` + `LIBFUTURO_STAGE ok frames=60 evidence=E0-repeatability-only` |
| T13 | The negatives stages prove each notice assertion can fail; summary counts become `controls=10` (libretro) and `controls=12` (libfuturo) | ✓ VERIFIED (current counts 12/12; the plan's 10 was superseded) | Baseline-pass guard plus mutations per header are present and load-bearing; `LIBRETRO_NEG_RESULT ok controls=12` and `LIBFUTURO_NEG_RESULT ok controls=12`. WR-03 raised libretro to 11 (notice + README controls); close-out `206dace` added the refused-feature control (`sed '/Not provided: save states/d'`, rejected by the new `rewind`/`run-ahead`/`core options` required strings) to reach 12. The truth's substance holds and the control set grew |
| T14 | The licences and rights-tree stages are PASS and the scoped GPL grep exits 1 with no output; only the owned 0BSD fixture is cited | ✓ VERIFIED | `CHECK licences PASS`, `CHECK rights-tree PASS`; scoped grep exit 1, no output; `fixtures/manifest/consumer_io.toml` `licence = "0BSD"` |
| T15 | `docs/ci-timings.md` gains a `## Phase 16 v1.5 adapter stages (local, not CI)` section recording one full timed run with date, commit, machine, load, whole-second resolution, and the four readings plus their sum | ✓ VERIFIED (disclosed deviation: load average not recorded) | Section present; date 2026-12-10, commit `bdd28f9`, machine/tool versions, warm-tree condition, command, whole-second resolution, four readings 3/3/3/4 and sum 13 all present. The section states "the one-minute load average was not recorded for this run." `build/gate/phase16-final-timing.out` (mtime 13:38, after `bdd28f9` at 13:27) shows `CHECK RESULT PASS`, 74 stages, sum 599, adapter 3/3/3/4; `build/gate/phase16-timing.out` (12:39) shows the earlier b3789da run at 2/3/3/4, sum 743 |
| T16 | The section states no hosted CI run includes the stages, makes no CI row or projection, does not quote `native-host` as a CI cost, and does not mix the phase-summary readings into the run | ✓ VERIFIED | Section states "CI for Phase 16: unverified", "no CI claim and no projection", `native-host` is macOS-only and not a CI cost, and "phase-summary readings of 2/4/3/5 s are from other runs and are not mixed into this run" |
| T17 | The report's `## Measured gate-cost snapshot` carries the same readings and sum, cites the ci-timings section, and states local-not-CI | ✓ VERIFIED | Report rows 3/3/3/4 and `the four \| 13` match the ci-timings rows; cites `docs/ci-timings.md`; states "The readings are local and not CI", "No hosted CI run includes", "claims no CI row and no projection" |
| T18 | No new recurring CI job: `gate.yml` unchanged at `4f5ab92`, new work is `run_stage` lines, and the workflow stage is PASS | ✓ VERIFIED | `git log -1 --format=%h -- .github/workflows/gate.yml` → `4f5ab92`; `CHECK workflow PASS`; `run_stage` count 74 unchanged; no phase commit touches `.github/` |
| T19 | `core-boundary` and `public-api` PASS and the one-off `nm -u`/`otool -L` inspection confirms only the system C library, so no third-party dependency reached the core | ✓ VERIFIED | `CHECK core-boundary PASS`, `CHECK public-api PASS`; report records `nm -u` allowed symbols (`memcpy`, `memset`, `bzero`, `__stack_chk_fail`, `__stack_chk_guard`, `__chkstk_darwin`) and `otool -L` naming only `/usr/lib/libSystem.B.dylib` |

**Score:** 23/23 truths verified (0 present, behavior-unverified)

### Decision Coverage

No trackable decisions in CONTEXT.md. `gsd-tools query check.decision-coverage-verify` returned `{skipped: true, blocking: false, reason: "no trackable decisions", total: 0, honored: 0, not_honored: []}`. The CONTEXT decisions are recorded and were honored by inspection; the gate found no structured decision items to score.

### Deferred Items

None. No gap was deferred to a later milestone phase.

### Advisory (New Scope, Unevidenced)

None. The re-verification raised no new-scope findings without deterministic evidence; the open items below are carried forward from the recorded code review.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `docs/integration/v1.5-integration-report.md` | Durable E0 integration report | ✓ VERIFIED | 241 lines, SPDX pair, 9 sections, E0 evidence rows, rights/dependency facts |
| `scripts/docs-check` | Report claim-word and E0-label rules with guards | ✓ VERIFIED | `# rule-report-claim`, `# rule-report-e0`, `# rule-report-required`; Codes block entries |
| `scripts/check` | Notice helpers, call sites, selftest pairs, controls | ✓ VERIFIED | `libretro_notice_ok`, `libfuturo_notice_ok`, `libretro_readme_ok`; 4 new selftest pairs; `controls=12` both negatives |
| `tests/docs/report-claim-word/` | Negative control for claim-word rule | ✓ VERIFIED | EXPECT `DOCS_REPORT_CLAIM_WORD`; nested report holds one withheld word + valid E0 table |
| `tests/docs/report-no-e0/` | Negative control for E0-label rule | ✓ VERIFIED | EXPECT `DOCS_REPORT_E0_LABEL`; nested report has no E0 table |
| `tests/docs/report-e0-hidden/` | HTML-comment bypass control | ✓ VERIFIED | EXPECT `DOCS_REPORT_E0_LABEL`; only table is inside a comment |
| `tests/docs/report-e0-split/` | Separated-table control (WR-01) | ✓ VERIFIED | EXPECT `DOCS_REPORT_E0_LABEL`; E0 cell in an unrelated table |
| `tests/docs/ok-report/` | Positive sample | ✓ VERIFIED | Clean nested report with valid E0 table; no EXPECT; passes |
| `README.md` | Host adapters section + index bullets | ✓ VERIFIED | Section + `hosts/` bullet + extended `docs/integration/` bullet |
| `docs/ci-timings.md` | Phase 16 local-not-CI section | ✓ VERIFIED | Section with context, four readings, sum, no CI claim |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `scripts/docs-check` | `docs/integration/v1.5-integration-report.md` | `# rule-report-claim` guarded by `rpt_regular` | ✓ WIRED | Fixture `report-claim-word` emits exactly `DOCS_REPORT_CLAIM_WORD` |
| `scripts/docs-check` | `docs/integration/v1.5-integration-report.md` | `# rule-report-e0` same-block table scan | ✓ WIRED | `report-e0-hidden` and `report-e0-split` both emit `DOCS_REPORT_E0_LABEL`; `ok-report` passes |
| `scripts/check` | `scripts/docs-check` | `mutation-docs-claim-word` selftest pairs | ✓ WIRED | All 8 pairs PASS, including `report-claim-word`, `report-no-e0`, `report-e0-hidden`, `report-e0-split` |
| `scripts/check` | `hosts/libretro/libretro.h` | `libretro_notice_ok` marker/hash/grant/copyright | ✓ WIRED | Stage PASS; marker and body mutations rejected |
| `scripts/check` | `hosts/libfuturo/libfuturo.h` | `libfuturo_notice_ok` marker/SPDX/pin/hash | ✓ WIRED | Stage PASS; SPDX and pin mutations rejected |
| `stage_libretro` / `stage_libfuturo` | `libretro_notice_ok` / `libfuturo_notice_ok` | call sites before the stage marker | ✓ WIRED | Helpers called before the `*_STAGE ok` lines |
| `stage_libretro_negatives` | `libretro_readme_ok` | refused-feature control (`sed '/Not provided: save states/d'`) | ✓ WIRED | Mutated copy rejected; `CONTROL BROKEN` path not taken |
| `README.md` | `hosts/libretro/README.md`, `hosts/libfuturo/README.md` | adapter paragraphs | ✓ WIRED | Both links present |
| `README.md` | `docs/integration/v1.5-integration-report.md` | Where things are bullet | ✓ WIRED | Path present |
| `docs/integration/v1.5-integration-report.md` | `docs/ci-timings.md` | Measured gate-cost snapshot citation | ✓ WIRED | Rows and sum match |

### Data-Flow Trace (Level 4)

Not applicable. This phase produces prose records, shell gate rules, and static test fixtures; there is no rendered dynamic-data path to trace. The gate-rule data flow (report/fixture → `docs-check` → verdict → `scripts/check` stage) was traced through the behavioral checks below and the negative controls.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Real-tree docs gate passes with the report required | `sh scripts/docs-check --require-report` | `INTG rows=11 five_with_reproducer=5`; `STATUS docs ok`; exit 0 | ✓ PASS |
| Claim-word rule fires on a report holding a withheld word | `sh scripts/docs-check --root tests/docs/report-claim-word --expect DOCS_REPORT_CLAIM_WORD` | `EXPECT_OK`; exit 0 | ✓ PASS |
| E0 rule fires on a report lacking a visible E0 evidence row | `sh scripts/docs-check --root tests/docs/report-no-e0 --expect DOCS_REPORT_E0_LABEL` | `EXPECT_OK`; exit 0 | ✓ PASS |
| E0 rule rejects a table hidden in an HTML comment | `sh scripts/docs-check --root tests/docs/report-e0-hidden --expect DOCS_REPORT_E0_LABEL` | `EXPECT_OK`; exit 0 | ✓ PASS |
| E0 rule rejects an E0 row outside the header table | `sh scripts/docs-check --root tests/docs/report-e0-split --expect DOCS_REPORT_E0_LABEL` | `EXPECT_OK`; exit 0 | ✓ PASS |
| Positive sample passes | `sh scripts/docs-check --root tests/docs/ok-report` | `STATUS docs ok`; exit 0 | ✓ PASS |
| Each tagged rule is load-bearing | `sh scripts/check --selftest mutation-docs-claim-word` | All 8 pairs PASS; `SELFTEST RESULT PASS` | ✓ PASS |
| Docs stages | `sh scripts/check --stage docs-claims` / `--stage docs-claims-negatives` | Both PASS | ✓ PASS |
| Adapter stages and their controls | `--stage libretro` / `libretro-negatives` / `libfuturo` / `libfuturo-negatives` | All PASS; `controls=12` and `controls=12` | ✓ PASS |
| Rights and dependency stages | `--stage provenance` / `licences` / `rights-tree` / `core-boundary` / `public-api` / `workflow` | All PASS | ✓ PASS |
| Scoped GPL scan | `git grep -n -E 'GPL\|General Public License\|AGPL\|LGPL' -- src include hosts consumer api packaging` | exit 1, no output | ✓ PASS |
| Workflow unchanged | `git log -1 --format=%h -- .github/workflows/gate.yml` | `4f5ab92` | ✓ PASS |
| Stage count unchanged | `grep -c '^\s*run_stage ' scripts/check` | 74 | ✓ PASS |
| Vendored notice facts | recomputed `shasum -a 256` on both bodies; line positions | `469b0fbe…` / `f02dfea3…`; sizes 384355/384327, 16505/16264; line positions 1/13/15 and 1/2/3 | ✓ PASS |
| Full gate record | `build/gate/phase16-final-timing.out` (saved at 13:38, tree `bdd28f9`) | `CHECK RESULT PASS`; 74 stages; sum 599; adapter 3/3/3/4 | ✓ PASS (saved evidence; full gate not re-run) |

### Probe Execution

Not applicable. No phase-declared probe scripts or `scripts/*/tests/probe-*.sh` exist for this phase; the gate stages are the executable checks and were run above.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| EVID-05 | 16-01 | A v1.5 integration report records each adapter's evidence, limits, and owner gates; every result is labelled E0 repeatability/integration, not accuracy | ✓ SATISFIED | Report exists with all sections; E0/Does not prove rows; docs-check rules with controls and selftests |
| DOC-02 | 16-02 | README and ledger/docs are updated to describe the two adapters and their limits without adding a support or compatibility claim | ✓ SATISFIED | README Host adapters section + index bullets; docs-claims and negatives PASS; no ledger/claim-inventory change |
| RIGHTS-03 | 16-03 | The vendored `libretro.h` preserves its MIT notice, no GPL core code is copied, LibFuturo's Apache-2.0 notice is preserved, and only the owned 0BSD fixture is used | ✓ SATISFIED | Notice helpers enforced with negative controls; licences/rights-tree/provenance PASS; scoped GPL grep empty; 0BSD manifest |
| BUILD-01 | 16-04 | The new host targets and gate stages add no third-party dependency to the core and no recurring CI job; the added stage cost is measured and recorded | ✓ SATISFIED | 74 stages unchanged; no dependency/workflow file change; gate.yml at 4f5ab92; timing record 13 of 599 s with saved full-run evidence |

No orphaned requirements: REQUIREMENTS.md maps exactly these four IDs to Phase 16, and each is claimed by one plan.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `tests/docs/report-claim-word/` + selftest pair | EVID-05 | yes | 0 | no | Behavioral (`EXPECT_OK` exact violation set; rule deletion flips it) | ✓ |
| `tests/docs/report-no-e0/`, `report-e0-hidden/`, `report-e0-split/` + selftest pairs | EVID-05 | yes | 0 | no | Behavioral (`EXPECT_OK` exact violation set; rule deletion flips it) | ✓ |
| `tests/docs/ok-report/` | EVID-05 | yes | 0 | no | Behavioral (positive `STATUS docs ok`) | ✓ |
| `libretro-negatives` / `libfuturo-negatives` notice and README controls | RIGHTS-03 | yes | 0 | no | Behavioral (baseline passes; each mutation rejected with exit 2) | ✓ |

**Disabled tests on requirements:** 0. **Circular patterns detected:** 0. **Insufficient assertions:** 0.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `scripts/check` | 2740 | `XXXXXX` in a `mktemp` template | ℹ️ Info | False positive: a temp-directory template, not a debt marker |
| — | — | `TBD`/`FIXME`/`XXX` debt markers in changed files | — | None found (the only `XXX` match is the `mktemp` template above) |
| — | — | `TODO`/`HACK`/`PLACEHOLDER`/stub prose in report or README | — | None found |
| — | — | Lines over 4096 bytes in changed files | — | None found |

**Code review disposition:** `16-REVIEW.md` (re-review after `8681adf`) plus `16-REVIEW-DISPOSITION.md` record three Warnings (WR-01, WR-02, WR-03) all fixed — WR-01 by `bdd28f9` (same-block E0 table), WR-02 by `--require-report`, WR-03 by `libretro_readme_ok` — and ten Info findings (`IN-01`..`IN-10`, unique ids) left open by design. None of the open Info findings is a blocker. The close-out `206dace` additionally added the refused-feature required strings and control (the milestone-audit warning), raising `libretro-negatives` to `controls=12`.

### Noted Deviations (non-blocking)

1. **Timing load average not recorded (T15).** Plan 16-04's must-have listed the load average among the measurement context. The durable section explicitly states "the one-minute load average was not recorded for this run." The measurement, commit, machine, warm-tree condition, command, whole-second resolution, four readings, and sum are all present, and the saved `build/gate/phase16-final-timing.out` confirms the run at `bdd28f9`. The omission is disclosed, so the record remains honest; it does not affect the phase goal or BUILD-01.
2. **Libretro control count is 12, not the plan's 10 (T13).** Review WR-03 added a `libretro_readme_ok` claim control (11), and close-out `206dace` added the refused-feature control (12). The truth's substance — every notice/README assertion is proved able to fail — holds and the control set is larger. `16-03-SUMMARY.md` still records the historical `controls=10`; the current stage prints `controls=12`.
3. **Timing note describes the current control set, not the cited run's set (IN-08).** The row note now reads "twelve ... including the notice and refused-feature controls", while the cited run at `bdd28f9` had `LIBRETRO_NEG_RESULT ok controls=11` (the refused-feature control postdates it). The 3 s whole-second reading is unaffected by a `sed` plus a few greps, and the note describes the stage as it now stands; the provenance nuance is recorded here and in the disposition rather than hidden.
4. **Report hash-assertion wording (IN-01).** The report says the 64-hex file and body SHA-256 values are "asserted by the two gate stages"; the stages assert the body hashes only, while the file-level hashes are recorded in `PROVENANCE.md`. This is a precision item carried forward open in the disposition; the body hash is the load-bearing drift detector and is enforced.
5. **`16-SECURITY.md` control count is stale.** T-16-07's mitigation text still says `libretro-negatives (controls=10)`; the current count is 12. The mitigation substance (baseline plus mutations, each rejected with exit 2) holds; this is a planning-artifact bookkeeping staleness.

### Human Verification Required

N/A — this is a documentation/records phase with no user-facing elements. The one manual-only item in `16-VALIDATION.md` (prose honesty of the report and README) was reviewed directly: the report and README consistently present every result as E0 repeatability/integration, with explicit `Does not prove` cells and negated accuracy/compatibility/support statements. No accuracy/support overclaim was found; the only precision items are the recorded Info findings above. All acceptance criteria are verifiable programmatically and were checked.

### Gaps Summary

No blocking gaps. The phase goal is achieved on the frozen tree at `277b941`: the v1.5 integration report records both adapters' evidence, limits, and owner gates under the E0 label; the README describes both adapters and the deliberate ledger omission without a support claim; the vendored MIT and Apache-2.0 notices are enforced fail-closed with negative controls; no GPL code appears in the product tree; only the owned 0BSD fixture is used; no third-party dependency or recurring CI job was added; and the added stage cost is measured and recorded as local-not-CI (3/3/3/4 s = 13 of 599 s). The noted deviations are minor, disclosed, and non-blocking.

---

_Verified: 2026-12-10T20:25:04Z_
_Verifier: Claude (gsd-verifier)_
