# Phase 16: Evidence and Documentation - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Produce the milestone's integration evidence and documentation: one v1.5
integration report covering both host adapters (evidence, limits, owner gates,
E0 label), README and docs updates that describe the adapters without adding a
support or compatibility claim, a rights audit record for the vendored headers
and the owned fixture, and a build/dependency/cost record. No new support claim,
no new third-party dependency, and no recurring CI job.

</domain>

<decisions>
## Implementation Decisions

### Integration Report
- One durable report at `docs/integration/v1.5-integration-report.md`
  (lowercase-hyphen, SPDX `MIT OR Apache-2.0`), not a `.planning` artifact and
  not a split across host READMEs.
- The report indexes the gate-enforced adapter READMEs; it does not restate
  contract constants, declared rates, or SHA-256 values. A contract change turns
  the adapter README's gate red rather than silently forking prose.
- Structure: scope and evidence label; what E0 means here; adapter summary
  table; one section per adapter (gate and artifacts, evidence table, limits,
  owner gates); milestone owner gates; measured gate-cost snapshot; rights and
  dependency audit snapshot; linked records.
- Every evidence row carries `Tier = E0` and a "Does not prove" cell. No bare
  `PASS` row, and no matching-digest or gate-PASS result presented as accuracy,
  correctness, compatibility, or support.
- Owner-gate rows name the decision owner and status: LibFuturo adoption or
  contract change (owner/upstream, not requested); reliance on the local,
  unpushed `f13f3a8` pin (re-verify first); public distribution or packaging of
  the libretro core (owner); any new recurring CI job or hosted matrix (none);
  E3 hardware qualification (not attempted).
- The report is added to `scripts/docs-check`'s withheld-claim scan with a
  negative control, so the E0-only label is gate-checked rather than prose only.

### README and Ledger
- Add a `## Host adapters` section to `README.md` between "Native macOS local
  play (installed-only)" and "Where things are": one short paragraph per
  adapter, a shared E0 limits sentence, and links to `hosts/libretro/README.md`
  and `hosts/libfuturo/README.md` for all contract detail.
- Add one `hosts/` bullet to "Where things are" and point the existing
  `docs/integration/` bullet at the report.
- Do not add ledger entries or claim-inventory rows. Adapter results are E0-only
  and cannot qualify as `supported` under the ledger schema; they are host
  integration evidence, not named hardware behaviour. State the omission
  explicitly in the adapter section so it reads as deliberate.
- Do not create `docs/integration/README.md`.
- Do not touch `## Status`. Avoid the gate's withheld claim words. Do not
  duplicate gated contract literals.

### Rights Evidence
- Audit once and record the result in the integration report's rights section.
  `PROVENANCE.md` remains the copied-code register and gains no narrative.
- Enforce the vendored notices inside the existing gate stages, not a new stage
  or checker: in `stage_libretro`, require the line-1 `Provenance: PROV-0001`
  marker, the body hash after the marker line equal to upstream
  `469b0fbe…`, and the MIT grant sentence; in `stage_libfuturo`, require the two
  prepended notice lines (Apache-2.0 SPDX and the pin pointer) in addition to
  the body hash the stage already checks.
- "No GPL core code is copied" is recorded as a scoped process claim: a
  `git grep` over `src include hosts consumer api packaging` for
  GPL/AGPL/LGPL/General Public License returns empty; the benign out-of-scope
  hits (planning docs, the provenance rejection control, the external-tool
  note) are named; the residual risk is stated plainly (the register is the only
  admission path, and a scan cannot prove no unmarked copying).
- "Only the owned 0BSD fixture is used" is cited from the existing
  `licence-check` stage and the fixture manifest licence lines.
- Record the exact facts: libretro file and body hashes and sizes and the notice
  line positions; the libfuturo marker/SPDX/pin lines. Upstream LibFuturo has no
  copyright line, so "Apache-2.0 notice preserved" is recorded as the SPDX line
  plus the root `LICENSE-APACHE`, and that interpretation is stated.

### Build and Cost Evidence
- "No third-party dependency reached the core" cites the existing
  `core-boundary` stage as the automated proof, plus a recorded one-off
  link-surface inspection (`nm -u` on the built archive and `otool -L`/`ldd` on
  the built libretro module) and the provenance/licence stages for the two
  vendored headers. No new checker.
- "No recurring CI job" records that `.github/workflows/gate.yml` is unchanged
  (commit `4f5ab92`, 2026-11-14) and that the new stages are `run_stage` lines
  inside the existing `sh scripts/check` step; the workflow gate already
  refuses an added job without aggregator edits.
- Add a "v1.5 adapter stages (local, not CI)" section to `docs/ci-timings.md`
  using the Phase 6 and Phase 11 shape, measured from one full
  `sh scripts/check --timing` run on a warm tree with the date, commit, machine,
  and load recorded; cite it from the report. Whole-second readings only.
- State explicitly that no hosted CI run includes these stages, so no CI row and
  no projection are claimed. Do not quote `native-host` (macOS-only, 0 s on CI)
  as a CI cost, and do not mix the phase-summary 2/4/3/5 readings into one run.

