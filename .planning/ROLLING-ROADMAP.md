# DuoSpool Rolling Roadmap

Updated: 2026-12-05
Status: v1.3 is complete and archived. Phase 11 verification and the milestone audit passed: six plans, eight requirements, Nyquist-compliant validation, and a green final local gate. Owner resolutions are recorded for the evidence, content, and API/ABI boundaries. The agent-recommended native macOS local-play candidate has been carried into v1.4 under the standing delegation. Requirements and the Phase 12 roadmap are complete; implementation has not begun. This is not a stable API/ABI or compatibility decision.

This document tracks direction across milestones. `.planning/ROADMAP.md` tracks
the phase plan for the active GSD milestone. Routine candidate selection and
scope advance under the owner's standing delegation; the recommendation does
not settle public compatibility, rights, hardware qualification, or publication
authority.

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
  is connected. The later post-audit closeout gate passed 67 stages at 479
  seconds summed stage time. This is local evidence, not hosted CI evidence.
  Phase 9 preserves the 75-row inventory and one non-authoritative rights
  advisory; the profile divisor remains open. See the [v1.1 milestone audit](v1.1-MILESTONE-AUDIT.md),
  [Phase 9 verification](milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-VERIFICATION.md),
  and [v1.1 requirements](REQUIREMENTS-v1.1.md).
- **v1.2 code and test observations:** Phase 10 passed semantic verification
  6/6 and the milestone audit passed 6/6 requirements with no integration
  blocker. The local gate passed after the phase changes; it checks repository
  consistency and emulator behavior, not interactive host behavior. Nyquist
  remains partial because a documentation-only phase has no conventional
  behavior tests. See the [v1.2 milestone audit](milestones/v1.2-MILESTONE-AUDIT.md),
  [Phase 10 verification](milestones/v1.2-phases/10-owner-first-host-workflow-discovery/10-VERIFICATION.md),
  and [Phase 10 handoff](milestones/v1.2-phases/10-owner-first-host-workflow-discovery/10-WORKFLOW-DISCOVERY.md).
- **v1.3 code and test observations:** Phase 11 implemented post-step logical
  input, held-plus-pending snapshot state, and a bounded raw-video sink through
  the installed C package. Its authored 0BSD fixture and relocated consumer
  distinguish correct/no/wrong guest input, selected raw-video fields, loss,
  and refusals. The final local gate passed; the verification report covers
  all eight requirements and 15/15 decisions, and the milestone audit found no
  integration gaps. Recorded timings are local only; no hosted CI run or
  hardware capture was performed. See the [Phase 11
  verification](milestones/v1.3-phases/11-installed-consumer-input-and-raw-video-proof/11-VERIFICATION.md),
  [milestone audit](milestones/v1.3-MILESTONE-AUDIT.md), and [timing
  record](../docs/ci-timings.md).
- **Current public-boundary observation:** The installed C package now exposes
  provisional timestamped input and caller-owned, byte-capacity raw-video
  storage. A separate consumer passes after install relocation with source and
  build trees unavailable. This is a fixture-bounded software observation;
  input/video semantics and API/ABI remain provisional, and it is not a
  hardware or broad compatibility claim. See
  [the public header](../include/duospool/duospool.h),
  [the consumer proof](../scripts/consumer-proof), and [Phase 11
  verification](milestones/v1.3-phases/11-installed-consumer-input-and-raw-video-proof/11-VERIFICATION.md).
- **Historical reports:** The Dec. 1 v1 audit and 2026-12-03 branch/CI notes
  are snapshots, not current remote status. No hosted CI run, push, or staged
  workflow dispatch occurred in v1.1, v1.2, or v1.3. Recheck remote state
  before any external action.
- **Unknowns:** The exact owner image, provenance, declarations, named action,
  expected response, and machine-time bound remain unknown. The provisional
  input/video interface has fixture-level evidence but no stable compatibility
  policy. Manual publisher/edition/scan provenance and redistribution rights
  remain unknown. No hardware capture or physical qualification was performed;
  open profile values remain unresolved by design.

## v1.2 closeout

