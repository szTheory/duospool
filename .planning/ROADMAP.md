# Roadmap: DuoSpool

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1-6 incl. 04.1 and 05.1 (shipped 2026-12-01, audit: tech_debt, no blockers)
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9 (completed 2026-12-04; audit passed with one non-blocking rights advisory)

## v1.1 Base HuCard Profile Evidence and Qualification

## Overview

v1.1 strengthens the evidence for selected claims in `pce-hucard-2btn@r1`
and gives readers a complete account of the profile's supported, assumed, and
open behavior. It builds on the [shipped v1 core and verification path](milestones/v1-ROADMAP.md).
The [research summary](research/SUMMARY.md) identifies candidate claims.
Their final selection depends on source quality and the behavior each claim
helps a maintainer understand. Manual scan identity, edition and rights
provenance, and the independent PSG-period verdict still need review.

The milestone preserves the existing r1 values and open fields and stays within
the base HuCard profile. The PSG-period evidence is limited to the named host
model conditions; `psg_tick_divisor` remains open. Manual source rights remain
unknown and no scans were copied. Hardware captures, expansions, new
dependencies, and frontend and public API changes are outside its scope.

## Phases

- [x] **Phase 7: Source Review and Claim Reconciliation** - Trace selected claims to reviewed manufacturer documentation and reconcile their wording and status (completed 2026-12-03)
- [x] **Phase 8: PSG Diagnostic Eligibility** - Establish the evidence tier of the existing PSG-period diagnostic and the provenance of any new fixture used for support. (completed 2026-12-03)
- [x] **Phase 9: Profile Inventory and Support Verification** - Make the full claim status visible and verify the support wording and final local gate (completed 2026-12-04).

## Phase Details

### Phase 7: Source Review and Claim Reconciliation

**Goal**: A maintainer can trace each claim in a bounded set of high-impact `pce-hucard-2btn@r1` behaviors to the exact manufacturer document passage and judge the resulting ledger wording and status.
**Depends on**: Nothing
**Requirements**: SRC-01, CLM-01
**Status**: Complete (verified 2026-12-03)
**Success Criteria** (what must be TRUE):

1. A maintainer can identify the selected claims and follow each citation to the reviewed source image. The source record identifies the document and its byte identity, maps the fact to the applicable label with both printed and PDF numbering where they differ, and names the reviewer and review date.
2. A maintainer can compare each reviewed passage against the final ledger wording and status. Clear passages support only the stated behavior, and unclear or disputed behavior is labeled assumed or open, with the specific limit recorded.
3. Unknown publisher, edition, and redistribution provenance is visible as unknown. Repository and CI inputs contain scans only when their use is permitted.

**Plans**: 1/1 plans executed
- [x] 07-01-PLAN.md

### Phase 8: PSG Diagnostic Eligibility

**Goal**: A maintainer can reproduce the evidence-tier decision for the existing PSG-period diagnostic and understand the test conditions that bound its result.
**Depends on**: Phase 7
**Requirements**: DIAG-01, FIX-01
**Success Criteria** (what must be TRUE):

1. The eligibility record shows where the expected period comes from, whether it can be derived independently of emulator and trace output, and which clock and raw-audio cadence assumptions apply.
2. An E2 claim appears only when a fresh run matches the independent expectation for the bounded model period and a wrong-result control is rejected. In every other case, the ledger retains the lower evidence tier and the decision record names the remaining gap.
3. The result is limited to its named test conditions. `psg_tick_divisor` remains open, with physical pitch and hardware qualification outside the claim.
4. Any new fixture used for support is original or explicitly rights-cleared. Its record gives the source, build recipe, toolchain, hash, license, notices, redistribution terms, meaning, and verdict source.

**Plans**: 1/1 plans complete
- [x] 08-01-PLAN.md — Evaluate the existing PSG period diagnostic and record the bounded eligibility decision.

### Phase 9: Profile Inventory and Support Verification

**Goal**: A maintainer can inspect exactly what DuoSpool claims for `pce-hucard-2btn@r1` and reproduce the checks behind that support boundary.
**Depends on**: Phase 8
**Requirements**: INV-01, DOC-01, GATE-01
**Status**: Complete (verified 2026-12-04; one flagged judgment-tier prohibition is recorded in `09-VERIFICATION.md`)
**Success Criteria** (what must be TRUE):

1. The profile inventory accounts for every associated ledger claim exactly once, with its ID, narrow wording, supported/assumed/open status, tier, and linked source or fixture evidence or an explicit unresolved reason.
2. The inventory and project support wording agree with the ledger and explicitly name the profile and evidence limits. Each supported entry has qualifying evidence. E0 is identified as repeatability and E4 as triage, and the wording limits support to the evidenced behavior.
3. `sh scripts/check` runs every new checker and required diagnostic case through the existing gate. Each has a negative control that produces the intended failure. The verification record gives the incremental gate cost and identifies the distinct recurring failure and measured justification for any added CI job.
4. The final profile comparison confirms the r1 revision, selected values, and open fields match the starting milestone record.

**Plans**: 1/1 plans executed
- [x] 09-01-PLAN.md — Generate the r1 inventory, enforce the support boundary and record gate evidence.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 7. Source Review and Claim Reconciliation | 1/1 | Complete | 2026-12-03 |
| 8. PSG Diagnostic Eligibility | 1/1 | Complete    | 2026-12-03 |
| 9. Profile Inventory and Support Verification | 1/1 | Complete | 2026-12-04 |
