# Phase 9: Profile Inventory and Support Verification - Research

**Researched:** 2026-12-03
**Domain:** Ledger-derived documentation and POSIX shell/AWK verification
**Confidence:** HIGH

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

The following decisions are copied verbatim from `.planning/phases/09-profile-inventory-and-support-verification/09-CONTEXT.md`.

### Inventory source and presentation
- **D-01:** Keep `ledger/entries/*.toml` as the source of truth. Add a checked-in Markdown inventory for `pce-hucard-2btn@r1`, generated deterministically from every entry whose `profile` is `pce-hucard-2btn`; resolve the profile to the existing frozen `profiles/pce-hucard-2btn/r1.toml`.
- **D-02:** Include each claim ID exactly once, its exact ledger statement, the ledger's actual status (including `deferred`), all recorded evidence tiers and references, and local source/fixture links where they exist. If evidence is empty or a limitation remains, show the explicit ledger disagreement/assumption or unresolved reason. Do not paraphrase a broader claim into a narrower supported statement, infer support from the presence of evidence, or treat E0/E4 as qualifying support.
- **D-03:** State clearly that the ledger's `profile` field contains the profile ID, not a revision. The inventory is the current r1 view; it must not imply that the ledger itself binds an entry to a revision. Future revision-specific claims require a separately designed mapping.
- **D-04:** Preserve statuses as they are today: 15 supported, 55 assumed, 3 open, and 2 deferred across 75 profile-bound entries. Recompute the inventory from current ledger data instead of hard-coding these counts as a second source of truth.

### Inventory checker and local gate
- **D-05:** Add one focused profile-inventory command that can render/update the Markdown view and check it for drift. Prefer the existing POSIX shell/AWK parsing patterns and avoid dependencies. Keep its scope separate from `scripts/inventory-check` (required conformance cases and pins) and `scripts/docs-check` (README policy and supported-ID list).
- **D-06:** Wire the check and an omission/stale-row negative control into `sh scripts/check`. The negative control must demonstrate that a missing claim row or field makes the check fail with its intended code. Do not add a new conformance ROM or diagnostic case unless the final plan shows that one is required to prove an invariant.
- **D-07:** Measure the focused stage and the full gate before and after the new stage on the same local environment. Record the incremental cost and its measurement limits. Keep CI on the existing gate; add no job unless the evidence identifies a distinct recurring failure that warrants its maintenance and runner cost.

### README and support boundary
- **D-08:** Keep README support prose concise, name the exact `pce-hucard-2btn@r1` profile, link to the exhaustive inventory, and retain the ledger-matched supported-ID list enforced by `scripts/docs-check`.
- **D-09:** Define `supported` as the bounded documentary or diagnostic evidence actually recorded, not hardware qualification. State that E0 establishes repeatability only and E4 is differential triage only; neither alone qualifies support. Keep assumed, open, and deferred claims visible through the inventory, and state that physical hardware accuracy and broad game compatibility are not claimed.
- **D-10:** Compare the existing r1 revision and all selected/open fields with `docs/decisions/0002-first-profile.md` and the milestone's starting profile record. Report the result without changing the frozen profile.

### Rights, verification, and scope
- **D-11:** Use existing project records and checks only. Do not fetch manuals, include manual scans, add ROMs/firmware/saves, alter ledger evidence, or imply that links or hashes establish rights or hardware truth.
- **D-12:** Automate inventory coverage, README/ledger consistency, negative controls, profile comparison, and the final gate. No human UAT is needed; no user/authority decision is currently open.

### Adversarial challenge
- A generated inventory proves that its view matches the ledger; it does not prove each ledger claim is true. Preserve the existing Phase 7 source review, Phase 8 bounded evidence, and each ledger limit as the truth evidence.
- Avoid separate generator and validator implementations: use one focused command with explicit render and check modes, so those paths cannot drift.
- Because `profile = "pce-hucard-2btn"` does not identify a revision, bind this output to the existing r1 file and label the mapping honestly. Do not solve future revision membership in this phase.
- Preserve `deferred` as a distinct ledger status; do not normalize it to `assumed` or `open` to fit a shorter table.

### the agent's Discretion

No discretion section is recorded in CONTEXT.md.

