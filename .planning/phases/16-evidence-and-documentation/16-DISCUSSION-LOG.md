# Phase 16: Evidence and Documentation - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 16-Evidence and Documentation
**Areas discussed:** Integration Report, README and Ledger, Rights Evidence, Build and Cost Evidence

---

## Integration Report

| Option | Description | Selected |
|--------|-------------|----------|
| Single report at `docs/integration/v1.5-integration-report.md` | Durable, discoverable, one auditable EVID-05 surface; links canonical adapter READMEs | ✓ |
| Index at `docs/integration/README.md` plus per-adapter sections in `hosts/*/README.md` | Colocated with gate-enforced READMEs, but splits the evidence and has no single E0 record | |
| `.planning/milestones/v1.5-INTEGRATION-REPORT.md` | Matches milestone-audit convention, but is not a durable docs artifact and is hidden from adapter users | |

**User's choice:** Decided autonomously (reversible technical choice).
**Notes:** The report indexes the gate-enforced adapter READMEs rather than restating contract constants or hashes. Every evidence row carries E0 and a "does not prove" cell. The report is added to `scripts/docs-check`'s withheld-claim scan with a negative control.

---

## README and Ledger

| Option | Description | Selected |
|--------|-------------|----------|
| Short `## Host adapters` section plus links to `hosts/*/README.md` | Single source of truth stays in the adapter READMEs; no drift; no ledger churn | ✓ |
| Full adapter contract inline in README | Self-contained, but duplicates gated literals and risks drift | |
| Ledger entries for adapter integration | Machine-visible non-claims, but the ledger is a hardware/profile claim record and E0 results cannot be `supported` | |

**User's choice:** Decided autonomously (reversible technical choice).
**Notes:** No ledger entries or claim-inventory rows. The adapter section states the omission is deliberate. `## Status` is untouched and withheld claim words are avoided.

---

## Rights Evidence

| Option | Description | Selected |
|--------|-------------|----------|
| Audit once; record in the integration report; add notice/hash assertions to the existing libretro and libfuturo stages | Reproducible and cheap; closes the current gap where `licence-check` does not scan `hosts/` | ✓ |
| Record only, with a "re-verify before reliance" note | Zero gate cost, but the libretro hash and both notices stay unenforced and drift is silent | |
| New `rights-notices` script, control tree, and stage | Strongest and most testable, but a new script, control tree, stage, and timing row for a two-file invariant | |

**User's choice:** Decided autonomously (reversible technical choice).
**Notes:** "No GPL core code" is recorded as a scoped process claim with the exact `git grep`, named benign out-of-scope hits, and the residual risk. Only the owned 0BSD fixture is cited from `licence-check` and the fixture manifest.

---

## Build and Cost Evidence

| Option | Description | Selected |
|--------|-------------|----------|
| Cite `core-boundary` plus a one-off link-surface inspection; record local stage cost in `docs/ci-timings.md` and the report | Uses existing machine checks; keeps measurement and verdict in their established homes | ✓ |
| Integration report only | One doc, but severs the ci-timings chain and leaves the next CI row without a baseline | |
| Push or dispatch a run for a real CI row | Strongest evidence, but needs the owner's push authority and is not a phase-time action | |
| Add a "dependency" gate stage | Self-defeating: a new stage is the recurring cost BUILD-01 denies | |

**User's choice:** Decided autonomously (reversible technical choice).
**Notes:** No hosted CI run includes the new stages, so no CI row or projection is claimed. Local readings are whole-second, warm-tree, with date, commit, machine, and load recorded. `native-host` is not quoted as a CI cost.

---

## Decided autonomously

[auto] [Integration Report] — Q: "Where does the v1.5 report live?" → Selected: "docs/integration/v1.5-integration-report.md" (reversible technical — decided autonomously: one new file; a rename is local)
[auto] [Integration Report] — Q: "Does the report restate contract constants?" → Selected: "No — link the gate-enforced adapter README anchors" (reversible technical — decided autonomously: text edit only)
[auto] [Integration Report] — Q: "How is E0 represented?" → Selected: "Tier column with E0 on every evidence row plus a 'Does not prove' cell" (reversible technical — decided autonomously: table edit)
[auto] [Integration Report] — Q: "Is the report scanned by docs-check?" → Selected: "Yes — add it to the withheld-claim scan with a negative control" (reversible technical — decided autonomously: one rule and one control case; reverting is local)
[auto] [README] — Q: "How much adapter detail in README?" → Selected: "Short Host adapters section linking to hosts/*/README.md; no duplicated contract literals" (reversible technical — decided autonomously: a text edit)
[auto] [README] — Q: "Where does the section go?" → Selected: "After Native macOS local play, before Where things are" (reversible technical — decided autonomously: a section reorder)
[auto] [Ledger] — Q: "New ledger entries or claim-inventory rows?" → Selected: "No — E0 adapter results cannot be supported and are host integration, not hardware claims; state the omission" (reversible technical — decided autonomously: entries can be added later)
[auto] [Rights] — Q: "Where is the rights record?" → Selected: "A section in the integration report; PROVENANCE.md stays the register" (reversible technical — decided autonomously: text edit only)
[auto] [Rights] — Q: "How are the vendored notices enforced?" → Selected: "Add fixed-string and hash assertions to the existing libretro and libfuturo stages; no new stage" (reversible technical — decided autonomously: a few lines in an existing stage)
[auto] [Rights] — Q: "How is 'no GPL core code' shown?" → Selected: "A scoped git grep over src include hosts consumer api packaging with the command and empty result recorded, plus named benign out-of-scope hits and the residual risk" (reversible technical — decided autonomously: rerun the audit)
[auto] [Build] — Q: "How is 'no third-party dependency' shown?" → Selected: "Cite core-boundary plus a one-off nm/otool link-surface inspection; no new checker" (reversible technical — decided autonomously: rerun the inspection)
[auto] [Build] — Q: "How is 'no recurring CI job' shown?" → Selected: "Record the unchanged gate.yml commit and the run_stage lines in the existing check step" (reversible technical — decided autonomously: text edit only)
[auto] [Build] — Q: "Where is the stage cost recorded?" → Selected: "docs/ci-timings.md (measurement of record) plus a citing paragraph in the report, measured with --timing and labelled local-not-CI" (reversible technical — decided autonomously: text edit only)

## Claude's Discretion

- Exact prose and table column widths.
- Whether the per-adapter evidence rows group by gate stage or by observation, provided every row carries E0 and a "Does not prove" cell.
- The exact placement of the new assertions inside the existing stage functions.

## Deferred Ideas

None — discussion stayed within phase scope.