### Decided autonomously
- [Integration Report] Q: "Where does the v1.5 report live?" → Selected: "docs/integration/v1.5-integration-report.md" — one new file; a rename is local.
- [Integration Report] Q: "Does the report restate contract constants?" → Selected: "No — link the gate-enforced adapter README anchors" — text edit only.
- [Integration Report] Q: "How is E0 represented?" → Selected: "Tier column with E0 on every evidence row plus a 'Does not prove' cell" — table edit.
- [Integration Report] Q: "Is the report scanned by docs-check?" → Selected: "Yes — add it to the withheld-claim scan with a negative control" — one rule and one control case; reverting is local.
- [README] Q: "How much adapter detail in README?" → Selected: "Short Host adapters section linking to hosts/*/README.md; no duplicated contract literals" — a text edit.
- [README] Q: "Where does the section go?" → Selected: "After Native macOS local play, before Where things are" — a section reorder.
- [Ledger] Q: "New ledger entries or claim-inventory rows?" → Selected: "No — E0 adapter results cannot be supported and are host integration, not hardware claims; state the omission" — entries can be added later.
- [Rights] Q: "Where is the rights record?" → Selected: "A section in the integration report; PROVENANCE.md stays the register" — text edit only.
- [Rights] Q: "How are the vendored notices enforced?" → Selected: "Add fixed-string and hash assertions to the existing libretro and libfuturo stages; no new stage" — a few lines in an existing stage.
- [Rights] Q: "How is 'no GPL core code' shown?" → Selected: "A scoped git grep over src include hosts consumer api packaging with the command and empty result recorded, plus named benign out-of-scope hits and the residual risk" — rerun the audit.
- [Build] Q: "How is 'no third-party dependency' shown?" → Selected: "Cite core-boundary plus a one-off nm/otool link-surface inspection; no new checker" — rerun the inspection.
- [Build] Q: "How is 'no recurring CI job' shown?" → Selected: "Record the unchanged gate.yml commit and the run_stage lines in the existing check step" — text edit only.
- [Build] Q: "Where is the stage cost recorded?" → Selected: "docs/ci-timings.md (measurement of record) plus a citing paragraph in the report, measured with --timing and labelled local-not-CI" — text edit only.

### Claude's Discretion
- Exact prose and table column widths.
- Whether the per-adapter evidence rows group by gate stage or by observation,
  provided every row carries E0 and a "Does not prove" cell.
- The exact placement of the new assertions inside the existing stage functions.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `hosts/libretro/README.md` and `hosts/libfuturo/README.md` are the canonical,
  gate-enforced contract descriptions; link them, do not restate them.
- `docs/integration/libfuturo/{README.md,MISMATCHES.tsv}` hold the contract-ref
  rows and the non-durable pin record; `scripts/docs-check` resolves their pins.
- `docs/ci-timings.md` already has "local, not CI" sections from Phase 6 and
  Phase 11 with the exact shape to follow.
- `PROVENANCE.md` carries PROV-0001 (libretro.h, MIT) and PROV-0002
  (libfuturo.h, Apache-2.0); `scripts/provenance-check` enforces structure.
- `scripts/check` stages `libretro`, `libretro-negatives`, `libfuturo`,
  `libfuturo-negatives` are the gate surface; `build/gate/results.tsv` holds the
  transient per-stage timings.

### Established Patterns
- Evidence labels are E0 repeatability only; a hash or gate PASS is never a
  verdict.
- Gate stages are fail-closed shell stages with typed markers and negative
  controls; a new invariant goes into an existing stage unless it is large.
- Durable records live in `docs/`, `PROVENANCE.md`, and the ledger; `.planning`
  holds phase artifacts and transient evidence.
- Local timings are a record, never a CI claim; a CI row is added only from a
  real run id.

### Integration Points
- `docs/integration/v1.5-integration-report.md` (new)
- `README.md` (new Host adapters section; Where things are bullets)
- `scripts/docs-check` (report added to the claim-word scan, with a control)
- `scripts/check` (notice/hash assertions in the existing libretro and
  libfuturo stages)
- `docs/ci-timings.md` (new local-not-CI section)
- `PROVENANCE.md`, `hosts/*/README.md` (read-only references)

</code_context>

<specifics>
## Specific Ideas

- Gate markers to quote: `LIBRETRO_STAGE ok frames=60
  evidence=E0-repeatability-only` and the libfuturo fit-check's
  `evidence=E0-repeatability-only` result line.
- Vendored notice facts: libretro.h local SHA-256 `4abe7890…`, upstream body
  `469b0fbe…` (384327 bytes); libfuturo.h local SHA-256 `941f2120…`, upstream
  body `f02dfea3…` (16264 bytes); libfuturo prepended lines are the provenance
  marker, `SPDX-License-Identifier: Apache-2.0`, and the pin pointer.
- Recent full-gate stage timings in `build/gate/results.tsv` (2026-12-10):
  libretro 3 s, libretro-negatives 3 s, libfuturo 3 s, libfuturo-negatives 4 s.
  Re-measure from one run rather than copying these.
- `docs/integration/libfuturo/MISMATCHES.tsv` verdicts must not be summarised as
  "fits" without "fit is not accuracy, compatibility or qualification".

</specifics>

<deferred>
## Deferred Ideas

None — discussion stayed within phase scope.

</deferred>