### Deferred Ideas (OUT OF SCOPE)

- Changing any r1 profile value, ledger status, or claim wording.
- Assigning ledger claims to future profile revisions or changing the ledger schema to carry revision IDs.
- Hardware captures, physical qualification, broad game compatibility, expansions, or new system profiles.
- A new CI job, third-party parser/dependency, or separate test ROM.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research support |
|----|-------------|------------------|
| INV-01 | A maintainer can inspect a profile-bound inventory of every claim ledger entry associated with `pce-hucard-2btn@r1`, including each claim ID, narrow wording, supported/assumed/open status, evidence tier, and linked source/fixture or explicit unresolved reason. E0 repeatability and E4 emulator differential evidence never appear as sufficient support. | The ledger schema, strict TOML reader, existing qualifying-evidence policy, and current profile-ID/revision boundary define the inventory inputs and limits. `[VERIFIED: .planning/REQUIREMENTS-v1.1.md:18-22; ledger/SCHEMA.md:21-26, 39-49]` |
| DOC-01 | Project support language and the profile inventory agree with the claim ledger, name the applicable profile and evidence limits, and make no unqualified hardware-accuracy or broad game-compatibility claim. | Existing `docs-check` already enforces the supported ID list and narrow documentary meaning; its scope needs to remain bounded while the README adds the profile identity, inventory link, and evidence limits. `[VERIFIED: .planning/REQUIREMENTS-v1.1.md:57-59; scripts/docs-check:145-174]` |
| GATE-01 | Any new checker or required diagnostic case runs through the existing fail-closed `sh scripts/check` path and has a negative control. Its incremental gate cost is measured; v1.1 does not add a CI job unless it detects a distinct recurring failure that justifies the cost. | `scripts/check` has fail-closed checker markers, mini-root controls, an all-stages-run invariant, and is already invoked by the existing gawk/mawk CI jobs. `[VERIFIED: .planning/REQUIREMENTS-v1.1.md:53-56; scripts/check:30-41, 60-71, 1509-1543, 5050-5080; .github/workflows/gate.yml:14-16, 77, 136]` |
</phase_requirements>

## Summary

Use the ledger as canonical data and build one deterministic, checked-in Markdown view for the current profile mapping. The existing `toml-subset.awk` reader is the right parsing boundary: `ledger-rules.awk` validates entries and reports status, ID, origin, and profile, but does not expose the statement, all evidence references, source details, disagreement, assumption, or withheld limits that the inventory must render. The focused command can run the existing ledger check, consume the strict subset reader's full records, and implement both explicit write and drift-check modes without introducing a second TOML parser. `[VERIFIED: ledger/SCHEMA.md:6-8; scripts/ledger-check:73-98; scripts/lib/toml-subset.awk:4-11; scripts/lib/ledger-rules.awk:4-14, 89-98]`

Keep README concise and reuse the current supported-list rule. The README currently lists the supported entries but says “Every other claim is a labelled modelling assumption”; that statement does not fit the ledger's distinct `open` and `deferred` states. The ledger schema explicitly preserves both. Make the README name `pce-hucard-2btn@r1`, link to the exhaustive inventory, define the limited meaning of `supported`, and retain the supported-ID list. The inventory must show every original status and evidence tier without promoting claims or treating rendered consistency as evidence truth. `[VERIFIED: README.md:58-75; ledger/SCHEMA.md:23-26, 37-48; .planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md:5-29; .planning/phases/08-psg-diagnostic-eligibility/08-ELIGIBILITY.md:8-20, 70-74]`

Wire the new check and exact negative controls through the existing local gate. Measure a full-gate baseline and the post-change full gate on the same local environment; report the new stage's timing separately and note whole-second gate timing resolution. The existing CI already runs the full command with gawk and mawk, so another job would repeat current evidence without a distinct failure class. `[VERIFIED: scripts/check:6-16, 1509-1543, 1852-1863, 5063-5079; .github/workflows/gate.yml:14-16, 77, 136; docs/ci-timings.md:105-115]`

**Primary recommendation:** Implement one ledger-derived renderer/checker using the existing strict parser, add a focused gate stage and omission/field-drift negative controls, and keep the README support summary checked by `docs-check`.

## Architectural Responsibility Map

