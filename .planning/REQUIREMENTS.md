# Requirements: DuoSpool

**Defined:** 2026-12-03  
**Milestone:** v1.1 — Base HuCard Profile Evidence and Qualification  
**Core Value:** For each claimed profile, a fresh deterministic headless run reproduces behavior and exposes the evidence behind the claim.

These requirements scope an evidence increment for the existing
`pce-hucard-2btn@r1` profile. The research summary is
[`.planning/research/SUMMARY.md`](research/SUMMARY.md); profile scope and
evidence policy are owner-recorded in
[`decision 0002`](../docs/decisions/0002-first-profile.md) and
[`decision 0008`](../docs/decisions/0008-evidence-tier-policy.md).

## v1.1 Requirements

### Evidence Inventory

- [ ] **INV-01**: A maintainer can inspect a profile-bound inventory of every
  claim ledger entry associated with `pce-hucard-2btn@r1`, including each
  claim ID, narrow wording, supported/assumed/open status, evidence tier, and
  linked source/fixture or explicit unresolved reason. E0 repeatability and E4
  emulator differential evidence never appear as sufficient support.

### Source Review and Claim Reconciliation

- [ ] **SRC-01**: For each claim selected for v1.1 review, its cited source
  record identifies the source and byte identity, maps the reviewed fact to
  the applicable page label (including printed and PDF page numbers when they
  differ), and records who reviewed it and when. Unknown edition, publisher,
  or rights provenance stays labeled unknown; scans are not copied into the
  repository or CI without permission.
- [ ] **CLM-01**: A bounded set of high-impact existing claims for
  `pce-hucard-2btn@r1` is checked against its cited primary-manual pages. Each
  resulting ledger status and wording matches what that page actually supports;
  unclear or disputed behavior remains assumed or open, with its limit stated.

### Independent Diagnostic Evidence

- [ ] **DIAG-01**: The existing PSG-period diagnostic candidate is evaluated
  for E2 eligibility. It is promoted only if its expected result is derived
  independently of emulator output and trace data, its clock/cadence
  assumptions are explicit, and a negative control demonstrates that a wrong
  result is rejected. Otherwise its current lower evidence status is retained
  and the reason is recorded. This does not close `psg_tick_divisor` or claim
  physical pitch or hardware qualification.
- [ ] **FIX-01**: Any new diagnostic fixture used to support a claim has
  recorded source, recipe, toolchain, hash, license, notices, redistribution
  terms, meaning, and verdict source. Only original or explicitly
  rights-cleared fixtures are admitted.

### Verification and Support Language

- [ ] **GATE-01**: Any new checker or required diagnostic case runs through the
  existing fail-closed `sh scripts/check` path and has a negative control.
  Its incremental gate cost is measured; v1.1 does not add a CI job unless it
  detects a distinct recurring failure that justifies the cost.
- [ ] **DOC-01**: Project support language and the profile inventory agree with
  the claim ledger, name the applicable profile and evidence limits, and make
  no unqualified hardware-accuracy or broad game-compatibility claim.

## Future Requirements

Deferred until a named user outcome, evidence path, and required authority are
clear:

- A player-facing host workflow and any related public consumer/API changes.
- Separate multitap, regional, or CPU-revision profiles.
- SuperGrafx, CD-ROM²/Super CD-ROM², Arcade Card, special media, or additional
  peripherals.
- Physical-hardware measurement, analog capture, or hardware qualification.
- Save-file, replay, debugger, or performance-optimization milestones.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Changing any open field or selected value in `pce-hucard-2btn@r1` | An open field is not a default. A profile change requires adequate evidence and an explicit owner decision; a changed profile needs a new revision. |
| E3 hardware capture or physical-hardware qualification | Separate owner authorization, setup, and uncertainty record are required. |
| SuperGrafx, CD-ROM²/Super CD-ROM², Arcade Card, multitap, and other expansions | These widen hardware, media, rights, and test scope without a selected v1.1 user outcome. |
| Commercial ROMs, firmware/system cards, private saves, or third-party fixtures without explicit rights | A hash or public mirror does not grant use or redistribution permission. |
| An API/ABI freeze, frontend, or new runtime dependency | No consumer or evidence gap has established a need for these in this milestone. |
| Broad accuracy/compatibility claims from emulator agreement, hashes, boots, or screenshots | These do not provide independent evidence for such a claim; E4 remains triage only. |

## Traceability

The roadmap agent will map every v1.1 requirement to exactly one phase.

| Requirement | Phase | Status |
|-------------|-------|--------|
| INV-01 | Pending roadmap | Pending |
| SRC-01 | Pending roadmap | Pending |
| CLM-01 | Pending roadmap | Pending |
| DIAG-01 | Pending roadmap | Pending |
| FIX-01 | Pending roadmap | Pending |
| GATE-01 | Pending roadmap | Pending |
| DOC-01 | Pending roadmap | Pending |

**Coverage:** 7 v1.1 requirements; 0 mapped until roadmap creation.

---
*Requirements defined: 2026-12-03*  
*Last updated: 2026-12-03 after v1.1 research and scope selection*
