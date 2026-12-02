# Phase 6: Headless Runner, Installed-Consumer Proof and Staged Verification - Discussion Log

> Human reference only (audits, retrospectives). Not consumed by researcher, planner or executor.

**Date:** 2026-11-14
**Mode:** autonomous discuss (`--auto`) with the owner's standing fan-out protocol.

## Process

Gray areas were chosen by the orchestrator (all of them, per `--auto`): the public header and host boundary, the headless runner, the installed package and independent consumer, staged fuzzing with fast-gate replay, the named-workload benchmark, and the LibFuturo fit evaluation.

One research subagent per area ran in parallel through the determinism, evidence-honesty, content-security, CI-cost, dependency, API-stability, consumer-ergonomics, portability and maintainability lenses. A seventh adversarial agent read all six reports and returned one reconciled set of decisions, a plan split and the minimal owner questions. The reports and the
reconciliation are in `06-FANOUT-REPORTS.md`.

## Main reconciliations (adversarial pass)

- Archive build: two STATIC targets compiling the core twice (0.73 s) over an OBJECT-library refactor that would touch the toy controls.
- One ABI pin mechanism (header sha256 plus ABI number in `api/duospool.api`); the git-history bump check was dropped because it cannot be fail-closed on shallow clones.
- Public surface cut from 13 functions to the 9 the consumer actually calls; PSG and PCM sinks only.
- One script parser (`src/runner/script.{c,h}`, `.dsin`), the fuzz harness goes through the public header, the snapshot fuzz target and the `.toml` raw replay were dropped.
- One staged workflow file, one `release` preset, stage grouping to about five new stages, docs and stage count updated once in the last plan.
- Cut as scope creep: CMake config and CMake consumer route, `bench-compare`, the LibFuturo adapter and header, `--skip-if-rom-absent`, a macOS CI job, a corpus cache, `build_id` export.
- Estimated gate growth 35 to 50 s on a 483 s critical path; stop rule 540 s.

## Owner questions asked

| Question | Options | Answer |
|----------|---------|--------|
| Decision 12: host/platform targets and package format | Accept default (static lib, one header, `.pc`, `duospool-run`, Linux and macOS, no CMake config) / also add a CMake config / amend | Accept the default |
| Decision 7: LibFuturo contract access | Defer, repo material only / owner provides contract / authorize read-only sibling access | Defer, repo material only |

The licence-wording question the adversarial pass raised was dropped: record 0004 already records `MIT OR Apache-2.0` for code with SPDX header lines, so new files simply follow it (D-238).

## Deferred ideas

See `<deferred>` in `06-CONTEXT.md`.