| Capability | Primary tier | Secondary tier | Rationale |
|------------|--------------|----------------|-----------|
| Canonical claim data | Repository data | — | Each claim's wording, status, profile ID, evidence, sources, disagreement, and limits live in `ledger/entries/*.toml`. The schema says the checker enforces structure, not truth. `[VERIFIED: ledger/SCHEMA.md:6-8, 19-35]` |
| Inventory rendering and drift detection | Local tooling | Checked-in documentation | A shell/AWK command reads repository data and writes or compares the derived Markdown view; it is not runtime emulator behavior. `[VERIFIED: scripts/ledger-check:73-98; scripts/check:30-41]` |
| README policy | Project documentation | Local tooling | README remains the concise support boundary; `docs-check` owns the supported-ID subset and its defined meaning. `[VERIFIED: scripts/docs-check:145-174]` |
| Gate and CI | Local verification | Existing CI | `scripts/check` owns stage registration and controls; the existing CI jobs run this same command under two awk implementations. `[VERIFIED: scripts/check:5063-5079; .github/workflows/gate.yml:14-16, 77, 136]` |

## Standard Stack

### Core

| Component | Version | Purpose | Why it fits |
|-----------|---------|---------|-------------|
| POSIX `/bin/sh` | System shell | Command modes, file/path checks, temporary-file lifecycle, and gate integration. | Existing checkers use this boundary; no new runtime or package is needed. `[VERIFIED: scripts/check:1, 17-25; scripts/ledger-check:1, 13-15]` |
| POSIX `awk` | System awk | Consume strict parser records, render deterministic output, and compare expected inventory invariants. | The existing TOML subset reader explicitly avoids awk dialect extensions. `[VERIFIED: scripts/lib/toml-subset.awk:4-11]` |
| `scripts/lib/toml-subset.awk` | Repository-owned | Parse the accepted ledger TOML subset into typed flat records with a terminal sentinel. | Reusing it avoids a second parser and preserves the format boundary already used by `ledger-check`. `[VERIFIED: scripts/lib/toml-subset.awk:4-11, 26-67; scripts/ledger-check:89-98]` |
| `sh scripts/check` | Repository gate | Run the new checker, controls, every other declared stage, and the full gate before commits. | It fails a silent checker and reports any declared stage that was not invoked. `[VERIFIED: scripts/check:6-16, 30-41, 5050-5080, 5110-5111]` |

### Supporting

| Existing component | Purpose | Scope |
|--------------------|---------|-------|
| `scripts/ledger-check` | Validate ledger schema and qualifying evidence rules before rendering. | Structure/policy only; it does not establish claim truth. `[VERIFIED: ledger/SCHEMA.md:6-8, 39-51]` |
| `scripts/docs-check` | Check the README supported-ID set against `status = "supported"` ledger entries and require the existing documentary-meaning wording. | Keep README policy here; do not turn it into the full inventory renderer. `[VERIFIED: scripts/docs-check:145-174]` |
| `run_controls` in `scripts/check` | Run passing mini-roots and exact-code negative controls. | New inventory tests should use this gate convention and fail closed on missing controls. `[VERIFIED: scripts/check:60-71, 1517-1543, 1859-1863]` |

### Alternatives Considered

| Instead of | Could use | Tradeoff |
|------------|-----------|----------|
| Focused profile inventory command | Extend `docs-check` to parse and render all ledger entries | `docs-check` already owns README wording and supported IDs; full claim/status/tier/evidence parsing would blur its policy boundary. The phase context selects a focused command. `[LOCKED: CONTEXT D-05]` |
| Focused profile inventory command | Extend `inventory-check` | `inventory-check` verifies required conformance cases, ledger test pins, and constants; its source explicitly says it does not judge test assertions. Profile evidence display is outside that purpose. `[VERIFIED: scripts/inventory-check:5-7, 9-27]` |
| Generated view | Hand-authored table or README duplication | Both duplicate 75 current entries and can drift from ledger wording/status. The generated view is selected by context and must remain only a view of the ledger. `[LOCKED: CONTEXT D-01, D-04]` |

**Installation:** None. Add no dependency or package manager step. `[LOCKED: CONTEXT D-05, Deferred Ideas]`

