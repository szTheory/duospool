---
phase: "13"
slug: "adapter-ready-hygiene"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-09"
---

# Phase 13 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Project shell gate (`scripts/check`) + XCTest (`ui-proof.sh`), plus `gsd-tools` record commands |
| **Config file** | `scripts/check` stage registry; `consumer/macos/NativeHostProof.xcodeproj` |
| **Quick run command** | `sh scripts/check --stage native-host --timing` (macOS) |
| **Full suite command** | `sh scripts/check` (the documented fast gate; ~540 s budget) |
| **Estimated runtime** | ~540 seconds (full), ~120 seconds (native-host stage) |

---

## Sampling Rate

- **After every task commit:** Run the focused stage for the edited artifact (`sh scripts/check --stage native-host` / `--stage docs-claims`).
- **After every plan wave:** Run `sh scripts/check` (full fast gate).
- **Before `/gsd-verify-work`:** Full suite must be green.
- **Max feedback latency:** ~540 seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| TBD | — | — | GATE-03 (ui-shell in all) | — | Marker inventory cannot be skipped silently | integration | `sh scripts/check --stage native-host` then `sh scripts/native-host-check build/gate/native-host.out` | ✅ | ⬜ pending |
| TBD | — | — | GATE-03 (skip must fail) | — | A dropped picker marker fails the gate | negative | `sh scripts/check --stage native-host-negatives` (absent-picker control) | ➕ add control | ⬜ pending |
| TBD | — | — | GATE-03 (callback wait) | — | No timing-flake pass/fail | integration | `sh scripts/check --stage native-host` (run ≥3) | ✅ | ⬜ pending |
| TBD | — | — | EVID-04 (#5 fixed) | — | Ledger reflects code reality | record | `gsd_run windows status` | ✅ | ⬜ pending |
| TBD | — | — | EVID-04 (digest/status) | — | Verification record agrees with body/location | record | `gsd_run verification status .planning/milestones/v1.4-phases/12-native-macos-local-play` | ✅ | ⬜ pending |
| TBD | — | — | DOC-01 (TSV validates) | T-13 docs smuggling | `docs-check` accepts verified rows; README records no durable ref | static | `sh scripts/check --stage docs-claims` | ✅ | ⬜ pending |
| TBD | — | — | DOC-01 (negatives) | — | A verified row with no ref still fails | negative | `sh scripts/check --stage docs-claims-negatives` | ✅ | ⬜ pending |
| TBD | — | — | CODE-01 (IN-01..05) | — | Defined behavior only; no uninitialized atomics/channels | unit + integration | `sh scripts/check --stage native-host`; `--stage native-production-build`; `--stage consumer-proof` | ✅ | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] Optional: `consumer/macos/MediaTests.m` case for IN-03 multi-buffer multi-channel trailing channels.
- [ ] Optional: `tests/docs/ok-lfm-local-verified/` positive fixture (only if the contract_ref grammar is extended).
- [ ] Add a `scripts/check` `native-host-negatives` absent-picker control (needed to prove the new marker requirement can fail).
- [ ] No new framework install needed.

*Existing infrastructure covers all other phase requirements.*

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| — | — | — | — |

*All phase behaviors have automated verification; the rendered `NSOpenPanel` limitation is already owner-waived and unchanged by this phase.*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 540s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
