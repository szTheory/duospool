---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 10
subsystem: integration-record-and-closeout
tags: [libfuturo, mismatch-record, docs-check, ci-projection, stop-rule, timing, validation, intg-01, d-264, d-278]
status: complete

requires:
  - phase: 06 plans 01 to 09
    provides: the header and manifest, the runner, the package and consumer proof, fuzz replay, the benchmark, the staged workflow, baseline B0
provides:
  - docs/integration/libfuturo/MISMATCHES.tsv and README.md, eleven rows, every LibFuturo side assumed
  - the LFM layer of scripts/docs-check (pins resolved, arithmetic recomputed, INTG line) with 13 negatives
  - scripts/ci-projection and 15 mini-roots, the mechanical 540 s rule
  - the stage-count prose (65), README Phase 6 paragraph, the Phase 6 close-out of docs/ci-timings.md
  - 06-VALIDATION.md signed from gate output
affects: [phase verifier, first CI run, owner hand-offs]

requirements-completed: []
requirements-advanced: [INTG-01]

actuals:
  tokens: 60000
  tasks: 3
  commits: 5
plan_head_before: 9a97f0fc221c5847fe27c9072c4f548196726416
plan_head_after: 6cbe4442808ddfabe21fb5b85bf23a9cca9d6461

key-files:
  created:
    - docs/integration/libfuturo/MISMATCHES.tsv
    - docs/integration/libfuturo/README.md
    - scripts/ci-projection
    - docs/ci-timings-final.tsv
    - tests/docs/ok-lfm and 13 tests/docs/lfm-* mini-roots
    - tests/gate/ci-projection/ (15 mini-roots)
  modified:
    - scripts/docs-check, scripts/check, scripts/audit-history.allow, README.md, docs/ci-timings.md, 06-VALIDATION.md

key-decisions:
  - "06-10: the projection is judged on the stage-wise median of two final runs (the plan's load-swing rule): 540 s, at the limit and not over, so no cut was applied and docs/ci-timings-b0.tsv stays the committed 06-01 B0"
  - "06-10: the invented path of the bench-lint path-leak control gets a narrow audit-history allowance (flagged for owner review)"

duration: about 6 h wall, most of it gates and the container run on a shared host at load 8 to 30
completed: 2026-12-01
---

# Phase 6 Plan 10: The LibFuturo record, the 540 s rule and the Phase 6 close-out Summary

**A reproducible-case mismatch record (11 rows, LibFuturo side assumed, five INTG-01 areas each with a runnable DuoSpool-side reproducer) checked by docs-check, a scripted projection of the CI critical path (540 s, at the limit), the stage count and timing documents made true (65 stages), and 06-VALIDATION.md signed. Everything is E0; fit is not accuracy, compatibility or qualification.**

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | 8e5f5f7 | MISMATCHES.tsv, its README, the LFM layer of docs-check, ok-lfm and 13 negatives, mutation-docs-lfm-pin |
| 2 | 353b83f | scripts/ci-projection, its 15 mini-roots and stage cases, mutation-ci-projection-cap, 65-stage prose, README |
| 3 | 310d108 | docs/ci-timings-final.tsv and the Phase 6 close-out section |
| fix | 2b094dd | narrow audit allowance for tests/gate/bench-lint/path-leak/bench.toml (Rule 3) |
| 3 | 6cbe444 | 06-VALIDATION.md signed |

## INTG-01 decision (D-264) for the phase verifier

`sh scripts/docs-check` prints `INTG rows=11 five_with_reproducer=5`. Reproducers: input-mask-width and sample-point `case:input_refusal_rows` (late and second push refused), video-geometry-palette `case:vid_frame_lines`, audio-cadence `case:pcm_cadence`, content-spans `case:ref_too_large_size_max`. Caveat text for the tick: reproducible-case form; LibFuturo side assumed, contract access deferred (decision 7). This plan did NOT tick INTG-01; `git diff .planning/REQUIREMENTS.md` is empty after all tooling.

