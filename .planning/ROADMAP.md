# Roadmap: DuoSpool

## Overview

v1.6 extends the plain HuCard mapper from three size classes to five. It starts by establishing the 128 KiB and 512 KiB mirror rules from sources and recording them as ledger entries, then implements and proves the two classes with synthetic fixtures and an independent oracle, and finally verifies both host adapters and ships a preview. Every statement remains E0 repeatability/integration evidence for the named profile; no accuracy or compatibility claim is added, and the plain mapper is the only mapper in scope.

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6, including 4.1 and 5.1; completed 2026-12-01 ([roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9; completed 2026-12-04 ([roadmap](ROADMAP-v1.1.md), [audit](v1.1-MILESTONE-AUDIT.md))
- ✅ **v1.2 Owner-first Host Workflow Discovery** — Phase 10; completed 2026-12-04 ([roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md))
- ✅ **v1.3 Installed Consumer Input and Raw Video Feasibility** — Phase 11; completed 2026-12-05 ([roadmap](milestones/v1.3-ROADMAP.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md))
- ✅ **v1.4 Native macOS Local Play** — Phase 12; completed 2026-12-09 ([roadmap](milestones/v1.4-ROADMAP.md), [audit](milestones/v1.4-MILESTONE-AUDIT.md))
- ✅ **v1.5 Host Integration Breadth** — Phases 13–16; completed 2026-12-10 ([roadmap](milestones/v1.5-ROADMAP.md), [audit](milestones/v1.5-MILESTONE-AUDIT.md))
- 🚧 **v1.6 HuCard Size-Class Coverage** — Phases 17–20 (in progress)

## Phases

**Phase Numbering:** integer phases are planned milestone work; phase numbering continues from v1.5 (which ended at Phase 16).

- [x] **Phase 17: Evidence and Mirror-Rule Research** - Establish and record the 128 KiB and 512 KiB mirror rules with sources, tiers, and pins before implementation (completed 2026-12-11)
- [x] **Phase 18: Loader and Mapper Size Classes** - Accept, classify, and map 128 KiB and 512 KiB images while keeping every unsupported boundary typed (completed 2026-12-11)
- [x] **Phase 19: Synthetic Fixtures and Conformance** - Generate tagged 128K/512K fixtures and prove both classes, mirror signatures, tracer reads, and refusals with red-capable controls (completed 2026-12-11)
- [x] **Phase 20: Host Integration, Documentation, and Preview Release** - Verify both adapters on the new sizes, state the scope under E0, and ship `v1.6-preview.1` (completed 2026-12-11)

## Phase Details

### Phase 17: Evidence and Mirror-Rule Research

**Goal**: Primary-source research establishes the 128 KiB and 512 KiB plain-mapper mirror rules and records them as ledger entries, so implementation follows recorded evidence instead of assumed arithmetic.
**Depends on**: Nothing (first phase of v1.6)
**Requirements**: EVID-01, EVID-02
**Success Criteria** (what must be TRUE):
  1. Ledger entries record the 128 KiB and 512 KiB mirror rules with their evidence tier, cited sources, pins, and any disagreements; the open `LED-LOAD-0004` conflict is updated to reflect the recorded rule.
  2. Each rule is stated precisely enough to implement (exact bank arithmetic and boundary behavior) and is either source-backed or explicitly labelled an assumption with its disagreements recorded — the arithmetic is a Phase 17 research outcome, not assumed in this roadmap.
  3. The claim inventory and profile records stay accurate: no new size class is listed as supported and no unqualified compatibility claim is added; new and amended ledger IDs resolve in both directions under the existing checks.
  4. The ledger statement is written in the clause form the independent oracle guards, so the two must change together on purpose and a drifted rule makes the oracle refuse to judge.
**Plans**: 1/1 plans complete
- [x] 17-01-PLAN.md — Record the 128 KiB and 512 KiB mirror rules, guard the clauses in the oracle, reconcile the open conflict and pins, and regenerate the claim inventory

### Phase 18: Loader and Mapper Size Classes

**Goal**: A 128 KiB and a 512 KiB plain HuCard image are accepted, classified as their own size classes, and mapped through the researched mirror rules, while every unsupported size and boundary still returns its typed loader refusal.
**Depends on**: Phase 17
**Requirements**: LOAD-01, LOAD-02, LOAD-03, LOAD-04
**Success Criteria** (what must be TRUE):
  1. A 128 KiB plain image boots and the run record reports its own size class (131072 bytes); a 512 KiB image boots and reports 524288 bytes.
  2. Every bank 0–127 of a 128 KiB and a 512 KiB image reads the file bank given by the researched mirror rule, and the core's size-indexed table agrees with the independent oracle bank by bank.
  3. The size enum, classifier, and size-indexed table gain the two classes without changing existing 256K/384K/1M classification, mapping, digests, or conformance results.
  4. Unsupported sizes and boundaries still return typed refusals (e.g. 192 KiB, 768 KiB, 8192 bytes, 1 MiB + 8 KiB, above the 1 MiB cap), each observed by a negative control, and banks `0x80` and above stay unmapped.
  5. `sh scripts/check` passes with the new classes and no new dependency or recurring CI job.
**Plans:** 1/1 plans complete
- [x] 18-01-PLAN.md — Add the 128 KiB and 512 KiB size classes, flip both former refusal rows to acceptance, prove the boundary refusals with a size-lenient control, and run the full gate

### Phase 19: Synthetic Fixtures and Conformance

**Goal**: The gate generates deterministic `plain-128k` and `plain-512k` fixtures with bank tags, manifest hashes, and provenance, and conformance cases prove both size classes, their mirror signatures, tracer reads, and boundary refusals, with negative controls that turn the gate red.
**Depends on**: Phase 18
**Requirements**: FIX-01, FIX-02, FIX-03
**Success Criteria** (what must be TRUE):
  1. `plain-128k` and `plain-512k` recipes produce the same deterministic LCG stream with per-bank tags; each has a manifest entry with size, sha256, licence, provenance, and the hashed generator spec.
  2. Conformance cases accept both sizes — recorded size, bank signatures over banks 0–127 against the independent oracle, and tracer reads — and the former 128K/512K refusal rows become acceptance cases with new boundary refusals around them.
  3. Negative controls — wrong mirror arithmetic, an off-by-one bank, and a wrong size — each turn the gate red and are shown to fail closed.
  4. The fixtures and inventory stages pass with the new manifest entries and cases, and `sh scripts/check` is green.
**Plans:** 1/1 plans complete

Plans:
- [x] 19-01-PLAN.md — Add tagged 128K/512K fixtures, banksig cases, the five-size unmapped kind, red-capable controls, and ledger pins

### Phase 20: Host Integration, Documentation, and Preview Release

**Goal**: Both host adapters load and boot the new sizes within their existing bounded cap, the project records state the new scope under E0, and `v1.6-preview.1` ships for a Deck smoke test.
**Depends on**: Phase 19
**Requirements**: INT-01, INT-02, DOC-01, DOC-02
**Success Criteria** (what must be TRUE):
  1. The libretro adapter loads and boots 128 KiB and 512 KiB content within its existing 1 MiB cap, and the headless harness observes deterministic frames and audio for each size.
  2. The LibFuturo adapter/fit-check accepts the new sizes through the public API or records the same bounded limit, with its evidence labelled E0 integration.
  3. README, `ROLLING-ROADMAP.md`, the v1.6 integration report, and release notes state the new size-class scope under E0, with no accuracy, compatibility, or adoption claim.
  4. `v1.6-preview.1` is built and published from a clean merged commit via `scripts/release-preview`, attaching the module, `.info`, fixture, `SHA256SUMS`, `REVISION`, and `PREVIEW.md`, with the release stating E0 only.
**Plans:** 1/1 plans complete

Plans:
- [x] 20-01-PLAN.md — Verify both adapters on the 128 KiB and 512 KiB sizes, document the five-size scope under E0, and prepare the `v1.6-preview.1` release text

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 17. Evidence and Mirror-Rule Research | 1/1 | Complete    | 2026-12-11 |
| 18. Loader and Mapper Size Classes | 1/1 | Complete    | 2026-12-11 |
| 19. Synthetic Fixtures and Conformance | 1/1 | Complete    | 2026-12-11 |
| 20. Host Integration, Documentation, and Preview Release | 1/1 | Complete    | 2026-12-11 |

## Completed Phases

<details>
<summary>✅ v1.5 Host Integration Breadth — 4 phases, 15 plans</summary>

Phases 13–16 delivered adapter-ready hygiene, a loadable libretro core, a pinned LibFuturo adapter fit-check, and the integration evidence and documentation. Every adapter result is E0 repeatability/integration evidence only. See the [archived roadmap](milestones/v1.5-ROADMAP.md), [audit](milestones/v1.5-MILESTONE-AUDIT.md), and [integration report](docs/integration/v1.5-integration-report.md).

</details>
