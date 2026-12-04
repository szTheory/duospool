# Phase 09: Profile Inventory and Support Verification — Pattern Map

**Mapped:** 2026-12-03
**Files analyzed:** 7 implementation paths, plus the new generated inventory
**Analogs found:** 6 / 7; the ledger-to-Markdown inventory has no direct existing analog.

## File Classification

The paths below are implementation candidates from `09-RESEARCH.md`; the research labels proposed names explicitly. The planner should keep the locked data flow and select final names where they remain open.

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `scripts/profile-inventory` (proposed) | utility | batch file I/O and transform | `scripts/ledger-check` | role-match; same ledger input and shell/awk boundary, different output |
| `scripts/lib/profile-inventory.awk` (optional) | utility | typed-record transform | `scripts/lib/ledger-rules.awk` plus `scripts/lib/toml-subset.awk` | role-match; reuse the existing parser record protocol |
| `docs/claim-inventory/pce-hucard-2btn-r1.md` (proposed) | generated documentation | deterministic transform | `ledger/SCHEMA.md`, `README.md` | partial; neither is generated or exhaustive |
| `tests/gate/profile-inventory/` (proposed) | test fixtures | batch checker controls | `tests/gate/inventory/` | exact gate-control pattern |
| `scripts/check` | gate/configuration | batch orchestration | its existing `inventory` and `docs-claims` stages | exact pattern in-place |
| `scripts/docs-check` | policy checker | file I/O and assertions | its existing supported-ID and claim-word checks | exact pattern in-place |
| `README.md` | project documentation | static content read by `docs-check` | current Status section | exact format, content needs correction/extension |

## Pattern Assignments

### `scripts/profile-inventory` (proposed utility, batch file I/O and transform)

**Analog:** `scripts/ledger-check`.

`ledger-check` establishes the shell wrapper pattern: POSIX `sh`, `set -eu`, `LC_ALL=C`, quoted file paths, a private `mktemp -d`, and an `EXIT` trap. Its parsing stages fail closed instead of letting an empty output look like a valid ledger. The key boundary is lines 89–98:

```sh
awk -f "$here/lib/toml-subset.awk" "$f" > "$t1" 2>/dev/null || : > "$t1"
if fname="$base" awk -f "$here/lib/ledger-rules.awk" "$t1" > "$t2" 2>/dev/null && [ -s "$t2" ]; then :; else
  printf '%s\tV\tSTAGE2_DEAD\t0\t\n' "$f" >> "$raw"
  return 0
fi
```

Keep one command with explicit render and check modes, validate the ledger before rendering, use task-owned temporary output and compare it with the checked-in inventory in check mode. Do not `eval` ledger fields or construct shell code from them. Follow the parser's `END` sentinel and fail on a missing sentinel, empty parse, or unexpected status. The renderer needs the full stage-one typed records: `ledger-rules.awk` emits a validation summary, not every statement, source, tier, disagreement, assumption, and withheld limit required by the inventory.

**Data constraints:** Filter by the ledger's `profile` ID `pce-hucard-2btn`; label the resulting document as the current view mapped to `profiles/pce-hucard-2btn/r1.toml`. The ledger does not bind a revision. Preserve the exact statement, actual status (including `deferred`), all tier/reference pairs, and recorded limits. Escape Markdown table text and make links only for verified, existing, repository-relative references. Empty evidence must display the ledger's reason; a rendered row or matching hash is not evidence of truth.

### `scripts/lib/profile-inventory.awk` (optional helper, typed-record transform)

**Analogs:** `scripts/lib/toml-subset.awk` and `scripts/lib/ledger-rules.awk`.

The stage-one reader's documented interface is a flat TSV stream: `TABLE<TAB>KEY<TAB>TYPE<TAB>VALUE<TAB>LINE`, followed by `END<TAB>NR`; parse errors are `ERR` records. It is POSIX awk and rejects tabs/control bytes that would corrupt the stream (`scripts/lib/toml-subset.awk:1–22, 26–68`). `ledger-rules.awk` consumes that protocol, uses an explicit sentinel, stores parsed fields, then emits structured records and violations (`scripts/lib/ledger-rules.awk:1–30, 34–50, 67–99`).

Use this protocol rather than adding another TOML parser. Read multi-value arrays using the parser's unit-separator encoding, not whitespace splitting. Keep string values in data variables; escape for Markdown at the output boundary. If the new helper needs source-to-link handling beyond the current schema, treat non-path references as text and restrict path links before emitting them.

### `docs/claim-inventory/pce-hucard-2btn-r1.md` (proposed generated documentation)

**Nearest analogs:** `ledger/SCHEMA.md:19–51` and the `README.md` Status section at lines 58–75. **No generated claim inventory exists.**

`ledger/SCHEMA.md` presents the canonical field and status vocabulary, including the profile-ID/revision boundary (`ledger/SCHEMA.md:21–37`) and the evidence/support rules (`ledger/SCHEMA.md:39–51`). Use it for field names and status language, not as a source of claim contents. The README's Supported entries paragraph is intentionally a concise subset; it is not a substitute for the exhaustive generated table.

The generated file should state `pce-hucard-2btn@r1` as the current mapping and immediately explain that ledger records bind only to profile ID. Show each claim once, preserve the exact ledger statement/status/evidence tiers and references, include local source/fixture links where safe, and surface each recorded unresolved reason. Derive counts from the ledger at render time. Keep claims bounded: E0 means repeatability; E4 means differential triage; neither qualifies support. Do not imply hardware qualification, broad accuracy, or broad game compatibility.

