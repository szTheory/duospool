---
phase: 11-installed-consumer-input-and-raw-video-proof
plan: "06"
subsystem: testing
tags: [c, installed-package, logical-input, raw-video, authored-fixture]
requires:
  - phase: 11
    provides: relocated package, provisional input/video seams, and bounded gate infrastructure
provides:
  - Authored 0BSD consumer_io fixture with source-derived input and static-video expectations
  - Relocated installed-consumer proof for input, raw video, pending queue reuse, bounded loss, and invalid-storage refusals
  - Required positive and wrong-literal negative markers plus measured local gate timings
affects: [phase-11-verification, consumer-api-evidence, fixture-rights]
actuals:
  tokens: 20145
  tasks: 3
  commits: 3
plan_head_before: 8e96bab612db99c2ea69d3eb9e87eaee0bd2628d
plan_head_after: 5d6c7b9635c3fbaada498a2bf5ce7ff4e9a144b9
commits: 3
tech-stack:
  added: []
  patterns: [fixture-authored independent expectations, returned-time input scheduling, fail-closed named consumer markers]
key-files:
  created: [fixtures/src/consumer_io.s, fixtures/src/consumer_io.checks, fixtures/manifest/consumer_io.toml]
  modified: [consumer/main.c, scripts/consumer-proof, scripts/check, docs/ci-timings.md]
key-decisions:
  - "Keep the one authored fixture and its expected input/video values independent of emulator output, and label model-dependent observations as fixture assumptions."
  - "Judge consumer input and raw-video literals with distinct results and a deliberately wrong-literal control; use digests only for refusal atomicity or repeatability."
  - "Reuse the existing fixture build and package install; local timing did not justify a dependency, cache, new CI job, or hosted CI projection."
patterns-established:
  - "Schedule consumer input from the latest returned machine time and report requested and actual bounds separately."
  - "Require every positive and negative consumer proof marker so a silent success cannot pass the gate."
requirements-completed: [PKG-01, INPUT-01, INPUT-02, VIDEO-01, EVID-01, EVID-02, RIGHTS-01, GATE-01]
coverage:
  - id: D1
    description: "The authored fixture has reproducible source, build identity, 0BSD provenance and generated-only-in-scratch terms."
    requirement: RIGHTS-01
    verification:
      - kind: integration
        ref: "sh scripts/check (fixture-build, fixtures, rights-tree)"
        status: pass
    human_judgment: false
  - id: D2
    description: "A C consumer built from the relocated install distinguishes correct, missing and wrong input and observes release."
    requirement: INPUT-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage consumer-proof"
        status: pass
    human_judgment: false
  - id: D3
    description: "The consumer accepts and consumes more than 1,024 scheduled events, observes later guest changes, and proves typed refusal leaves state unchanged."
    requirement: INPUT-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage consumer-proof"
        status: pass
    human_judgment: false
  - id: D4
    description: "The consumer checks selected raw-video literals and distinguishes complete-record loss, invalid storage and a wrong literal."
    requirement: VIDEO-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage consumer-proof --timing; sh scripts/check --stage consumer-negatives --timing"
        status: pass
    human_judgment: false
  - id: D5
    description: "Fresh positive and negative fixture results are independently judged against authored expectations."
    requirement: EVID-01
    verification:
      - kind: integration
        ref: "sh scripts/check (consumer-proof and consumer-negatives)"
        status: pass
    human_judgment: false
  - id: D6
    description: "Direct returned times, guest bytes, queue counts, video counters and refusal reasons make the bounded results reproducible."
    requirement: EVID-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage consumer-proof"
        status: pass
    human_judgment: false
  - id: D7
    description: "The existing local gate requires the proof markers and the timing report records stage cost without claiming hosted results."
    requirement: GATE-01
    verification:
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D8
    description: "The independent C consumer runs from an installed prefix after source/build trees and the original prefix path are unavailable."
    requirement: PKG-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage consumer-proof"
        status: pass
    human_judgment: false
duration: 92min
completed: 2026-12-05
status: complete
---

# Phase 11 Plan 06: Installed Consumer Input and Raw Video Proof Summary

**A relocated C consumer now verifies authored input and raw-video expectations, queue reuse, bounded record loss, and refusal behavior through the existing local gate.**

## Performance

- **Duration:** 1h 32m 28s
- **Started:** 2026-12-05T04:11:06Z
- **Completed:** 2026-12-05T05:43:34Z
- **Tasks:** 3
- **Files modified:** 7