1. **v1.2 is complete and archived.** Phase 10 documented the owner-approved
  local-play scenario, host/core responsibilities, content boundary, and
  evidence handoff. Verification and the milestone audit passed; no runtime
  host or input/video API was implemented.
2. **Recommended next milestone:** Under the owner's standing delegation,
  recommend a
  bounded installed-consumer feasibility proof for post-step live input and raw
  video using project-authored fixtures. Today's public API exposes neither
  operation, so the proof must exercise a minimal candidate interface as
  provisional test material. The user's request authorizes milestone scoping;
  this recommendation does not freeze API/ABI or authorize a release.
3. **No v1.2 closeout action remains.** The next milestone needs no owner ROM,
  hardware capture, external CI, redistribution, release, or publication.

## Completed milestone record — v1.2

### v1.2 Owner-first Host Workflow Discovery

**Status:** Phase 10 and the v1.2 milestone audit passed. The following record
preserves the original candidate selection and scope that led to v1.2. Its
implementation scope ended with documentation; the future directions below are
not approved by this completed milestone.

**Completed goal:** Document the owner-approved local HuCard play workflow for DuoSpool,
with a concrete start-to-finish scenario and enough host, content, input/output,
and evidence detail to guide a later consumer milestone.

**Original rationale:** The installed package and independent C consumer already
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

## Completed milestone record — v1.3

### Installed-consumer feasibility proof for interactive seams

**Status:** Agent recommendation under the owner's standing delegation,
approved for v1.3 planning and implemented in Phase 11. Verification and the
milestone audit passed all eight requirements with no integration gaps. Owner
resolutions preserve the fixture-only evidence claim, project-owned 0BSD
content boundary, and provisional API/ABI status. This is not hardware
qualification or a compatibility commitment.

**User outcome:** A maintainer can determine whether an interactive host can use
DuoSpool through the installed C package for post-step input and raw-video
observation, with a narrowly judged authored fixture and explicit evidence.

**Bounded goal:** Build the smallest installed-only consumer proof that
exercises post-step input and raw-video access through a candidate interface.
Because today's public API exposes neither operation, the proof scope must
include the smallest interface candidate as explicitly provisional test
material. Use its results to retain, revise, or reject the candidate before any
stable public-contract or compatibility decision. Do not build a desktop UI.

**Why this leads:** Phase 10 and the integration audit identify a direct seam:
the existing public input is a pre-run schedule and public sinks expose PSG/PCM
but not raw video. An independent installed consumer and package proof already
exist, so a fixture-based seam proof is a bounded next step. The narrower
HuC6270 SATB experiment addresses one assumed hardware claim but does not
unblock interactive use. A native macOS host depends on the missing seams and
would add file selection, presentation, device, lifecycle, and packaging
surfaces before they are proven.

**Fan-out and adversarial synthesis:**

- **Product and consumer:** Test the smallest boundary a future host needs;
  this does not implement or validate owner-content play.
- **Architecture and API:** The proof must exercise a provisional input/video
  candidate. Keep the core independent of file systems, physical devices,
  wall clocks, UI, and device output. Do not promise stable ABI compatibility.
- **Code and package:** The existing input schedule is immutable after the
  first machine step, and the public package has no video sink. The core's
  private video path already uses caller-owned, byte-capacity storage and
  variable-length whole-line DSVR records. The installed consumer must be the
  proof boundary; runner-private paths cannot stand in for the public API.
- **CPU, video, and audio:** Verify raw video at the installed consumer boundary
  before host presentation. Keep the selected r1 profile and avoid new hardware
  accuracy claims. Treat absolute input levels and their machine-time ordering
  as candidate semantics; do not imply physical controller polling or response
  timing.
- **Security and rights:** Use project-authored diagnostic fixtures. No owner
  ROM, firmware, system card, private save, or third-party payload is needed.
- **Testing and evidence:** Exercise input after stepping with correct-input,
  no-input, and wrong-input controls; independently judge the guest response
  and selected raw-video fields; bound machine time; make sink capacity/loss,
  invalid updates, release-to-zero, fresh state, and package relocation
  observable. A hash or a second read of the same model is not the oracle.
