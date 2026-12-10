---
phase: "14"
slug: "libretro-core"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-09"
---

# Phase 14 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | POSIX `sh` gate (`scripts/check`) + C harness + `scripts/libretro-check` |
| **Config file** | `scripts/check` (stage registry) |
| **Quick run command** | `sh scripts/check --stage libretro` |
| **Full suite command** | `sh scripts/check` |
| **Estimated runtime** | ~30–60 s for the libretro stage; ~540 s full gate |

---

## Sampling Rate

- **After every task commit:** `sh scripts/check --stage libretro`
- **After every plan wave:** `sh scripts/check --stage libretro && sh scripts/check --stage libretro-negatives`
- **Before `/gsd-verify-work`:** Full suite green
- **Max feedback latency:** ~540 seconds

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| T14-01 | — | — | LR-01 | T-14-01 | Module loads; 25 symbols; `retro_api_version()==1`; `.info` present | integration | `sh scripts/check --stage libretro` | ❌ W0 | ✅ green |
| T14-02 | — | — | LR-02 | T-14-02 | One complete 256×240 XRGB8888 frame per `retro_run` | integration | `sh scripts/check --stage libretro` | ❌ W0 | ✅ green |
| T14-03 | — | — | LR-03 | T-14-03 | DSVR→XRGB8888; PCM→s16 batch; non-blocking | integration | `sh scripts/check --stage libretro` | ❌ W0 | ✅ green |
| T14-04 | — | — | LR-04 | T-14-04 | Poll once per run; pad mapping; release to zero | integration | `sh scripts/check --stage libretro` | ❌ W0 | ✅ green |
| T14-05 | — | — | LR-05 | T-14-05 | Reset re-boots; unload frees; `serialize_size==0` | integration | `sh scripts/check --stage libretro` | ❌ W0 | ✅ green |
| T14-06 | — | — | LR-06 | T-14-06 | Harness proves the above; negatives fail closed | gate | `sh scripts/check --stage libretro` and `--stage libretro-negatives` | ❌ W0 | ✅ green |

*Status: ✅ green · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `hosts/libretro/CMakeLists.txt` — MODULE + harness behind `DUOSPOOL_BUILD_LIBRETRO`
- [x] `hosts/libretro/libretro.c` — the 25 entry points and singleton state
- [x] `hosts/libretro/libretro.h` — vendored header + `Provenance: PROV-NNNN` marker
- [x] `hosts/libretro/duospool_libretro.info` — core info
- [x] `hosts/libretro/libretro_harness.c` — dlopen harness + typed markers
- [x] `scripts/libretro-check` — log validator
- [x] `scripts/check` — register `libretro` and `libretro-negatives` stages
- [x] `PROVENANCE.md` — new entry for the vendored header
- [x] `CMakePresets.json` — `DUOSPOOL_BUILD_LIBRETRO=ON` in the `gate` preset

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| RetroArch smoke | LR-06 (optional) | RetroArch is not a gate dependency; an interactive frontend is optional | Load the built core in RetroArch, open the owned fixture, confirm one frame per run and audio; record the observation as optional, not a gate result |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 540s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-10

## Validation Audit 2026-12-10

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
