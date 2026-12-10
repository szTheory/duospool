# Phase 16: Evidence and Documentation - Research

**Researched:** 2026-12-10
**Domain:** Durable evidence records + fail-closed documentation/rights gates in a POSIX-shell project (no new product code)
**Confidence:** HIGH for the gate mechanics and exact facts (read from source and executed this session); MEDIUM for the prose-shape recommendations (judgment calls inside CONTEXT's discretion)

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Integration Report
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

#### README and Ledger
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

#### Rights Evidence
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

#### Build and Cost Evidence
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

#### Decided autonomously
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

### Deferred Ideas (OUT OF SCOPE)
None — discussion stayed within phase scope.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| EVID-05 | A v1.5 integration report records each adapter's evidence, limits, and owner gates; every result is labelled E0 repeatability/integration, not accuracy. | Code Examples 0b (report skeleton), 1 (docs-check rule), 2 (controls), 3 (selftest); Common Pitfalls 1-3; the E0 definition quoted under Standard Stack ("What E0 means here"); Validation Architecture. |
| DOC-02 | README and ledger/docs are updated to describe the two adapters and their limits without adding a support or compatibility claim. | Code Examples 0a (the verified README text); Common Pitfalls 2, 7 and 8; the ledger-schema quote under Standard Stack; the verified scratch-root run in Code Examples 0a. |
| RIGHTS-03 | The vendored `libretro.h` preserves its MIT notice, no GPL core code is copied, LibFuturo's Apache-2.0 notice is preserved, and only the owned 0BSD fixture is used. | Code Examples 4 (helpers), 5 (controls), 6 (GPL grep); Common Pitfalls 5 and 6; Environment Availability; Sources. |
| BUILD-01 | The new host targets and gate stages add no third-party dependency to the core and no recurring CI job; the added stage cost is measured and recorded. | Code Examples 7 (`nm`/`otool`), 8 (measurement), 9 (ci-timings section); Architectural Responsibility Map; Environment Availability. |
</phase_requirements>

## Summary

Phase 16 adds no product code and no new gate stage. It produces one durable report,
one README section, one docs-check rule with controls, two in-stage notice
assertions with controls, one `docs/ci-timings.md` section, and one measured
full-gate run. Every fact the report must cite is already in the repository and
is enforced (or not) by a named checker; this research reads each checker and
records the exact strings, line positions, hashes, and commands.

The single largest risk is not the report prose: it is that a docs edit trips a
gate rule whose message does not name the edit. The claim-word expression, the
`Supported entries` paragraph parser, the README required-line set, the
provenance marker scan, and the `licence-check` directory list are all
line-sensitive. Each is documented below with its exact regex or literal and
with a verified example.

Three designs were probed this session against scratch copies (no repository
file changed): the new `docs-check` report rule (negative + positive + absent-file
cases), the libretro notice helper against four mutations, and the real README
with the proposed `## Host adapters` section inserted (the full `docs-check`
still prints `INTG rows=11 five_with_reproducer=5` / `STATUS docs ok`). The
single-line rule shape is deliberate: deleting a tagged line inside a shell
`for`/`if` block leaves an empty block, which is a **syntax error** in POSIX sh
(`syntax error near unexpected token 'done'`), so the rule must be one shell
line, not a loop.

**Primary recommendation:** Treat `scripts/docs-check` and `scripts/check` as the
only sources of truth. Add exactly one claim-word rule for the report and one
notice helper per vendored header; cite every other fact by pointing at the
checker or `PROVENANCE.md` instead of copying its literals a third time.

## Project Constraints (from CLAUDE.md)

Actionable directives extracted from `.claude/CLAUDE.md` and `AGENTS.md` that
constrain this phase:

- **Core Value / evidence:** support claims must name the profile and the
  evidence tier; a matching hash proves repeatability only unless tied to an
  independent oracle.
- **Authority gates:** licensing, repository visibility, public release, game and
  firmware rights, physical-hardware qualification, and external publication
  require explicit owner decisions. Routine reversible work advances
  autonomously.
- **CI:** the fast PR path stays fast; no new recurring CI job for this phase.
- **Dependencies:** small, flat, well-justified tree; a copied helper with
  recorded provenance can beat a dependency.
- **Content as attack surface:** game images, firmware, disc images, saves, and
  archive parsers are security boundaries.
- **Local gate:** `sh scripts/check` is the one documented local command; a green
  gate precedes any commit; `scripts/docs-check` keeps the README's claims true.
- **Verify phases:** shift left, automate, zero human UAT; record what was
  automated and what was handed off.
- **Milestone close:** keep main green, refresh the rolling roadmap, release only
  where authority permits.


## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Durable integration evidence | `docs/integration/` (durable record) | `.planning/phases/16-*` (transient) | The report outlives the phase; `.planning` is not a docs artifact. |
| Claim-word enforcement | `scripts/docs-check` (static checker) | `scripts/check` stage `docs-claims` | The checker is the single rule set; the stage only runs it fail-closed. |
| Negative control for the report rule | `tests/docs/<case>/` mini-root | `stage_docs_claims_negatives` | Existing `run_controls` globs `tests/docs/*/`; no stage edit needed. |
| Vendored-notice enforcement | `scripts/check` `stage_libretro` / `stage_libfuturo` | `PROVENANCE.md` (register) | CONTEXT: a few lines in an existing stage, no new stage. |
| Notice negative controls | `stage_libretro_negatives` / `stage_libfuturo_negatives` | scratch copies of the headers | The established pattern (`libfuturo_readme_ok`) is a helper called by both the stage and its negatives. |
| GPL audit | one-off `git grep` | report prose | A recurring checker would be a new gate cost the requirement denies. |
| Dependency proof | `core-boundary` + `public-api` stages | one-off `nm -u` / `otool -L` / `ldd` | Automated source- and archive-level proofs exist; the link surface is a one-off record. |
| CI neutrality | `.github/workflows/gate.yml` (unchanged) | `workflow-check` (`WF_AGGREGATOR`) | The workflow gate already refuses an unaggregated new job. |
| Cost measurement | `docs/ci-timings.md` | `build/gate/results.tsv` (transient) | `build/` is gitignored; the durable record is the docs section. |

## Standard Stack

No new library, package, or tool is introduced. The phase uses tools already in
the gate's `preflight` list plus the host's `nm`/`otool` for a one-off
inspection.

### Core

| Tool | Version (this host) | Purpose | Why Standard |
|------|--------------------|---------|--------------|
| POSIX `sh` | `/bin/sh` (Darwin) | Run the gate, the checkers, and the probes | The gate is written in POSIX sh; `dash` compatibility is a recorded CI failure class. |
| `awk` | BWK awk 20200816 (`/usr/bin/awk`) | Claim-word scan, paragraph parsing, symbol filtering | `scripts/docs-check` is deliberately POSIX awk (no `\b`, no `IGNORECASE`). |
| `git` | 2.41.0 | The scoped GPL grep and history facts | `git grep` reads tracked files only, which excludes ignored build output. |
| `sha256sum` / `shasum -a 256` | both present (`/sbin/sha256sum`, `/usr/bin/shasum`) | Body-hash pins for the two vendored headers | The gate's existing `stage_libfuturo` picks one of the two. |
| `nm` | llvm-nm (reports the GNU format) | Undefined-symbol inspection of the built archive | `core-boundary` and `public-api` already use `nm -P -u`/`-g`. |
| `otool` | `/usr/bin/otool` | Link-surface inspection of the built module and fit-check | macOS equivalent of `ldd`; `ldd` is absent on this host. |

### Supporting

| Tool | Version | Purpose | When to Use |
|------|---------|---------|-------------|
| `perl`, `iconv` | system | `rights-check`'s text classification | Only if a checker is run directly; the gate runs them. |
| `pkgconf`, `ca65`, `ld65` | pkgconf 3.0.9; cc65 package 2.19 (`ca65`/`ld65` print `V2.18 - N/A`) | `preflight` prerequisites; fixture build | Not touched by this phase, but `DOCS_TOOL_MISSING` requires them to stay named in the README. |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| A new `rights-notices` script + stage | Notice assertions in the two existing stages | CONTEXT chose the existing stages: a new stage is the recurring cost BUILD-01 denies. |
| A new docs linter | `scripts/docs-check`'s existing `claim_re` | A second rule set would fork the claim list and drift. |
| Extending `licence-check` to `hosts/` | Notice assertions in the stages | **Would fail**: the vendored headers carry MIT/Apache-2.0 notices, not `SPDX-License-Identifier: MIT OR Apache-2.0` + the project holder line. |
| A CI job or projection | A local `docs/ci-timings.md` section | No hosted run includes these stages; a projection would be a claim. |

**Installation:** none.

### What E0 means here (the report's definition section)

The report's "what E0 means here" paragraph has an owner-recorded source, not a
researcher's gloss. `docs/decisions/0008-evidence-tier-policy.md:30-32` says,
verbatim:

> - E0 proves repeatability only and never counts toward `supported`.
> - E4 never backs a correctness claim and never counts toward `supported`, alone or combined with E0.
> - A `supported` entry needs at least one E1, E2 or E3 item.

`ledger/SCHEMA.md:45` repeats the structural rule: "At least one E1, E2 or E3
evidence item. E0 and E4 never count, alone or combined
(SUPPORTED_NO_QUALIFYING_EVIDENCE)." This is the basis for adding no ledger entry
for an adapter result (DOC-02): an E0-only result cannot reach `supported`, and
the ledger's `status` values are `open`, `assumed`, `supported`, `refuted`,
`deferred` or `withdrawn` (`ledger/SCHEMA.md:24`).

## Package Legitimacy Audit

No external package is installed or recommended by this phase. The package
legitimacy gate is therefore not triggered; there is nothing to remove, flag, or
approve. The only third-party artifacts are the two already-vendored headers,
whose provenance is recorded as `PROV-0001` and `PROV-0002` in `PROVENANCE.md`.

## Architecture Patterns

### System Architecture Diagram

```
authored prose / README edit
        |
        v
scripts/docs-check  <-- claim_re (line 131), paragraph parser, LFM block
        |                    ^
        |                    |
        |            tests/docs/<case>/  (negative + positive mini-roots)
        v
scripts/check  stage docs-claims  ->  CHECK docs-claims PASS|FAIL
        |
        +--> stage libretro ----------> libretro_notice_ok (marker/hash/MIT) --> harness -> libretro-check
        |                                        ^
        |                              stage libretro-negatives (mutated header copies)
        |
        +--> stage libfuturo ---------> libfuturo_notice_ok (marker/SPDX/pin/hash) --> fitcheck -> libfuturo-check
        |                                        ^
        |                              stage libfuturo-negatives (mutated header copies)
        |
        +--> stage provenance / licences / rights-tree / core-boundary / public-api / workflow
        |
        v
build/gate/results.tsv (transient)  --->  docs/ci-timings.md (durable measurement)
```

### Pattern 1: One rule, one tag, one control
**What:** A gate rule is a single tagged line (or a tagged line inside awk) that
a control mini-root turns red, and a `--selftest` mutation deletes to prove the
rule is what turns it red.
**When to use:** Every new docs-check rule in this phase.
**Example:** the existing `mutation-docs-claim-word` loop deletes the line tagged
`rule-claim-word` from a copy of `scripts/docs-check` and requires the control's
`--expect` to stop being met (`scripts/check:4665-4691`).

### Pattern 2: Helper shared by stage and negatives
**What:** Extract an assertion into a top-level function that takes a file path,
call it from the stage with the real path and from the negatives stage with a
scratch copy.
**When to use:** The two vendored-notice assertions.
**Example:** `libfuturo_readme_ok FILE` (`scripts/check:2988-3028`) is called by
`stage_libfuturo` (`:3087`) and by the README control in
`stage_libfuturo_negatives`.

### Pattern 3: Fail-closed harness errors
**What:** A missing artifact, a tampered vendored file, or an unrunnable checker
returns 2 (`HARNESS_ERROR`), never 0 or a silent pass; a test assertion returns 1.
**When to use:** Notice/hash assertions; a missing report file is *skipped*, not
failed (see Pitfall 3).
**Example:** the existing body-hash mismatch in `stage_libfuturo` returns 2
(`scripts/check:3050-3053`).

### Anti-Patterns to Avoid
- **A loop body as the only tagged line:** deleting it leaves `for ...; do done`,
  which POSIX sh rejects (`syntax error near unexpected token 'done'`). Use one
  shell line.
- **Copying the claim regex:** reuse `$claim_re` from `scripts/docs-check:131`.
- **A second claim list for the report:** it will drift from the README list.
- **A `PASS` row without `Tier = E0` and `Does not prove`:** the report's own
  rule (CONTEXT).
- **Quoting the `.info` description verbatim:** it contains the withheld word
  `boots` (`hosts/libretro/duospool_libretro.info:21`).

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Claim-word matching | A new markdown/word scanner | `$claim_re` in `scripts/docs-check:131` | One list; one set of controls; one selftest mutation. |
| Control harness | A new test loop | `run_controls` (`scripts/check:73-178`) | It already handles ok-prefix, `--expect`, `@DIR@`, empty-expect refusal, and `NO_CONTROLS`. |
| SHA-256 | A new hash helper | `sha256sum`/`shasum -a 256` as the existing stages do | The host tools are in `preflight`; a hand-rolled hash would be a defect. |
| Notice enforcement | A `rights-notices` script + stage | `libretro_notice_ok`/`libfuturo_notice_ok` in existing stages | CONTEXT; no new recurring stage. |
| Dependency proof | A dependency scanner | `core-boundary` + `public-api` (`API_UNDEF`) | They already parse the real objects/archive against `scripts/core-boundary.allow`. |
| CI shape enforcement | A new workflow check | `workflow-check` (`WF_AGGREGATOR`, `WF_NO_GATE_STEP`) | It already refuses an unaggregated job. |
| Timing record | A benchmark harness | `sh scripts/check --timing` + `build/gate/results.tsv` | The gate already records per-stage seconds. |

**Key insight:** In this repository a documentation claim is only as durable as
the checker that reads it. Every added sentence that states a fact already has a
checker; the phase's job is to point at the checker, not to re-state the fact.

## Common Pitfalls

### Pitfall 1: The claim-word expression is boundary-sensitive, not substring-sensitive
**What goes wrong:** A well-meaning sentence trips the gate, or a risky sentence
slips through.
**Why it happens:** The expression is
`(^|[^a-z0-9_])(…)([^a-z0-9_]|$)` applied to `tolower(line)`
(`scripts/docs-check:131`). A hyphen is a boundary; a letter is not.
**How to avoid:** Use the tested wordings. The quoted words in this pitfall are
deliberate examples; do not copy them into a scanned file. Verified this session
against the exact expression:
- `compatibility` does **not** match (it does not contain `compatible`).
- `incompatible` does **not** match (the preceding `n` is a letter).
- `not compatible` **matches** (space boundary).
- `inaccurate` does **not** match; `not accurate` **matches**.
- `boots` **matches**; `starts`, `loads`, `runs` do not.
- `supports TG-16` and `supports PC Engine` match; bare `supports` does not.
- `plays music`, `band-limited`, `renders correctly`, `plays games` match.
**Warning signs:** `DOCS_CLAIM_WORD`, `LFM_CLAIM_WORD`, or the new report code on
a line you did not expect.

### Pitfall 2: The README's `Supported entries` paragraph is parsed by line prefix
**What goes wrong:** A new section that starts a line with `Supported entries`
adds LED ids to the compared list and turns `DOCS_SUPPORTED_LIST` red.
**Why it happens:** The awk sets `inpar` on `/^Supported entries/` and collects
`LED-[A-Z]+-[0-9]+` until a blank line (`scripts/docs-check:157-169`).
**How to avoid:** Do not start any line with `Supported entries`; do not put LED
ids in a paragraph that starts that way. The proposed `## Host adapters` text
does neither.
**Warning signs:** `DOCS_SUPPORTED_LIST` naming a list that differs from the
ledger's 15 supported entries.

### Pitfall 3: An absent report must be skipped, not failed, or every mini-root breaks
**What goes wrong:** A report rule that runs unconditionally makes all 30+
`tests/docs` mini-roots fail with a missing-file error.
**Why it happens:** `run_controls` runs every `tests/docs/*/` case against the
same `docs-check`.
**How to avoid:** Guard the rule with `[ -f "$root/$rpt_rel" ]`, exactly as the
LFM block is guarded (`scripts/docs-check:239`). Verified: with the report absent
the checker prints `STATUS docs ok`.
**Warning signs:** `HARNESS_NO_FILE docs/integration/v1.5-integration-report.md`
in a control.

### Pitfall 4: The only tagged line inside a shell block must not be the block's body
**What goes wrong:** The `mutation-docs-claim-word` selftest deletes the tagged
line; if that line is the only statement in a `for`/`if` body, the copy becomes a
syntax error and the selftest reports a harness failure instead of a red control.
**Why it happens:** POSIX sh requires a non-empty compound-list.
**How to avoid:** Write the rule as one shell line, e.g.
`if [ -f … ]; then awk … >> "$viol0"; fi # rule-report-claim`. Verified: deleting
that line leaves a valid script and the `--expect` run exits 1 with
`EXPECT_MISMATCH … got '<none>'`.
**Warning signs:** `SELFTEST mutation-docs-claim-word … FAIL` with a shell syntax
error.

### Pitfall 5: `licence-check` must not be widened to `hosts/`
**What goes wrong:** Adding `hosts` to `for lic_dir in include api consumer packaging`
(`scripts/licence-check:137`) fails on both vendored headers.
**Why it happens:** `spdx_scan` requires
`SPDX-License-Identifier: MIT OR Apache-2.0` and
`SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors` in the first
five lines (`scripts/licence-check:35-37,108-118`). `libretro.h` has neither;
`libfuturo.h` carries `Apache-2.0`.
**How to avoid:** Enforce the vendored notices in the two stages; leave
`licence-check`'s directory list unchanged.

### Pitfall 6: `PROVENANCE.md`'s marker scan reads the report too
**What goes wrong:** A report bullet that begins with `* Provenance: PROV-9999`
is a provenance marker with an unknown id and fails `PROV_UNRESOLVED_MARKER`.
**Why it happens:** The scan is
`^[[:space:]]*(//|#|;|\*|/\*)[[:space:]]*Provenance: PROV-[0-9]{4}` anywhere in
the tree (`scripts/provenance-check:58-59`), pruned only for `.git`, `target`,
`build`, `out`, `prefix` (`:130`).
**How to avoid:** Write ids as `` `PROV-0001` `` in prose or table cells; never
as a line-leading `* Provenance: …` bullet.
**Warning signs:** `PROV_UNRESOLVED_MARKER docs/integration/v1.5-integration-report.md`.

### Pitfall 7: `DOCS_PROFILE_SUPPORT` reads only the `## Status` section
**What goes wrong:** Editing `## Status` (or inserting a `##` heading inside it)
breaks the bounded-support text check.
**Why it happens:** It extracts from `^## Status` to the next `^## `
(`scripts/docs-check:205-210`) and requires ten fixed strings
(`:218-229`), including `Supported entries (bounded evidence):`,
`documentary comparison`, and `not a hardware measurement`.
**How to avoid:** Do not touch `## Status`; insert `## Host adapters` after
`## Native macOS local play (installed-only)` (`README.md:110`) and before
`## Where things are` (`:159`).

### Pitfall 8: The README's required whole line and tool names
**What goes wrong:** A docs edit removes the `sh scripts/check` line or a
preflight tool name.
**Why it happens:** `DOC_NO_GATE_README` requires the whole line
(`scripts/docs-check:79`); `DOCS_TOOL_MISSING` requires every entry of
`tools="cmake ninja cc nm perl iconv awk git sha256sum|shasum pkgconf|pkg-config ca65 ld65"`
(`scripts/preflight:20`) to appear as a word (`scripts/docs-check:100-125`).
**How to avoid:** Leave the `## Local gate` code block and the tool-prerequisite
paragraph untouched.

### Pitfall 9: Stage timings are whole seconds and `--stage` wipes the record
**What goes wrong:** The report quotes a number that came from a `--stage` run
(which pays the build) or from a mixed set of runs.
**Why it happens:** `run_stage` truncates `build/gate/results.tsv` at the start of
every run, including `--stage` (`scripts/check:6160-6162`), and prints
`TIMING <stage> <seconds>` from `date +%s` deltas (`:6098-6111`).
**How to avoid:** Measure one full `sh scripts/check --timing` on a warm tree;
read the four adapter rows from that run's `results.tsv`; record date, commit,
machine, and load; state whole-second resolution.
**Warning signs:** a total that does not equal the sum of the table, or a
`libretro` reading of 0 s that actually includes a cold build.

### Pitfall 10: The prompt-supplied "responsive-separator/box-drawing guard" does not exist in this repo
**What goes wrong:** Effort is spent satisfying a rule that no checker enforces.
**Why it happens:** The research brief lists it as a trap. Searches this session
found no such rule: `grep -rn "box-drawing\|box drawing\|U+2500\|─\|│\|responsive" .planning/ docs/ AGENTS.md .claude/`
returns only unrelated prose about a "responsive" native host; `grep -rn "box-drawing\|responsive\|separator" scripts/ tests/`
returns only record-separator comments. This is an absence observation from a
bounded search, not a proof of absence.
**How to avoid:** Rely on the guards that do exist and are listed in this section.
A Markdown table separator (`|---|`) is harmless: `rights-check`'s `EXT` rule
does not list `.md` (`scripts/rights-check:121`), `LINELEN` is 4096, and
`NONASCII` only fires at 20 % density over 1 KiB.

### Pitfall 11: A quoted `.info` line or a stale control count
**What goes wrong:** The report quotes
`boots the owned 0BSD consumer_io HuCard fixture` from
`hosts/libretro/duospool_libretro.info:21` and trips the new rule; or it quotes
`LIBRETRO_NEG_RESULT ok controls=8`, which becomes 12 after the notice controls.
**Why it happens:** The `.info` is not scanned today, so its wording is
unconstrained; the control count is printed by the stage.
**How to avoid:** Paraphrase with `starts`/`loads`; quote the marker prefix
(`LIBRETRO_NEG_RESULT ok`) and let the count come from the final stage run, or
omit the count.

## Code Examples

### 0a. The README section (verified in a scratch root)
This text was inserted between `## Native macOS local play (installed-only)`
and `## Where things are` in a scratch root holding the real `README.md`,
`AGENTS.md`, `scripts/check`, `scripts/preflight`, `ledger/entries`,
`profiles/`, `docs/claim-inventory/`, `docs/integration/`, `api/`,
`src/core/`, `tests/conformance/REQUIRED`, `.planning/bootstrap/EMULATOR-DNA.md`
and `scripts/fuzz`. The full `docs-check` printed
`INTG rows=11 five_with_reproducer=5` / `STATUS docs ok`. It contains no claim
word and no LED id inside a `Supported entries` paragraph.

```markdown
## Host adapters

Two host adapters sit over the public C API, both under `hosts/`, both limited to
the project-owned 0BSD `consumer_io` fixture. Each is a host layer: it does no
file I/O, never blocks, and spawns no thread.

- `hosts/libretro/` is a loadable libretro core that presents one complete video
  frame per `retro_run` and declares its geometry, frame rate and audio rate to
  the frontend. Its fixed contract, harness and evidence limit are in
  [hosts/libretro/README.md](hosts/libretro/README.md).
- `hosts/libfuturo/` is a fit-check adapter for the local/unpushed LibFuturo pin
  `f13f3a8`, presenting one fixed frame per `lf_advance`. It is not adoption and
  it has no stable ABI. Its contract, limits and evidence limit are in
  [hosts/libfuturo/README.md](hosts/libfuturo/README.md).

Every adapter result is E0 repeatability and integration evidence only. A
matching digest, a complete frame or a gate PASS does not establish accuracy,
compatibility or a support claim. The ledger gains no entry and the claim
inventory gains no row, because an E0 result cannot qualify an entry for
`supported` and an adapter result is host integration, not a named hardware
behaviour. That omission is deliberate.
```

Also add one `hosts/` bullet to `## Where things are` and extend the existing
`docs/integration/` bullet (`README.md:164`) to name the report.

### 0b. The report skeleton (sections fixed by CONTEXT)
```markdown
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# v1.5 integration report

## Scope and evidence label
## What E0 means here
## Adapter summary
## libretro core
### Gate and artifacts
### Evidence
### Limits
### Owner gates
## LibFuturo fit-check adapter
### Gate and artifacts
### Evidence
### Limits
### Owner gates
## Milestone owner gates
## Measured gate-cost snapshot
## Rights and dependency audit snapshot
## Linked records
```

Every `### Evidence` table carries four columns; the last two are the CONTEXT
requirement:

```markdown
| Observation | Tier | Result | Does not prove |
|---|---|---|---|
| `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only` | E0 | the stage printed its ok marker | accuracy, compatibility or support |
```

Do not write a bare `PASS` row; quote the marker or describe the observation.

### 1. The new docs-check report rule (verified against scratch roots)
Add after the LFM block and before `sort -u "$viol0" > "$viol"`
(`scripts/docs-check:354`). The tag is on the one shell line so the selftest can
delete it safely.

```sh
# v1.5 integration report (plan 16): E0-only prose and no withheld claim word.
# Skipped when ROOT has no report, so every docs mini-root keeps passing.
rpt_rel=docs/integration/v1.5-integration-report.md
if [ -f "$root/$rpt_rel" ]; then awk -v re="$claim_re" -v rel="$rpt_rel" 'tolower($0) ~ re { printf "%s\tDOCS_REPORT_CLAIM_WORD\t%d\t%s\n", rel, NR, "a withheld claim word" }' "$root/$rpt_rel" >> "$viol0"; fi # rule-report-claim
```

Add the code to the header list (`scripts/docs-check:8-32`), one rule each:
`DOCS_REPORT_CLAIM_WORD  ROOT/docs/integration/v1.5-integration-report.md contains a withheld claim word (same expression and boundaries as DOCS_CLAIM_WORD; no quoted allowance).`

Verified this session:
- report with `The adapters are compatible with the frontend.` →
  `--expect DOCS_REPORT_CLAIM_WORD` prints `EXPECT_OK` (exit 0).
- report with only E0 prose → `STATUS docs ok` (exit 0).
- report absent → `STATUS docs ok` (exit 0).
- deleting the tagged line → the copy still parses and the `--expect` run exits 1
  with `EXPECT_MISMATCH wanted 'DOCS_REPORT_CLAIM_WORD' got '<none>'`.

### 2. The negative and positive controls
`tests/docs/report-claim-word/` (negative):
- `README.md`, `AGENTS.md`, `scripts/check` — the standard mini-root triple
  (`tests/docs/claim-word/` is the template; the stub `scripts/check` holds the
  `# usage:` line).
- `docs/integration/v1.5-integration-report.md` — a short report with one
  withheld word (e.g. `The adapters are compatible with the frontend.`).
- `EXPECT` — one line: `DOCS_REPORT_CLAIM_WORD`.

`tests/docs/ok-report/` (positive):
- the same triple plus a report whose only claim sentence is
  `Every result is E0 repeatability and integration evidence only. It does not
  state accuracy, compatibility, or a support claim.` (verified clean against
  `claim_re`).

No `scripts/check` edit is needed: `stage_docs_claims_negatives` already globs
`tests/docs` (`scripts/check:2117`).

### 3. The selftest case
Add one pair to the `mutation-docs-claim-word` loop
(`scripts/check:4668`):

```sh
for cw_pair in claim-word:DOCS_CLAIM_WORD:rule-claim-word claim-word-quoted:DOCS_CLAIM_WORD:rule-claim-word report-claim-word:DOCS_REPORT_CLAIM_WORD:rule-report-claim supported-list:DOCS_SUPPORTED_LIST:rule-supported-list supported-meaning:DOCS_SUPPORTED_MEANING:rule-supported-meaning; do
```

The loop derives `cw_root="tests/docs/$cw_case"`, so the case name must equal the
directory name.

### 4. The notice helper (libretro), verified against four mutations
Define a top-level function beside `libfuturo_readme_ok`
(`scripts/check:2988`). It returns 2 on any failure, matching the existing
body-hash error class.

```sh
# libretro_notice_ok FILE: the vendored libretro.h keeps its PROV-0001 marker,
# the upstream body hash, and the MIT grant. A missing file or any drift is a
# harness error (2), never a pass.
libretro_notice_ok() {
  lr_n=$1
  [ -f "$lr_n" ] || { echo "HARNESS_ERROR $lr_n is missing"; return 2; }
  [ "$(sed -n '1p' "$lr_n")" = "/* Provenance: PROV-0001 */" ] || { echo "HARNESS_ERROR $lr_n does not start with the PROV-0001 marker"; return 2; }
  if command -v sha256sum > /dev/null 2>&1; then
    lr_b=$(tail -n +2 "$lr_n" | sha256sum | awk '{ print $1 }')
  else
    lr_b=$(tail -n +2 "$lr_n" | shasum -a 256 | awk '{ print $1 }')
  fi
  [ "$lr_b" = "469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da" ] || { echo "HARNESS_ERROR the vendored libretro.h body hash does not match PROV-0001"; return 2; }
  grep -Fq 'Permission is hereby granted, free of charge,' "$lr_n" || { echo "HARNESS_ERROR $lr_n lacks the MIT grant sentence"; return 2; }
  grep -Fq 'Copyright (C) 2010-2024 The RetroArch team' "$lr_n" || { echo "HARNESS_ERROR $lr_n lacks the upstream copyright line"; return 2; }
  return 0
}
```

Call it in `stage_libretro` after the artifact checks and before the harness run
(`scripts/check:2806`): `libretro_notice_ok hosts/libretro/libretro.h || return 2`.

For `stage_libfuturo`, move the existing marker + body-hash checks
(`scripts/check:3045-3057`) into `libfuturo_notice_ok` and add the two missing
lines:

```sh
  [ "$(sed -n '2p' "$lf_n")" = "/* SPDX-License-Identifier: Apache-2.0 */" ] || { echo "HARNESS_ERROR $lf_n does not carry the Apache-2.0 SPDX line"; return 2; }
  grep -Fqx '/* libfuturo.h - pinned LibFuturo source API, local/unpushed pin f13f3a8 (include/libfuturo/libfuturo.h); Apache-2.0 licence and hashes: see PROVENANCE.md (PROV-0002). */' "$lf_n" || { echo "HARNESS_ERROR $lf_n does not carry the PROV-0002 pin pointer"; return 2; }
```

Verified this session against `hosts/libretro/libretro.h`: baseline passes; a
removed marker line, a changed marker id, one body byte changed, and a removed
grant line are each rejected. Because any body edit changes the hash, the hash
assertion is the load-bearing drift detector; the marker/grant assertions give a
typed reason and state *why* the hash is pinned.

### 5. The notice controls in the negatives stages
In `stage_libretro_negatives`, after the eight existing controls
(`scripts/check:2921`), copy the real header to scratch, assert the baseline
passes, then mutate and require exit 2:

```sh
  cp hosts/libretro/libretro.h "$lr_neg/notice.h"
  if ! libretro_notice_ok "$lr_neg/notice.h" > "$lr_neg/notice-ok.out" 2>&1; then
    cat "$lr_neg/notice-ok.out"; lr_bad=1; echo "CONTROL BROKEN libretro-notice-baseline"
  fi
  tail -n +2 hosts/libretro/libretro.h > "$lr_neg/notice-no-marker.h"
  if libretro_notice_ok "$lr_neg/notice-no-marker.h" > /dev/null 2>&1; then lr_bad=1; echo "CONTROL BROKEN libretro-notice-marker"; fi
  awk 'NR==15 { sub(/free of charge/, "free of charGe") } { print }' hosts/libretro/libretro.h > "$lr_neg/notice-body.h"
  if libretro_notice_ok "$lr_neg/notice-body.h" > /dev/null 2>&1; then lr_bad=1; echo "CONTROL BROKEN libretro-notice-hash"; fi
```

Mirror the pattern in `stage_libfuturo_negatives` with an SPDX-line mutation and
a pin-pointer mutation. Update the two summary lines:
`LIBRETRO_NEG_RESULT ok controls=12 evidence=E0-repeatability-only` and
`LIBFUTURO_NEG_RESULT ok controls=14 evidence=E0-repeatability-only` (if four
controls per header are added). If two per header are preferred, the counts are
9 and 11; the choice is inside CONTEXT's discretion.

### 6. The scoped GPL audit (run this session)
```sh
git grep -n -E 'GPL|General Public License|AGPL|LGPL' -- src include hosts consumer api packaging
```
Result: no output, exit status 1 (no match). The out-of-scope hits named in the
report are: `.planning/` (44 files), `.claude/CLAUDE.md`,
`docs/claim-inventory/pce-hucard-2btn-r1.md`,
`docs/decisions/0004-licence-visibility.md`, `0005-fixture-rights.md`,
`0007-copied-code-provenance.md`, `fixtures/lib/TOOLS.md`,
`ledger/entries/LED-TOOL-0001.toml`, `scripts/decision-check`,
`scripts/xasm-check`, and `tests/provenance/gpl-spdx/PROVENANCE.md` (the
rejection control). State the residual risk: the register is the only admission
path and a text scan cannot prove no unmarked copying.

### 7. The dependency inspection (run this session)
```sh
nm -u build/gate/libduospool.a | awk '{print $NF}' | grep -v ':$' | sed 's/^_//' | sort -u | grep -v '^ds_'
# __chkstk_darwin __stack_chk_fail __stack_chk_guard bzero memcpy memset
otool -L build/gate/hosts/libretro/duospool_libretro.dylib
# /usr/lib/libSystem.B.dylib only
otool -L build/gate/hosts/libfuturo/libfuturo_fitcheck
# /usr/lib/libSystem.B.dylib only
```
Every non-`ds_` undefined symbol in the archive is on
`scripts/core-boundary.allow` (verified by `comm`). The module's undefined
symbols are libc allocator/string/memory and the stack protector; the decisive
dependency list is `otool -L`. On Linux the equivalent is `ldd`. Cite the
automated proofs as `core-boundary` (`SCANNED sources=20 objects=21 api=1`,
`STATUS core-boundary ok`) and `public-api` (`API_UNDEF`,
`scripts/public-api-check:24,300-307`).

### 8. The measurement of record
```sh
sh scripts/check --timing
awk -F'\t' '{s+=$3} END {print "stages="NR, "sum_s="s}' build/gate/results.tsv
awk -F'\t' '$1 ~ /^(libretro|libretro-negatives|libfuturo|libfuturo-negatives)$/ {print}' build/gate/results.tsv
```
The current (pre-phase) file reads 74 stages and 643 s, with `libretro` 3 s,
`libretro-negatives` 3 s, `libfuturo` 3 s, `libfuturo-negatives` 4 s. Re-measure;
do not copy these.

### 9. The `docs/ci-timings.md` section shape
Append after the Phase 11 section (end of file, `docs/ci-timings.md:1712`),
following `## Phase 6 close-out (plan 06-10; local runs, not CI runs)` (`:1633`)
and `## Phase 11 plan 11-06 timing (local, not CI)` (`:1696`):

```markdown
## Phase 16 v1.5 adapter stages (local, not CI)

CI for Phase 16: unverified. No push is authorised, so no Phase 16 commit has run
on a GitHub runner, no hosted run includes the libretro or libfuturo stages, and
this section makes no CI claim and no projection. Every reading is E0.

Measured on <date> on the owner's development machine (<machine>, macOS <ver>,
<awk>, <cc>) at commit <sha>, warm tree (`build/` present), with
`sh scripts/check --timing`. Load average <1/5/15> at the start. Whole seconds
from the gate's own clock, so 0 means under a second.

| Stage | Seconds | Note |
|-------|---------|------|
| `libretro` | N | ... |
| `libretro-negatives` | N | ... |
| `libfuturo` | N | ... |
| `libfuturo-negatives` | N | ... |
| the four | N | of the gate's N summed stage seconds |

The notice assertions added in Phase 16 cost 0 s at whole-second resolution:
they hash a 384 KB and a 16 KB header and run a few fixed-string greps. No cache,
dependency or CI job is justified by these readings.
```

State explicitly that `native-host` is macOS-only and is not a CI cost, and do
not mix the phase-summary 2/4/3/5 readings into this run.

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Prose-only support claims | Claim words gate-scanned; the README may quote them only on a `Withheld claim words:` policy line | Phase 3 (plan 03-33) | A docs edit is a gate event, not just a review event. |
| Copied files without provenance | A register plus line-start markers, scanned tree-wide | Phase 1 (D-26) | Every copy has an admission path; an unmarked copy is a violation. |
| Ad-hoc hash checks | Fixed body-hash pins in the stages that use the file | Phase 14/15 | A tampered vendored header fails the stage before it runs. |
| CI timing as a claim | Local readings labelled "local, not CI"; CI rows only from a real run id | Phase 6/11 | No projection is invented from a local number. |
| Evidence labels as adjectives | A closed tier list with structural enforcement (`ledger-check`) | Decision 0008 (2026-12-01) | E0 never counts toward `supported`. |

**Deprecated/outdated:**
- Quoting `native-host` as a CI cost: it is macOS-only and records `SKIP` on a
  non-Darwin host.
- Treating `PROVENANCE.md` as hash-verified: `provenance-check` enforces
  structure, not the hash values; the stages do.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | GitHub heading anchor slugs (if the report links `#fixed-frontend-contract`, `#no-stable-abi-localunpushed-pin`, etc.) resolve as expected. | Summary / report links | A dead anchor; no gate checks links, so the cost is cosmetic. Prefer plain file links if unsure. |
| A2 | No "responsive-separator/box-drawing" gate rule exists in this repository. | Pitfall 10 | Wasted effort satisfying a non-rule; the search commands are recorded so it can be re-checked. |
| A3 | The four adapter stages stay in the 3-4 s range on re-measure. | Section 9 | The `docs/ci-timings.md` table is wrong; it is a record, not a gate, so the fix is a re-measure. |
| A4 | The report should cite `PROVENANCE.md` for the 64-hex hash values rather than copy them a third time. | Open Question 2 | If the planner copies them, drift risk rises; no gate catches it. |
| A5 | A claim-word scan alone does not satisfy CONTEXT's "so the E0-only label is gate-checked"; a presence rule is added. | Open Question 1 | Resolved: `DOCS_REPORT_E0_LABEL` checks the `Tier`/`Does not prove` header and an `| E0 |` row, with a negative control (plan 16-01 Task 2). |

**If this table is empty:** not applicable.

## Open Questions (RESOLVED)

1. **Does the report need a positive E0-label assertion in addition to the claim-word scan?**
   - What we know: CONTEXT says the report is added to the withheld-claim scan
     "so the E0-only label is gate-checked rather than prose only". A claim-word
     scan proves the *absence* of accuracy words; it does not prove the presence
     of `Tier = E0` or a `Does not prove` cell.
   - What's unclear: whether the planner should add a second rule
     (`grep -Fq 'E0'` and `grep -Fq 'Does not prove'`, with a `report-no-e0`
     control) or keep the single rule and rely on review.
   - Recommendation: add the cheap presence rule if the phase wants the stated
     intent to be literally true; it is one fixed-string check and one control.
     Otherwise, say plainly in the report that the gate checks claim words, not
     the table shape.
   - **Resolution:** adopted the presence rule — plan 16-01 Task 2 adds a
     `# rule-report-e0` one-line rule to `scripts/docs-check` (a `Tier` header,
     at least one `| E0 |` cell, and a `Does not prove` cell) with the
     `tests/docs/report-no-e0` negative control and a
     `report-no-e0:DOCS_REPORT_E0_LABEL:rule-report-e0` selftest pair, so
     CONTEXT's "the E0-only label is gate-checked" is literally true.

2. **Do the report's rights facts repeat the 64-hex hashes, or cite `PROVENANCE.md`?**
   - What we know: the Integration Report decision says the report "does not
     restate … SHA-256 values"; the Rights decision says "Record the exact facts:
     libretro file and body hashes and sizes".
   - What's unclear: whether the rights section is an exception.
   - Recommendation: record the sizes (384355 / 384327 / 16505 / 16264 bytes) and
     the notice line positions as literals, and cite `PROVENANCE.md` plus the
     stage assertion for the hash values. This satisfies "record the facts"
     without a third copy of the hex.
   - **Resolution:** record the sizes and notice line positions as literals and
     cite `PROVENANCE.md` plus the stage assertion for the hash values
     (plan 16-01 Task 1).

3. **Notice assertion exit class and control count.**
   - What we know: the existing body-hash mismatch returns 2
     (`scripts/check:3050-3053`); `run_controls` treats 2 as a harness error.
   - What's unclear: whether a tampered vendored file is a FAIL (1) or a
     HARNESS_ERROR (2).
   - Recommendation: 2, matching the existing check; the negatives call the
     helper directly (not through `run_controls`) and require 2.
   - **Resolution:** exit 2 for a missing or tampered file; the negatives call
     the helper directly and require 2 (plan 16-03).

4. **Two or four notice controls?**
   - What we know: the hash assertion subsumes any body edit; the marker/SPDX/pin
     assertions are semantic.
   - Recommendation: two per header (one notice-line mutation, one body-byte
     mutation) keeps the controls count small and proves both classes.
   - **Resolution:** two controls per header, one notice-line mutation and one
     body-byte mutation; the summary counts become `controls=10` and
     `controls=12` (plan 16-03).

5. **Report row grouping.**
   - Claude's discretion: group by gate stage (four rows) or by observation
     (contract, frames, audio, input, reset, refusals, limits). Either is
     acceptable if every row carries `Tier = E0` and `Does not prove`.
   - **Resolution:** group by observation; every row carries `Tier = E0` and a
     `Does not prove` cell (plan 16-01 Task 1).

6. **Should the README section mention `is_experimental`/`single_purpose`?**
   - The `.info` carries both as `"true"`
     (`hosts/libretro/duospool_libretro.info:19-20`). It is a strong non-claim
     signal; optional.
   - **Resolution:** the README section does not mention
     `is_experimental`/`single_purpose`; it states the shared E0 limit and links
     the adapter READMEs (plan 16-02).

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| POSIX `sh` | gate | ✓ | `/bin/sh` | — |
| `awk` | docs-check, probes | ✓ | BWK 20200816 | gawk/mawk are the CI dialects |
| `git` | GPL audit, history facts | ✓ | 2.41.0 | — |
| `sha256sum` / `shasum` | header pins | ✓ | both present | either one |
| `nm` | archive inspection | ✓ | llvm-nm | GNU nm on Linux |
| `otool` | module link surface | ✓ | `/usr/bin/otool` | `ldd` on Linux (absent here) |
| `ldd` | Linux link surface | ✗ | — | `otool -L` on this host; `ldd` in a Linux container |
| `cmake`, `ninja`, `cc`, `pkgconf`, `ca65`, `ld65` | gate build/fixtures | ✓ | 4.4.3, 1.13.2, clang 21.0.0, 3.0.9, cc65 2.19 | `preflight` fails closed by name |

**Missing dependencies with no fallback:** none for this phase.
**Missing dependencies with fallback:** `ldd` (Linux only) — use `otool -L` here
and `ldd` only if a Linux container is used.

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | The project gate: POSIX-sh checkers run by `sh scripts/check` (no pytest/Jest) |
| Config file | none — the stage list is `scripts/check:6164-6237` |
| Quick run command | `sh scripts/docs-check` plus the focused `sh scripts/check --stage <name>` for each touched stage |
| Full suite command | `sh scripts/check` (74 stages; ~643 s warm on this host) |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| EVID-05 | The report exists and holds no withheld claim word | unit (checker) | `sh scripts/docs-check` (prints `INTG rows=11 …` / `STATUS docs ok`) | ❌ Wave 0 (report + rule) |
| EVID-05 | The report rule can fail | negative control | `sh scripts/docs-check --root tests/docs/report-claim-word --expect DOCS_REPORT_CLAIM_WORD` | ❌ Wave 0 |
| EVID-05 | The rule is what turns the control red | selftest | `sh scripts/check --selftest mutation-docs-claim-word` | ❌ Wave 0 (case added) |
| DOC-02 | README section passes every README rule | unit (checker) | `sh scripts/docs-check` | ✅ (verified with the proposed text in a scratch root) |
| DOC-02 | The README rules still have controls | negative controls | `sh scripts/check --stage docs-claims-negatives` | ✅ |
| RIGHTS-03 | libretro notice + body hash hold | stage | `sh scripts/check --stage libretro` | ✅ (assertion ❌ Wave 0) |
| RIGHTS-03 | libfuturo marker/SPDX/pin + body hash hold | stage | `sh scripts/check --stage libfuturo` | ✅ (two lines ❌ Wave 0) |
| RIGHTS-03 | Each notice assertion can fail | negative controls | `sh scripts/check --stage libretro-negatives` and `--stage libfuturo-negatives` | ❌ Wave 0 |
| RIGHTS-03 | No GPL string in the product tree | one-off audit | `git grep -n -E 'GPL|General Public License|AGPL|LGPL' -- src include hosts consumer api packaging` (exit 1, no output) | ✅ (run this session) |
| RIGHTS-03 | Only the owned 0BSD fixture is used | stage | `sh scripts/check --stage licences` (fixtures 0BSD) and `--stage rights-tree` | ✅ |
| BUILD-01 | No third-party symbol reaches the core | stage | `sh scripts/check --stage core-boundary` and `--stage public-api` | ✅ |
| BUILD-01 | Link surface is the C library only | one-off inspection | the `nm -u`/`otool -L` commands in Code Example 7 | ✅ (run this session) |
| BUILD-01 | No new workflow job | stage | `sh scripts/check --stage workflow` (`WORKFLOWS 2`, `STATUS workflow ok`) | ✅ |
| BUILD-01 | Cost is measured and recorded | manual measurement | `sh scripts/check --timing` + `awk` on `build/gate/results.tsv` | ❌ Wave 0 (docs section) |

### Sampling Rate
- **Per task commit:** `sh scripts/docs-check` plus the focused `--stage` for each
  stage the task edits (e.g. `sh scripts/check --stage libretro`).
- **Per wave merge:** all touched stages, then `sh scripts/check --stage docs-claims-negatives`
  and the two adapter-negatives stages.
- **Phase gate:** full `sh scripts/check` green before `/gsd-verify-work`.

### Wave 0 Gaps
- [ ] `tests/docs/report-claim-word/{README.md,AGENTS.md,scripts/check,EXPECT,docs/integration/v1.5-integration-report.md}` — covers the EVID-05 negative control.
- [ ] `tests/docs/ok-report/{README.md,AGENTS.md,scripts/check,docs/integration/v1.5-integration-report.md}` — covers the positive sample.
- [ ] The `report-claim-word:…:rule-report-claim` selftest pair in `scripts/check:4668`.
- [ ] `libretro_notice_ok` / `libfuturo_notice_ok` and their controls in the two negatives stages.
- [ ] `docs/integration/v1.5-integration-report.md` and the `docs/ci-timings.md` section.
- [ ] Framework install: none — the gate is already present.

## Security Domain

`security_enforcement` is `true` in `.planning/config.json`.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | — |
| V3 Session Management | no | — |
| V4 Access Control | no | — |
| V5 Input Validation | yes | `scripts/docs-check` treats file content as data; every rule is a fixed regex/literal; a missing file is a typed harness error or an explicit skip, never a silent pass. |
| V6 Cryptography | yes (integrity only) | SHA-256 of the vendored headers through the host tool; never hand-rolled. |
| V7 Error Handling and Logging | yes | The gate's exit classes: 0 pass, 1 violation, 2 harness error; a silent exit 0 is refused (`checker()`, `scripts/check:35-43`). |
| V1, V8–V14 | no | No auth, session, or data-protection surface is touched. |

### Known Threat Patterns for this stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Tampered vendored header silently changes the ABI/notice | Tampering | Body-hash + marker/SPDX/pin assertions in the stage; negative controls prove they fail. |
| A support/accuracy word slips into a durable doc | Repudiation / elevation of claim | The single `claim_re` scan on README, the report, the LFM record, and the libfuturo README. |
| A new rule fails open on a missing file | Elevation of privilege (silent pass) | `[ -f … ]` skip is deliberate for optional records; the negative control proves the rule fires when the file exists; `run_controls --require-negative` refuses an empty control set. |
| A docs edit removes a required README line or tool name | Denial of evidence | `DOC_NO_GATE_README`, `DOCS_TOOL_MISSING`, `DOCS_PROFILE_SUPPORT` fixed strings. |
| A new recurring CI job is added quietly | Resource exhaustion / evidence drift | `workflow-check` `WF_AGGREGATOR` / `WF_NO_GATE_STEP`; the phase changes no workflow file. |
| A provenance marker with an unknown id in the report | Tampering | `provenance-check`'s tree-wide marker scan; write ids in backticks. |

## Sources

### Primary (HIGH confidence)
- `scripts/docs-check` (lines 8-32 code list; 72 `addv`; 79-97 README required line/flags; 100-125 tool names; 131 `claim_re`; 132-145 README claim scan; 147-177 supported list; 179-231 profile support; 233-352 LFM; 354 sort; 356-366 `--expect`) — read verbatim this session.
- `scripts/check` (35-43 `checker`; 73-178 `run_controls`; 392-404 provenance/licence stages; 708-710 rights; 1378-1380 core-boundary; 2068-2070 workflow; 2109-2117 docs stages; 2788-2856 `stage_libretro`; 2863-2980 `stage_libretro_negatives`; 2988-3028 `libfuturo_readme_ok`; 3034-3090 `stage_libfuturo`; 3100-3223 `stage_libfuturo_negatives`; 4665-4691 docs selftest; 6090-6122 `run_stage`; 6160-6162 results truncation; 6164-6237 `run_stage` list; 6246-6247 stage inventory).
- `scripts/licence-check` (31-37 pins; 108-118 `spdx_scan`; 137-148 directory list and fixtures).
- `scripts/provenance-check` (57-59 marker regex; 126-159 scan and pruning).
- `scripts/public-api-check` (22-24, 300-307 `API_UNDEF`).
- `scripts/workflow-check` (25-31 codes) and `scripts/lib/workflow-rules.awk` (174-181, 426-429 aggregator rules).
- `PROVENANCE.md` (17-31 PROV-0001; 33-47 PROV-0002).
- `ledger/SCHEMA.md:24` (status values) and `:43-49` (supported rules).
- `docs/decisions/0008-evidence-tier-policy.md:30-32` ("E0 proves repeatability only and never counts toward `supported`").
- `README.md` (9-11 Status; 60-63 Supported entries; 76-80 withheld lines; 82-86 Local gate; 110 Native macOS; 159-166 Where things are).
- `hosts/libretro/libretro.h:1,13,15`; `hosts/libfuturo/libfuturo.h:1-3`; `fixtures/manifest/consumer_io.toml:12-16`.
- `docs/ci-timings.md:1633-1712` (Phase 6 and Phase 11 "local, not CI" shapes).
- `.github/workflows/gate.yml` (unchanged at `4f5ab92`, 2026-11-14).

### Secondary (MEDIUM confidence)
- Executed probes this session: the report rule against scratch roots (negative,
  positive, absent, deleted-tag); the libretro notice helper against four
  mutations; the real README with the proposed section in a scratch root
  (`STATUS docs ok`); the scoped GPL grep (exit 1); `nm -u`/`otool -L`; the
  claim-regex word table.

### Tertiary (LOW confidence)
- GitHub anchor slugs (A1) — not verified this session; no gate checks links.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no new dependency; every tool is already in `preflight`.
- Architecture: HIGH — the checker/stage/control structure is read from source and the key designs were probed.
- Pitfalls: HIGH for the gate mechanics; MEDIUM for the prose-shape judgments.
- Exact facts (hashes, sizes, line positions, commands): HIGH — read or run this session.

**Research date:** 2026-12-10
**Valid until:** 2026-12-24 (the gate changes every phase; re-read `scripts/check` and `scripts/docs-check` before planning).