- **Build, performance, and DevOps:** Reuse the package and local gate. Add no
  dependency or recurring CI job without measured need and a distinct failure
  class.
- **Adversarial challenge:** Adding an interface solely for a test could make a
  weak shape appear validated by construction. Keep input ordering, event
  history, video capacity units, and loss/refusal behavior provisional; use an
  independently judged fixture to retain, revise, or reject the candidate.
  This narrows the evidence claim but does not change the candidate.

| Candidate | Evidence and trade-off | Direction |
|---|---|---|
| Installed-consumer live-input/raw-video proof | Directly tests both documented package gaps; moderate C/package/fixture scope; needs provisional input ordering and variable-record video capacity semantics | Recommended |
| Full native macOS host | Closest to local play but depends on missing seams and increases UI/device/lifecycle/package risk | Defer until the seam proof passes |
| HuC6270 SATB evidence | Narrow source-linked software-model evidence; no physical qualification and no direct consumer progress | Alternate if that claim becomes a support gate |

**Approved and delivered scope:**

- **Include:** Provisional post-step logical input and raw-video surfaces;
  installed package/export and relocation checks; an independent C consumer;
  authored fixture(s) with separately judged guest and raw-video expectations;
  correct/no-input/wrong-input and release controls; machine-time bounds,
  capacity/loss and refusal behavior, fresh-state checks; a source-linked
  decision record and measured local-gate result.
- **Exclude:** Native windowing or file selection, macOS device output, full
  player lifecycle, owner/commercial content, compatibility guarantees, API/ABI
  freeze, hardware capture, broad accuracy claims, and unmotivated CI expansion.
- **Evidence path:** Consumer linked to the installed package with source/build
  trees unavailable; independently judged guest response; selected raw DSVR
  fields checked before host conversion; explicit time, capacity/loss, refusal,
  release, and fresh-instance observations. Do not use runner-private functions
  or hashes alone as correctness evidence. Label model-dependent video/timing
  expectations as assumptions.
- **Cost:** Moderate C API/core, package, consumer, and fixture work. Reuse the
  existing package proof and authored-fixture tooling; run the full local gate
  before commits and record the added stage cost. No new dependency or CI job is
  proposed without measured need and a distinct failure class.
- **Success / stop:** Pass only if a separate installed-package consumer can
  submit input after stepping, judge the independent guest response across
  correct/no/wrong controls, and read non-empty raw video matching narrow
  authored expectations; run time and buffer loss/refusal are bounded and
  visible. Stop if the proof needs private runner paths, lacks an independent
  oracle for either result, cannot define update ordering or bounded loss, or
  expands into a native player, game-compatibility claim, or owner-content
  acceptance.
- **Owner-only gates:** Keep candidate interfaces provisional. Stable
  compatibility/ABI commitments, publication, external content use, physical
  capture, or qualification need separate owner authority. Exact owner-image
  acceptance values remain unresolved; no owner-content approval is needed for
  this authored-fixture proof.

**Strongest alternate — HuC6270 SATB transfer evidence:** The checked manual
copy describes a 256-word transfer, DVSSR high-byte trigger, and following
VBlank start, but does not establish transfer duration or physical behavior.
Publisher, edition, scan provenance, and redistribution rights remain unknown.
A bounded authored-fixture test could refine a software-model claim, not
qualify hardware. See the [SATB source review](research/v1.2-satb-source-review.md).

## Immediate — v1.4 Native macOS Local Play

### Native macOS local-play slice

**Status:** Agent recommendation under the owner's standing delegation, opened
as v1.4 after v1.3 passed verification and audit. Requirements and the Phase
12 roadmap are complete in [the active roadmap](ROADMAP.md) and
[requirements](REQUIREMENTS.md). Implementation has not begun. This is not a
release or API/ABI commitment.

**User outcome:** A user can open one locally selected HuCard image in a small
native macOS app, see the running guest, and control it with keyboard input.
The owned 0BSD fixture is the automated end-to-end example; this does not
accept or qualify a specific owner game.

