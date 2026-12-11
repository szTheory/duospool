---
phase: "18"
slug: "loader-and-mapper-size-classes"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-11"
---

# Phase 18 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Project-owned C conformance runner (`tests/conformance/runner.c`) + committed `tests/controls/*` mutation controls + POSIX sh gate |
| **Config file** | `scripts/check` (stage registry); `CMakePresets.json` for the build |
| **Quick run command** | `sh scripts/check --stage conformance` |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | focused stage ~seconds; full gate ~11 minutes |

---

## Sampling Rate

- **After every task commit:** `sh scripts/check --stage conformance` (plus `--stage libretro`/`--stage named-controls` when the probe move is touched).
- **After every plan wave:** `sh scripts/check`.
- **Before `/gsd-verify-work`:** Full suite must be green.
- **Max feedback latency:** ~660 seconds (full gate); focused stages are seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 18-01-01 | 01 | 1 | LOAD-01, LOAD-02, LOAD-03 | T-18-01/02/03 | 128K/512K classify and boot; 256K/384K/1M rows unchanged | integration (conformance) | `sh scripts/check --stage conformance` | ✅ | ✅ green |
| 18-01-02 | 01 | 1 | LOAD-04 | T-18-04 | Size-unsupported and too-large refusals are red-capable | negative control | `sh scripts/check --stage conformance` (`CONTROL size-lenient RED_OK`, `CONTROL size-cap RED_OK`) | ✅ | ✅ green |
| 18-01-03 | 01 | 1 | LOAD-01..04 | T-18-01..04 | Full gate and phase boundary | integration | `sh scripts/check` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `DS_SIZE_128K`/`DS_SIZE_512K` and the two `size_row` rows — this phase.
- [x] `mirror_128k`/`mirror_512k` one-line rules — this phase.
- [x] `ref_size_128k`/`ref_size_512k` acceptance rows — this phase.
- [x] `tests/controls/size-lenient` and `tests/controls/size-cap` — this phase.
- [ ] `plain_128k`/`plain_512k` bank-signature fixtures and `accept_*banksig` cases — Phase 19.
- [ ] Framework install: none; the existing C/control/sh stack covers everything.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| None | — | All phase behaviors have automated verification through conformance, controls and the full gate. | — |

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
