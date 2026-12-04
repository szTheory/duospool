# DuoSpool Rolling Roadmap

Updated: 2026-12-04
Status: v1.1 audit passed. v1.2 Owner-first Host Workflow Discovery is selected under the owner's standing delegation; the primary scenario and Phase 10 roadmap are owner-approved. Target host and exact content path remain open for Phase 10 discovery.

This document tracks direction across milestones. .planning/ROADMAP.md tracks the
phase plan for the active GSD milestone. A selected candidate remains an agent
recommendation until the owner approves its bounded scope in the new-milestone
workflow.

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
  milestone audit. All seven requirements are satisfied and cross-phase wiring
  is connected. The audit recorded a 67-stage local gate at 414 seconds summed
  stage time; the later post-audit closeout gate passed the same 67 stages at
  479 seconds summed time (conformance 79 seconds, sanitizers 215 seconds,
  determinism 64 seconds). These are two local runs; use the later closeout run
  as the current cost baseline. Neither is hosted CI evidence.
  Phase 9 preserves the 75-row inventory and one non-authoritative rights
  advisory; the profile divisor remains open. See the [v1.1 milestone audit](v1.1-MILESTONE-AUDIT.md),
  [Phase 9 verification](phases/09-profile-inventory-and-support-verification/09-VERIFICATION.md),
  and [v1.1 requirements](REQUIREMENTS-v1.1.md).
- **Historical reports:** The Dec. 1 v1 audit and the 2026-12-03 branch/CI notes
  are snapshots, not current remote status. No hosted CI run, push, or staged
  workflow dispatch occurred in v1.1. Recheck remote state before any external
  action.
- **Unknowns:** Manual publisher/edition/scan provenance and redistribution
  rights remain unknown. No hardware capture or physical qualification was
  performed. The profile's PSG divisor and other open fields remain unresolved
  by design.

## Immediate

1. **v1.1 is complete.** All phases and seven requirements passed review. The
   later post-audit local gate is the current cost baseline; hosted CI and
   remote integration remain unverified.
2. **v1.2 selected and bounded:** Owner-first Host Workflow Discovery is the
   agent-recommended candidate under the owner's standing delegation. The owner
   approved local play of an entitled HuCard image as the primary scenario;
   target host, exact content path, and public interface remain unresolved.
3. **No external action is needed.** Dispatching the staged workflow, pushing,
   hardware capture, redistribution, and publication remain separate owner
   gates.

## Near term — selected and approved; Phase 10 ready for discussion

### v1.2 Owner-first Host Workflow Discovery

**Status:** Selected under the owner's standing delegation. The owner approved
local play of a HuCard image they are entitled to use as the primary scenario.
The target host, exact content path, and resulting implementation choices remain
open; this proposal does not infer them.

**Goal:** Document the owner-approved local HuCard play workflow for DuoSpool,
with a concrete start-to-finish scenario and enough host, content, input/output,
and evidence detail to guide a later consumer milestone.

**Why this leads:** The installed package and independent C consumer already
prove a developer integration path, while no owner-approved player workflow had
been selected. The owner has now chosen local HuCard play; its host, input,
video/audio presentation, content handling, lifecycle, and any resulting API
needs still require discovery. The SATB evidence gap is real and well bounded,
but it affects one of 75 claims and the claim can safely remain assumed meanwhile.

**Fan-out synthesis:**

- **Product and consumer:** Discovery has the greatest downstream leverage.
  The fan-out compared owner-operated play of HuCard content, developer
  integration, and diagnostic/verification use. The owner approved local play
  as the primary scenario; the other jobs remain later alternatives.
- **Architecture and API:** Start from the existing headless runner and
  installed C package. Name concrete mismatches before proposing interface
  changes; keep the public API provisional and the core independent of host
  devices, filesystems, clocks, and UI.
- **CPU, video, and audio:** Keep the selected `pce-hucard-2btn@r1` profile.
  Specify which raw machine outputs and timing observations the chosen workflow
  needs; do not widen hardware or claim accuracy from a visible result alone.
- **Security and rights:** Content is an input and rights boundary. Prefer
  authored or explicitly rights-cleared content; no public mirror, hash, or
  source citation grants redistribution permission.
