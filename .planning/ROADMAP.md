# Roadmap: DuoSpool

## Overview

No active milestone. **v1.6 HuCard Size-Class Coverage** shipped on 2026-12-11: the
plain HuCard mapper now covers five size classes (128 KiB, 256 KiB, 384 KiB,
512 KiB and 1 MiB), with the two new mirror rules recorded as assumed/E0 ledger
entries, proved by deterministic synthetic fixtures against an independent
oracle, verified through both host adapters, and shipped as `v1.6-preview.1`.
Every statement remains E0 repeatability/integration evidence for the named
profile; no accuracy or compatibility claim was added. The next milestone is not
yet defined.

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6, including 4.1 and 5.1; completed 2026-12-01 ([roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9; completed 2026-12-04 ([roadmap](ROADMAP-v1.1.md), [audit](v1.1-MILESTONE-AUDIT.md))
- ✅ **v1.2 Owner-first Host Workflow Discovery** — Phase 10; completed 2026-12-04 ([roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md))
- ✅ **v1.3 Installed Consumer Input and Raw Video Feasibility** — Phase 11; completed 2026-12-05 ([roadmap](milestones/v1.3-ROADMAP.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md))
- ✅ **v1.4 Native macOS Local Play** — Phase 12; completed 2026-12-09 ([roadmap](milestones/v1.4-ROADMAP.md), [audit](milestones/v1.4-MILESTONE-AUDIT.md))
- ✅ **v1.5 Host Integration Breadth** — Phases 13–16; completed 2026-12-10 ([roadmap](milestones/v1.5-ROADMAP.md), [audit](milestones/v1.5-MILESTONE-AUDIT.md))
- ✅ **v1.6 HuCard Size-Class Coverage** — Phases 17–20; completed 2026-12-11 ([roadmap](milestones/v1.6-ROADMAP.md), [audit](milestones/v1.6-MILESTONE-AUDIT.md))

## Phases

**Phase Numbering:** integer phases are planned milestone work; phase numbering
continues from v1.6 (which ended at Phase 20).

<details>
<summary>✅ v1.6 HuCard Size-Class Coverage (Phases 17–20) — SHIPPED 2026-12-11</summary>

- [x] Phase 17: Evidence and Mirror-Rule Research — recorded the 128K/512K mirror rules as assumed/E0 ledger entries and guarded both clauses in the independent oracle (completed 2026-12-11)
- [x] Phase 18: Loader and Mapper Size Classes — accepted, classified and mapped the two new sizes while every unsupported boundary stayed a typed refusal (completed 2026-12-11)
- [x] Phase 19: Synthetic Fixtures and Conformance — deterministic tagged fixtures, oracle-backed banksig cases, a five-size unmapped case and four red-capable controls (completed 2026-12-11)
- [x] Phase 20: Host Integration, Documentation, and Preview Release — both adapters verified twice with independent frame/audio digests, the five-size E0 scope documented, and `v1.6-preview.1` shipped (completed 2026-12-11)

See the [archived roadmap](milestones/v1.6-ROADMAP.md) for phase goals and success
criteria, and the [audit](milestones/v1.6-MILESTONE-AUDIT.md) for requirements
coverage, integration, and recorded tech debt.

</details>

<details>
<summary>✅ v1.5 Host Integration Breadth — 4 phases, 15 plans</summary>

Phases 13–16 delivered adapter-ready hygiene, a loadable libretro core, a pinned
LibFuturo adapter fit-check, and the integration evidence and documentation.
Every adapter result is E0 repeatability/integration evidence only. See the
[archived roadmap](milestones/v1.5-ROADMAP.md),
[audit](milestones/v1.5-MILESTONE-AUDIT.md), and
[integration report](docs/integration/v1.5-integration-report.md).

</details>
