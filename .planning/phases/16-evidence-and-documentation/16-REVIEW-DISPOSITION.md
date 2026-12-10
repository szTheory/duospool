---
phase: 16
review: 16-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: fixed
    title: "DOCS_REPORT_E0_LABEL satisfied by hidden or prose tokens (and, after the first fix, by an E0 row outside the header table)"
  - id: WR-02
    severity: warning
    disposition: fixed
    title: "A missing or symlinked report silently disables both EVID-05 report rules"
  - id: WR-03
    severity: warning
    disposition: fixed
    title: "README calls both adapter READMEs gate-enforced while the libretro README is unread"
  - id: IN-01
    severity: info
    disposition: open
    title: "Report says the 64-hex file and body hashes are asserted by the stages; only body hashes are"
  - id: IN-02
    severity: info
    disposition: open
    title: "The GPL out-of-scope hit list omits the report file itself"
  - id: IN-03
    severity: info
    disposition: open
    title: "libfuturo-negatives prose says twelve log, source and README mutations (sums to 10)"
  - id: IN-04
    severity: info
    disposition: open
    title: "The withheld-claim ERE was duplicated; now shared as readme_claim_re"
  - id: IN-05
    severity: info
    disposition: open
    title: "The libretro body-mutation control hardcodes line 34"
  - id: IN-06
    severity: info
    disposition: open
    title: "No selftest deletes the Perl UTF-8 fallback"
  - id: IN-07
    severity: info
    disposition: open
    title: "The report claim rule has no quoted allowance for a negated claim"
  - id: IN-08
    severity: info
    disposition: open
    title: "Timing record pinned to tree b3789da, before the notice and README controls"
  - id: IN-09
    severity: info
    disposition: open
    title: "libretro_readme_ok does not check the rewind, run-ahead, core-options refusal line"
  - id: IN-10
    severity: info
    disposition: open
    title: "The symlink control only symlinks the report file, not a parent component"
open: 10
total: 13
recorded: 2026-12-10T18:40:00Z
---

# Phase 16: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | fixed | REVIEW-FIX.md (iterations 1 and 2) |
| WR-02 | warning | fixed | REVIEW-FIX.md |
| WR-03 | warning | fixed | REVIEW-FIX.md |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |
| IN-06 | info | open | - |
| IN-07 | info | open | - |
| IN-08 | info | open | - |
| IN-09 | info | open | - |
| IN-10 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.

Note: the two `IN-` sets come from the two review passes. The first pass (21 files) reported seven Info findings; the re-review after the warning fixes reported three different Info findings (recorded as IN-08..IN-10 to keep the ids unique). All ten remain out of `critical_warning` fix scope and are recorded open rather than silently dropped. The three Warnings were fixed in commit 8681adf and the residual E0-table warning in commit bdd28f9.
