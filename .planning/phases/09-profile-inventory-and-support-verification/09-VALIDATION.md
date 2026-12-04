---
phase: "09"
slug: "profile-inventory-and-support-verification"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-03"
---

# Phase 09 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Repository shell/AWK gate; no separate test framework for this phase. |
| **Config file** | `scripts/check`; existing `tests/docs/` controls and task-owned mini-roots for profile inventory and README link drift. |
| **Quick run command** | `sh scripts/check --stage profile-inventory --timing` and `sh scripts/check --stage profile-inventory-negatives --timing`. |
| **Full suite command** | `sh scripts/check --timing` for baseline and post-change timing; `sh scripts/check` before each commit. |
| **Estimated runtime** | Measure locally before and after the new stage; no estimate is asserted. |

---

## Sampling Rate

- **Before every task commit:** Run the full `sh scripts/check` gate.
- **During development:** Run the focused profile-inventory stage and `docs-claims` after changes to those areas; narrow runs do not replace the full gate.
- **After every plan wave:** Run the full `sh scripts/check` gate.
- **Before `$gsd-verify-work`:** The full gate must be green.
- **Max feedback latency:** Measure the new stage and full gate locally; keep the recorded whole-second timing limits explicit.

---

## Per-Task Verification Map

Task and wave assignments follow 09-01-PLAN.md.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 09-01-01 | 01 | 1 | INV-01, DOC-01, GATE-01 | T-09-01, T-09-02, T-09-04 | Produce literal table rows and bounded links, and catch omitted or stale rows. | Checker and controls | `sh scripts/check --stage profile-inventory --timing`, `sh scripts/check --stage profile-inventory-negatives --timing`, `sh scripts/check --stage docs-claims`, full gate | New checker and controls | ⬜ pending |
| 09-01-02 | 01 | 1 | INV-01, DOC-01, GATE-01 | T-09-03 | Check the README scope, prove the exact link-omission failure, compare profile fields and record gate cost. | Documentation and profile checks, gate timing | `sh scripts/check --stage docs-claims`, `sh scripts/check --stage docs-claims-negatives`, `sh scripts/check --stage profile-records`, and Task 2 comparisons of profile, rows and timed full gate logs | Existing stages with new assertions | ⬜ pending |

---

## Wave 0 Requirements

Existing infrastructure covers the phase requirements. The new checker, inventory, controls, and gate stage are phase deliverables; they do not require a setup wave.

---

## Manual-Only Verifications

All phase behaviors have automated verification. No human UAT is needed.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verification or Wave 0 dependencies.
- [ ] Sampling continuity has no three consecutive tasks without automated verification.
- [ ] Wave 0 covers all missing references.
- [ ] No watch-mode flags.
- [ ] Measured feedback latency is recorded.
- [ ] `nyquist_compliant: true` is set after validation.

**Approval:** pending
