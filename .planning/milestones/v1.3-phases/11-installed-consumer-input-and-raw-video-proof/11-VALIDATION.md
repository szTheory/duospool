---
phase: "11"
slug: "installed-consumer-input-and-raw-video-proof"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-04"
---

# Phase 11 — Validation Strategy

> Feedback plan for the installed consumer input and raw-video proof. Signal status remains pending until execution produces evidence.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing C API/conformance tests and shell gate; no additional test framework. |
| **Config file** | `CMakeLists.txt`; existing gate and fixture scripts configure the test build. |
| **Quick run command** | `sh scripts/check --stage public-api` for public descriptor changes; use `--stage conformance` or `--stage consumer-proof` for their respective seams. |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | About 4–5 minutes from recent full local runs; remeasure after the consumer proof changes. |

## Sampling Rate

- After each cohesive implementation slice, run the narrowest relevant existing stage (`public-api`, `conformance`, or `consumer-proof`) for fast feedback.
- Before every commit and before phase close, run the full `sh scripts/check` gate as required by `AGENTS.md`.
- For the cost report, run `sh scripts/check --stage consumer-proof --timing` before changing the public transport, before adding the fixture, and after completing the proof. The prior 3-second result is historical.
- Max feedback latency: use the focused stage during iteration; the full gate is expected to take about 4–5 minutes.

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 11-01-01 | 01 | 1 | PKG-01, VIDEO-01 | T-11-01, T-11-02 | A consumer rebuilt from the relocated install reads complete records under explicit byte capacity. | integration | `sh scripts/check --stage consumer-proof` | ✅ | ✅ PASS |
| 11-01-02 | 01 | 1 | VIDEO-01 | T-11-01 | Byte capacity, whole-record loss, invalid storage, canaries and unchanged refused outputs. | API + sanitizer | `sh scripts/check --stage public-api` | ✅ | ✅ PASS |
| 11-02-01 | 02 | 2 | EVID-02 | T-11-04 | Declared list identity survives when live machine slots differ. | conformance | `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-02-02 | 02 | 2 | EVID-02 | — | Host snapshot hash and per-region mutation checks retain independent layout authority. | conformance | `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-03-01 | 03 | 3 | INPUT-01, INPUT-02 | T-11-03 | Activate version 10 and independent layout and digest pins together. | conformance | `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-03-02 | 03 | 3 | INPUT-01, INPUT-02 | T-11-03 | Valid held levels round-trip and malformed levels and reserved bytes are refused before mutation. | conformance | `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-04-01 | 04 | 4 | INPUT-01, INPUT-02 | T-11-05, T-11-06, T-11-07 | Live queue and version pin change together with atomic snapshot timestamp refusal. | API + conformance | `sh scripts/check --stage public-api` and `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-04-02 | 04 | 4 | INPUT-01, INPUT-02 | T-11-05, T-11-06 | Insertion, actual time, release, capacity and refusal preserve queue invariants. | API + conformance | `sh scripts/check --stage public-api` and `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-05-01 | 05 | 5 | INPUT-01, EVID-02 | T-11-11 | Restored occupied levels and pending events affect guest reads and preserve chunk equivalence. | conformance | `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-05-02 | 05 | 5 | EVID-02 | T-11-12 | The declared list retains its identity when an actual run compacts the pending events. | conformance | `sh scripts/check --stage conformance` | ✅ | ✅ PASS |
| 11-06-01 | 06 | 6 | RIGHTS-01, GATE-01 | T-11-08, T-11-10 | Build and pin the authored ROM in scratch and capture the local baseline. | fixture + rights | `sh scripts/check --stage fixture-build`, `sh scripts/check --stage fixtures` and full gate | ✅ | ✅ PASS |
| 11-06-02 | 06 | 6 | PKG-01, INPUT-01, INPUT-02, VIDEO-01, EVID-01, EVID-02 | T-11-08, T-11-09 | Fresh guest controls and literal video have separate verdicts through the relocated package. | integration | `sh scripts/check --stage consumer-proof` | ✅ | ✅ PASS |
| 11-06-03 | 06 | 6 | INPUT-02, VIDEO-01, EVID-01, EVID-02, GATE-01 | T-11-05, T-11-09, T-11-10 | Queue reuse, typed refusal, bounded sinks, wrong-literal control and measured stage cost. | integration | `sh scripts/check --stage consumer-proof --timing`, `sh scripts/check --stage consumer-negatives --timing` and full gate | ✅ | ✅ PASS |

## Wave 0 Requirements

Existing infrastructure covers the phase requirements. Add no test framework or external dependency. The authored fixture, manifest, and video expectation are phase deliverables, not a new test framework prerequisite.

## Manual-Only Verifications

All in-scope behavior is automatable through the installed consumer and existing gate. Hardware capture, owner-selected game acceptance, publication, and release are outside this phase and remain owner-only gates for future work.

## Validation Sign-Off

- [x] Every planned task has an automated verify command or a Wave 0 dependency.
- [x] No three consecutive tasks lack automated verification.
- [x] Wave 0 covers all missing infrastructure references.
- [x] No watch-mode commands are used.
- [x] Focused feedback remains available before the full gate.
- [x] `nyquist_compliant: true` after the final plan and validation mapping is checked.

**Approval:** Validation coverage reconciled after execution on 2026-12-05; full local gate and all focused proof stages passed.

## Validation Audit 2026-12-05

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