## Architecture Patterns

### Data flow

```mermaid
flowchart LR
  L[Claim ledger files] --> P[Existing strict TOML subset reader]
  P --> F[Filter profile ID and preserve full entry fields]
  F --> R[Focused render or drift-check command]
  R --> I[Checked-in profile inventory]
  I --> D[README inventory link]
  L --> C[Existing ledger and documentation checks]
  D --> C
  R --> G[Existing fail-closed scripts/check]
  C --> G
  G --> CI[Existing gawk and mawk CI gate jobs]
```

### Recommended project structure

| Location | Responsibility |
|----------|----------------|
| `ledger/entries/*.toml` | Canonical claim content. |
| `scripts/profile-inventory` and an AWK helper, if needed | Single render/check command; no separate generator and validator. Proposed names only. |
| `docs/claim-inventory/pce-hucard-2btn-r1.md` or another plan-selected docs path | Generated reviewable inventory; proposed path only. |
| `tests/gate/profile-inventory/` | Minimal valid and negative mini-roots for omitted-row and stale-field controls; proposed path only. |
| `scripts/check` | Register the new checker and control stage(s) so every run covers them. |

### Pattern: deterministic derived artifact

Render from sorted profile-filtered ledger entries, keep the ledger as the only editable source, and have check mode compare a fresh render with the committed artifact. The command should validate ledger structure before rendering, require parser sentinels, write through a task-owned temporary file, and leave the checked-in inventory untouched in check mode. This follows the existing checker's two-stage parse and dead-stage sentinel pattern. `[VERIFIED: scripts/ledger-check:73-98; scripts/lib/toml-subset.awk:4-11, 26-67]`

`ledger-rules.awk` does not export the full entry needed by the report: its documented records are `V`, `S`, `I`, `F`, and `PROFILE`. The renderer therefore needs to consume the existing stage-one typed records (or a deliberately shared export added without creating a new TOML parser), rather than trying to reconstruct statements/evidence from `ledger-check`'s normal output. `[VERIFIED: scripts/lib/ledger-rules.awk:4-14, 89-98]`

The source's exact shell/awk invocation pattern is:

```sh
awk -f "$here/lib/toml-subset.awk" "$f" > "$t1"
```

`[VERIFIED: scripts/ledger-check:89-98]`

### Anti-patterns to avoid

- Do not infer revision membership from `profile = "pce-hucard-2btn"`; the ledger schema says that field is a profile ID and only requires that a matching `profiles/<id>/rN.toml` exists. Label the document as the current r1 view and defer future revision mapping. `[VERIFIED: ledger/SCHEMA.md:21-24; LOCKED: CONTEXT D-03]`
- Do not map `deferred` to `assumed` or `open`. The schema's exact status list is: `open`, `assumed`, `supported`, `refuted`, `deferred` or `withdrawn`. `[VERIFIED: ledger/SCHEMA.md:23-26]`
- Do not make a `supported` decision from evidence tier presence. Ledger policy requires E1, E2, or E3; E0 and E4 never count, while other source and test rules still apply. `[VERIFIED: ledger/SCHEMA.md:39-49]`
- Do not call generated agreement or hashes proof that the claim text is true or rights-cleared. `[LOCKED: CONTEXT adversarial challenge, D-11; VERIFIED: ledger/SCHEMA.md:6-8]`
- Do not emit raw statement/source text as Markdown syntax or turn arbitrary ledger text into links. Escape table delimiters and restrict links to safe repository-relative paths that exist; keep manual labels and descriptions as text. This follows the need to render repository strings into a distinct Markdown syntax context. `[CITED: OWASP ASVS 5.0.0 V1 Encoding and Sanitization]`

## Don't Hand-Roll