## Accomplishments

- Added one project-authored 0BSD fixture. Its manifest records the source, ca65/ld65 recipe, toolchain, generated 262,144-byte image identity and scratch-only terms.
- Extended the installed C consumer and relocated proof to distinguish correct, missing and wrong input; observe release; schedule and consume 1,026 events; and show queue-full refusal without state mutation.
- Added independent raw-video literal checks, complete-record bounded-loss and invalid-storage controls, plus a wrong-literal negative control. The gate requires all positive and negative markers.
- Recorded local focused and whole-gate timings. The focused consumer stages stayed within one-second measurement resolution of the warm baselines; the full timed gate passed 67 stages in 505 seconds wall time with 504 summed stage seconds. No hosted Phase 11 CI projection is claimed.

## Task Commits

1. **Task 1: Author one input and static-video fixture with source-derived expectations** — `c2ce0c2` (`feat`)
2. **Task 2: Judge input and raw video from the moved installed package** — `118c6b7` (`feat`)
3. **Task 3: Exercise pending reuse, bounded video and negative controls** — `5d6c7b9` (`feat`)

## Files Created/Modified

- `fixtures/src/consumer_io.s`, `fixtures/src/consumer_io.checks`, `fixtures/manifest/consumer_io.toml` — authored guest behavior, literal expectations and provenance.
- `consumer/main.c` — installed-API input/video judges and bounded queue/capacity controls.
- `scripts/consumer-proof`, `scripts/check` — relocated proof cases, fail-closed markers and negative control.
- `docs/ci-timings.md` — local focused and full-gate measurements, conditions and efficiency review.

## Decisions Made

- The expected bytes and video fields come from fixture source writes and are judged independently. Pad scan and model-dependent video timing remain labeled assumptions, not hardware qualification.
- Input and video verdicts remain separate. A deliberately wrong expected color/index proves the same video judge can reject a wrong literal.
- The existing installer and gate are reused. A single local measurement set does not support a cache, dependency, CI job or hosted timing projection.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Shortened an overlong fixture manifest description.**
- **Found during:** Task 1
- **Issue:** Fixture validation rejected a manifest `meaning` line longer than the existing limit.
- **Fix:** Kept the same scope statement in a shorter manifest line.
- **Files modified:** `fixtures/manifest/consumer_io.toml`
- **Verification:** Fixture-build and fixture validation passed, followed by the full gate.
- **Committed in:** `c2ce0c2`

**2. [Rule 3 - Blocking issue] Removed an unused consumer variable found by strict compilation.**
- **Found during:** Task 2
- **Issue:** Strict C compilation reported an unused `raw` variable in the new consumer path.
- **Fix:** Removed the unused variable without changing the proof behavior.
- **Files modified:** `consumer/main.c`
- **Verification:** Focused consumer proof and full gate passed.
- **Committed in:** `118c6b7`

**Total deviations:** 2 auto-fixed blocking issues.
**Impact on plan:** Both fixes were local validation corrections; deliverables and scope remained as planned.

## Issues Encountered

The GSD commit helper could not write `.git/index.lock` under the default sandbox on its first staging attempt. The same approved GSD commit operation succeeded with the required filesystem escalation. No raw Git staging or commit commands were used.

The requirements helper updated the traceability rows but did not recognize this file's bold-colon checkbox spelling, so it reported an incomplete write set. All eight requirement checkboxes were reconciled and now match the completed traceability table. The roadmap progress helper also left the status as `Ready to execute` after the sixth plan summary appeared; the status row now reads `Ready for verification`, matching STATE.md.

## User Setup Required

None. No external service or owner-only action is part of this plan.

## Next Phase Readiness

Phase 11's installed-consumer proof is ready for phase verification. Results are limited to the authored fixture, provisional API seam and local environment; they establish neither hardware accuracy nor broad game compatibility. The local timing report does not claim a Phase 11 hosted CI result.

---
*Phase: 11-installed-consumer-input-and-raw-video-proof*
*Completed: 2026-12-05*

## Self-Check: PASSED

- Summary file exists at the required phase path.
- Task commits `c2ce0c2`, `118c6b7` and `5d6c7b9` are ancestors of HEAD.
- Measured plan commit count is 3, from `8e96bab612db99c2ea69d3eb9e87eaee0bd2628d` through `5d6c7b9635c3fbaada498a2bf5ce7ff4e9a144b9`.
- The eight requirement checkboxes and traceability rows are complete, and the roadmap records 6/6 plans ready for verification.
