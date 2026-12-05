---
phase: "12"
slug: "native-macos-local-play"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-05"
---

# Phase 12 — Validation Strategy

> Automate the fixture path from native file selection through guest progress, input, presentation, audio, reset, and quit. Keep raw guest observations separate from host presentation.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing shell gate and package consumer proof; macOS XCTest/XCUIAutomation for native UI automation; no third-party test dependency |
| **Config file** | `scripts/check` |
| **Quick run command** | `sh scripts/check --stage native-host` (tracer from 12-01-02, complete suite from 12-05-02) |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | Record the focused and full timings after the first implementation run; the native UI stage must report measured cost |

---

## Sampling Rate

- **After every task:** Run the exact focused verification from its plan, then the full `sh scripts/check` on the changes to be committed. A failed gate blocks the commit.
- **Between tasks and waves:** Finish verification and the current commit before starting the next task. The five plans run in serial waves because the full gate writes shared results and consumer outputs.
- **Before `$gsd-verify-work`:** Full `sh scripts/check` must be green.
- **Max feedback latency:** Record measured stage timing with `sh scripts/check --timing`; keep parser/ring checks independently callable when that is faster than the native UI stage.

---

## Per-Task Verification Map

Task 12-01-03 records all twelve approved task IDs across waves 1–5, their focused commands, full gate and runnable entry-point dependencies. The rows below remain pending until that task.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| pending plan review | pending | Wave 0 | HOST-02, FILE-01, HOST-03 | T-12-01 | Relocated installed package only; bounded read-only fixture load and separate malformed, oversized and unsupported selection refusal | integration | `sh scripts/check --stage native-host` | ❌ W0 | ⬜ pending |
| pending plan review | pending | Wave 0 | INPUT-03, VIDEO-02, AUD-04 | T-12-02 | Logical input and focus release; complete frames; callback only consumes bounded prepared audio | unit/integration | `sh scripts/check --stage native-host` | ❌ W0 | ⬜ pending |
| pending plan review | pending | Wave 0 | HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02 | T-12-03 | Fresh reset state; ordered teardown; fixture provenance; negative controls in the local gate | integration/negative | `sh scripts/check --stage native-host` | ❌ W0 | ⬜ pending |

---

## Wave 0 Requirements

- [ ] Create the Objective-C/AppKit host and build it against a relocated package prefix with source/build trees absent.
- [ ] Add deterministic fixture-only host tests for the loader, worker/input path, DSVR parser/frame assembly, and bounded audio ring.
- [ ] Add native UI automation that exercises the real single-file selection flow and reports a clear harness error if the GUI automation environment cannot run.
- [ ] Add the `native-host` stage and negative controls to `scripts/check`; document platform-specific coverage without claiming native execution on a non-macOS runner.
- [ ] Keep run-owned scratch under a per-run temporary directory and remove it on success, failure, and interruption.

---

## Manual-Only Verifications

All phase behaviors have automated verification. No owner game acceptance, human UAT, hardware capture, distribution signing, notarization, or publication is in scope.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verification or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verification
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency recorded from stage timing
- [ ] `nyquist_compliant: true` set in frontmatter after validation

**Approval:** pending