| Problem | Don't build | Use instead | Why |
|---------|------------|-------------|-----|
| Parsing the accepted ledger format | A second ad hoc TOML parser | `scripts/lib/toml-subset.awk`, after `ledger-check` validation | It implements the project's restricted TOML grammar, type records, and `END` sentinel; duplicate parsers can disagree. `[VERIFIED: scripts/lib/toml-subset.awk:4-11, 26-67]` |
| README supported-list verification | A second comparison in the inventory renderer | Existing `docs-check` rule | It already compares exactly the README IDs with supported ledger entries. `[VERIFIED: scripts/docs-check:145-174]` |
| Gate orchestration | A new CI workflow or a second gate entry point | Existing `scripts/check` stage inventory and CI jobs | A new job has no distinct failure class in the selected scope. `[LOCKED: CONTEXT D-07; VERIFIED: .github/workflows/gate.yml:14-16, 77, 136]` |
| Profile decision or claim adjudication | Inferences from evidence counts, hashes, or generated rows | Existing ledger status, Phase 7 review, Phase 8 eligibility record, and profile decision | This phase exposes records; it does not settle their truth or alter statuses. `[LOCKED: CONTEXT D-02, D-09-D-11]` |

**Key insight:** The new checker can establish completeness and drift-free rendering. It cannot independently validate hardware behavior, source truth, or redistribution rights.

## Common Pitfalls

### 1. Dropped ledger fields or nondeterministic output

**What goes wrong:** One or more statuses, evidence references, unresolved limits, or rows disappear, or two check modes render different ordering.
**Why:** The ledger wrapper exports only a subset of fields, and status counts can change independently of a hard-coded inventory.
**How to avoid:** Consume typed stage-one records; sort deterministically; retain every status and every tier/reference; check coverage both directions; derive counts rather than hard-coding them. `[VERIFIED: scripts/lib/ledger-rules.awk:4-14; LOCKED: CONTEXT D-02, D-04]`
**Warning signs:** A row count is the only check, or the inventory omits empty evidence, `deferred`, or source limits.

### 2. Treating a profile ID as a revision

**What goes wrong:** The report implies all matching ledger rows were explicitly assigned to revision 1.
**Why:** Ledger `profile` is the ID `pce-hucard-2btn`, while revision resides in a separate profile record.
**How to avoid:** State that the inventory maps current profile-ID rows to `profiles/pce-hucard-2btn/r1.toml`; do not claim the ledger pins the revision. `[VERIFIED: ledger/SCHEMA.md:21-24; profiles/pce-hucard-2btn/r1.toml:7-9; LOCKED: CONTEXT D-03]`

### 3. Mistaking an inventory for support evidence

**What goes wrong:** A generated row, matching hash, or evidence tier label is presented as proof that a claim is true.
**Why:** The ledger checker enforces structure and evidence policy, not truth.
**How to avoid:** Keep Phase 7 source review, Phase 8 bounded model evidence, and each entry's limits as the factual basis. The Phase 8 PSG entry remains `assumed` while the profile divisor remains open. `[VERIFIED: ledger/SCHEMA.md:6-8; .planning/phases/08-psg-diagnostic-eligibility/08-ELIGIBILITY.md:70-74; profiles/pce-hucard-2btn/r1.toml:72-77]`

### 4. Losing README support boundaries

**What goes wrong:** README claims all non-supported entries are assumptions, omits the exact r1 scope, or weakens the current supported-ID check.
**Why:** README currently says “Every other claim is a labelled modelling assumption,” although open/deferred statuses also exist.
**How to avoid:** Keep the supported-ID paragraph in the exact form `docs-check` understands, explicitly distinguish `assumed`, `open`, and `deferred`, and name the evidence and compatibility limits. `[VERIFIED: README.md:58-75; ledger/SCHEMA.md:23-26; scripts/docs-check:145-174]`

### 5. Overbuilding a subsecond check or duplicating CI

**What goes wrong:** Timing noise is mistaken for meaningful gate cost, or another job repeats the same command.
**Why:** `docs/ci-timings.md` records whole-second stage timing, so a short new stage may display zero.
**How to avoid:** Capture focused stage elapsed time as well as the gate's timing, compare before/after full runs on the same host, and report resolution/load limits. Keep the existing CI matrix unless it exposes a distinct recurring failure. `[VERIFIED: docs/ci-timings.md:105-115; .github/workflows/gate.yml:14-16, 77, 136; LOCKED: CONTEXT D-07]`

## State of the Art

No framework or package is introduced. For this codebase-only task, the current approach is the project's existing POSIX shell/AWK gate and strict local data reader; no external technology migration is indicated. `[VERIFIED: scripts/lib/toml-subset.awk:4-11; LOCKED: CONTEXT D-05, Deferred Ideas]`

