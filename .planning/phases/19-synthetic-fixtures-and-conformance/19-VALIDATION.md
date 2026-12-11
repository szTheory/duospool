---
phase: "19"
slug: "synthetic-fixtures-and-conformance"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-11"
---

# Phase 19 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Project-owned C conformance runner (`tests/conformance/runner.c`) + committed `tests/controls/*` mutation controls + fixture hash checker + POSIX sh gate |
| **Config file** | `scripts/check` (stage registry); `CMakePresets.json` for the build |
| **Quick run command** | `sh scripts/check --stage fixtures && sh scripts/check --stage conformance` |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | focused stages ~seconds; full gate ~11 minutes |

---

## Sampling Rate

- **After every task commit:** `sh scripts/check --stage fixtures && sh scripts/check --stage conformance`.
- **After every plan wave:** `sh scripts/check`.
- **Before `/gsd-verify-work`:** Full suite must be green.
- **Max feedback latency:** ~660 seconds (full gate); focused stages are seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 19-01-01 | 01 | 1 | FIX-01, FIX-02 | T-19-01/02/04 | 128K fixture/manifest/case/pin are deterministic and hash-checked | integration (fixtures + conformance) | `sh scripts/check --stage fixtures && sh scripts/check --stage conformance` | ✅ | ✅ green |
| 19-01-02 | 01 | 1 | FIX-01, FIX-02 | T-19-01/02 | 512K fixture/manifest/case and five-size unmapped coverage | integration (fixtures + conformance) | `sh scripts/check --stage fixtures && sh scripts/check --stage conformance` | ✅ | ✅ green |
| 19-01-03 | 01 | 1 | FIX-03 | T-19-03/04 | Wrong-mirror/off-by-one/wrong-size controls are red-capable; pins resolve both ways | negative control + inventory | `sh scripts/check --stage conformance` (`CONTROL ... RED_OK`) and `sh scripts/check --stage inventory` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `plain-128k`/`plain-512k` recipes, manifests, and hash checks — this phase.
- [x] `accept_128k_banksig`/`accept_512k_banksig` cases and REQUIRED rows — this phase.
- [x] Five-size `accept_unmapped_banks`/`kind_unmapped` — this phase.
- [x] `wrong-mirror-128k`, `wrong-mirror-512k`, `bank-off-by-one-128k`, `size-class-off-by-one` — this phase.
- [x] `LED-LOAD-0006`/`LED-LOAD-0007` `TEST:` pins and inventory — this phase.
- [ ] Framework install: none; the existing C/control/sh stack covers everything.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| None | — | All phase behaviors have automated verification through fixtures, conformance, controls, inventory and the full gate. | — |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 660s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-11

## Validation Audit 2026-12-11

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
