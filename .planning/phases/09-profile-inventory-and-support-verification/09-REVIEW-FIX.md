# Phase 09: Code Review Fixes

All five warnings from `09-REVIEW.md` were fixed by the phase executor on 2026-12-04. The fixes are covered by the `profile-inventory-negatives` and `docs-claims-negatives` controls and by a full passing `sh scripts/check --timing` run.

## Fixed Issues

### WR-01: Working-tree files can become inventory links

The repository path allowlist now comes from Git's cached tracked paths. It retains existing regular files only, rejects symlink components, and filters Git metadata and generated output directories. The fallback for mini-roots prunes Git and generated directories. The negative stage initializes a Git-backed mini-root and proves an untracked file and a build output remain plain text.

### WR-02: Unmatched URL references become active Markdown links

Unmatched URL schemes, `www.` references, and email addresses are rendered with their autolink delimiter encoded as an HTML entity. The visible reference is unchanged. The inventory negative stage checks URL references in both the source and evidence columns.

### WR-03: Hidden Markdown comments satisfy the README policy check

`docs-check` strips HTML comments from the README before locating the visible Status heading or matching its policy clauses. The negative stage hides the entire Status section in a comment and requires exactly `DOCS_PROFILE_SUPPORT`.

### WR-04: The README inventory target check follows symlinks outside the root

`docs-check` canonicalizes the root physically and rejects symlinked `docs`, `docs/claim-inventory`, or inventory target components. The negative stage points the expected target at a readable file outside its mini-root and requires exactly `DOCS_PROFILE_SUPPORT`.

### WR-05: Positive gate probes downgrade harness errors to test failures

Positive probes now distinguish exit 2 harness errors from exit 1 control failures. Exit 0 still requires the expected success marker where the checker contract provides one.
