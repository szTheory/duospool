---
phase: 10-owner-first-host-workflow-discovery
plan: "01"
subsystem: workflow-discovery
tags: [local-content, consumer-boundary, evidence, macos]
requires: []
provides:
  - Source-linked owner-operated local HuCard workflow and evidence plan
affects: [future-host-consumer, public-consumer-proof, profile-content-admission]
actuals:
  tokens: 6959.25
  tasks: 1
  commits: 0
plan_head_before: 6b2af0b797602a53cc53016ac56d109ae3635c51
plan_head_after: 6b2af0b797602a53cc53016ac56d109ae3635c51
tech-stack:
  added: []
  patterns: [source-linked scenario, separate machine and presentation evidence]
key-files:
  created:
    - .planning/phases/10-owner-first-host-workflow-discovery/10-WORKFLOW-DISCOVERY.md
  modified: []
key-decisions:
  - "Carry native macOS as the recommended future host direction only; implementation and platform details remain open."
  - "Require owner confirmation of the exact image and expected guest response before later owner-content acceptance."
patterns-established:
  - "Separate guest progress, machine time, raw outputs, host presentation, and lifecycle evidence."
requirements-completed: [WF-01, HOST-01, CONSUMER-01, CONTENT-01, EVID-01, HANDOFF-01]
duration: "about 21 min"
completed: 2026-12-04
status: complete
---

# Phase 10 Plan 01: Owner-first Host Workflow Discovery Summary

**A source-linked local HuCard play scenario and evidence handoff now defines the proposed macOS-first consumer direction and its open acceptance prerequisites.**

## Performance

- **Duration:** About 21 minutes; task start time was not captured at dispatch, so duration is approximate.
- **Started:** Approximately 2026-12-04 17:34 UTC; start time is approximate.
- **Completed:** 2026-12-04 17:55 UTC.
- **Tasks:** 1.
- **Files modified:** 1 deliverable.
- **Actual effort scale:** 27,837 ASCII bytes in the deliverable / 4 = 6,959.25 chars-per-four estimate tokens.

## Accomplishments

- Documented an owner-operated sequence from local image selection through bounded read, explicit declarations, fresh boot, named input, an owner-confirmed response, and exit, including cancellation, refusal, timeout, and not-evaluated outcomes.
- Recommended a native macOS host for a later consumer and mapped selection, input, machine time, raw output, presentation, audio, lifecycle, and evidence responsibilities across host and core.
- Mapped the current scripted runner and installed C consumer to the future scenario; recorded the pre-run input limit, missing public raw-video sink, private runner artifacts, and the required installed-consumer proof.
- Kept guest progress, machine time, raw video, raw audio, host presentation, and refusal/lifecycle evidence distinct with their available or future oracles and claim limits.
- Preserved the unresolved owner image, provenance, declarations, action/response, and bound as later prerequisites; no payload or production code was added.

## Verification

- `test -s .planning/phases/10-owner-first-host-workflow-discovery/10-WORKFLOW-DISCOVERY.md` — exit 0.
- `sh scripts/docs-check` — exit 0; output included `STATUS docs ok`.
- `git diff --check` — exit 0.
- `sh scripts/check` — exit 0; output ended with `CHECK RESULT PASS`.
- The latest full local run recorded 418 aggregate stage seconds: sanitizers 172s, conformance 75s, determinism 64s, and headless 14s. These are summed stage times, not wall-clock latency.
- No hosted CI run occurred. I reviewed the measured local gate: the longest stages cover distinct sanitizer, conformance, and determinism evidence. No low-risk stage removal or CI change is supported without weakening a distinct check; no caching or concurrency change was justified by this single run.
- The local gate and `docs-check` establish repository consistency, not semantic completeness of the workflow document. The phase verifier should check the six requirement outcomes and source accuracy before the phase is sealed.

## Files Created/Modified

- `.planning/phases/10-owner-first-host-workflow-discovery/10-WORKFLOW-DISCOVERY.md` — proposed local-play workflow, host/core responsibility map, consumer gap analysis, evidence matrix, content boundary, and downstream handoff.
- `.planning/phases/10-owner-first-host-workflow-discovery/10-01-SUMMARY.md` — execution record.

## Decisions Made

- Followed the accepted macOS-first recommendation as a downstream direction only; no implementation or package/API decision was made.
- Kept the exact content image and its expected guest response as owner-confirmation prerequisites for later consumer acceptance.

## Deviations from Plan

None. The plan's task output and verification commands were completed as written. The task and summary remain unstaged for the orchestrator's final phase review, gate, and commit.

## Issues Encountered

None.

## User Setup Required

None for this documentation phase.

## Next Phase Readiness

The discovery handoff is ready to inform a later consumer scope. Before owner-content acceptance, confirm the exact locally entitled image, declarations, named input, expected response, and machine-time bound. Before a stable API decision, a separately approved installed-consumer proof must exercise the smallest candidate interface for post-step live input and public raw video; that interface remains provisional during the proof. No host implementation is authorized by this phase.

## Self-Check: PASSED

- Summary file exists and is nonempty.
- The planning baseline commit `6b2af0b797602a53cc53016ac56d109ae3635c51` is present in the current history.
- The deliverable contains no TODO, FIXME, placeholder, or empty-rendering stub markers.
- The deliverable is ASCII-only as required by the local rights-tree check.

---
*Phase: 10-owner-first-host-workflow-discovery*
*Completed: 2026-12-04*
