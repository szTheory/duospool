---
phase: "17"
slug: "evidence-and-mirror-rule-research"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-10"
---

# Phase 17 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Project-owned C conformance runner (`tests/conformance/runner.c`) + POSIX awk oracles + POSIX sh gate |
| **Config file** | `scripts/check` (stage registry); `CMakePresets.json` for the build |
| **Quick run command** | `sh scripts/check --stage ledger-entries` (also `profile-inventory`, `inventory`, `conformance`, `docs-claims`) |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | focused stages ~seconds each; full gate ~10 minutes |

---

## Sampling Rate

- **After every task commit:** Run the focused stage(s) for the files touched: `sh scripts/check --stage ledger-entries`, `--stage profile-inventory`, `--stage inventory`, `--stage conformance`, `--stage docs-claims`.
- **After every plan wave:** Run `sh scripts/check`.
- **Before `/gsd-verify-work`:** Full suite must be green.
- **Max feedback latency:** ~600 seconds (full gate); focused stages are seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 17-01-01 | 01 | 1 | EVID-01 | T-17-01 | Ledger entries are schema-valid, assumed/E0, and listed in `ledger/REQUIRED` | unit (ledger) | `sh scripts/check --stage ledger-entries` | ✅ entries to add | ✅ green |
| 17-01-01 | 01 | 1 | EVID-01 | T-17-02 | The oracle guards the new clauses and refuses on drift | unit (awk) | `sh scripts/check --stage conformance` | ✅ guard to add | ✅ green |
| 17-01-02 | 01 | 1 | EVID-01 | T-17-03 | New/amended ledger IDs resolve both ways and the inventory is a clean projection | unit (pins/inventory) | `sh scripts/check --stage inventory && sh scripts/check --stage profile-inventory` | ✅ | ✅ green |
| 17-01-02 | 01 | 1 | EVID-02 | T-17-04 | No new `supported` entry and no claim word; README supported list unchanged | unit (docs) | `sh scripts/check --stage docs-claims` | ✅ | ✅ green |
| 17-01-03 | 01 | 1 | EVID-01/02 | T-17-05 | Focused stages and the full gate stay green | integration | `sh scripts/check` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `ledger/entries/LED-LOAD-0006.toml` and `LED-LOAD-0007.toml` — this phase.
- [x] `ledger/REQUIRED` rows and the `ref_size_768k`/`ref_size_512k` pin edits — this phase.
- [x] `tests/conformance/mirror-oracle.awk` guard/mirror/size edits and the `scripts/conformance-run` loop/row count — this phase.
- [x] Claim inventory regeneration and README supported-list check — this phase.
- [ ] Phase 19 fixtures (`plain-128k`/`plain-512k`), banksig cases, and red-capable controls — later phase, not Wave 0 here.
- [ ] Framework install: none; the existing C/awk/sh stack covers everything.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| None | — | All phase behaviors have automated verification through the ledger, oracle, inventory, docs and full gate. | — |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 600s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-11

## Validation Audit 2026-12-11

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
