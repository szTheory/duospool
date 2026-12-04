# Roadmap: DuoSpool

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6 including 4.1 and 5.1 ([archived roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9 ([archived roadmap](ROADMAP-v1.1.md))
- 🚧 **v1.2 Owner-first Host Workflow Discovery** — Phase 10

## v1.2 — Owner-first Host Workflow Discovery

## Overview

The owner approved local play of a HuCard image they are entitled to use as
the primary scenario for the existing `pce-hucard-2btn@r1` profile. Discovery
will identify a target host and content path, then recommend a concrete
workflow for a later consumer milestone. The work is limited to documenting
the scenario, reviewing existing consumer evidence, and planning acceptance.
The existing profile evidence is a starting point for discovery.
[Phase 9 verification](milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-VERIFICATION.md)

## Phases

- [ ] **Phase 10: Owner-first Host Workflow Discovery** - Recommend one host and content path for owner-operated local HuCard play, with acceptance evidence and owner decisions identified.

## Phase Details

### Phase 10: Owner-first Host Workflow Discovery

**Goal**: A maintainer can use a documented local HuCard play scenario and its evidence plan to scope a later host consumer for `pce-hucard-2btn@r1`.
**Depends on**: Nothing
**Requirements**: WF-01, HOST-01, CONSUMER-01, CONTENT-01, EVID-01, HANDOFF-01
**Success Criteria** (what must be TRUE):

1. The discovery record defines the owner’s actions from selecting a HuCard image through an observable guest result, with assumptions and a completion condition. It records the owner-stated authority basis, identifies an available source or an unresolved source decision, and states local handling limits. Repository or CI use of game and firmware payloads requires separately established rights; links and hashes serve only as references and identifiers.
2. The discovery record recommends one target host and explains why it fits the scenario. A maintainer can identify which work belongs to the host and which belongs to the deterministic core for content loading, physical and logical input, raw video/audio and presentation, and lifecycle. Any host or platform decision that needs owner approval is explicit.
3. A maintainer can trace the scenario through the existing headless runner and installed C consumer, identify the steps each supports, and see concrete integration gaps and later consumer needs. The recommendation treats the C API as provisional.
4. A maintainer can use the acceptance plan to check guest progress, machine time, raw video, raw audio, and host presentation separately. Each proposed correctness claim names an independent oracle. Hash matches provide repeatability evidence and emulator agreement serves as triage.
5. A downstream maintainer can use the recommendation to scope the next consumer. It records the user outcome, candidate host and content path, acceptance evidence, automated checks, dependencies, major failure cases, costs, and owner decisions needed before implementation.

**Plans**: 1 plan

Plans:
- [ ] 10-01-PLAN.md - Document the owner play workflow, evidence plan, and downstream consumer recommendation.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 10. Owner-first Host Workflow Discovery | 0/1 | Planned | - |