**Bounded goal:** Build a single-window AppKit host in Objective-C against the
installed C package. Exercise transient read-only file selection, fresh
machine start, bounded input, focus-loss release, raw-video frame presentation,
audio output, reset, and quit. Keep the C core independent of filesystems,
windowing, host clocks, and physical device discovery; the host owns those
edges. The candidate API and video format remain provisional.

**Fan-out and adversarial synthesis:**

- **Product and consumer:** Local-play was the owner-selected v1.2 scenario;
  v1.3 proved the installed input/video seam. A fixture-only window without a
  file-open path would not exercise the selected local-file workflow.
- **Architecture and build:** AppKit with Objective-C calls the C API directly
  and adds no third-party dependency or Swift bridge. Keep emulation in bounded
  worker chunks; prepare immutable frame data before the view draws it.
- **Security and rights:** Use a one-file, read-only open-panel path with
  transient access. Do not persist security-scoped bookmarks or bundle owner
  content. The existing authored 0BSD fixture remains the automated test
  input; owner-game acceptance is a separate gate.
- **Video and audio:** Assemble only complete, version-checked raw records for
  display. Keep presentation separate from guest results. Feed audio through a
  bounded buffer and keep the real-time callback nonblocking; make no hardware
  sample-rate or analog-output claim.
- **Testing and DevOps:** Automate fixture launch, input/release, raw-video,
  reset/quit, and malformed/unsupported-file behavior. Measure the host stages
  locally and add no recurring CI job until a distinct failure class and a
  suitable macOS runner are demonstrated.
- **Adversarial challenge:** A host smoke shell alone would repeat v1.3 and
  overstate progress toward local play. A named owner-game acceptance test
  would require image identity, provenance, declarations, action, response, and
  machine-time bounds that are still unknown. The bounded middle path is a real
  transient file-open flow tested only with the owned fixture.

| Candidate | Evidence and trade-off | Direction |
|---|---|---|
| Native macOS host with transient file-open | Advances local play and exercises event loop, input, raw-video presentation, and audio; macOS-only UI work, but built-in AppKit/AVFAudio keeps dependencies flat. | Recommended |
| Owner-game acceptance first | Enables a named game outcome, but needs the exact entitled image and expected behavior; it blocks reusable host integration on owner-only inputs. | Defer until the owner supplies a concrete acceptance case |
| HuC6270 SATB model evidence | Improves one source-linked software-model claim, but does not advance local play or qualify physical timing. | Alternate if sprite-transfer support becomes a user priority |

**Evidence path:** Build the host against the installed package, open the
generated fixture from scratch storage, and keep source/build trees unavailable
for the consumer run. Report guest progress, machine time, raw video/audio,
and host presentation separately. Test event-loop responsiveness and
nonblocking audio. A matching hash remains repeatability evidence only.

**Cost:** Moderate host, package, and UI test work, with a macOS-specific
target. Use system AppKit and AVFAudio; add no third-party framework. Integrate
focused checks before the full local gate and record measured stage costs.
No hosted-CI claim is made until a suitable runner is actually verified.

**Success / stop:** Pass if the separate host opens the owned fixture through
the public package, shows a moving guest image, applies keyboard input and
focus-loss release, keeps the UI responsive, and delivers bounded audio/video
without overrun. Stop if the host needs runner-private calls, changes the core's
host boundary, blocks the event/audio thread, or requires a stable API promise
or unapproved content.

**Owner-only gates:** Specific owner-game acceptance still needs the exact
image, provenance, declarations, action, response, and machine-time bound.
Signing, notarization, publication, physical hardware capture, and release
remain separate authority gates.

**Primary Apple references used for the host boundary:**

- [NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel?changes=_9)
  provides the native user-selected file flow. Keep the host to one selected
  image and read-only loading; do not persist a bookmark when access is only
  needed for the current run.