### `tests/gate/profile-inventory/` (proposed mini-roots)

**Analog:** `tests/gate/inventory/`.

The existing gate controls use `ok-*` directories as passing examples and a one-line `EXPECT` for each failing mini-root. For example, `tests/gate/inventory/case-missing-field/EXPECT` contains `INV_CASE_FIELD`; its mini-root supplies only the ledger fields needed to isolate that check. `tests/gate/inventory/ok-consistent/ledger/entries/LED-PROF-0001.toml` is a tracked passing ledger fixture. Follow this compact positive/negative layout, but make the mini-root satisfy the new inventory command's real inputs.

Add at least one passing profile inventory and a negative that removes a claim row or required inventory field and asserts the exact intended checker code. If separate error classes are needed for stale output, malformed references, or missing unresolved reasons, use one focused fixture per expected code. Ensure the directory contains a must-fail control so an accidentally empty control glob cannot pass.

### `scripts/check` (existing gate)

**Analog:** existing stage and negative-stage functions, plus `run_controls`.

`run_controls` requires a positive `ok-*` case, validates the `EXPECT` codes on failing cases, and can reject an empty negative set with `--require-negative` (`scripts/check:60–72, 110–175`). Existing inventory wiring illustrates stage separation: `stage_inventory` runs the real checker, while `stage_inventory_negatives` runs mini-roots and small runtime probes (`scripts/check:1513–1543`). Existing docs wiring similarly has separate `docs-claims` and `docs-claims-negatives` stages (`scripts/check:1855–1863`).

Register the focused check and its negative control as separately named stages, using `checker sh "$here/profile-inventory"` and `run_controls` in the same style. Add each function to the ordered `run_stage` list (`scripts/check:5063–5078`); the gate's defined-versus-run comparison will catch an unregistered stage. Preserve the existing single full gate in CI: the current workflow already exercises the same command with gawk and mawk.

### `scripts/docs-check` and `README.md` (support policy)

**Analog:** the current `DOCS_SUPPORTED_LIST`, `DOCS_SUPPORTED_MEANING`, and withheld-word checks in `scripts/docs-check:145–174`, with mini-roots under `tests/docs/`.

The supported-ID parser reads the paragraph beginning `Supported entries`, stops at the next blank line, extracts ledger IDs, and compares the sorted set against `status = "supported"` entries. Preserve that exact heading/paragraph boundary and the fixed documentary meaning. Do not move exhaustive claim-row rendering into `docs-check`; the new focused inventory command owns that dataset.

The README currently says that “Every other claim is a labelled modelling assumption” (`README.md:71–73`), which is false for the existing `open` and `deferred` ledger statuses. Update the prose to name the exact profile, link the generated inventory, and bound support to recorded evidence while retaining the existing Supported entries list. If automating the new README assertions, add only those focused rules to `docs-check` and corresponding isolated controls under `tests/docs/`; retain the existing supported-ID negative control pattern (`tests/docs/supported-list/EXPECT`).

## Shared Patterns

### Parsing and fail-closed behavior

**Sources:** `scripts/ledger-check:73–98`, `scripts/lib/toml-subset.awk:1–22, 26–68`, `scripts/lib/ledger-rules.awk:1–30, 67–99`.

Run the canonical ledger structural check first, then consume the existing strict parser's typed records. Check every stage's output/sentinel before trusting it. Preserve `set -eu`, quoted paths, `LC_ALL=C`, temporary-file cleanup traps, and stable structured error codes. Do not treat missing input, parse failure, absent sentinel, or empty controls as success.

### Status, evidence, and revision limits

**Sources:** `ledger/SCHEMA.md:21–51`, `docs/decisions/0008-evidence-tier-policy.md`, Phase 7 source review, Phase 8 eligibility record.

Render original ledger status and evidence verbatim; do not normalize `deferred`, infer support from a tier's presence, or promote claims. Preserve Phase 7/8 as source evidence. The current ledger's profile ID maps to the r1 view for this phase, but that is not revision binding in the ledger.

### Gate and control integrity

**Sources:** `scripts/check:60–175, 1513–1543, 1855–1863, 5063–5078`.

Keep each command's responsibility narrow: profile claim inventory in its new checker, README policy in `docs-check`, and required conformance case pins in `inventory-check`. Run positive and exact-code negative controls in `sh scripts/check`. Record same-host pre/post full-gate timing and focused-stage elapsed time; timing below the gate's one-second resolution should be reported as such. No extra CI job is warranted unless implementation discovers a distinct recurring failure class.

## No Analog Found

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| `docs/claim-inventory/pce-hucard-2btn-r1.md` | generated documentation | batch transform | No existing generated claim-to-source/status inventory exists; use schema and README only for terminology and layout. |
| Markdown escaping/link emission inside the new renderer | utility behavior | string transform | Existing scripts check documentation but do not serialize ledger claim fields into links. Implement a small context-specific escaping/link rule and test its unsafe cases if supported by the chosen schema. |

## Metadata

**Analog search scope:** `scripts/`, `scripts/lib/`, `tests/gate/inventory/`, `tests/docs/`, `ledger/`, `docs/`, `README.md`.
**Tracked-source check:** Every named code/test analog above is tracked by git; no ignored runtime mirror is used.
**Pattern extraction date:** 2026-12-03
