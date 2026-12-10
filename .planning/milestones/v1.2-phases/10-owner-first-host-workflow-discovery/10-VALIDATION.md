---
phase: "10"
slug: "owner-first-host-workflow-discovery"
status: validated
nyquist_compliant: false
wave_0_complete: true
created: "2026-12-04"
---

# Phase 10 — Validation Strategy

> Per-phase validation contract for the documentation-only host workflow discovery.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | None; this phase creates documentation only. |
| **Config file** | Existing `.planning/config.json`; documentation gate is `scripts/docs-check`. |
| **Quick run command** | `sh scripts/docs-check` (checks the existing README and gate documentation contract; it does not assert the new artifact's content). |
| **Full suite command** | `sh scripts/check` before any commit. |
| **Estimated runtime** | Two full local runs recorded 430s and 426s of aggregate stage time (~7m10s and ~7m06s). The first run's longest stages were sanitizers 177s, conformance 77s, and determinism 64s. These sums are not wall-clock latency; semantic artifact review has no runtime estimate. |

---

## Sampling Rate

- **After every task commit:** No task-level commit; run the full gate before any phase commit.
- **After every plan wave:** `sh scripts/check` if the wave changes files that will be committed.
- **Before phase verification:** Full suite must be green; the GSD verifier also checks the discovery artifact against all six requirements.
- **Max feedback latency:** Use the observed 430 aggregate stage seconds as the current full-gate planning estimate; remeasure from `build/gate/results.tsv` after a future run.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Verification Method | File Exists | Result |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 10-01-01 | 01 | 1 | WF-01 | — | No payload/path persistence or unsupported content inference | Artifact contract | GSD goal verifier checks the start-to-finish scenario and observable guest result | — | ✅ semantic pass |
| 10-01-01 | 01 | 1 | HOST-01 | — | Host and core responsibilities remain separated | Artifact contract | GSD goal verifier checks the host recommendation and responsibility map | — | ✅ semantic pass |
| 10-01-01 | 01 | 1 | CONSUMER-01 | — | No private runner seam is described as public API | Source-linked artifact review | GSD goal verifier checks runner/installed-consumer mapping and gaps against source | — | ✅ semantic pass |
| 10-01-01 | 01 | 1 | CONTENT-01 | T-10-01 | Local content stays bounded; game/firmware payloads remain outside repository and CI | Security artifact review | GSD goal verifier checks content handling, rights boundary, and source claims | — | ✅ semantic pass |
| 10-01-01 | 01 | 1 | EVID-01 | — | Repeatability and emulator agreement are not correctness oracles | Evidence artifact review | GSD goal verifier checks separate observables and independent oracles | — | ✅ semantic pass |
| 10-01-01 | 01 | 1 | HANDOFF-01 | — | Recommendations remain distinct from implementation approval | Artifact contract | GSD goal verifier checks outcome, evidence, cost, failures, and owner gates | — | ✅ semantic pass |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

No Wave 0 code-test infrastructure is planned. The Nyquist audit found 0 of 6 conventional behavior tests; the source-aware GSD goal verifier is the semantic acceptance path for this documentation-only deliverable. No test framework, code tests, or recurring checker is justified for a one-time document.

---

## Manual-Only Verifications

None. There is no owner UAT for this discovery phase. The GSD verifier is an automated workflow review, not a repeatable test command; its result must be recorded separately. Exact owner content and its expected guest response remain explicitly unresolved and are not required for this phase's acceptance.

---

## Validation Sign-Off

- [x] All plan tasks have a workflow-level semantic verification method, and it passed
- [x] Sampling continuity: the single task has a verification method
- [x] Wave 0 is complete with no setup work; no code-test infrastructure is in scope
- [x] No watch-mode flags
- [x] `nyquist_compliant: false` records the Nyquist auditor's partial result; no conventional behavior tests were added

**Validation:** Conventional behavior-test coverage is PARTIAL (0 of 6 conventional tests) because this phase is documentation-only. The GSD goal verifier passed all six requirements and source claims on 2026-12-04 after one factual correction. No code tests or human UAT were added or requested.

## Validation Audit 2026-12-04

| Metric | Count |
|---|---|
| Gaps found | 6 |
| Resolved | 0 |
| Escalated | 0 |

## Semantic Re-verification 2026-12-04

The GSD goal verifier initially found one inaccurate statement about copier-header detection. The workflow record now says the consumer and core refuse by length and explicitly states that neither scans for or strips a copier header. Re-verification passed all 6 of 6 requirements; no gaps or regressions remain. This semantic review does not change the Nyquist count of 0 conventional behavior tests.
