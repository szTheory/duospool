---
phase: 09-profile-inventory-and-support-verification
plan: 01
subsystem: testing
tags: [posix-shell, awk, claim-ledger, documentation, verification]

# Dependency graph
requires:
  - phase: 07-source-review-and-claim-reconciliation
    provides: Reviewed source references, claim limits, and ledger entries.
  - phase: 08-psg-diagnostic-eligibility
    provides: The bounded E2 evidence linked from the assumed PSG claim.
provides:
  - Deterministic current-r1 claim inventory rendered from validated ledger records.
  - README support boundary enforced by the local gate.
  - Automated inventory, documentation, profile-freeze, and gate-timing evidence.
affects: [claim-ledger, documentation, local-gate, phase-10]

# Actuals (#2632)
actuals:
  tokens: 43899
  tasks: 2
  commits: 2
plan_head_before: d6e201c9dcd6738869464d6f37a52c5ce602fb86
plan_head_after: b3dca231ebf9d2f61bf52877b44c1e016cf25c37

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Typed TOML parser output feeds a deterministic Markdown projection.
    - Safe local links are allowlisted from regular repository files and the citation registry.
    - Negative controls assert one exact drift or policy failure at a time.

key-files:
  created:
    - docs/claim-inventory/pce-hucard-2btn-r1.md
    - scripts/profile-inventory
    - scripts/lib/profile-inventory.awk
    - .planning/phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md
  modified:
    - README.md
    - scripts/check
    - scripts/docs-check

key-decisions:
  - "The ledger remains canonical; the inventory maps current pce-hucard-2btn entries to r1 without revision-binding ledger records."
  - "Keep recorded statuses and evidence limits unchanged; E0 repeatability and E4 differential triage do not qualify claims for support."
  - "Keep the existing gawk and mawk CI jobs; the local stages add no separate CI job or dependency."

patterns-established:
  - "Validate ledger inputs with the existing strict parser before rendering or comparing the snapshot."
  - "Treat inventory and README mutations as exact negative controls in the existing local gate."

requirements-completed: [INV-01, DOC-01, GATE-01]
coverage:
  - id: D1
    description: "The current r1 inventory contains all 75 ledger claims with exact statuses, evidence references, sources, and limits."
    requirement: INV-01
    verification:
      - kind: integration
        ref: "sh scripts/profile-inventory --check; sh scripts/check --stage profile-inventory; 75 sorted ID/status pairs compared to ledger"
        status: pass
      - kind: integration
        ref: "sh scripts/check --stage profile-inventory-negatives; omission and stale-status controls each return PROFILE_INVENTORY_DRIFT"
        status: pass
    human_judgment: false
  - id: D2
    description: "README names pce-hucard-2btn@r1, links the inventory, and states the bounded support policy while preserving the supported ID list."
    requirement: DOC-01
    verification:
      - kind: integration
        ref: "sh scripts/docs-check; docs-claims-negatives positive and link-only omission controls"
        status: pass
    human_judgment: false
  - id: D3
    description: "The full gate enforces the inventory and README checks, and the evidence record confirms the frozen profile and measured gate costs."
    requirement: GATE-01
    verification:
      - kind: integration
        ref: "sh scripts/check --timing; 09-GATE-EVIDENCE.md; final exit 0 and CHECK RESULT PASS"
        status: pass
    human_judgment: false

# Metrics
duration: 73m
completed: 2026-12-04
status: complete
---

# Phase 09 Plan 01: Profile Inventory and Support Verification Summary

**The current r1 claim inventory and its bounded README support policy are generated and enforced by the local gate.**

## Performance

- **Duration:** 73 minutes from plan commit through summary preparation.
- **Started:** 2026-12-04T05:02:12Z
- **Completed:** 2026-12-04T06:15:06Z
- **Tasks:** 2
- **Files modified:** 7

## Accomplishments

- Added a deterministic inventory for all 75 `pce-hucard-2btn` ledger claims, retaining statuses, evidence tiers, references, source details, and limits.
- Added exact snapshot drift controls and README scope/link/support checks to the existing `sh scripts/check` gate.
- Verified the profile remains byte-identical to milestone-start commit `1025f76`; `psg_tick_divisor` remains open and the Phase 8 PSG evidence remains model-bound.
- Recorded positive and negative control results, focused stage timings, and the successful final full-gate run in [09-GATE-EVIDENCE.md](./09-GATE-EVIDENCE.md).

## Verification

- Plan checker re-run after the requested two fixes: passed with zero blockers.
- All four focused stages passed three final samples each; `profile-records` also passed.
- Final isolated `sh scripts/check --timing`: exit 0, `CHECK RESULT PASS`, 423.35 seconds. The full-gate comparison and measurement limits are in [09-GATE-EVIDENCE.md](./09-GATE-EVIDENCE.md).
- No human UAT was required.

## Task Commits

1. **Task 1: Generate the r1 claim inventory and wire its gate controls** — `7ed132a` (`feat`)
2. **Task 2: Enforce the README boundary and record profile and gate evidence** — `b3dca23` (`feat`)

The plan was committed as `d6e201c` before execution; it is separate from the two task commits.

## Files Created/Modified

- `docs/claim-inventory/pce-hucard-2btn-r1.md` — generated current-r1 inventory.
- `scripts/profile-inventory` and `scripts/lib/profile-inventory.awk` — validated render and byte-drift checker.
- `scripts/check` — inventory and README policy stages with exact negative controls.
- `scripts/docs-check` — profile-scoped README boundary rule.
- `README.md` — profile identity, inventory link, bounded support language, and preserved supported IDs.
- `.planning/phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md` — profile, control, and timing evidence.

## Deviations from Plan

### Auto-fixed verification issues

1. The embedded ledger/snapshot comparison split an escaped `\|` in a claim statement as a Markdown column. The capture was corrected to split only unescaped separators, then passed with all 75 ID/status pairs matching.
2. A `git archive` checkout lacked repository metadata required by existing `git ls-files` gate stages. That failed setup capture is retained separately; the same full gate passed from a fresh local clone with `.git` present and identical Task 2 source hashes.

**Total deviations:** 2 verification/setup adjustments; no product scope changes.

## Issues Encountered

- The GSD commit helper could not write `.git/index` in the normal sandbox. After each required full gate passed, the exact plan-owned paths were committed with the authorized elevated Git command; no protected user files were staged.
- The first final-gate checkout setup lacked Git metadata. The corrected Git-backed clone passed the full gate; the failed attempt is explicitly retained in the evidence record.

## User Setup Required

None.

## Next Phase Readiness

Phase 9 provides a reproducible inventory and support boundary for follow-on work. The PSG divisor remains open, and the recorded PSG result does not qualify physical hardware timing or broad compatibility.

---
*Phase: 09-profile-inventory-and-support-verification*
*Completed: 2026-12-04*

## Self-Check: PASSED

The summary exists, and both task commits (`7ed132a`, `b3dca23`) are ancestors of the plan head recorded above.

## OpenGSD Model Profile

| GSD tier | Model | Effort |
|---|---|---|
| light | gpt-6-luna | xhigh |
| standard | gpt-6-luna | xhigh |
| heavy | gpt-6.2-sol | high |
