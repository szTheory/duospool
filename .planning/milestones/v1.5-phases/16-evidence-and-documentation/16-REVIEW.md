---
phase: 16-evidence-and-documentation
reviewed: 2026-12-10T18:23:48Z
depth: standard
files_reviewed: 26
files_reviewed_list:
  - README.md
  - docs/ci-timings.md
  - docs/integration/v1.5-integration-report.md
  - scripts/check
  - scripts/docs-check
  - scripts/rights-check
  - tests/docs/ok-report/AGENTS.md
  - tests/docs/ok-report/README.md
  - tests/docs/ok-report/docs/integration/v1.5-integration-report.md
  - tests/docs/ok-report/scripts/check
  - tests/docs/report-claim-word/AGENTS.md
  - tests/docs/report-claim-word/EXPECT
  - tests/docs/report-claim-word/README.md
  - tests/docs/report-claim-word/docs/integration/v1.5-integration-report.md
  - tests/docs/report-claim-word/scripts/check
  - tests/docs/report-no-e0/AGENTS.md
  - tests/docs/report-no-e0/EXPECT
  - tests/docs/report-no-e0/README.md
  - tests/docs/report-no-e0/docs/integration/v1.5-integration-report.md
  - tests/docs/report-no-e0/scripts/check
  - tests/docs/report-e0-hidden/AGENTS.md
  - tests/docs/report-e0-hidden/EXPECT
  - tests/docs/report-e0-hidden/README.md
  - tests/docs/report-e0-hidden/docs/integration/v1.5-integration-report.md
  - tests/docs/report-e0-hidden/scripts/check
  - tests/rights/synthetic.sh
findings:
  critical: 0
  warning: 1
  info: 3
  total: 4
  necessity: 0
status: issues_found
---

# Phase 16: Code Review Report (re-review after 8681adf)

**Reviewed:** 2026-12-10T18:23:48Z
**Depth:** standard
**Files Reviewed:** 26
**Status:** issues_found

## Summary

Re-review of the warning-fix commit `8681adf` (`fix(16): WR-01 WR-02 WR-03 harden report and adapter README gates`). The three prior warnings are resolved as requested:

- **WR-01 (prior):** `DOCS_REPORT_E0_LABEL` now strips HTML comments and requires a visible line that starts with `|` carrying `Tier` and `Does not prove` plus a visible `E0` row. The real report passes, the new `tests/docs/report-e0-hidden` fixture fails with exactly `DOCS_REPORT_E0_LABEL`, and the `mutation-docs-claim-word` selftest pair for it flips (verified by direct runs and `--selftest`).
- **WR-02 (prior):** `--require-report` makes a missing or symlinked report emit `DOCS_REPORT_MISSING`. `stage_docs_claims` sets it on the real tree; the docs mini-roots do not. The new missing/symlink/present controls are exercised in `docs-claims-negatives` and pass. Verified by running the stage and by constructing the missing and symlink roots.
- **WR-03 (prior):** `libretro_readme_ok` exists, is called from `stage_libretro`, and is mirrored by a baseline+claim control in `libretro-negatives`. The shared `readme_claim_re` is byte-identical to `scripts/docs-check`'s `claim_re` (compared programmatically). The emitted `controls=11` matches the mutation count (7 log + 1 source + 2 notice + 1 README); the docs notes were updated consistently.

I ran `docs-claims`, `docs-claims-negatives`, `libretro`, `libretro-negatives`, `libfuturo-negatives`, `rights-tree`, `licences`, and `--selftest mutation-docs-claim-word`; all pass. `sh -n` is clean on all three scripts. No changed file has a line over 4096 bytes, no new gate stage is registered (`run_stage` count unchanged at 74), no dependency was added, and `.github/workflows/gate.yml` is untouched.

The fixes did introduce no functional regression, but one residual gap remains in the reworked E0 rule (a Warning), plus three documentation/control-precision items (Info). None is a security vulnerability or a data-loss risk.

**Necessity:** no necessity finding (`necessity: 0`). The new `libretro_readme_ok` and `--require-report` are instantiated controls; the notice/README checks are trust-boundary defense in depth, which the rubric excludes.

## Warnings

### WR-01: The `E0` row need not belong to the `Tier`/`Does not prove` table, so the rule still under-enforces its documented shape

