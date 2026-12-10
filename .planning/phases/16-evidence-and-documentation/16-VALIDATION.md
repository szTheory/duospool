---
phase: "16"
slug: "evidence-and-documentation"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: draft
nyquist_compliant: false
wave_0_complete: false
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
| **Full suite command** | `sh scripts/check` (74 stages; ~643 s warm on this host) |
| **Estimated runtime** | ~643 seconds full; under ~10 seconds for the focused docs and adapter stages |

---

## Sampling Rate

- **After every task commit:** Run `sh scripts/docs-check` plus the focused `sh scripts/check --stage <name>` for each stage the task edits.
- **After every plan wave:** Run every touched stage, then `sh scripts/check --stage docs-claims-negatives` and the two adapter-negatives stages.
- **Before `/gsd-verify-work`:** Full `sh scripts/check` must be green.
- **Max feedback latency:** 20 seconds per focused stage.

---

## Per-Task Verification Map

Task IDs are assigned by the plans; this map binds each requirement to its automated
verification and its negative control.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| TBD | 01 | 1 | EVID-05 | T-16-01 | The report exists and holds no withheld claim word | unit (checker) | `sh scripts/docs-check` | ❌ W0 (report + rule) | ⬜ pending |
| TBD | 01 | 1 | EVID-05 | T-16-02 | The report claim rule can fail | negative control | `sh scripts/docs-check --root tests/docs/report-claim-word --expect DOCS_REPORT_CLAIM_WORD` | ❌ W0 | ⬜ pending |
| TBD | 01 | 1 | EVID-05 | T-16-02 | The rule is what turns the control red | selftest | `sh scripts/check --selftest mutation-docs-claim-word` | ❌ W0 (case added) | ⬜ pending |
| TBD | 02 | 1 | DOC-02 | T-16-03 | README section passes every README rule | unit (checker) | `sh scripts/docs-check` | ✅ | ⬜ pending |
| TBD | 02 | 1 | DOC-02 | T-16-03 | The README rules still have controls | negative controls | `sh scripts/check --stage docs-claims-negatives` | ✅ | ⬜ pending |
| TBD | 03 | 2 | RIGHTS-03 | T-16-04 | libretro notice + body hash hold | stage | `sh scripts/check --stage libretro` | ✅ (assertion ❌ W0) | ⬜ pending |
| TBD | 03 | 2 | RIGHTS-03 | T-16-04 | libfuturo marker/SPDX/pin + body hash hold | stage | `sh scripts/check --stage libfuturo` | ✅ (two lines ❌ W0) | ⬜ pending |
| TBD | 03 | 2 | RIGHTS-03 | T-16-05 | Each notice assertion can fail | negative controls | `sh scripts/check --stage libretro-negatives` and `--stage libfuturo-negatives` | ❌ W0 | ⬜ pending |
| TBD | 03 | 2 | RIGHTS-03 | T-16-06 | No GPL string in the product tree | one-off audit | `git grep -n -E 'GPL|General Public License|AGPL|LGPL' -- src include hosts consumer api packaging` (exit 1, no output) | ✅ (run in research) | ⬜ pending |
| TBD | 03 | 2 | RIGHTS-03 | T-16-06 | Only the owned 0BSD fixture is used | stage | `sh scripts/check --stage licences` and `--stage rights-tree` | ✅ | ⬜ pending |
| TBD | 04 | 2 | BUILD-01 | T-16-07 | No third-party symbol reaches the core | stage | `sh scripts/check --stage core-boundary` and `--stage public-api` | ✅ | ⬜ pending |
| TBD | 04 | 2 | BUILD-01 | T-16-07 | Link surface is the C library only | one-off inspection | `nm -u build/gate/libduospool.a` and `otool -L build/gate/hosts/libretro/duospool_libretro.dylib` | ✅ (run in research) | ⬜ pending |
| TBD | 04 | 2 | BUILD-01 | T-16-08 | No new workflow job | stage | `sh scripts/check --stage workflow` | ✅ | ⬜ pending |
| TBD | 04 | 2 | BUILD-01 | T-16-08 | Cost is measured and recorded | manual measurement | `sh scripts/check --timing` plus `awk` on `build/gate/results.tsv` | ❌ W0 (docs section) | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `tests/docs/report-claim-word/{README.md,AGENTS.md,scripts/check,EXPECT,docs/integration/v1.5-integration-report.md}` — covers the EVID-05 negative control.
- [ ] `tests/docs/ok-report/{README.md,AGENTS.md,scripts/check,docs/integration/v1.5-integration-report.md}` — covers the positive sample.
- [ ] The `report-claim-word:…:rule-report-claim` selftest pair in `scripts/check`.
- [ ] `libretro_notice_ok` / `libfuturo_notice_ok` and their controls in the two negatives stages.
- [ ] `docs/integration/v1.5-integration-report.md` and the `docs/ci-timings.md` section.
- [ ] Framework install: none — the gate is already present.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Prose honesty of the report and README (no overclaim by implication) | EVID-05, DOC-02 | The gate proves the absence of withheld words, not the meaning of a sentence | Read the report and README section against the E0 definitions in `docs/decisions/0008-evidence-tier-policy.md`; every result must read as repeatability/integration, never accuracy or support |

*If none: "All phase behaviors have automated verification."*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 20s per focused stage
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
