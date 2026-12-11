---
phase: 18
review: 18-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "Size-class two-load check can pass vacuously — no frame/audio assertion"
  - id: WR-02
    severity: warning
    disposition: open
    title: "Stale \"exactly its three members\" precedence comment contradicts the five-size set"
  - id: IN-01
    severity: info
    disposition: open
    title: "Unused `DS_BANK_COUNT` macro"
  - id: IN-02
    severity: info
    disposition: open
    title: "`--frames`/`--cycles` parsed with unchecked `strtoul`"
open: 4
total: 4
recorded: 2026-12-11T12:58:59Z
---

# Phase 18: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| WR-02 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently.