## Assumptions Log

| # | Claim | Section | Risk if wrong |
|---|-------|---------|---------------|
| — | No unverified implementation assumption is required for planning; command and file names listed as proposed are explicitly labelled proposals. | — | Planner should select concrete names and verify them against the final plan. |

## Open Questions

None requiring an owner decision. The specific renderer/checker filenames and inventory path are routine implementation choices. The ledger's future revision-membership ambiguity is explicitly deferred by D-03.

## Environment Availability

| Dependency | Required by | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| `/bin/sh` | Checker and gate | Yes (`/bin/sh`) | System | None needed. |
| `awk` | Strict parser and gate checks | Yes (`/usr/bin/awk`) | System implementation; CI additionally exercises gawk and mawk | Existing POSIX subset is the portability target. |
| `git`, `diff`, `mktemp` | Baseline/profile comparison, drift check, temporary output | Yes (`/opt/homebrew/bin/git`, `/usr/bin/diff`, `/usr/bin/mktemp`) | System tools | None needed. |

No external service, package install, ROM, firmware, manual scan, or additional runtime is required. `[VERIFIED: command -v checks on 2026-12-03; CONTEXT D-11]`

## Validation Architecture

### Test framework

| Property | Value |
|----------|-------|
| Framework | Repository shell/AWK gate; no separate unit-test framework for this task. `[VERIFIED: scripts/check:1-16]` |
| Config file | `scripts/check`; mini-root controls under `tests/docs/` and `tests/gate/inventory/`. `[VERIFIED: scripts/check:1517-1543, 1859-1863]` |
| Quick run | `sh scripts/check --stage <new-stage> --timing` after the plan chooses the stage name. `[VERIFIED: scripts/check:6-11]` |
| Full run | `sh scripts/check --timing` for before/after measurements; `sh scripts/check` before each commit. `[VERIFIED: AGENTS.md, Local gate]` |

### Phase requirements to validation

| Requirement | Behavior | Test type | Automated command | File exists? |
|-------------|----------|-----------|-------------------|--------------|
| INV-01 | Inventory has every profile-ID ledger row once and retains exact statement, status, tiers/references, local links, and unresolved reasons. | Checker + negative controls | New checker check mode and its gate stage; negative mini-root omits a row and mutates a required field. | No; phase work. |
| DOC-01 | README names `pce-hucard-2btn@r1`, links inventory, retains the ledger-supported IDs, and states evidence/claim limits. | Documentation checker + inventory checker | `sh scripts/check --stage docs-claims --timing` plus the profile inventory stage. | Existing supported-list check; new profile/link/policy assertions require implementation. |
| GATE-01 | New checker and negative controls run in the same fail-closed gate; cost is measured before/after. | Gate integration + timing | `sh scripts/check --timing`; no separate CI job. | Existing gate; new stage/control require implementation. |

### Sampling rate

- **Per task commit:** full `sh scripts/check`, as required by `AGENTS.md`.
- **During development:** focused new stage and the affected documentation stage for faster feedback; those narrow runs do not replace the full pre-commit gate.
- **Phase gate:** full `sh scripts/check` green, plus recorded inventory/profile comparisons and negative-control observations. No human UAT is needed.

### Wave 0 gaps

- None. The gate, strict TOML reader, README checker, control runner, and CI awk matrix already exist. The new stage, checker, inventory, and controls are phase deliverables, not infrastructure prerequisites.

## Security Domain

This is a local documentation/checker change with no authentication, session, access-control, cryptography, network service, or emulator-runtime surface. OWASP ASVS 5.0.0 is used only as a security lens: its V1 covers encoding/sanitization and its V2 covers validation/business logic. `[CITED: https://github.com/OWASP/ASVS/blob/master/5.0/en/0x10-V1-Encoding-and-Sanitization.md; https://github.com/OWASP/ASVS/blob/master/5.0/en/0x11-V2-Validation-and-Business-Logic.md]`