**File:** `scripts/docs-check:397-400`
**Category:** code quality (gate-rule correctness)
**Issue:** The reworked rule sets two independent flags: `header=1` when any visible line starting with `|` holds both `Tier` and `Does not prove`, and `row=1` when any visible line starting with `|` holds `E0`. Nothing ties the two to the same table. Reproduced on this tree: a report whose first table is a visible `| Observation | Tier | Result | Does not prove |` header with no E0 data row, followed by an unrelated `| Adapter | Evidence tier |` / `| core | E0 |` table, prints `STATUS docs ok` and exits 0. That contradicts the documented behavior ("a visible table with a Tier/Does not prove header line and an E0 evidence row", `scripts/docs-check:28-29`). The real report happens to satisfy both in one table, so the tree is green, but the evidence-row assertion can be satisfied by the adapter-summary table's `E0` cell after the evidence rows are deleted. The same looseness lets a table inside a fenced code block count, because only HTML comments are stripped. This is narrower than the original WR-01 (the hidden-comment bypass is fixed and the new fixture fails), but the rule still does not require an E0 *evidence* row.
**Fix:** Track the header table block and only count an E0 row inside it, e.g. set `header=1` on the header line, set `row=1` only while a later line still starts with `|` (until a blank or non-`|` line ends the block), and reset the block state on a blank line. Optionally skip fenced code blocks (` ``` `) in the same pass. The real report and all four fixtures keep their current verdicts under that stricter rule.

## Info

### IN-01: The timing snapshots are pinned to `b3789da` but the note now describes the post-`8681adf` mutation set

**File:** `docs/ci-timings.md:1717-1722` (also `docs/integration/v1.5-integration-report.md:162-168`)
**Issue:** Both sections say the readings come from one warm `sh scripts/check --timing` run at tree `b3789da`. That tree had `LIBRETRO_NEG_RESULT ok controls=10` and no `libretro_readme_ok` (confirmed with `git show b3789da:scripts/check`). The fix changed the `libretro-negatives` row's Note to "eleven log, source and README mutations", so the row now describes a control set that did not exist in the run it cites. The fix report acknowledges the seconds were not re-measured. The added control is two greps and an awk call, so the 3 s whole-second reading is almost certainly unchanged, but the provenance of the note is now inconsistent with the pinned tree.
**Fix:** Re-run `sh scripts/check --timing` on the fixed tree and update the commit reference (and the "the four | 12" total if it moves), or state that the mutation-count note postdates the `b3789da` measurement.

### IN-02: `libretro_readme_ok` does not check the "rewind, run-ahead, core options" refusal statements its comment claims

**File:** `scripts/check:3140-3162`
**Issue:** The helper comment says the README "must state ... the unsupported features", and the README's contract line is "Not provided: save states (`retro_serialize_size` returns 0), rewind, run-ahead, and core options" (`hosts/libretro/README.md:21-22`). The required-text list anchors save states only through `retro_serialize_size`; it contains no `rewind`, `run-ahead`, or `core options` token. Deleting those three refused features from the README would leave the helper green. The report's Limits section (`docs/integration/v1.5-integration-report.md:76-77`) states those refusals, so the README text and the report can drift apart without the gate noticing.
**Fix:** Add the refused-feature phrases to the required list (for example `'rewind'`, `'run-ahead'`, `'core options'`), or narrow the helper comment to what it actually anchors.

### IN-03: The report symlink control does not exercise the `docs`/`docs/integration` component checks

**File:** `scripts/check:2312-2334` (rule at `scripts/docs-check:372-374`)
**Issue:** `rpt_regular` rejects a symlink at `docs`, at `docs/integration`, or at the report path. The new control symlinks only the report file, so it is caught by the `-L "$rpt_rel"` check and never exercises the two directory-component checks. If the `docs` or `docs/integration` component test were removed, the stage would still pass. A symlinked `docs/integration` directory pointing at an external directory is exactly the escape the component checks exist to reject, so it is worth proving load-bearing.
**Fix:** Add a control that replaces `$dc_req_root/docs/integration` with a symlink to an external directory holding a clean report, and require `DOCS_REPORT_MISSING`.

---

_Reviewed: 2026-12-10T18:23:48Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
