# Roadmap: DuoSpool

## Milestones

- ✅ **v1 First Vertical Slice** — Phases 1–6, including 4.1 and 5.1; completed 2026-12-01 ([roadmap](milestones/v1-ROADMAP.md))
- ✅ **v1.1 Base HuCard Profile Evidence and Qualification** — Phases 7–9; completed 2026-12-04 ([roadmap](ROADMAP-v1.1.md), [audit](v1.1-MILESTONE-AUDIT.md))
- ✅ **v1.2 Owner-first Host Workflow Discovery** — Phase 10; completed 2026-12-04 ([roadmap](milestones/v1.2-ROADMAP.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md))
- ✅ **v1.3 Installed Consumer Input and Raw Video Feasibility** — Phase 11; completed 2026-12-05 ([roadmap](milestones/v1.3-ROADMAP.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md))
- ✅ **v1.4 Native macOS Local Play** — Phase 12; completed 2026-12-09 ([roadmap](milestones/v1.4-ROADMAP.md), [audit](milestones/v1.4-MILESTONE-AUDIT.md))
- 🚧 **v1.5 Host Integration Breadth** — Phases 13–16 (in progress)

## Phases

- [x] **Phase 13: Adapter-Ready Hygiene** - Close v1.4 gate gaps and refresh stale records so the two adapters build on a trustworthy, consistent gate (completed 2026-12-09)
- [x] **Phase 14: Libretro Core** - A loadable libretro core boots the owned fixture from memory and emits deterministic frames, audio, and input with no save states (completed 2026-12-09)
- [x] **Phase 15: LibFuturo Adapter Fit** - A bounded LibFuturo adapter fit-check against the pinned contract, reporting media and snapshots unsupported (completed 2026-12-10)
- [x] **Phase 16: Evidence and Documentation** - Integration evidence report plus README/ledger, rights, and dependency/CI-neutrality records (completed 2026-12-10)

## Phase Details

### Phase 13: Adapter-Ready Hygiene
**Goal**: The gate, records, and integration notes are trustworthy and internally consistent before either adapter builds on them
**Depends on**: Nothing
**Requirements**: GATE-03, EVID-04, DOC-01, CODE-01
**Success Criteria** (what must be TRUE):
  1. `consumer-proof all` runs the `ui-shell` app-seam mode and enforces the `NATIVE_APP_PICKER_*` markers, so a gate that skips the app-seam check fails instead of passing silently
  2. The `native-host` device-callback assertion waits deterministically for the first callback, eliminating the boot-timing flake instead of racing frame publication
  3. `WINDOWS.md` #5 is closed as fixed with code evidence, and `12-VERIFICATION.md` frontmatter status and `covered_files` paths agree with its body and archived location
  4. `docs/integration/libfuturo/` is refreshed against the current local header pin (`f13f3a8`, unpushed and subject to rewrite; re-verify before relying) with contract-ref rows and no assumed/no-repo framing
  5. IN-01..IN-05 are fixed or explicitly deferred with a recorded reason, with no behaviour change beyond the listed defects
**Plans**: 4/4 plans complete

Plans:
**Wave 1**
- [x] 13-01-PLAN.md — Enforce ui-shell app-seam coverage in the native gate and a deterministic first-callback wait (GATE-03)
- [x] 13-03-PLAN.md — Pin the local f13f3a8 LibFuturo contract in verified rows and record the non-durable pin (DOC-01)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 13-02-PLAN.md — Fix IN-01..IN-05 host defects: dead fields, atomic init, channel guard, temp+rename, computed fixture count (CODE-01)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 13-04-PLAN.md — Close WINDOWS #5 and reconcile 12-VERIFICATION.md to a passed, archived state (EVID-04)

### Phase 14: Libretro Core
**Goal**: A libretro frontend (e.g. RetroArch) can load DuoSpool, run the owned fixture one frame at a time, and observe bounded, deterministic video, audio, and input with save states explicitly unsupported
**Depends on**: Phase 13
**Requirements**: LR-01, LR-02, LR-03, LR-04, LR-05, LR-06
**Success Criteria** (what must be TRUE):
  1. A libretro frontend can discover and load the core: it builds as a shared library with a vendored MIT `libretro.h`, an `.info` file, and all required `retro_*` entry points returning `retro_api_version` 1
  2. Loading the owned 0BSD HuCard fixture, the frontend receives exactly one complete XRGB8888 frame per `retro_run`, at a documented fixed geometry and frame rate
  3. Raw DSVR video is presented as XRGB8888 and PCM as s16 interleaved stereo at a declared frontend rate, streamed through the batch callback without the core ever blocking
  4. A 2-button pad (D-pad, I, II, RUN, SELECT) drives the game, polling once per `retro_run` and releasing to a zero mask, with no multitap, turbo, or core options
  5. Reset re-boots from the saved content and unload releases all state, while `retro_serialize_size` returns 0 so save states, rewind, and run-ahead are off; a project-owned headless harness proves non-black active pixels, deterministic frame/audio digests, reset, and unload as a fast-gate stage
