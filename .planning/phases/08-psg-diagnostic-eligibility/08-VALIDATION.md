---
phase: "08"
slug: "psg-diagnostic-eligibility"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: draft
nyquist_compliant: false
wave_0_complete: false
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
| **Runtime** | Record the measured conformance-stage and full-gate durations during execution. |

---

## Sampling Rate

- **Task 1:** Run the timed conformance stage and fixture lint. Check the derivation, provenance, verdict layers and claim limits in both dispositions. Match every available required case verdict and period crossing line from the fresh captures verbatim in the record. Use the source and captured results to confirm eligibility or reproduce the first failed or missing prerequisite named in the withheld record. Check the withheld ledger against baseline. Run the full gate after copying the stage evidence and passing the record assertions.
- **Task 2:** Check the files against the recorded disposition, run the ledger stage, and confirm Phase 7 verification is current on either branch.
- **Before each task commit and phase verification:** The full `sh scripts/check` gate must pass on the resulting tree. The tracer recheck uses the fresh captured results.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 08-01-01 | 01 | 1 | DIAG-01, FIX-01 | T-08-01, T-08-03 | Both outcomes document the scoped derivation, verdict layers, provenance and claim limits, and preserve every available required case verdict and per-side crossing line verbatim. Eligibility requires the exact raw PCM and wrong-divisor results. A withheld gap matches an observed source or capture failure and preserves the ledger. | integration, record and fixture validation | `sh scripts/check --stage conformance --timing`, `sh scripts/check --stage fixture-lint`, and the plan's record-content, capture and gap assertions, followed by a passing `sh scripts/check` before the Task 1 commit | Yes: cases, runner, fixture and manifest | pending |
| 08-01-02 | 01 | 1 | DIAG-01 | T-08-02, T-08-03 | Eligible requires exactly one scoped E2 item, all other ledger fields preserved, and current Phase 7 verification covering the ledger. Withheld requires a byte-for-byte match for the ledger and Phase 7 report. Both preserve the open divisor. | static ledger and report verification | Plan's disposition checks, `sh scripts/check --stage ledger-entries`, `gsd_run query verification.status .planning/phases/07-source-review-and-claim-reconciliation`, and a passing `sh scripts/check` before the Task 2 commit | Yes: ledger entry and Phase 7 report | pending |

Plan-time syntax checks only parse the shell. [UNVALIDATABLE: The capture and record paths supplied during execution are unavailable to the plan-time checks. Runtime results and gate timings remain pending.]

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. Do not add a fixture, checker, runtime test case, dependency, or CI job.

---

## Manual-Only Verifications

All phase behaviors have automated verification. The source interpretation is already recorded in the Phase 7 source review; Phase 8 reuses its pinned citations and tests the bounded model result.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Record measured feedback latency
- [ ] `nyquist_compliant: true` set in frontmatter after successful validation

**Approval:** pending