| ASVS area | Applies | Relevant control for this phase |
|------------|---------|---------------------------------|
| V1 Encoding and Sanitization | Yes, narrowly | Escape ledger strings for Markdown table/link contexts; do not interpret raw content as HTML, shell, or a link target. `[CITED: ASVS 5.0.0 V1]` |
| V2 Validation and Business Logic | Yes, narrowly | Validate expected ledger fields and supported reference shapes; restrict generated local links to existing repository-relative paths. `[CITED: ASVS 5.0.0 V2]` |
| Authentication, sessions, cryptography, web/API controls | No | No service, credentials, network transport, or secret storage is added. `[VERIFIED: phase scope in 09-CONTEXT.md domain]` |

### Known threat patterns

| Pattern | STRIDE | Mitigation |
|---------|--------|------------|
| Ledger punctuation changes generated Markdown structure or forges a link | Tampering | Escape output by Markdown context; allow only safe, existing, repository-relative link targets; add focused malformed-text controls if the generator supports them. |
| A data string is interpolated into shell syntax or a path escapes the repository | Tampering / elevation | Keep values in quoted data arguments, never `eval` or construct `sh -c`; validate path shape and existence before linking. |
| Parser failure or missing sentinel looks like an empty valid inventory | Tampering | Fail closed on nonzero parser status, empty output, or missing `END` sentinel. `[VERIFIED: scripts/lib/toml-subset.awk:6-11; scripts/ledger-check:89-98]` |

## Sources

### Primary project sources (HIGH confidence)

- `.planning/phases/09-profile-inventory-and-support-verification/09-CONTEXT.md` — locked inventory, gate, README, evidence, and scope decisions.
- `.planning/REQUIREMENTS-v1.1.md:18-22, 53-59` and `.planning/ROADMAP-v1.1.md:64-72` — INV-01, DOC-01, GATE-01 and Phase 9 success criteria.
- `ledger/SCHEMA.md:6-8, 19-49` — canonical ledger fields, statuses, profile-ID meaning, and qualifying evidence rules.
- `scripts/lib/toml-subset.awk:4-11, 26-67`, `scripts/lib/ledger-rules.awk:4-14, 89-98`, and `scripts/ledger-check:73-98` — parser and validation output boundaries.
- `scripts/docs-check:145-174`, `scripts/inventory-check:5-30`, and `scripts/check:30-41, 60-71, 1509-1543, 1852-1863, 5050-5080` — existing documentation, test-inventory, gate, and control responsibilities.
- `profiles/pce-hucard-2btn/r1.toml:4-10, 11-96` and `docs/decisions/0002-first-profile.md:28-53` — frozen revision, six owner-selected values, and seven open proposals.
- `README.md:58-75`, `docs/decisions/0008-evidence-tier-policy.md:28-36`, Phase 7 source review, and Phase 8 eligibility record — current support wording and bounded truth/evidence limits.
- `.github/workflows/gate.yml:14-16, 77, 136` and `docs/ci-timings.md:105-115` — existing CI gate coverage and timing resolution.
- v1.1 starting profile boundary: `1025f76` creates the v1.1 roadmap; `git diff --quiet 1025f76 HEAD -- profiles/pce-hucard-2btn/r1.toml` exited 0 on 2026-12-03. Re-run this comparison in phase verification rather than relying on this research-time observation.

### External security source (MEDIUM confidence)

- [OWASP ASVS 5.0.0 V1: Encoding and Sanitization](https://github.com/OWASP/ASVS/blob/master/5.0/en/0x10-V1-Encoding-and-Sanitization.md) — scoped output-encoding guidance.
- [OWASP ASVS 5.0.0 V2: Validation and Business Logic](https://github.com/OWASP/ASVS/blob/master/5.0/en/0x11-V2-Validation-and-Business-Logic.md) — input-structure validation guidance. The GSD confidence seam classified the cross-checked web result as MEDIUM; these are web-security principles adapted narrowly to generated Markdown, not a claim that ASVS compliance applies to the emulator.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing repository parser and gate are directly inspected.
- Architecture: HIGH — all data paths and checker boundaries are in-repository and phase scope is locked.
- Pitfalls: HIGH for ledger/profile/evidence rules; MEDIUM for applying OWASP web output-encoding guidance to generated Markdown.

**Research date:** 2026-12-03
**Valid until:** 2027-01-02 for repository structure; re-check external ASVS version if the security contract becomes relevant later.
