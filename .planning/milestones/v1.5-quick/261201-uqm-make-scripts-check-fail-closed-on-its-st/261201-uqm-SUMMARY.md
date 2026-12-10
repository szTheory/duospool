---
phase: quick-261201-uqm
plan: 01
status: complete
requirements: [V1-AUDIT-WARNING-1]
key-files:
  modified: [scripts/check]
commits: 1
plan_head_before: a7e1c3e
plan_head_after: 8018b84
actuals:
  tasks: 3
  commits: 1
---

# Quick 261201-uqm: scripts/check fails closed on its stage inventory

A full `sh scripts/check` run now compares the `stage_*` functions defined in `scripts/check` with the stages `run_stage` actually ran. Any stage that was defined but not run prints `CHECK_STAGE_NOT_RUN <function>` and the verdict becomes `CHECK RESULT FAIL` (exit 1). This closes v1 audit WARNING 1.

## What changed (scripts/check only)
- `inventory_missing SCRIPT RANLIST`: one awk pass that reads the column-0 `stage_*` definitions. It prints each one that was not run, or `NO_STAGE_FUNCTIONS` if it finds none.
- `run_stage` appends each executed function to `ran_fns`. The verdict calls the comparison on full runs only, so `--stage NAME` is unchanged. The verdict line carries the tag `# rule-stage-inventory`.
- `inv_control` runs inside `stage_named_controls` (no new stage). It checks four cases: a complete list, one missing, an empty list, and a file with no stage functions.
- Selftest `mutation-stage-inventory`: on a scratch copy with stage execution stubbed, it checks three runs. The unmutated copy passes. Deleting one `run_stage` line gives FAIL plus `CHECK_STAGE_NOT_RUN`. Also deleting the tagged verdict line gives PASS again.
- Header comment extended.

## Verification
- `--stage ledger-entries` and `--stage named-controls`: PASS.
- Counts: 65 `stage_` definitions, 65 `run_stage` lines, 1 tag line. This matches the plan's expected counts.
- `--selftest mutation-stage-inventory`: PASS.
- Full `sh scripts/check`: `CHECK RESULT PASS`, 65 stages PASS, no `CHECK_STAGE_NOT_RUN` line.
- Full `sh scripts/check --selftest`: `SELFTEST RESULT PASS`, no FAIL line.

## Deviations from Plan
- The three tasks edit one file in one pass, so there is a single commit (8018b84) covering all three, not one commit per task.
- The scratch-copy break test for `inv_control` was not run. The selftest mutation covers the live wiring.

## Known Stubs
None.

## Self-Check: PASSED
