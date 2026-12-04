# Phase 9: Profile Inventory and Support Verification - Context

**Gathered:** 2026-12-03
**Status:** Ready for planning

<domain>
## Phase Boundary

Make the claim boundary for the existing `pce-hucard-2btn@r1` profile inspectable and checkable. Keep the ledger as the canonical claim source, expose every profile-bound entry and its actual status/evidence limits in a readable inventory, align the README with that inventory, and verify the inventory and support wording through the existing fail-closed local gate. Confirm the existing r1 profile still matches its starting milestone record. Do not revise profile values, close open fields, change claim statuses, add broader compatibility claims, introduce commercial or third-party content, add a dependency, or create a hosted CI job without a separately justified failure class.

</domain>

<decisions>
## Implementation Decisions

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

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Phase scope and profile boundary
- `.planning/ROADMAP-v1.1.md` - Phase 9 goal, requirements, exclusions, and success criteria.
- `.planning/REQUIREMENTS-v1.1.md` - INV-01, DOC-01, and GATE-01 acceptance requirements.
- `.planning/STATE.md` - Current v1.1 milestone position.
- `docs/decisions/0002-first-profile.md` - Owner-selected scope, profile values, and r1 baseline.
- `profiles/pce-hucard-2btn/r1.toml` - Frozen profile record and open proposals.

### Claims, evidence, and support language
- `ledger/SCHEMA.md` and `ledger/REQUIRED` - Canonical ledger fields and required claim IDs.
- `ledger/entries/*.toml` - Claim statements, profile ID, statuses, sources, tiers, assumptions, and unresolved limits.
- `docs/decisions/0008-evidence-tier-policy.md` - Evidence tier meaning and qualifying support policy.
- `README.md` - Current project scope and supported-claim wording.
- `.planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md` and `07-VERIFICATION.md` - Reviewed manual scope and current claim boundaries.
- `.planning/phases/08-psg-diagnostic-eligibility/08-ELIGIBILITY.md` and `08-VERIFICATION.md` - Bounded Phase 8 evidence and its implementation links.

### Existing checks and CI boundary
- `scripts/ledger-check` and `scripts/lib/ledger-rules.awk` - Ledger structure and evidence policy checks.
- `scripts/profile-check` and `scripts/lib/profile-rules.awk` - Versioned profile structure checks.
- `scripts/docs-check` and `tests/docs/` - README support-list and claim-word checks with controls.
- `scripts/inventory-check` and `tests/gate/inventory/` - Conformance case and ledger-pin inventory checks.
- `scripts/check` - The required local fail-closed gate and stage inventory.
- `.github/workflows/gate.yml` - Existing local-gate execution in CI; no new job is selected.
- `docs/ci-timings.md` - Existing gate-cost history; use same-host measurements for any incremental estimate.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- Each ledger record carries a single profile ID and the canonical statement/status/evidence data. There are 75 current entries for `pce-hucard-2btn`.
- `scripts/docs-check` already compares README's supported-ID list with supported ledger entries and tests the supported wording.
- `scripts/check` already supports a stage plus a separate negative-control stage, and requires every declared stage to run.
- Existing parsing is POSIX shell/AWK and is exercised in the current gate; preserve the project's small dependency tree.

### Established Boundaries
- The current profile has six owner-selected scope values and seven open proposals; an open proposal never acts as a default.
- Phase 7 and Phase 8 evidence remain bounded to their reviewed claims and named test conditions. E0 hashes/consistency are repeatability only; E4 is triage only.
- A structurally consistent inventory or matching hash is not independent proof that a claim is true or that a fixture/source is redistributable.

### Integration Points
- The Markdown inventory must be generated and checked against the profile-filtered ledger set and the r1 profile record.
- README's supported list remains the exact supported subset and continues to be enforced by `docs-check`.
- The final profile comparison must read the decision record and current profile file, not rely on the README summary.
- The final full `sh scripts/check` must pass before each commit; the same check is the existing CI path.

</code_context>

<specifics>
## Specific Ideas

Use the inventory as a direct ledger index: one sorted row per claim, with statement, original status, evidence tier set, and links/reason. Show the `pce-hucard-2btn@r1` identity above the table and explain that ledger records bind to the profile ID because they do not carry a revision. Keep the complete detail in this linked inventory and a concise support summary in README.

</specifics>

<deferred>
## Deferred Ideas

- Changing any r1 profile value, ledger status, or claim wording.
- Assigning ledger claims to future profile revisions or changing the ledger schema to carry revision IDs.
- Hardware captures, physical qualification, broad game compatibility, expansions, or new system profiles.
- A new CI job, third-party parser/dependency, or separate test ROM.

</deferred>

---

*Phase: 09-Profile Inventory and Support Verification*
*Context gathered: 2026-12-03*
