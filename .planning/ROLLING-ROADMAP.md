# DuoSpool Rolling Roadmap

Updated: 2026-12-04
Status: v1.1 audit passed. The next milestone proposal below is not owner-approved or initialized.

This document tracks direction across milestones. .planning/ROADMAP.md tracks the
phase plan for the active GSD milestone. Proposed work remains a proposal until
the owner starts the GSD workflow in a fresh context.

## Current footing and evidence freshness

- **Owner decisions:** The base profile remains pce-hucard-2btn@r1. Its selected
  and open values remain unchanged. E4 remains differential triage only. The
  core remains independent of host devices, clocks, filesystems and UI; public
  API/ABI shape remains provisional. See decision 0002, decision 0003 and
  decision 0008.
- **Source-backed facts:** Phase 7 reviewed selected PSG manual pages. Phase 8
  recorded the bounded PSG period derivation and its host-model observations.
  The HuC6270 manual's H7-12 page states that the VRAM-to-SATB copy transfers
  256 words at VBlank, is triggered by access to DVSSR's high byte, and starts
  at the following VBlank when the register is set. The searchable copy is a
  transcription of the Hudson manual; it is a source locator, not permission to
  copy the scan or redistribute its text:
  [HuC6270 manual, H7-12](https://archive.org/stream/PCEDev/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual_djvu.txt).
- **Code and test observations:** v1.1 completed Phases 7–9 and passed its
  milestone audit. All seven requirements are satisfied, cross-phase wiring is
  connected, and the latest post-audit local sh scripts/check --timing run
  passed all 67 stages (479 seconds summed stage time; conformance 79 seconds;
  sanitizers 215 seconds). This is local evidence, not a hosted CI result.
  Phase 9 preserves the 75-row inventory and one non-authoritative rights
  advisory; the profile divisor remains open. See the [v1.1 milestone audit](v1.1-MILESTONE-AUDIT.md),
  [Phase 9 verification](phases/09-profile-inventory-and-support-verification/09-VERIFICATION.md),
  and [requirements](REQUIREMENTS.md).
- **Historical reports:** The Dec. 1 v1 audit and the 2026-12-03 branch/CI notes
  are snapshots, not current remote status. No hosted CI run, push, or staged
  workflow dispatch occurred in v1.1. Recheck remote state before any external
  action.
- **Unknowns:** Manual publisher/edition/scan provenance and redistribution
  rights remain unknown. No hardware capture or physical qualification was
  performed. The profile's PSG divisor and other open fields remain unresolved
  by design.

## Immediate

1. **Close v1.1 locally.** The audit passed and all phase work is complete.
   Do not start another phase or initialize v1.2 from this context.
2. **Optional external CI evidence:** staged.yml has not had a hosted run.
   Dispatching it would be an owner-controlled external action and is not a
   prerequisite for the next milestone. No current default-branch or remote
   run claim is made here.

## Near term — proposal, not approved

### v1.2 HuC6270 SATB Transfer Evidence

**Status:** Proposed for owner review; no requirements or GSD roadmap have been
created.

**Goal:** Reconcile the narrow VRAM-to-SATB transfer claim LED-VID-0013 against
the HuC6270 manual and a direct, deterministic observation tied to the VBlank
boundary. Promote only the manual-stated count/trigger/start behavior if the
observation distinguishes it from the current modeled DS delay; otherwise keep
the claim assumed and record the gap.

**Why this is the leading proposal:** The owner-selected base profile and
evidence-bounded support policy remain the active product direction. The
current inventory already covers all 75 r1 claims. Register access and
background scrolling (LED-VID-0006 and LED-VID-0009) already have narrow E1
evidence, so repeating those checks has low value. LED-VID-0013 remains assumed:
the current final-word SATB check does not establish when the copy occurred.
H7-12 provides a specific primary-source statement to test. A focused outcome
can improve one existing claim without changing r1 values or widening the
machine profile.

**Proposed scope for GSD to refine:**

- Re-read and pin the source identity and H7-11/H7-12 page facts. Record the
  manual's exact scope and uncertainty; do not add scan bytes or copied manual
  text to the repository or CI.
- Reuse the project-owned SATB fixture and compare a high-byte DVSSR access with
  a low-byte-only control. Observe SATB at the VBlank event identified by the
  manual-backed VD status, before DS is raised. Require a negative control that
  fails if the copy is delayed until the modeled DS event.
- Keep the ledger claim narrow: 256 words, high-byte trigger and next-VBlank
  start only if all are independently judged. Leave copy duration, DS timing,
  repeat behavior and hardware timing open/assumed. If the observation cannot
  separate the VBlank copy from DS timing, retain assumed status and document
  why; do not promote from a final-state comparison alone.
- Update only the relevant ledger evidence, inventory row and support wording
  after the evidence decision. Preserve the r1 profile values, E0/E4 limits and
  all unrelated claims.
- Run focused controls, measure the incremental stage, then run the existing
  full sh scripts/check gate before commit. Add no CI job unless the evidence
  identifies a distinct recurring failure class not covered by the current
  GCC/Clang and gawk/mawk gate jobs.

**Exclusions:** No hardware capture, physical qualification, exact transfer
duration, DS timing claim, sprite overflow/collision resolution, graphics
accuracy claim, broad game compatibility claim, profile revision, new host/UI,
multitap, SuperGrafx, CD-ROM², firmware, commercial images, new dependency or
scan redistribution.

**Owner gates:** Starting v1.2 requires owner approval in a fresh GSD context.
Physical hardware capture, redistribution of source material, a profile value
change, a new external CI action, or publication each require their own
authority decision. The proposed software-only source and fixture work does not
authorize those actions.

**Evidence risks and failure cases:** Sampling SATB only after DS repeats the
current timing ambiguity. Sampling at a model-internal timestamp without a
manual-backed VBlank marker proves only model consistency. Marking existing
DS-delayed rows MAN would repeat the Phase 4 review error. The authored fixture
is project-owned and generated output remains uncommitted; hashes and links
remain references, not rights evidence.

**Strongest alternative:** a no-code host-workflow discovery milestone could
identify a concrete user outcome, target host and rights-cleared content path
before building a player-facing consumer. It has greater potential user value,
but no workflow is selected and v1 already has an installed-consumer proof.
If the owner wants product discovery to lead, defer the SATB proposal and name
the workflow first. Multitap is weaker without a five-player outcome and an
independent protocol oracle. Sprite overflow is weaker without new evidence:
H7-4 and H7-19 disagree, and neither resolves the model's collision/flag timing.

**GSD command sequence after owner approval:** In a fresh context, run
$gsd-new-milestone first. Let that workflow create the approved milestone's
requirements and phase roadmap. Only after those artifacts exist and are
approved, run $gsd-autonomous. Do not initialize those artifacts while this
proposal is being reviewed.

## Mid term

- **Host consumer:** After the owner names a useful workflow, define the target
  host, input method, rights-cleared content, observable completion criteria,
  and host/device boundaries. Keep the API provisional until the consumer proves
  a stable shape. See decision 0003 and decision 0009.
- **Multitap:** Treat it as a separate input profile only after a concrete
  multiplayer outcome and independent protocol oracle are selected. Do not
  extend r1's owner-selected two-button scope silently.
- **Claim evidence:** Continue only where a source-backed statement and an
  independent observation change the useful support boundary. The inventory
  itself is complete; do not repeat generic bookkeeping without a measured gap.

## Long term

- **SuperGrafx:** Consider a separate profile only with a named user outcome
  and a test plan for the second VDC, HuC6202 mixing, IRQ behavior and raw-video
  composition. Reverse-engineering sources are leads, not hardware oracles.
- **CD-ROM² / Super CD-ROM² / Arcade Card:** Treat each as separate media,
  firmware, storage, security and fixture-rights decisions. Do not treat them
  as defaults of the HuCard profile.
- **Regional and CPU revisions:** Add profiles only when a concrete user outcome
  and evidence path justify them. A selected profile does not prove which
  physical console contains a particular chip revision.
- **Physical qualification:** Requires explicit owner authorization, a defined
  setup, calibration and uncertainty record. No claim is made from the current
  model evidence.

## Provenance and source limits

| Evidence | Classification | Use | Limit |
|---|---|---|---|
| Decision 0002 and the r1 profile | Owner decision | Base HuCard scope and selected/open values | Scope is not a hardware fact |
| Decision 0008 and ledger schema | Owner decision | Evidence-tier meanings and support rules | Structural validation does not prove source interpretation |
| Phase 7–9 verification reports and v1.1 audit | Code/test observations | Completed source review, bounded PSG evidence, full inventory and local gate | No physical hardware qualification or hosted CI evidence |
| Hudson/HuC6270 VDC manual, H7-11/H7-12 | Primary source, accessed through an Internet Archive transcription | VDC register, transfer count, trigger and VBlank statements | Recheck the exact page image before adjudication; mirror/transcription grants no redistribution rights |
| MAME HuC6270 implementation | Third-party code observation | Compare implementation details and identify questions for a test | Not a hardware specification or independent correctness oracle: [current source](https://github.com/mamedev/mame/blob/master/src/devices/video/huc6270.cpp) |
| Current branch, remote and hosted CI | Unknown until checked for a specific external action | Avoid stale integration claims | No remote fetch, push or hosted run was performed for this refresh |

## Milestone update rule

At each milestone boundary, refresh this roadmap before opening the next GSD
milestone. Reconcile the latest evidence and shipped work, update all four
horizons, mark the next proposal as a proposal until owner approval, and leave
GSD requirements, roadmap creation and phase work to the approved fresh-context
workflow.
