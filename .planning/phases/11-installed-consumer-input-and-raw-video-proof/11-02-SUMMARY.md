---
phase: 11-installed-consumer-input-and-raw-video-proof
plan: "02"
subsystem: testing
tags: [c, input-provenance, conformance, digest, snapshot]

requires:
  - phase: 11-01
    provides:
      - Phase 11's provisional installed-consumer API baseline
provides:
  - Run identity records hash the caller's original declared input schedule.
  - Conformance proves that identity remains stable when machine pending input differs.
  - Digest and snapshot case descriptions identify current C layout tables as authoritative.
affects: [phase-11, input-identity, canonical-digest, snapshots]

actuals:
  tokens: 6062
  tasks: 2
  commits: 2
  plan_head_before: 5e748cc79057802e7bbf879f131a7d43f65053c1
  plan_head_after: 2fe298d85c228535f78ddddfa93894a76cb5e7ab

tech-stack:
  added: []
  patterns:
    - Keep caller-declared input identity separate from mutable machine state.
    - Validate bounded event metadata before canonical text output.
    - Keep independent frame and digest checks in hand-maintained conformance code.

key-files:
  created: []
  modified:
    - src/text/ds_text.h
    - src/text/text.c
    - src/runner/main.c
    - tests/conformance/reckinds.c
    - tests/conformance/cases/record_input_shown.toml
    - tests/conformance/cases/digest_region.toml
    - tests/conformance/cases/snapshot_equals_digest.toml

key-decisions:
  - "The run identity reports the caller-owned declared schedule, independent of the machine's changing pending queue."
  - "The hand-maintained digest and snapshot layout checks remain authoritative; duplicated historical size notes are labeled as such."

requirements-completed: [INPUT-01, INPUT-02, EVID-02]
coverage:
  - id: D1
    description: "Input identity follows the declared caller schedule even when a copied machine has a different pending queue."
    requirement: INPUT-02
    verification:
      - kind: unit
        ref: "sh scripts/check --stage conformance"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D2
    description: "Independent digest-region and snapshot host-hash checks retain current layout coverage."
    requirement: EVID-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false

duration: 29min
completed: 2026-12-04
status: complete
---

# Phase 11 Plan 02: Caller Input Provenance Summary

**Run identity now hashes the caller's declared input schedule, while independent digest and snapshot layout checks remain current.**

## Performance

- **Duration:** 29 min 22 sec
- **Started:** 2026-12-04T19:03:55-05:00
- **Completed:** 2026-12-04T19:33:17-05:00
- **Tasks:** 2
- **Files modified:** 7

## Accomplishments

- Added the original parsed schedule and event count to private `ds_text_run` provenance. The runner supplies the accepted caller list when it writes run identity after execution.
- The formatter validates the bounded list, button masks, ports, and `(time, port)` order before hashing the canonical decimal `AT,PORT,MASK` lines.
- Conformance compares the declared schedule with its independent case expectation after emptying a scratch machine's queue, and rejects malformed caller metadata.
- Updated digest and snapshot case prose to distinguish historical sizes from the current independent checks in `digkinds.c` and `snapkinds.c`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Keep headless input provenance in the caller** — `4f10ca9` (`feat(11-02): retain declared input identity provenance`)
2. **Task 2: Keep independent stream checks authoritative for changing layouts** — `2fe298d` (`docs(11-02): keep independent stream checks authoritative`)

## Files Created/Modified

- `src/text/ds_text.h` — caller-owned schedule fields in private run context.
- `src/text/text.c` — bounded schedule validation and canonical identity hash.
- `src/runner/main.c` — passes the accepted original schedule to identity output.
- `tests/conformance/reckinds.c` — independent expected identity and malformed-list controls.
- `tests/conformance/cases/record_input_shown.toml` — documents caller provenance coverage.
- `tests/conformance/cases/digest_region.toml` — labels the former SCHD size as historical.
- `tests/conformance/cases/snapshot_equals_digest.toml` — points to the current independent frame and size table.

## Decisions Made

- The identity record describes the caller's original declaration; mutable machine state and state digests remain separate.
- The independent hand-maintained C frame checks remain the layout authority, with TOML descriptions avoiding duplicated current size pins.

## Verification

- `sh scripts/check --stage conformance` passed after the explanatory comments were wrapped to satisfy the 400-character case-line limit.
- The full `sh scripts/check` gate passed before each task commit. Both runs passed conformance, sanitizers, determinism, public API, and installed-consumer checks.
- `git diff --check` passed, and both task commits contain no file deletions.

## Deviations from Plan

None — the planned code and explanatory case updates were completed.

## Issues Encountered

- The first focused conformance run caught three overlong TOML comment lines. The comments were split without changing executable expectations, and the focused and full gates passed afterward.
- The sandbox denied writing the plan ledger under `.git`. The starting HEAD was captured in the task's temporary directory and used to measure the two task commits; the GSD commit operation completed both commits with hooks. Protected user changes remained unstaged.

## Known Stubs

None found in the files changed by this plan.

## Threat Flags

None. The caller-owned bounded schedule and validation are covered by threat T-11-04 in the plan.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

The identity record no longer depends on mutable pending machine slots. Plan 11-03 can change the canonical held-and-pending state layout while the independent digest and snapshot checks continue to guard their own framing.

---
*Phase: 11-installed-consumer-input-and-raw-video-proof*
*Completed: 2026-12-04*

## Self-Check: PASSED

- Summary file exists at the expected phase path.
- Task commits `4f10ca9` and `2fe298d` are ancestors of the plan head.
- Measured task range: 2 commits from `5e748cc79057802e7bbf879f131a7d43f65053c1` to `2fe298d85c228535f78ddddfa93894a76cb5e7ab`; realized diff is 24,246 bytes (`actuals.tokens: 6062`).