## Timing and the 540 s rule

Seven stages added, 65 in all (D-275 estimated about 63; it counted each stage with its negatives as one group). New stage seconds (median): public-api-negatives 8, public-api 6, headless 18, consumer-proof 2, consumer-negatives 3, fuzz-replay 7, bench-check 5 (49 s). Shared install: pkg-install alone 4 s; one `$here/pkg-install` call site, three package stages share it, ds_bench built alone and incrementally; no skip helper (D-278). `scripts/ci-projection --auto`: `ADDED_GATE_S=68`, `ADDED_STEP_S=0`, `PROJECTION_CI_S=540`.

Spread: one tree read 638 s (load 30) and 522 s (load 8); B0 re-runs 616 and 546. The first final run alone projects 572 s (over); the plan's rule for a result within 40 s of the limit is the median of two runs in one session, which gives 540 (536 against the same-session B0 median). **Deviation recorded:** the plan's mechanical rule was followed, but the figure is at the limit and inside the noise; no cut was applied and none was needed by the rule. Candidate cuts stay named in docs/ci-timings.md. The first CI run is the real measurement.

## Phase-gate set

| Gate | Result |
|------|--------|
| `sh scripts/check --timing` | PASS, 65 stages (638 s and 522 s runs) |
| `dash scripts/check` | PASS, 65 stages, 508 s |
| `sh scripts/check --selftest` | PASS, 226 PASS lines, 0 FAIL, 161 s |
| `sh scripts/audit-history --range 4a8c562..HEAD` | one hit first, clean after the allowance (41 commits, 442 blobs) |
| `sh scripts/linux-repro`, eight default parts | RESULT PASS, 5148 s: default-awk (mawk), mawk, gawk (each gate and selftest PASS), gate-gcc, gate-clang, core-boundary-gcc, release-gcc, fuzz-liveness (three plants found and replayed) |
| D-277 | only the five header comment edits of 06-01 in src/core; no ledger, golden, text change |

## Honesty table

| Requirement | Cases and stages | Tier |
|-------------|------------------|------|
| RUN-01 | stage headless (26 HEADLESS_NEG), parser cases | E0 repeatability |
| PKG-01 | consumer-proof, consumer-negatives (13 controls), package selftests | E0 repeatability and packaging hygiene |
| CI-02 | fuzz-replay, fuzz-liveness (Linux), staged.yml shape (WF_STAGED); staged workflow has not run | E0 |
| PERF-01 | bench-check (13 BENCH_CTL), check mode only, no timing judged | E0 |
| INTG-01 | the INTG line above, 13 lfm negatives | E0, LibFuturo side assumed |

## Deviations from Plan

**1. [Rule 3 - Blocking] Phase audit hit.** tests/gate/bench-lint/path-leak/bench.toml (06-08) holds the invented path <invented-home>/lab for its negative control; audit-history flagged home-path-mac. Added a narrow allowance line to scripts/audit-history.allow (same form as two earlier owner-approved ones). Owner may want to confirm. Commit 2b094dd.

**2. [Interpretation] Median projection** as above; docs/ci-timings-b0.tsv not rewritten.

**3. 06-VALIDATION.md** long table cells were shortened to fit the 400-character line rule.

**4.** The plan-commit ledger file was created after the first commit (value is the HEAD at plan start, 9a97f0f).

## Hand-offs

The push and the first CI run carrying Phase 6; the first run of staged.yml; decision 7 (LibFuturo contract path or authorisation, default deferred); release policy and publication (decision 18); owner review of the audit allowance. No human UAT.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED

Files found: MISMATCHES.tsv, README.md, scripts/ci-projection, docs/ci-timings-final.tsv, 06-VALIDATION.md. Commits 8e5f5f7, 353b83f, 310d108, 2b094dd, 6cbe444 are ancestors of HEAD.