**Plans**: 4/4 plans complete

Plans:
**Wave 1**
- [x] 14-01-PLAN.md — Vendored MIT header, build target, 25 entry points, in-memory boot, and the one-frame end-to-end tracer (LR-01, LR-02)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 14-02-PLAN.md — Boundary plus carry-over frame slicing, XRGB8888 assembly, deterministic frame digests, and PCM to s16 batch audio (LR-02, LR-03)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 14-03-PLAN.md — 2-button input polling and mapping, reset from saved content, unload and deinit teardown, and save-state refusal (LR-04, LR-05)

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 14-04-PLAN.md — Marker checker, libretro and libretro-negatives gate stages, source mutation, and host README (LR-06)

### Phase 15: LibFuturo Adapter Fit
**Goal**: A DuoSpool LibFuturo adapter builds against the pinned local contract (`f13f3a8`, re-verified before use) and a fit-check demonstrates the basic profile with media and snapshot refusals, recorded as E0 integration evidence without adoption
**Depends on**: Phase 14
**Requirements**: LF-01, LF-02, LF-03, LF-04
**Success Criteria** (what must be TRUE):
  1. The adapter implements the basic profile (`lf_create`, `lf_destroy`, `lf_load`, `lf_set_input`, `lf_advance`, `lf_get_profile`, `lf_get_capability`) against the pinned contract (`f13f3a8`) and builds against the matching header
  2. Media and snapshot capabilities report `LF_UNSUPPORTED`, and the fit-check exercises those refusals so they are observed, not just declared
  3. A fit-check harness runs the adapter against the owned fixture and reports frame and audio observations that match direct DuoSpool runs, recorded as E0 integration evidence
  4. The adapter documents the frame-boundary input limit, the HuCard-only content limit, and the no-stable-ABI pin, with no LibFuturo adoption or compatibility claim
**Plans**: 3/3 plans complete

Plans:
**Wave 1**
- [x] 15-01-PLAN.md — Pinned header, build target, the 12-function adapter, and the one-frame end-to-end tracer (LF-01, LF-03)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 15-02-PLAN.md — Full 60-frame comparison, input schedule, observed refusals, marker checker, and the `libfuturo` gate stage (LF-02, LF-03)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 15-03-PLAN.md — Negatives, adapter README limits, LF-04 enforcement, and the corrected integration note (LF-04)

### Phase 16: Evidence and Documentation
**Goal**: The milestone's integration evidence, documentation, and rights/dependency records are complete and honest, without adding claims or recurring CI
**Depends on**: Phase 14, Phase 15
**Requirements**: EVID-05, DOC-02, RIGHTS-03, BUILD-01
**Success Criteria** (what must be TRUE):
  1. A v1.5 integration report records each adapter's evidence, limits, and owner gates, with every result labelled E0 repeatability/integration rather than accuracy
  2. README and ledger/docs describe the two adapters and their limits without adding a support or compatibility claim
  3. The vendored `libretro.h` preserves its MIT notice, no GPL core code is copied, LibFuturo's Apache-2.0 notice is preserved, and only the owned 0BSD fixture is used
  4. The new host targets and gate stages add no third-party dependency to the core and no recurring CI job, and the added stage cost is measured and recorded
**Plans:** 4/4 plans complete
**Wave 1**
- [x] 16-01-PLAN.md — v1.5 integration report, docs-check report rule, controls, and selftest

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 16-02-PLAN.md — README Host adapters section and index bullets
- [x] 16-03-PLAN.md — vendored notice helpers and negatives in the libretro and libfuturo stages

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 16-04-PLAN.md — local-not-CI stage timing record and report snapshot

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 13. Adapter-Ready Hygiene | 4/4 | Complete    | 2026-12-09 |
| 14. Libretro Core | 4/4 | Complete    | 2026-12-09 |
| 15. LibFuturo Adapter Fit | 3/3 | Complete    | 2026-12-10 |
| 16. Evidence and Documentation | 4/4 | Complete    | 2026-12-10 |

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
