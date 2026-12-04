---
phase: "10"
slug: "owner-first-host-workflow-discovery"
status: draft
nyquist_compliant: false
wave_0_complete: false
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
- **Max feedback latency:** Use the observed 430 aggregate stage seconds as the current full-gate planning estimate; remeasure from `build/gate/results.tsv` after a future run. |

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 10-01-01 | 01 | 1 | WF-01 | — | No payload/path persistence or unsupported content inference | Artifact contract | GSD verifier checks the start-to-finish scenario and observable guest result | ❌ W0 | ⬜ pending |
| 10-01-01 | 01 | 1 | HOST-01 | — | Host and core responsibilities remain separated | Artifact contract | GSD verifier checks one host recommendation and responsibility map | ❌ W0 | ⬜ pending |
| 10-01-01 | 01 | 1 | CONSUMER-01 | — | No private runner seam is described as public API | Source-linked artifact review | GSD verifier checks runner/installed-consumer mapping and recorded gaps | ❌ W0 | ⬜ pending |
| 10-01-01 | 01 | 1 | CONTENT-01 | T-10-01 | Local content stays bounded; game/firmware payloads remain outside repository and CI | Security artifact review | GSD verifier checks content handling and rights boundary | ❌ W0 | ⬜ pending |
| 10-01-01 | 01 | 1 | EVID-01 | — | Repeatability and emulator agreement are not correctness oracles | Evidence artifact review | GSD verifier checks separate observables and independent oracles | ❌ W0 | ⬜ pending |
| 10-01-01 | 01 | 1 | HANDOFF-01 | — | Recommendations remain distinct from implementation approval | Artifact contract | GSD verifier checks outcome, evidence, cost, failures, and owner gates | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. No test framework, code tests, or recurring checker is justified for this documentation-only phase.

---

## Manual-Only Verifications

None. The phase produces a direction-setting discovery document; semantic completeness is checked by the GSD verifier and repository-wide documentation consistency by the local gate. Exact owner content and its expected guest response remain explicitly unresolved and are not required for this phase's acceptance.

---

## Validation Sign-Off

- [ ] All plan tasks have an automated verification method
- [ ] Sampling continuity: no 3 consecutive tasks without automated verification
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [ ] `nyquist_compliant: true` set in frontmatter after validation

**Approval:** pending
