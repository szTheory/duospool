---
phase: "07"
slug: "source-review-and-claim-reconciliation"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-03"
signed: "2026-12-03"
---

# Phase 07 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing POSIX shell/AWK gate |
| **Config file** | None |
| **Quick run command** | `sh scripts/check --stage ledger-entries` |
| **Full suite command** | `sh scripts/check` |
| **Full gate observed runtime** | 407.19 s before the clock reconciliation commit and 411.07 s before the period reconciliation commit |

---

## Sampling Rate

- **After each ledger edit:** Run `sh scripts/check --stage ledger-entries`
- **After the phase plan wave:** Run `sh scripts/check`
- **Before phase verification:** The full gate must be green
- **Max feedback latency:** 900 seconds

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 07-01-01 | 01 | 1 | SRC-01, CLM-01 | T-07-01, T-07-02, T-07-03 | Both pinned copies match existing identity before local inspection, and the clock claim links to its dated review | structural + source review + full gate | `sh scripts/check --stage ledger-entries` and the plan's URL pin, matrix row, and backlink checks, followed by `sh scripts/check` | Existing gate; [review record](07-SOURCE-REVIEW.md) | ✅ green |
| 07-01-02 | 01 | 1 | SRC-01, CLM-01 | T-07-02, T-07-03 | All period clauses have a page-based disposition, both statuses stay assumed, and the r1 profile stays unchanged | structural + source review + full gate | `sh scripts/check --stage ledger-entries` and the plan's matrix row, backlink, and diff checks, followed by `sh scripts/check` | Existing gate; [review record](07-SOURCE-REVIEW.md) | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| The cited manual passages support the narrow claim wording and OSC1-unit conversion | SRC-01, CLM-01 | Existing scripts verify record shape and page references, not the meaning of a scanned page | Verify the pinned source hash, render H8-23/PDF 26, P8-9/PDF 11, and P8-12/PDF 14 in scratch storage, inspect the page images, and record the page-by-page reconciliation. Do not retain scans or copied text in the repository or CI. |

This is an agent source review, not owner UAT; no user validation is required.

Codex completed this inspection on 2026-12-03 and verified that the disposable
source directory was removed. The [plan summary](07-01-SUMMARY.md) records the
commands and measured outcomes.

---

## Validation Sign-Off

- [x] All plan tasks have an automated verification command
- [x] Sampling continuity: no 3 consecutive tasks without automated verification
- [x] Existing infrastructure covers all phase requirements; no Wave 0 setup is needed
- [x] No watch-mode flags
- [x] Both full gate runs finished below 900 seconds
- [x] `nyquist_compliant: true` set after verification

**Approval:** Codex, 2026-12-03, based on the completed source inspection and recorded checks.

## Validation Audit 2026-12-03

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
