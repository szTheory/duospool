---
phase: 09-profile-inventory-and-support-verification
reviewed: 2026-12-04T06:34:04Z
depth: standard
files_reviewed: 7
files_reviewed_list:
  - README.md
  - docs/claim-inventory/pce-hucard-2btn-r1.md
  - scripts/check
  - scripts/docs-check
  - scripts/lib/profile-inventory.awk
  - scripts/profile-inventory
  - .planning/phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md
findings:
  critical: 0
  warning: 5
  info: 0
  total: 5
  necessity: 0
status: issues_found
---

# Phase 09: Code Review Report

- **Reviewed:** 2026-12-04T06:34:04Z
- **Depth:** standard
- **Files Reviewed:** 7
- **Status:** issues_found

## Summary

Static review covered the seven scoped files and traced the renderer through the existing TOML and ledger validators, plus the new local gate stages. Five robustness and policy-enforcement defects remain. The supplied passing gate evidence was treated as context, not as proof that these paths are safe. No source changes or dynamic tests were made.

## Warnings

### WR-01: Working-tree files can become inventory links

- **Severity:** WARNING
- **File:** `scripts/profile-inventory:98`; `scripts/lib/profile-inventory.awk:66,103-108`

**Issue:** The renderer builds its “safe” path set with `find . -type f`, which includes `.git`, ignored build outputs, and other untracked files. The `.gitignore` excludes paths such as `build/`, but the path check accepts any matching name in this set and turns it into a Markdown link. A reference can therefore render differently on a developer checkout with local artifacts than on a clean checkout, causing snapshot drift or a link to a local-only file.
**Fix:** Build the allowlist from tracked repository paths and retain only existing regular files that are not symlinks. Exclude Git metadata and generated/ignored paths.

### WR-02: Unmatched URL references become active Markdown links

- **Severity:** WARNING
- **File:** `scripts/lib/profile-inventory.awk:70-89,103-123,137-165`

**Issue:** When a reference is not a citation or safe local path, `link_token` returns `esc(token)`. `esc` leaves `:` and `/` unchanged, so a ledger value containing a bare `https://…` URL is emitted as raw text and GFM renders it as a clickable external link. The parser and ledger rules accept such ASCII reference text, despite the renderer’s stated intent to keep other references inert.
**Fix:** Render unmatched references in a form that cannot autolink, such as escaped inline code or HTML-encoded URL delimiters, while preserving the visible text. Add a control containing a bare URL in both source and evidence references.

### WR-03: Hidden Markdown comments satisfy the README policy check

- **Severity:** WARNING
- **File:** `scripts/docs-check:186-206`

**Issue:** The checker flattens raw Markdown from the Status section and searches for required phrases. Markdown inside `<!-- ... -->` comments is invisible to readers but still matches every `grep`, so the gate can pass when the support boundary and inventory link are hidden from the rendered README.
**Fix:** Check visible Markdown text by stripping HTML comments before matching, or use a Markdown-aware extractor. Add a negative control with the required clauses and link inside an HTML comment.

### WR-04: The README inventory target check follows symlinks outside the root

- **Severity:** WARNING
- **File:** `scripts/docs-check:182-195`

**Issue:** `[ -f ]` and `[ -r ]` follow symlinks. A symlink at the expected inventory path that resolves to a readable file outside `--root` is accepted, even though the checker is meant to verify an in-root inventory target. The README link can then resolve to local content outside the project in tools that follow filesystem links.
**Fix:** Reject symlink targets and verify the resolved inventory file remains beneath the canonical root. Add a negative control whose inventory path points outside the mini-root.

### WR-05: Positive gate probes downgrade harness errors to test failures

- **Severity:** WARNING
- **File:** `scripts/check:1584-1587,1609-1613,2038-2042`

**Issue:** If the positive `profile-inventory` or `docs-check` probe exits 2 for a harness error, these branches report `CONTROL BROKEN` and return 1 (the docs branch does so when no earlier control already set `dc_rc=2`). The gate documents exit 2 as a harness error and `run_stage` distinguishes it as `ERROR`; these wrappers instead label the infrastructure problem as an ordinary failed control, obscuring the actual cause.
**Fix:** Capture each probe’s exit status and preserve 2 as a harness error. Return 1 only when a valid checker invocation rejects the positive fixture or its expected marker is absent.

---

- _Reviewed: 2026-12-04T06:34:04Z_
- _Reviewer: the agent (gsd-code-reviewer)_
- _Depth: standard_

## Fix disposition

All five warnings from this review were corrected on 2026-12-04. The focused `profile-inventory-negatives` and `docs-claims-negatives` stages pass, and the complete `sh scripts/check --timing` gate exits 0 with `CHECK RESULT PASS`. The inventory snapshot still matches the renderer.

| Finding | Resolution |
| --- | --- |
| WR-01 | Repository renders use tracked regular files only, reject symlink path components, and omit Git metadata and generated output paths. Mini-root fallback enumeration prunes Git and generated directories. The gate proves untracked and build paths remain unlinked. |
| WR-02 | Unmatched URL, `www.` and email references encode their autolink delimiter while preserving visible text. The gate checks URL refs in both source and evidence fields. |
| WR-03 | README HTML comments are removed before the visible Status heading and clauses are checked. A fully commented Status section produces exactly `DOCS_PROFILE_SUPPORT`. |
| WR-04 | The inventory target and its `docs` path components must not be symlinks; the root is canonicalized physically. A target symlink to a file outside the mini-root produces exactly `DOCS_PROFILE_SUPPORT`. |
| WR-05 | Positive profile-inventory and docs-check probes retain exit 2 as a harness error; only ordinary rejection or a missing success marker is a control failure. |

The final gate timing artifact is recorded in [09-GATE-EVIDENCE.md](09-GATE-EVIDENCE.md). This disposition records the fix and verification state; the review above remains the original static review findings.
