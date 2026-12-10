---
phase: "16"
slug: "evidence-and-documentation"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-10"
---

# Phase 16 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | The project gate: POSIX-sh checkers run by `sh scripts/check` (no pytest/Jest) |
| **Config file** | none — the stage list is `scripts/check:6164-6237` |
| **Quick run command** | `sh scripts/docs-check` plus the focused `sh scripts/check --stage <name>` for each touched stage |
| **Full suite command** | `sh scripts/check` (74 stages; 599 summed stage seconds in the final Phase 16 run) |
| **Estimated runtime** | ~12 minutes full on this host; under ~10 seconds for the focused docs and adapter stages |

---

## Sampling Rate

- **After every task commit:** Run `sh scripts/docs-check` plus the focused `sh scripts/check --stage <name>` for each stage the task edits.
- **After every plan wave:** Run every touched stage, then `sh scripts/check --stage docs-claims-negatives` and the two adapter-negatives stages.
- **Before `/gsd-verify-work`:** Full `sh scripts/check` must be green (the Phase 16 run ended `CHECK RESULT PASS`).
- **Max feedback latency:** 20 seconds per focused stage.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 16-01-T1 | 16-01 | 1 | EVID-05 | T-16-01 | The report exists with E0 rows and no withheld claim word | unit (checker) | `sh scripts/docs-check` | ✅ | ✅ green |
| 16-01-T2 | 16-01 | 1 | EVID-05 | T-16-02 | The report claim-word and E0-label rules can fail | negative control | `sh scripts/docs-check --root tests/docs/report-claim-word --expect DOCS_REPORT_CLAIM_WORD` and `--root tests/docs/report-no-e0 --expect DOCS_REPORT_E0_LABEL` | ✅ | ✅ green |
| 16-01-T2 | 16-01 | 1 | EVID-05 | T-16-02 | The rules are what turn the controls red | selftest | `sh scripts/check --selftest mutation-docs-claim-word` | ✅ | ✅ green |
| 16-01-T3 | 16-01 | 1 | RIGHTS-03 | T-16-06 | No GPL string in the product tree | one-off audit | `git grep -n -E 'GPL|General Public License|AGPL|LGPL' -- src include hosts consumer api packaging` (exit 1, no output) | ✅ | ✅ green |
| 16-01-T3 | 16-01 | 1 | BUILD-01 | T-16-07 | No third-party symbol reaches the core | stage | `sh scripts/check --stage core-boundary` and `--stage public-api` | ✅ | ✅ green |
| 16-02-T1 | 16-02 | 2 | DOC-02 | T-16-03 | README section passes every README rule | unit (checker) | `sh scripts/docs-check` | ✅ | ✅ green |
| 16-02-T2 | 16-02 | 2 | DOC-02 | T-16-03 | The README rules still have controls | negative controls | `sh scripts/check --stage docs-claims-negatives` | ✅ | ✅ green |
| 16-03-T1 | 16-03 | 2 | RIGHTS-03 | T-16-04 | libretro notice + body hash hold | stage | `sh scripts/check --stage libretro` | ✅ | ✅ green |
| 16-03-T1 | 16-03 | 2 | RIGHTS-03 | T-16-04 | libfuturo marker/SPDX/pin + body hash hold | stage | `sh scripts/check --stage libfuturo` | ✅ | ✅ green |
| 16-03-T2 | 16-03 | 2 | RIGHTS-03 | T-16-05 | Each notice assertion can fail | negative controls | `sh scripts/check --stage libretro-negatives` (controls=10) and `--stage libfuturo-negatives` (controls=12) | ✅ | ✅ green |
| 16-03-T1 | 16-03 | 2 | RIGHTS-03 | T-16-06 | Only the owned 0BSD fixture is used | stage | `sh scripts/check --stage licences` and `--stage rights-tree` | ✅ | ✅ green |
| 16-04-T1 | 16-04 | 3 | BUILD-01 | T-16-08 | No new workflow job | stage | `sh scripts/check --stage workflow` | ✅ | ✅ green |
| 16-04-T1 | 16-04 | 3 | BUILD-01 | T-16-08 | Cost is measured and recorded | measurement | `sh scripts/check --timing` full run ending `CHECK RESULT PASS`, recorded in `docs/ci-timings.md` and asserted against the report | ✅ | ✅ green |
| 16-04-T2 | 16-04 | 3 | BUILD-01 | T-16-07 | Link surface is the C library only | one-off inspection | `nm -u build/gate/libduospool.a` and `otool -L build/gate/hosts/libretro/duospool_libretro.dylib` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `tests/docs/report-claim-word/` — EVID-05 negative control.
- [x] `tests/docs/report-no-e0/` — EVID-05 E0-label negative control.
- [x] `tests/docs/ok-report/` — EVID-05 positive sample.
- [x] The `report-claim-word` / `report-no-e0` selftest pairs in `scripts/check`.
- [x] `libretro_notice_ok` / `libfuturo_notice_ok` and their controls in the two negatives stages.
- [x] `docs/integration/v1.5-integration-report.md` and the `docs/ci-timings.md` section.
- [x] Framework install: none — the gate was already present.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Prose honesty of the report and README (no overclaim by implication) | EVID-05, DOC-02 | The gate proves the absence of withheld words, not the meaning of a sentence | Read the report and README section against the E0 definitions in `docs/decisions/0008-evidence-tier-policy.md`; every result must read as repeatability/integration, never accuracy or support |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 20s per focused stage
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-10

## Validation Audit 2026-12-10

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
