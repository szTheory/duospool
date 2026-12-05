# Roadmap: DuoSpool

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6, including 4.1 and 5.1; completed 2026-12-01 ([roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9; completed 2026-12-04 ([roadmap](ROADMAP-v1.1.md), [audit](v1.1-MILESTONE-AUDIT.md))
- ✅ **v1.2 Owner-first Host Workflow Discovery** — Phase 10; completed 2026-12-04 ([roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md))
- 🚧 **v1.3 Installed Consumer Input and Raw Video Feasibility** — Phase 11 scoped and approved for execution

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

Phase 10 documented a source-linked local HuCard play scenario, recommended a native macOS host direction, mapped existing consumer gaps, and defined an evidence handoff. No host or API was implemented. See the [archived roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md), and [rolling roadmap](ROLLING-ROADMAP.md) for current direction and evidence limits.

</details>

## v1.3 — Installed Consumer Input and Raw Video Feasibility

## Overview

Phase 10 identified two gaps in the installed C package for the existing
`pce-hucard-2btn@r1` profile. One independent consumer will exercise both
candidate calls against a project-authored fixture. The evidence will inform
whether to retain, revise, or reject the provisional API and ABI. The scope is
installed-consumer feasibility with fixture-specific evidence. The native
player, owner-content acceptance, compatibility commitments, hardware
qualification, and publication require separate scope and authority.
[Rolling roadmap](ROLLING-ROADMAP.md)

## Phases

- [ ] **Phase 11: Installed Consumer Input and Raw Video Proof** - Submit post-step logical input and inspect raw video from a relocated install using an authored fixture.

## Phase Details

### Phase 11: Installed Consumer Input and Raw Video Proof

**Goal**: A maintainer can use an independent consumer of the installed C package to judge whether provisional post-step input and raw-video calls meet the bounded needs of the authored fixture.
**Depends on**: Nothing
**Requirements**: PKG-01, INPUT-01, INPUT-02, VIDEO-01, EVID-01, EVID-02, RIGHTS-01, GATE-01
**Success Criteria** (what must be TRUE):

1. A maintainer can build and run the separate C consumer using the relocated install prefix with the source and build trees unavailable. The fixture record identifies its source, generation recipe, identity, license, and use terms. Generated ROM bytes appear only in build scratch, and repository and package contents exclude commercial content, firmware, private saves, and unapproved third-party payloads.
2. The consumer can submit an ordered logical input level in machine time after the first step, observe the guest response, and release a held level with a zero mask. Invalid or late updates produce an observable refusal distinct from guest failure, with machine state preserved.
3. The consumer receives nonempty raw video records before host conversion in caller-owned storage with capacity expressed in bytes. Constrained or invalid storage makes loss or refusal visible, respectively, without writing beyond the supplied capacity.
4. The authored fixture and independent consumer distinguish correct-input, no-input, and wrong-input guest outcomes and check selected raw-video fields against expectations authored outside the core. Machine-time bounds, fresh-instance behavior, release, capacity and loss, and refusals can be reproduced through the installed C package using direct observations. Model-dependent timing and video expectations are labeled as assumptions.
5. The local `sh scripts/check` gate exercises the installed-consumer proof and detects failed negative controls. Timing reports show the added stage cost. Any new dependency or CI job has measured justification and catches a distinct failure class.

**Plans:** 6/6 plans executed
**Wave 1**
- [x] 11-01-PLAN.md — Prove raw video through the relocated package and enforce buffer bounds.

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 11-02-PLAN.md — Preserve caller input provenance and keep independent stream checks authoritative.

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 11-03-PLAN.md — Version the canonical held and pending state and exercise the decoder.

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 11-04-PLAN.md — Deliver post-step input, compaction, and atomic refusals.

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 11-05-PLAN.md — Prove restored input behavior and original schedule identity across compaction.

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 11-06-PLAN.md — Judge one authored fixture through the installed consumer and measure the gate cost.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 11. Installed Consumer Input and Raw Video Proof | 6/6 | Ready for verification | - |
