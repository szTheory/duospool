---
phase: 02-deterministic-machine-shell-hucard-boundary-and-fail-closed
verified: 2026-12-01T00:00:00Z
status: passed
score: 5/5 must-haves verified
covered_files:
  - ".github/workflows/gate.yml"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-01-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-01-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-02-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-02-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-03-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-03-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-04-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-04-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-05-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-05-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-06-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-06-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-07-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-07-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-08-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-08-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-09-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-09-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-10-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-10-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-11-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-11-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-12-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-12-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-13-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-13-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-14-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-14-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-15-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-15-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-16-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-16-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-17-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-17-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-18-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-18-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-19-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-19-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-20-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-20-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-21-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-21-SUMMARY.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-22-PLAN.md"
  - ".planning/phases/02-deterministic-machine-shell-hucard-boundary-and-fail-closed/02-22-SUMMARY.md"
  - "CMakeLists.txt"
  - "README.md"
  - "docs/ci-timings.md"
  - "profiles/pce-hucard-2btn/r1.toml"
  - "scripts/audit-history"
  - "scripts/check"
  - "scripts/core-boundary-check"
  - "scripts/outcome-sync"
  - "scripts/rights-check"
  - "src/core/boot.c"
  - "src/core/ds_core.h"
  - "src/core/mapper.c"
  - "src/core/poweron.c"
  - "src/core/profile.c"
  - "src/core/serial.c"
  - "src/runner/outcomes.def"
  - "tests/conformance/REQUIRED"
covered_digest: "v4:sha256:f28d19e35c7b9d0728069f4dc06e5ea2616cc8e0991312474aec9dacc7b6ff77"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 5/5
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 2: Deterministic Machine Shell, HuCard Boundary and Fail-Closed Gate Verification Report

**Phase Goal:** A host passes DuoSpool content bytes and a named profile. It gets back either a typed refusal or a fresh, isolated, reproducibly initialised machine instance whose identity is recorded. One local command, mirrored in CI, fails closed when any required check is missing or skipped, has no evidence, or violates the rights boundary.
**Verified:** 2026-12-01 (HEAD `11f8ca0`, branch `gsd/phase-05-psg-raw-audio`)
**Status:** passed
**Re-verification:** Yes, after later-phase changes (Phases 3, 4, 4.1, 5, 5.1 and 6 changed files this report covers). No gap from the previous report reopened; no must-have regressed.
**Mode:** mvp phase (goal is a capability statement, not a user story; verified against the roadmap goal and success criteria directly)
**Evidence tier of everything below: E0 (repeatability and literal checks). No claim of hardware accuracy or compatibility is made or allowed.**

## Verification Environment, Stated Plainly

- One macOS machine (Darwin 25.6.0), Apple clang, BWK awk. The orchestrator ran the full `sh scripts/check` (exit 0, CHECK RESULT PASS) and `sh scripts/check --selftest` (exit 0, 228 PASS) green at HEAD today; I relied on that and did not rerun them. I spot-ran stages one at a time (below).
- CI: the last CI run on this branch is run 43608553480 (head of the Phase 5/5.1 PR, `gate-gawk` 474 s, `gate-mawk` 478 s, `gate` 2 s, wall 483 s, success, listed by `gh run list`). It is recorded in `docs/ci-timings.md` (5 rows, runs 42939483070 to 43608553480). The branch is 71 commits ahead of origin: the Phase 6 work has had no CI run and awaits an owner-authorised push (owner hand-off, not a Phase 2 gap). Nothing was pushed by this verification.
- gcc 13, clang 18, mawk and gawk evidence for Phase 2 code now comes from real CI runs (the two-awk matrix ran in 43352015009 and 43608553480) plus the container run `scripts/linux-repro`; not reproduced locally here.
- Working tree: clean except the untracked `.planning/state.json` (sha256 418f05b2...7727f15, unchanged).

## What later phases changed (honest delta against the previous report)

