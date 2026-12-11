---
phase: "20"
slug: "host-integration-documentation-and-preview-release"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-11"
---

# Phase 20 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Project-owned headless libretro harness and LibFuturo fit-check + their marker checkers + docs-check + POSIX sh gate |
| **Config file** | `scripts/check` (stage registry); `CMakePresets.json` for the build |
| **Quick run command** | `sh scripts/check --stage libretro && sh scripts/check --stage libfuturo && sh scripts/check --stage docs-claims` |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | focused stages ~seconds; full gate ~11 minutes |

---

## Sampling Rate

- **After every task commit:** the focused stage(s) for the files touched.
- **After every plan wave:** `sh scripts/check`.
- **Before `/gsd-verify-work`:** Full suite must be green.
- **Max feedback latency:** ~660 seconds (full gate); focused stages are seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 20-01-01 | 01 | 1 | INT-01 | T-20-01/02 | libretro loads both new sizes twice with equal digests | integration (libretro) | `sh scripts/check --stage libretro && sh scripts/check --stage libretro-negatives` | ✅ | ✅ green |
| 20-01-02 | 01 | 1 | INT-02 | T-20-01/02 | LibFuturo loads both new sizes twice with equal digests | integration (libfuturo) | `sh scripts/check --stage libfuturo && sh scripts/check --stage libfuturo-negatives` | ✅ | ✅ green |
| 20-01-03 | 01 | 1 | DOC-01, DOC-02 | T-20-03/04 | v1.6 report/README/roadmap/release text state five sizes under E0 | docs + full gate | `sh scripts/check --stage docs-claims && sh scripts/check` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] libretro `--check-sizes` mode, markers, checker and negatives — this phase.
- [x] LibFuturo `--check-sizes` mode, markers, checker and negatives — this phase.
- [x] `docs/integration/v1.6-integration-report.md` and docs-check E0 rules — this phase.
- [x] README/ROLLING-ROADMAP/release-text updates — this phase.
- [ ] `v1.6-preview.1` publish — orchestrator after phase verification, not a test.
- [ ] Framework install: none; the existing host/checker/docs/sh stack covers everything.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Deck smoke test of the new sizes | INT-01 | The real frontend and real games require owner hardware and private content; the gate proves the adapter load path only. | After `v1.6-preview.1`, load Dead Moon (512 KiB), Blodia (128 KiB) and Boxyboy (128 KiB) on the Deck; report load success and any diagnostic lines. |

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
