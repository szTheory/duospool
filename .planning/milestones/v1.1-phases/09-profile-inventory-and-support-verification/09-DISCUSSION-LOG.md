# Phase 9: Profile Inventory and Support Verification - Discussion Log

> Audit trail only. Decisions are captured in `09-CONTEXT.md`.

**Date:** 2026-12-03
**Phase:** 9 - Profile Inventory and Support Verification
**Areas discussed:** Inventory source and representation, gate enforcement and cost, support wording and profile revision boundary

---

## Inventory source and representation

| Option | Description | Selected |
|--------|-------------|----------|
| Generated Markdown snapshot from the ledger | Render the complete r1 view from the canonical profile-bound ledger entries, with a deterministic check for omissions or drift. | Yes - recommended |
| Hand-authored Markdown table | Manually maintain all 75 statements, statuses, tiers, and evidence links. | |
| No complete inventory | Keep only the existing README supported subset and ledger files. | |

**Selection mode:** `$gsd-autonomous` selected the recommended option; it is reversible documentation work within the approved phase.
**Notes:** The inventory records each actual ledger status, including the two `deferred` entries. The ledger `profile` value names `pce-hucard-2btn` and does not carry a revision, so the inventory explicitly identifies the existing r1 profile without inferring revision membership from the ledger.

---

## Gate enforcement and cost

| Option | Description | Selected |
|--------|-------------|----------|
| Focused profile-inventory command in `sh scripts/check` | Add one shell/AWK command with render/check modes, a fail-closed stage, and a negative control for an omitted or stale row. | Yes - recommended |
| Extend `docs-check` | Add exhaustive claim/status/tier/evidence inventory parsing to the existing README-oriented checker. | |
| Extend `inventory-check` | Add profile claim semantics to the current required-test/pinning checker. | |
| Manual review only | Rely on a human comparing the inventory with the ledger. | |

**Selection mode:** `$gsd-autonomous` selected the recommendation after independent test/build/CI analysis; no hosted CI action is authorized or needed.
**Notes:** `docs-check` remains responsible for README support wording and the exact supported-ID list. `inventory-check` remains responsible for required conformance cases and ledger pins. The new stage stays in the existing full gate, with its incremental cost measured locally and no additional CI job.

---

## Support wording and evidence limits

| Option | Description | Selected |
|--------|-------------|----------|
| Concise README summary plus exhaustive linked inventory | Name `pce-hucard-2btn@r1`, retain the ledger-matched supported list, link the full inventory, and state the evidence limits. | Yes - recommended |
| Duplicate every status and tier in README | Repeat all 75 claims and evidence details in the main README. | |
| Inventory only | Add the inventory but leave README wording unchanged. | |

**Selection mode:** `$gsd-autonomous` selected the recommendation based on current project wording and the exact supported-list checker.
**Notes:** Keep the supported count and wording aligned with the ledger; identify E0 as repeatability only and E4 as triage only. Replace the inaccurate sentence that calls every non-supported claim a modelling assumption because open and deferred statuses also exist. Do not claim hardware qualification or broad compatibility.

---

## Fan-out and adversarial challenge

- Inventory/architecture analysis favored a generated Markdown view over an unverified hand-maintained table and confirmed that all 75 current entries use the profile ID. It emphasized keeping the ledger canonical and preserving all evidence tiers and unresolved fields.
- Test/DevOps analysis favored a separate focused checker because the complete row invariant exceeds both the README supported-ID check and the required-conformance-test inventory. The existing full gate already runs in CI, so another job would duplicate execution.
- Product/documentation analysis found README drift: it does not name the exact r1 profile and incorrectly labels every other claim an assumption. It also confirmed 15 supported, 55 assumed, 3 open, and 2 deferred ledger entries.
- Adversarial challenge: generation verifies consistency with the ledger, not the truth of each claim; the existing source/evidence reports remain the evidence source. Use one render/check command rather than separate implementations, show explicit unresolved reasons for empty evidence, and defer revision-specific ledger semantics.

## Owner gates

None. The phase changes reversible documentation and local validation only. No profile revision, status promotion, physical hardware test, new CI job, publication, or rights-sensitive input is selected.
