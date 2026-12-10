---
phase: 16-evidence-and-documentation
fixed_at: 2026-12-10T18:27:54Z
review_path: .planning/phases/16-evidence-and-documentation/16-REVIEW.md
iteration: 2
findings_in_scope: 1
fixed: 1
skipped: 0
status: all_fixed
---

# Phase 16: Code Review Fix Report

**Fixed at:** 2026-12-10T18:27:54Z
**Source review:** `.planning/phases/16-evidence-and-documentation/16-REVIEW.md` (re-review after `8681adf`)
**Iteration:** 2

**Summary:**
- Findings in scope: 1 (the single Warning; the three Info findings are out of `critical_warning` scope)
- Fixed: 1
- Skipped: 0

The fix was made and verified in the main checkout. `workflow.use_worktrees` is `false` in `.planning/config.json`, so no isolated worktree was created.

## Fixed Issues

### WR-01: The `E0` row need not belong to the `Tier`/`Does not prove` table, so the rule still under-enforces its documented shape

**Files modified:** `scripts/docs-check`, `scripts/check`, `tests/docs/report-e0-split/` (new fixture)
**Commit:** `bdd28f9`
**Applied fix:** The report table scan is now a single awk pass that tracks contiguous table blocks. It sets the header state on a visible line that starts with `|` and holds both `Tier` and `Does not prove`, and sets the evidence-row state only for a later line in the same block that starts with `|` and holds `E0`. A blank or non-`|` line ends the block and resets both states, and fenced code blocks are skipped, so an unrelated adapter-summary table with an `E0` cell (or a quoted example table) can no longer satisfy the rule. The final check reads one same-block flag. Added `tests/docs/report-e0-split/`, whose header table carries no `E0` row and whose only `E0` cell is in a later, unrelated table; its `EXPECT` is `DOCS_REPORT_E0_LABEL`. It was also added to the `mutation-docs-claim-word` pair list so deleting `rule-report-e0` flips it. The rule's usage text and header comment now state the same-block requirement.

## Verification

Ran in the main checkout (no worktree was created):

| Command | Result |
|---------|--------|
| `sh -n scripts/docs-check` / `sh -n scripts/check` | syntax OK |
| `sh scripts/docs-check --require-report` | `INTG rows=11 five_with_reproducer=5`; `STATUS docs ok` |
| `sh scripts/check --stage docs-claims` | `CHECK docs-claims PASS` |
| `sh scripts/check --stage docs-claims-negatives` | `CHECK docs-claims-negatives PASS` (new `report-e0-split` control included) |
| `sh scripts/check --selftest mutation-docs-claim-word` | `SELFTEST RESULT PASS`; all 8 pairs flip, including `report-e0-split` |
| direct: `docs-check --root tests/docs/report-e0-split --expect DOCS_REPORT_E0_LABEL` | `EXPECT_OK` (old independent-flag rule would have passed it) |
| direct: `docs-check --root tests/docs/ok-report` | `STATUS docs ok` |
| line-length scan of every changed/added file | no line reaches 4096 bytes |

## Notes

- No new stage, dependency, or CI job was added. The new fixture is picked up by the existing `run_controls` glob in `docs-claims-negatives`.
- The three Info findings (IN-01 timing provenance, IN-02 `libretro_readme_ok` refused-feature tokens, IN-03 report symlink component checks) are out of `critical_warning` scope and were not changed.

---

_Fixed: 2026-12-10T18:27:54Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 2_
