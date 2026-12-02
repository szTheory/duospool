---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
verified: 2026-12-01T00:00:00Z
status: passed
score: 5/5 must-haves verified
covered_files:
  - .github/workflows/gate.yml
  - .github/workflows/staged.yml
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-01-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-01-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-02-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-02-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-03-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-03-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-04-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-04-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-05-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-05-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-06-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-06-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-07-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-07-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-08-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-08-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-09-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-09-SUMMARY.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-10-PLAN.md
  - .planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-10-SUMMARY.md
  - docs/ci-timings.md
  - docs/integration/libfuturo/MISMATCHES.tsv
  - scripts/bench
  - scripts/check
  - scripts/ci-projection
  - scripts/consumer-proof
  - scripts/docs-check
  - scripts/fuzz
covered_digest: "v4:sha256:4077c05426361aada004c085d9c9f748e1ea346240bcd52bf9e50cfa8af874b9"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 6: Headless runner, installed-consumer proof, staged verification Verification Report

**Phase Goal:** A user outside the source tree installs the core, runs a fixture through the headless runner or an independent consumer, and gets a reproducible verdict, with every observation in its own artifact. Staged fuzzing, a benchmark, and the LibFuturo fit evaluation run without slowing the fast gate.
**Status:** passed
**Re-verification:** No, initial verification

All evidence is tier E0 (repeatability and negative controls). Nothing here is a claim of accuracy, speed or security.

## Goal Achievement

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | RUN-01: headless runner emits progress, machine time, video, audio, trace as separate artifacts | VERIFIED | `sh scripts/check --stage headless` run by this verifier: `CHECK headless PASS`. The orchestrator's full `sh scripts/check` (PASS) and `--selftest` (228 PASS) at HEAD d9e4c7a cover the negatives. |
| 2 | PKG-01: independent consumer builds against the installed artifact with source and build trees unavailable | VERIFIED | `sh scripts/check --stage consumer-proof`: `CHECK consumer-proof PASS`; consumer-negatives in the full gate. |
| 3 | CI-02: loader and script-parser fuzzing is staged outside the fast path; crash inputs replay in the gate | VERIFIED | `.github/workflows/staged.yml` has jobs fuzz-loader and fuzz-script (`sh scripts/fuzz ci TARGET`), weekly schedule plus manual dispatch only (no PR or push trigger). Gate side: `sh scripts/check --stage fuzz-replay` PASS. |
| 4 | PERF-01: named-workload benchmark records identity, build, input, warm-up, measurements, uncertainty, with correctness asserted | VERIFIED | `scripts/bench` runs ds_bench in measure mode and judges the record with `scripts/bench-lint`; the gate runs `bench-check` (assertions, no timing): `CHECK bench-check PASS`. The timed run is staged only (bench job in staged.yml). |
| 5 | INTG-01: LibFuturo fit evaluated by reproducible case documenting concrete mismatches, no adoption | VERIFIED (reproducible-case form) | `sh scripts/docs-check`: `INTG rows=11 five_with_reproducer=5`, `STATUS docs ok`. LFM-01 (mask width), LFM-02 (sample point), LFM-04 (video geometry/palette), LFM-05 (audio cadence), LFM-06 (content spans) each name a reproducer case; I confirmed `input_refusal_rows`, `vid_frame_lines`, `pcm_cadence`, `ref_too_large_size_max` each appear once in `tests/conformance/REQUIRED`. All 11 LibFuturo sides are status `assumed` (secondhand source); no adapter or LibFuturo dependency enters the tree. |

**Score:** 5/5. No behavior-unverified truths.

## Requirements Coverage

| Requirement | Plans | Status |
|-------------|-------|--------|
| RUN-01 | 06-02, 06-03, 06-04 | SATISFIED (already ticked, confirmed) |
| PKG-01 | 06-01, 06-05, 06-06 | SATISFIED (already ticked, confirmed) |
| CI-02 | 06-01, 06-02, 06-07 | SATISFIED (already ticked, confirmed) |
| PERF-01 | 06-08 | SATISFIED (already ticked, confirmed) |
| INTG-01 | 06-10 | SATISFIED with caveat: reproducible-case form; LibFuturo side assumed, contract access deferred (decision 7). Ticked by this verifier per D-264. |

No orphaned requirements: REQUIREMENTS.md maps exactly these five IDs to Phase 6, and every one appears in a plan.

## Fast-gate cost and the 540 s projection

`sh scripts/ci-projection --auto` prints `ADDED_GATE_S=68`, `ADDED_STEP_S=0`, `PROJECTION_CI_S=540`, `STATUS ci-projection ok`, and `docs/ci-timings.md` carries the same line. The projection sits exactly at the 540 s limit with zero margin, and by the plan's own note it is advisory (a 50 s swing of one stage moves it about 42 s). It is an estimate, not a measurement. The first real CI run is a hand-off and is not verified here. The fuzz and timed benchmark runs live only in staged.yml, so they add nothing to the fast gate.

## Anti-Patterns

None found in the spot-checked stages. The orchestrator's full gate and selftest passed on the final tree, and the code-review fixes (06-REVIEW-FIX.md) are in place.

## Hand-offs (not blockers)

- Push and first CI run, which will measure the real critical path against 540 s.
- First run of staged.yml, which can only run from the default branch.
- Decision 7: LibFuturo contract access, which would turn the assumed sides into verified ones.
- Review of the audit allowances in `scripts/audit-history.allow` for tests/gate/bench-lint/path-leak/bench.toml.
- Release policy.

`.planning/state.json` remains untracked and untouched (sha256 418f05b2...7727f15).

---

_Verified: 2026-12-01_
_Verifier: Claude (gsd-verifier)_