- **Testing and evidence:** Define an observable completion condition and an
  evidence path that separates guest progress, machine time, raw video/audio,
  and host presentation. Deterministic agreement remains repeatability unless
  tied to an independent oracle.
- **Build, performance, and DevOps:** Make no CI or dependency change during
  discovery. Use the existing gate if a later implementation adds checks, and
  measure any added stage before expanding CI.

**Approved scope carried into the GSD requirements:**

- Turn the owner-approved scenario into a concrete start, actions, expected
  output, and completion state. Label assumptions separately from owner
  decisions.
- Identify the host and interaction needs: content selection, logical/physical
  input boundary, display/audio output, pause/reset/exit, and whether persistent
  storage is actually part of the selected scenario.
- Identify a lawful content path and fixture policy. Do not add commercial
  ROMs, firmware, private saves, or third-party payloads without explicit
  rights.
- Map the scenario onto today's runner, installed consumer, core API, and
  host/package decisions. Report specific friction; do not freeze or change the
  API or platform as part of discovery.
- Produce a later implementation evidence plan. A throwaway prototype is
  justified only if it resolves a named workflow or integration uncertainty;
  production UI and emulator feature work stay downstream.

**Success and stop conditions:** The approved primary workflow has a runnable
or otherwise observable acceptance scenario, a lawful content path, explicit
host and core responsibilities, and an evidence plan. If discovery cannot
identify a workable host or content path without a new owner decision, record
that as the next gate and do not infer a platform, audience, or release goal.

**Exclusions:** No production frontend, new host/platform, API/ABI freeze,
profile revision, SuperGrafx, CD-ROM², multitap, save-state feature, commercial
content, firmware, hardware capture, physical qualification, publication,
dependency, or separate CI job.

**Strongest alternative: HuC6270 SATB Transfer Evidence.** H7-12 states 256
words, a DVSSR high-byte trigger, and start at the following vertical-blanking
period. A new test could sample the existing authored fixture at a guest-observed
VD boundary before modeled DS, but VD phase itself is an assumption and the
sample combines model status with internal SATB bytes. It would establish
source-backed software conformance only, not physical timing. The claim can
remain assumed until a later workflow makes this narrow evidence gap a priority.
The rechecked source and code findings are in
[the SATB source review](research/v1.2-satb-source-review.md).

**Owner gates:** The primary job is owner-approved. Any platform/package
change, third-party content use, profile change, hardware qualification,
external CI, or publication remains a separate gate.

## Mid term

- **Host consumer:** After Phase 10 recommends a host and content path and the
  owner resolves any required gates, build a bounded consumer proof around the
  approved input method, authorized content, observable completion, and
  host/device boundaries. Keep the API provisional until that consumer proves a
  stable shape. See decision 0003 and decision 0009.
- **Claim evidence:** Revisit the SATB transfer experiment if the selected
  workflow makes sprite loading or its support claim material. Preserve its
  assumed status and avoid repeating broad inventory bookkeeping meanwhile.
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
| Hudson/HuC6270 VDC manual, H7-11/H7-12 | Primary manual, rechecked as page images from a SHA-pinned MiSTer repository object on 2026-12-04 | 256 words, DVSSR high-byte trigger, following-VBlank start; see [source review](research/v1.2-satb-source-review.md) | Page does not state transfer duration or DS timing; original publisher, scan provenance, and redistribution rights remain unknown |
| MAME HuC6270 implementation | Third-party code observation at a pinned current source revision | Compare implementation details and identify questions for a test | Not a hardware specification or independent correctness oracle; see the pinned link in the source review |
| Current branch, remote and hosted CI | Unknown until checked for a specific external action | Avoid stale integration claims | No remote fetch, push or hosted run was performed for this refresh |

## Milestone update rule

At each milestone boundary, refresh this roadmap before opening the next GSD
milestone. Reconcile the latest evidence and shipped work, update all four
horizons, fan out on the live decision, challenge and select the strongest
candidate under the owner's standing delegation, then scope its outcome,
boundaries, evidence path, costs, and owner gates. Keep the rolling roadmap
directional; let the GSD requirements and phase-roadmap stages create their
formal artifacts, and leave implementation to phase execution.
