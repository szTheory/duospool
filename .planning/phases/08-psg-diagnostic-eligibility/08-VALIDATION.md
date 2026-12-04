---
phase: "08"
slug: "psg-diagnostic-eligibility"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-03"
---

# Phase 08 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing CMake-built C conformance runner and project-owned audio judge |
| **Config file** | Existing CMake presets and gate scripts |
| **Quick run command** | `sh scripts/check --stage conformance` |
| **Full suite command** | `sh scripts/check` |
| **Runtime** | Conformance 76.792 s; fixture lint 0.138 s; full gates 427.219 s and 412.703 s; tracer recheck 419.282 s. |

---

## Sampling Rate

- **Task 1:** The measured conformance stage and fixture lint passed. The record matches the derivation, provenance, verdict layers and claim limits; it preserves every required case result and both sides' crossing lines from the fresh capture. The positive source results and exact wrong-divisor control support eligibility.
- **Task 2:** The disposition checks and ledger stage passed; one scoped E2 item was added and Phase 7 verification passed with the ledger covered.
- **Before each task commit and phase verification:** The full `sh scripts/check` gate passed on the resulting tree. The tracer recheck used the fresh captured results.

Measured feedback: conformance 76.792 seconds; fixture lint 0.138 seconds; full gates 427.219 seconds and 412.703 seconds; tracer recheck 419.282 seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 08-01-01 | 01 | 1 | DIAG-01, FIX-01 | T-08-01, T-08-03 | Both outcomes document the scoped derivation, verdict layers, provenance and claim limits, and preserve every available required case verdict and per-side crossing line verbatim. Eligibility requires the exact raw PCM and wrong-divisor results. A withheld gap matches an observed source or capture failure and preserves the ledger. | integration, record and fixture validation | `sh scripts/check --stage conformance --timing`, `sh scripts/check --stage fixture-lint`, and the plan's record-content, capture and gap assertions, followed by a passing `sh scripts/check` before the Task 1 commit | Yes: cases, runner, fixture and manifest | ✅ green |
| 08-01-02 | 01 | 1 | DIAG-01 | T-08-02, T-08-03 | Eligible requires exactly one scoped E2 item, all other ledger fields preserved, and current Phase 7 verification covering the ledger. Withheld requires a byte-for-byte match for the ledger and Phase 7 report. Both preserve the open divisor. | static ledger and report verification | Plan's disposition checks, `sh scripts/check --stage ledger-entries`, `gsd_run query verification.status .planning/phases/07-source-review-and-claim-reconciliation`, and a passing `sh scripts/check` before the Task 2 commit | Yes: ledger entry and Phase 7 report | ✅ green |

Plan-time syntax checks only parse the shell. [PLAN-TIME LIMIT: Capture and record paths are supplied during execution and are checked by the plan's runtime assertions.]

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. Do not add a fixture, checker, runtime test case, dependency, or CI job.

---

## Manual-Only Verifications

All phase behaviors have automated verification. The source interpretation is already recorded in the Phase 7 source review; Phase 8 reuses its pinned citations and tests the bounded model result.

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] No MISSING references remain; existing infrastructure covers the requirements
- [x] No watch-mode flags
- [x] Measured feedback latency is recorded above
- [x] `nyquist_compliant: true` set in frontmatter after successful validation

**Approval:** validated 2026-12-04

## Validation Audit 2026-12-04

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