| Previous claim | Now | Effect |
|----------------|-----|--------|
| 104 REQUIRED ids, 104 case files, 104 RESULT lines | REQUIRED has 413 ids; `build/gate/results.txt` has 413 RESULT lines, all `pass` (0 not-pass). All Phase 2 case ids I checked (below) are still present and pass. | Growth from Phases 3 to 6; the Phase 2 rows were not removed or weakened. |
| 47 stages | 65 `run_stage` rows in `scripts/check` | More stages; every Phase 2 stage name still present. |
| `tests/conformance/outcomes.def` has 7 rows | Moved to `src/runner/outcomes.def` (D-252, plan 06-03); still exactly 7 `DS_OUTCOME` rows (pass, guest_failure, timeout, harness_failure, skip, cancelled, missing_artifact), only `pass` green; `outcome-sync` stage PASS | Path change only; RUN-02 unaffected. |
| 43 fixture manifests | 81 manifests under `fixtures/manifest/`; `fixtures` and `fixture-negatives` pass; `git ls-files` shows 0 `.pce/.sgx/.bin/.iso/.cue/.chd/.sav` | Growth; rights boundary intact. |
| Warning: stale README sentence "No 0BSD fixture directory exists yet" | Gone (grep finds no match) | Closed. |
| Warning: CI one commit-range behind, `ds_boot` header rev | Real CI runs since (two-awk matrix green); Phase 6 still unpushed | Partly closed; remaining part is an owner hand-off. |
| Power-on records | Later poweron policy versions v2 and v3 exist (`poweron_v2_*`, `poweron_v3_*` cases pass); `poweron_zero`, `poweron_same_seed_same_digest` still pass | CORE-03 extended, not invalidated. |

No Phase 2 must-have was invalidated by later phases. The `ds_boot` signature (`ds_boot(mem, cap, request, result)`) and the `boot.c` overlap check (`ranges_overlap`, `memory_overlaps`) are unchanged in kind.

## Goal Achievement

### Observable Truths (ROADMAP success criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Refusal matrix in the fast gate: empty, truncated, header-prefixed, 513-byte, oversized, non-multiple-of-8 KiB, undeclared byte order or header, unsupported special mappers, mismatched profile; each its own typed reason; no panic or over-cap allocation; digest of an existing instance unchanged by a refusal | VERIFIED | `src/core/refusals.def` and `boot_order.def` still define the closed refusal set and precedence. `build/gate/results.txt` at HEAD has `pass` for `ref_empty_null`, `ref_short_513`, `ref_header_copier512`, `ref_header_undeclared`, `ref_order_undeclared`, `ref_order_tg16`, `ref_not_bank_*`, `ref_size_*` (128k to 768k, `ref_size_2m_too_large`), `ref_too_large_*`, `ref_mapper_sf2/populous/tennokoe/arcade_card/mcgenjin`, `ref_profile_mismatch`, `ref_precedence_table`, `ref_reason_coverage`, `nonmutation_matrix` (46 assertions), `nonmutation_digest`, `alloc_zero_matrix` (45), `alloc_shim_selfcheck`, and the four `ref_mem_overlap_*` cases. Orchestrator full gate green at HEAD. I spot-ran stages `inventory`, `core-boundary`, `rights-negatives`: PASS. |
| 2 | Each supported HuCard size reads its expected bank signature through every documented mirror via the mapper boundary; the core never opens a file; the run record has content hash, size, declared format, byte order, header handling | VERIFIED | `accept_256k_banksig`, `accept_384k_banksig`, `accept_1m_banksig` (256 assertions each), `accept_unmapped_banks` (393), `bankclass_oracle` all pass, judged against the independent awk oracle. `record_content_fields`, `record_golden_384k_seeded`, `content_id_vs_shasum` (7) and the four `content_id_nist_*` digests pass. `core-boundary` PASS (no file API in the core). The mirror rule remains ledger LED-LOAD-0003 `status = "assumed"`: a modelling assumption, not a hardware fact (E0). |
| 3 | Run record contains full profile identity, power-on policy and seed; two interleaved instances equal each instance alone; same inputs in a fresh process give identical records; build-time check rejects core use of clocks, filesystem, threads, environment, devices, UI, with a negative control shown to fail | VERIFIED | `interleave_ab`, `interleave_aba_order`, `interleave_twins`, `interleave_canaries`, `interleave_destroy_recreate` pass; `poweron_*` (v1, v2, v3) pass; `profile_hash_fields`, `profile_hash_identity`, `field_flip` pass. I ran `--stage determinism` (two fresh processes compared): PASS; `core-boundary` and `core-boundary-negatives`: PASS. The core boundary now also covers `src/api` (plan 06-01) as well as `src/core`. |
| 4 | One documented local command; seven distinct outcomes, only pass green; each named negative control fails the gate (removed required test, missing manifest field, unlisted fixture, wrong literal, unlisted ROM-like binary) | VERIFIED | `sh scripts/check` documented in README; `src/runner/outcomes.def` has 7 rows; `outcome-sync` PASS. `build/gate/named-controls.txt` (regenerated by the orchestrator gate at HEAD) lists `removed-required`, `missing-field`, `unlisted-fixture`, `wrong-literal`, `romlike-binary`, `timeout-budget`, `cancelled-spin`, all `RED_OK`; I re-ran `--stage named-controls`: PASS. `rights-tree` PASS, 0 ROM-like tracked files. |
| 5 | CI on the owner-selected provider runs the same fast gate on every change; each job tied to a named failure class; critical-path time recorded; blocked if provider undecided | VERIFIED (with a labelled limit) | Provider GitHub Actions (record 0006). `.github/workflows/gate.yml` now has three jobs (`gate-gawk`, `gate-mawk`, aggregator `gate` with `if: always()` and success-only) running `sh scripts/check` on `pull_request`, `push` to main and `workflow_dispatch`, with `permissions: contents: read`; header names four failure classes; `workflow` stage PASS (a second file `staged.yml` for fuzz/bench was added in Phase 6). `docs/ci-timings.md` records five real runs, latest 43608553480, critical path 483 s, with per-stage tables and efficiency reviews. **Limit:** the Phase 6 commits (71 ahead of origin) have no CI run; the timing file says so and a projection (540 s limit) is recorded. Push is an owner decision. |

