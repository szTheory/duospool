---
phase: 17
review: 17-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: open
    title: "Evidence-provenance inconsistencies in the 128K/512K ledger entries"
  - id: IN-01
    severity: info
    disposition: open
    title: "`flatten_cases` does not verify the END sentinel its comment promises"
  - id: IN-02
    severity: info
    disposition: open
    title: "The oracle's rule-text guard does not cover its own arithmetic or the size list"
  - id: IN-03
    severity: info
    disposition: open
    title: "Artifact checks hardcode `build/gate` while the runner is built per `--preset`"
  - id: IN-04
    severity: info
    disposition: open
    title: "LED-LOAD-0004's 192K clause has no pin backlink"
  - id: IN-05
    severity: info
    disposition: open
    title: "The open LED-LOAD-0004 has no `revisit_phase`"
open: 6
total: 6
recorded: 2026-12-11T12:24:08Z
---

# Phase 17: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | open | - |
| IN-01 | info | open | - |
| IN-02 | info | open | - |
| IN-03 | info | open | - |
| IN-04 | info | open | - |
| IN-05 | info | open | - |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
Set `deferred` by hand and put the reason in the Source cell; both are preserved. A `|` in the reason is kept as prose and escaped on the next run.
Re-running the gate keeps every row it can. A row the current review no longer reports is kept and its Source cell flagged, so a finding does not leave this record silently.
