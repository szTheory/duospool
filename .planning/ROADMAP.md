# Roadmap: DuoSpool

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6, including 4.1 and 5.1; completed 2026-12-01 ([roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9; completed 2026-12-04 ([roadmap](ROADMAP-v1.1.md), [audit](v1.1-MILESTONE-AUDIT.md))
- ✅ **v1.2 Owner-first Host Workflow Discovery** — Phase 10; completed 2026-12-04 ([roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md))
- ✅ **v1.3 Installed Consumer Input and Raw Video Feasibility** — Phase 11; completed 2026-12-05 ([roadmap](milestones/v1.3-ROADMAP.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md))
- ✅ **v1.4 Native macOS Local Play** — Phase 12; completed 2026-12-09 ([roadmap](milestones/v1.4-ROADMAP.md), [audit](milestones/v1.4-MILESTONE-AUDIT.md))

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

<details>
<summary>✅ v1.4 Native macOS Local Play — 1 phase, 5 plans</summary>

Phase 12 built a separate Objective-C/AppKit host that opens, plays, and resets one local HuCard image through the relocated installed C package, with fixture-bounded keyboard input (zero-mask focus-loss release), complete raw-video presentation, bounded audio through `AVAudioSourceNode`, lifecycle teardown, and a fail-closed native gate. Verification passed 25/26 must-haves; rendered system `NSOpenPanel` automation was owner-waived as a labelled platform limitation. The milestone audit found no blocker and recorded tech debt. No owner-game acceptance, external content, physical capture, signing, or release occurred. See the [archived roadmap](milestones/v1.4-ROADMAP.md), [audit](milestones/v1.4-MILESTONE-AUDIT.md), and [rolling roadmap](ROLLING-ROADMAP.md).

</details>
