# Roadmap: DuoSpool

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6, including 4.1 and 5.1; completed 2026-12-01 ([roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9; completed 2026-12-04 ([roadmap](ROADMAP-v1.1.md), [audit](v1.1-MILESTONE-AUDIT.md))
- ✅ **v1.2 Owner-first Host Workflow Discovery** — Phase 10; completed 2026-12-04 ([roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md))
- ✅ **v1.3 Installed Consumer Input and Raw Video Feasibility** — Phase 11; completed 2026-12-05 ([roadmap](milestones/v1.3-ROADMAP.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md))
- 🚧 **v1.4 Native macOS Local Play** — Phase 12

## Completed Phases

<details>
<summary>✅ v1 First Vertical Slice — 8 phases, 114 plans</summary>

See the [archived v1 roadmap](milestones/v1-ROADMAP.md) for phase goals and results.

</details>

<details>
<summary>✅ v1.1 Base HuCard Profile Evidence and Qualification — 3 phases, 3 plans</summary>

See the [v1.1 roadmap](ROADMAP-v1.1.md) and [milestone audit](v1.1-MILESTONE-AUDIT.md).

</details>

<details>
<summary>✅ v1.2 Owner-first Host Workflow Discovery — 1 phase, 1 plan</summary>

Phase 10 documented a source-linked local HuCard play scenario, recommended a native macOS host direction, mapped installed-consumer gaps, and defined an evidence handoff. No host or API was implemented. See the [archived roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md), and [rolling roadmap](ROLLING-ROADMAP.md).

</details>

<details>
<summary>✅ v1.3 Installed Consumer Input and Raw Video Feasibility — 1 phase, 6 plans</summary>

Phase 11 proved fixture-bounded provisional input and raw video through a relocated installed C consumer. Verification and the milestone audit passed. No native host, owner-game acceptance, hosted CI run, or hardware capture occurred. See the [archived roadmap](milestones/v1.3-ROADMAP.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md), and [rolling roadmap](ROLLING-ROADMAP.md).

</details>

## v1.4 — Native macOS Local Play

## Overview

The local-play phase uses the relocated installed C package proven in Phase 11.
It exercises provisional input and raw-video semantics with the existing
`pce-hucard-2btn@r1` profile. Automated acceptance uses the project-owned 0BSD
fixture and generated negative controls. Owner-game acceptance, external content,
physical hardware capture and qualification, signing, notarization, distribution
packaging, publication, and release remain separate authority gates.
See the [rolling roadmap](ROLLING-ROADMAP.md) for the selected direction and
[requirements](REQUIREMENTS.md) for the evidence limits.

Use system frameworks and the existing local gate. Acceptance is automated on
macOS, with no human UAT or CI expansion. The existing fixture has a static
background and a live pad read. Extend its owned source with the presentation
and audio cues needed for this phase, preserving the Phase 11 proof.

## Phases

- [x] **Phase 12: Native macOS Local Play** - Open, play, and reset one local HuCard image in a native AppKit window using the installed C package. (completed 2026-12-09)

## Phase Details

### Phase 12: Native macOS Local Play

**Goal**: A user can select one local HuCard image, see the guest run, control it with a keyboard, hear its audio, and reset or quit from a responsive native macOS host.
**Depends on**: Phase 11
**Requirements**: HOST-02, FILE-01, HOST-03, INPUT-03, VIDEO-02, AUD-04, HOST-04, HOST-05, EVID-03, RIGHTS-02, GATE-02
**Success Criteria** (what must be TRUE):

1. A separate Objective-C/AppKit host builds and runs from the relocated installed C package with the emulator source and build trees unavailable. Automation exercises the native single-file selection flow and follows the selected 0BSD fixture through the normal loader to a fresh guest that advances within a machine-time bound. It verifies read-only, session-scoped access and the absence of retained copies or bookmarks.
2. An automated event-loop check observes input, redraw, reset, and quit being serviced within bounds while the host loads content or runs the machine. Malformed, unsupported, and oversized selections cause a visible refusal and leave no guest running. Reset starts a fresh machine and clears queued input, video, and audio. Failed startup and repeated launch, reset, and quit cycles demonstrate teardown of machine, file, worker, view, and audio resources and no stale guest or output state.
3. Automated keyboard and focus events exercise the selected profile's logical buttons and zero-mask release. The fixture's independently authored guest result distinguishes correct input, no input, wrong input, and release of a previously held button after focus loss.
4. The host presents complete frames prepared from validated installed-package video records. Automated checks observe a changing guest image and reject truncated, malformed, and unsupported records without partial presentation or out-of-bounds access. Separate checks observe raw guest audio reach the macOS render path through bounded host storage, verify observable underflow and overflow, and exercise the production callback under checks for blocking, allocation, file access, and emulator stepping.
5. Automated macOS checks report guest outcome, machine time, raw video, raw audio, and host presentation separately, using direct assertions and negative controls as correctness evidence. They verify the fixture's recorded source, generation recipe, identity, and terms and check repository, package, reports, and CI inputs for disallowed payloads. `sh scripts/check` detects missing or failing host checks and negative controls, exposes focused checks where they provide faster feedback, and records measured stage costs.

**Plans**: 5/5 plans complete

Plans:
**Wave 1**
- [x] 12-01-PLAN.md — Build the installed-package AppKit host and relocated fixture proof.

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 12-02-PLAN.md — Implement native file selection, refusal, and recovery UI.

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 12-03-PLAN.md — Verify input, focus release, reset, and teardown through the installed consumer.

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 12-04-PLAN.md — Assemble complete video frames and deliver bounded audio through the native render path.

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 12-05-PLAN.md — Integrate the fixture-only acceptance suite and fail-closed local gate.
**UI hint**: yes

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 12. Native macOS Local Play | 5/5 | Complete    | 2026-12-09 |