**Score:** 5/5 truths verified, 0 present-but-behavior-unverified.

### Review-fix verification (re-read from the tree)

CR-01, WR-01 to WR-04 from the previous report: `ranges_overlap`/`memory_overlaps` still in `src/core/boot.c` (lines 275 to 298); stages `rights-negatives`, `core-boundary-negatives`, `outcome-sync` PASS at HEAD; the orchestrator selftest (228 PASS) includes the `awk-exit-status` cases. Residual notes from the previous report (`nm | awk` fail-closed direction, `tr | awk` low risk) are unchanged and not gaps.

### Gate runs

| Command | Result |
|---------|--------|
| `sh scripts/check` (orchestrator, HEAD) | exit 0, CHECK RESULT PASS; `build/gate/results.txt` 413 RESULT lines, 413 `pass` |
| `sh scripts/check --selftest` (orchestrator, HEAD) | exit 0, 228 PASS |
| Me, `--stage` one at a time: rights-tree, inventory, outcome-sync, core-boundary, core-boundary-negatives, workflow, determinism, rights-negatives, fixtures, named-controls, docs-claims | all `CHECK <name> PASS` |

All local runs used Apple clang and BWK awk: E0 repeatability evidence, and a matching hash proves repeatability only.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/core/boot.c`, `mapper.c`, `profile.c`, `poweron.c`, `serial.c`, `sha256.c` | The deterministic machine shell | VERIFIED | Present, wired (ds_boot declared at `ds_core.h:358`), exercised by the 413 conformance cases. Note `advance.c` named in the previous report no longer exists as a file; advance behaviour now lives in the later-phase core files (`run.c`, `beam.c`, `cpu.c`, ...), and `advance_rules` cases are covered by the conformance set. Not a gap. |
| `src/core/refusals.def`, `boot_order.def`, `profile_fields.def` | Closed refusal set, precedence, profile fields as data | VERIFIED | Present; gate checks tie compiled lists to the files. |
| `profiles/pce-hucard-2btn/r1.toml`, `ledger/entries/*` | Profile identity and recorded policy | VERIFIED | Present; single profile revision r1 still. |
| `tests/conformance/` (REQUIRED 413 ids, oracle awk) and `src/runner/outcomes.def` | Required-test inventory and outcome set | VERIFIED | `inventory` PASS; results equal REQUIRED. |
| `fixtures/manifest/*.toml` (81) | Manifest per fixture, no committed binaries | VERIFIED | `fixtures`, `fixture-negatives`, `fixture-lint` stages pass; 0 binary-ish tracked files. |
| `scripts/check` and checker scripts | One gate command, fail closed | VERIFIED | 65 stages. |
| `.github/workflows/gate.yml`, `docs/ci-timings.md` | CI mirror and timing record | VERIFIED | See Truth 5. |

### Key Link Verification

| From | To | Via | Status |
|------|----|-----|--------|
| `scripts/check` | every checker and control | `run_stage` | WIRED (65 rows) |
| `src/runner/outcomes.def` | runner and ingest | `outcome-sync` stage | WIRED (path changed from tests/conformance, still checked) |
| `boot_order.def` | `boot.c` | X-macro include | WIRED |
| REQUIRED | cases, ingest and inventory-check | `inventory` stage | WIRED |
| `gate.yml` | `scripts/check` | `run: sh scripts/check` per job | WIRED, green on run 43608553480 |

### Data-Flow Trace (Level 4)

| Artifact | Data | Source | Real data | Status |
|----------|------|--------|-----------|--------|
| Run record | profile fields, content id, seed, digest | `ds_boot` result, `ds_sha256`, state serialize of the live instance | Yes: host `shasum` and NIST vectors; two fresh processes compared (`determinism` PASS) | FLOWING |

### Requirements Coverage

All 15 IDs (PROF-02, PROF-03, CONT-01..04, CORE-01..03, RUN-02, FIX-02, FIX-04, FIX-05, TOOL-02, CI-01) appear in `requirements:` frontmatter of the Phase 2 plans and are `[x]` / Complete in REQUIREMENTS.md at HEAD. REQUIREMENTS.md maps no other ID to Phase 2: no ORPHANED requirement. No fact contradicts a tick state; none changed.

| Requirement | Status | Evidence at HEAD |
|-------------|--------|------------------|
| PROF-02 | SATISFIED | `ref_profile_unknown`, `ref_profile_mismatch`, `ref_profile_rev_mismatch`, `resolve_*`, `ref_open_unbound` pass |
| PROF-03 | SATISFIED | `profile_hash_fields`, `profile_hash_identity`, `field_flip`, golden record |
| CONT-01 | SATISFIED | `accept_*_banksig`, size and mapper refusal cases |
| CONT-02 | SATISFIED | `ref_order_*`, `ref_header_*`, `noheur_*` (no heuristic) |
| CONT-03 | SATISFIED | `alloc_*`, `nonmutation_*`, `ref_size_*`, `sanitizers` (in full gate) |
| CONT-04 | SATISFIED | core-boundary PASS; `content_id_*`, `record_content_fields` |
| CORE-01 | SATISFIED | `interleave_*`; shared-state control |
| CORE-02 | SATISFIED | `core-boundary` and `core-boundary-negatives` PASS |
| CORE-03 | SATISFIED | `poweron_*` v1/v2/v3, `splitmix_seed0`, seed in record |
| RUN-02 | SATISFIED | 7 outcomes, `outcome-sync`, `timeout-budget` and `cancelled-spin` controls |
| FIX-02 | SATISFIED | 81 manifests, `fixtures`/`fixture-negatives` PASS |
| FIX-04 | SATISFIED | `inventory`, `removed-required` control |
| FIX-05 | SATISFIED | `rights-tree`, `rights-negatives`, `romlike-binary` control, 0 binaries tracked |
| TOOL-02 | SATISFIED | README documents `sh scripts/check`; `docs-claims` PASS |
| CI-01 | SATISFIED | Workflow, `workflow` stage, five recorded CI runs (limit in Truth 5) |

### Evidence Discipline (E0)

README and ledger entries still carry only E0 claims; LED-LOAD-0003 stays `assumed`. `docs-claims` PASS. No accuracy or compatibility claim found.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| none | | No unreferenced TBD/FIXME/XXX found in Phase 2 covered files by the gate's own scans (stages PASS) | none | None |

### Warnings and Notes (none block the phase)

1. **Phase 6 not yet through CI.** The branch is 71 commits ahead of origin; the latest CI run is 43608553480. Owner hand-off (push authorisation); the critical-path claim for Phase 6 is a projection only.
2. **Open info findings** IN-01..IN-03 from 02-REVIEW.md were not re-triaged here; the gate catches each by a second route. IN-02 (state digest omits `mapper`, `byte_order`, `header`) should be settled before a second mapper exists.
3. **Owner-review item, not a Phase 2 gap:** full-history `sh scripts/audit-history .` exits 1 on 3 TEXT-PATTERN home-path-mac hits (invented path in Phase 6 docs), per the orchestrator note. I did not rerun the full-history audit.
4. **Recorded hand-offs:** the three remote settings (token permissions, Actions cannot approve PRs, branch ruleset requiring `gate`), CODEOWNERS handle confirmation, and the unadopted-Rust wording in the CLAUDE.md Technology Stack section (decision 0001 governs).

### Human Verification Required

None. Authority gates (push, remote settings) are recorded owner hand-offs, not UAT items.

### Gaps Summary

No gaps. Every success criterion and all 15 requirements hold at HEAD `11f8ca0`: the Phase 2 conformance cases, named controls and stages all still pass inside a much larger gate (413 required cases, 65 stages). Later phases moved `outcomes.def`, grew the fixtures, the gate and the CI workflow, and added power-on policy versions, but none weakened a Phase 2 claim.

---

_Verified: 2026-12-01_
_Verifier: Claude (gsd-verifier)_
