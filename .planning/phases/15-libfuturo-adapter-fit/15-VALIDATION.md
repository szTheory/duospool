---
phase: "15"
slug: "libfuturo-adapter-fit"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-09"
---

# Phase 15 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | POSIX `sh` gate (`scripts/check`) + C fit-check harness + `scripts/libfuturo-check` |
| **Config file** | `scripts/check` (stage registry), `CMakePresets.json` (gate option) |
| **Quick run command** | `sh scripts/check --stage libfuturo` |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | ~10–20 s for the fit-check stage; ~5–10 s negatives; full gate ~623 s + added seconds |

---

## Sampling Rate

- **After every task commit:** `sh scripts/check --stage libfuturo`
- **After every plan wave:** `sh scripts/check --stage libfuturo && sh scripts/check --stage libfuturo-negatives`
- **Before `/gsd-verify-work`:** Full suite green
- **Max feedback latency:** ~623 seconds (full gate)

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| TBD | — | — | LF-01 | T-15-01 | Adapter builds against the vendored header; 7 basic functions | integration | `sh scripts/check --stage libfuturo` | ❌ W0 | ⬜ pending |
| TBD | — | — | LF-02 | T-15-02 | Media/snapshot capabilities and ops return `LF_UNSUPPORTED`; observed | integration | `sh scripts/check --stage libfuturo` | ❌ W0 | ⬜ pending |
| TBD | — | — | LF-03 | T-15-03 | Fit-check digests match a direct `duospool_*` run; E0 label | integration | `sh scripts/check --stage libfuturo` | ❌ W0 | ⬜ pending |
| TBD | — | — | LF-04 | T-15-04 | README documents the limits with no claim words | docs | `sh scripts/check --stage docs-claims` / `--stage rights-tree` | ❌ W0 | ⬜ pending |
| TBD | — | — | LF-01..03 | T-15-05 | Checker fails closed on log and source mutations | gate | `sh scripts/check --stage libfuturo-negatives` | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `hosts/libfuturo/CMakeLists.txt` — adapter `STATIC` lib + fitcheck executable behind `DUOSPOOL_BUILD_LIBFUTURO`
- [ ] `hosts/libfuturo/libfuturo_adapter.c` — the basic-profile functions, per-instance state
- [ ] `hosts/libfuturo/libfuturo.h` — vendored header + `Provenance: PROV-0002` + Apache-2.0 notice
- [ ] `hosts/libfuturo/fitcheck.c` — adapter vs direct comparison, refusal exercise, typed markers
- [ ] `hosts/libfuturo/ds_libfuturo_limits.h` — content cap 1,048,576, static-asserted
- [ ] `hosts/libfuturo/README.md` — LF-04 limits + E0 disclaimer + pin warning
- [ ] `scripts/libfuturo-check` — marker validator
- [ ] `scripts/check` — `stage_libfuturo` + `stage_libfuturo_negatives` + two `run_stage` lines
- [ ] `tests/gate/libfuturo/source-mutation.rule` — one source mutation
- [ ] `PROVENANCE.md` — `PROV-0002` entry
- [ ] `CMakePresets.json` — `DUOSPOOL_BUILD_LIBFUTURO=ON` in the `gate` (and `sanitize`) presets

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| — | — | — | — |

*All phase behaviors have automated verification. LibFuturo adoption is out of scope and not tested.*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 623s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