- [Accessing files from the macOS App Sandbox](https://developer.apple.com/documentation/Security/accessing-files-from-the-macos-app-sandbox)
  documents the user-selected-file access path for sandboxed apps. The
  milestone does not decide distribution or sandbox packaging; retain only
  transient access if sandboxing is used.
- [NSView drawing](https://developer.apple.com/documentation/appkit/nsview/draw%28_%3A%29?changes=latest_major)
  supports keeping drawing in the view's draw path. Parse and validate complete
  raw records and prepare immutable frame data before drawing rather than
  advancing the machine or decoding untrusted bytes there.
- [AVAudioSourceNode](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1)
  supplies a host audio render block. Treat it as real-time-sensitive: consume
  bounded prepared samples without locks, allocation, file access, or emulator
  stepping in the callback.

These references constrain host integration only. They establish no PC Engine
hardware behavior, audio sample-rate claim, compatibility level, or packaging
decision.

## Near term

- **Owner-game acceptance:** After the native host path exists, accept a named
  game only after the owner confirms the entitled image, provenance,
  declarations, action, expected response, and machine-time bound. See
  decision 0003 and decision 0009.
- **Claim evidence:** Revisit the SATB transfer experiment if sprite loading or
  its support claim becomes a material user outcome. The checked manual copy
  supports a narrow source claim, not physical timing qualification; preserve
  the assumed status otherwise.
- **Multitap:** Treat it as a separate input profile only after a concrete
  multiplayer outcome and independent protocol oracle are selected. Do not
  extend r1's owner-selected two-button scope silently.
- **Claim evidence:** Continue only where a source-backed statement and an
  independent observation change the useful support boundary. The inventory
  itself is complete; do not repeat generic bookkeeping without a measured gap.

## Mid term

- **Base-profile evidence:** Revisit narrow CPU, input, video, and audio claims
  only when an independently judged fixture or a better source can change a
  user-facing support boundary. The SATB transfer is the clearest named
  candidate if sprite loading becomes material; otherwise keep its claim
  assumed and preserve the present scope.
- **Consumer feedback:** After the local host path is usable, use actual
  integration findings to decide whether further API evolution or a new
  platform is warranted. Keep public compatibility policy open until a real
  consumer demonstrates a need.
- **Multitap:** Consider a separate input profile only for a concrete
  multiplayer outcome and with an independent protocol oracle; do not extend
  r1's two-button scope silently.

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
| Phase 10 verification and v1.2 audit | Code/document observations | Six requirements pass; current package input/video gaps are recorded; installed fixture flow is wired | No interactive host session, conventional behavior tests, hosted CI, or hardware qualification |
| Hudson/HuC6270 VDC manual, H7-11/H7-12 | Primary manual, rechecked as page images from a SHA-pinned MiSTer repository object on 2026-12-04 | 256 words, DVSSR high-byte trigger, following-VBlank start; see [source review](research/v1.2-satb-source-review.md) | Page does not state transfer duration or DS timing; original publisher, scan provenance, and redistribution rights remain unknown |
| MAME HuC6270 implementation | Third-party code observation at a pinned current source revision | Compare implementation details and identify questions for a test | Not a hardware specification or independent correctness oracle; see the pinned link in the source review |
| Current branch, remote and hosted CI | Unknown until checked for a specific external action | Avoid stale integration claims | No remote fetch, push or hosted run was performed for this refresh |
| Public header, core input/video code, install rules and consumer proof | Current code observations | Establish the pre-step-only input call, private raw-video route, caller-owned internal video buffer, and existing installed-consumer seam | Implementation behavior is not a hardware specification; candidate interface semantics remain undecided |
| HuC6280, HuC6270 and HuC6260 manual scans hosted by MiSTer | Primary manual content in a third-party mirror, consulted for relevant hardware boundaries | CPU I/O port, digital video records and palette fields | Original publisher/edition/scan provenance is not verified; pages do not define DuoSpool's input API or DSVR serialization, and do not establish analog output or hardware qualification ([HuC6280](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf), [HuC6270](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf), [HuC6260](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6260%20-%20CMOS%20Video%20Color%20Encoder%20Manual.pdf)) |

## Milestone update rule

At each milestone boundary, refresh this roadmap before opening the next GSD
milestone. Reconcile the latest evidence and shipped work, update all four
horizons, fan out on the live decision, challenge and select the strongest
candidate under the owner's standing delegation, then scope its outcome,
boundaries, evidence path, costs, and owner gates. Keep the rolling roadmap
directional; let the GSD requirements and phase-roadmap stages create their
formal artifacts, and leave implementation to phase execution.
