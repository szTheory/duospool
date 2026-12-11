# DuoSpool

## What This Is

DuoSpool is an emulator for the NEC / Hudson Soft PC Engine, sold in North
America as the TurboGrafx-16. It aims to emulate explicitly named hardware and
content profiles whose behavior can be understood, reproduced, tested, and
integrated into useful hosts. It is for the owner first, and for developers or
players who want an emulator whose support claims are tied to evidence rather
than an unqualified "works" or "accurate" label.

The name "DuoSpool" is the owner-selected working name. It does not imply
trademark clearance.

## Core Value

For every hardware/content profile DuoSpool claims to support, a fresh,
deterministic, headless run can reproduce the machine's behavior and show the
evidence — guest progress, machine time, raw video, raw audio — that backs the
claim.

If everything else fails, this must hold. A feature that cannot be reproduced
and evidenced is not supported, regardless of how it looks in a frontend.

## Current State

v1.6 (HuCard Size-Class Coverage) is complete and archived. The plain HuCard mapper now covers five size classes — 128 KiB, 256 KiB, 384 KiB, 512 KiB and 1 MiB — with the two new mirror rules (`b mod 16`, `b mod 64`) recorded as assumed/E0 ledger entries, proved by deterministic tagged fixtures against an independent oracle, and loaded by both host adapters twice with equal independent frame/audio digests. `v1.6-preview.1` is published from the verified commit, and the Deck smoke test confirmed 128K/512K admission and gameplay. Every result remains E0 repeatability/integration evidence, not accuracy, compatibility, adoption, or hardware qualification. The [milestone audit](milestones/v1.6-MILESTONE-AUDIT.md) records the remaining non-blocking tech debt, including the libretro size-check vacuity warning (Phase 18 review WR-01) and the stale `boot_order.def` comment (WR-02). See `.planning/ROLLING-ROADMAP.md` for current direction. Recheck volatile branch, remote, and CI state before external actions.

## Current Milestone

None active. The next milestone is not yet defined; `/gsd-new-milestone` creates its requirements and phase roadmap. The rolling roadmap's known candidate is the core video/audio triage from the Deck findings (black screens with admission OK and weak/garbled SFX), which is a separate defect from the size-class work.

<details>
<summary>Completed milestone record: v1.6 HuCard Size-Class Coverage</summary>

**Goal:** A user can load 128 KiB and 512 KiB plain HuCard images and observe the same deterministic bank mapping, typed refusals, and evidence coverage as the existing 256K/384K/1M classes.

**Delivered:** Two new plain-mapper size classes (`DS_SIZE_128K` = 4 with `b % 16`, `DS_SIZE_512K` = 5 with `b % 64`), recorded as assumed/E0 ledger entries (`LED-LOAD-0006`, `LED-LOAD-0007`) and guarded clause-for-clause by the independent `mirror-oracle.awk`. Deterministic `plain-128k` / `plain-512k` tagged fixtures with manifest hashes; oracle-backed banksig cases (256 assertions each); a five-size unmapped case (655 assertions); four red-capable controls; and typed refusals for 192K/768K/8192/1M+8K/2M/2.5M/size_max. Both host adapters load the emitted bytes twice and compare independent frame/audio digests, and `v1.6-preview.1` is published with the module, `.info`, fixture, `SHA256SUMS`, `REVISION`, and `PREVIEW.md`. The milestone audit is `tech_debt` with 13/13 requirements satisfied, 15/15 integration connections WIRED, and 3/3 E2E flows complete.

**Exclusions:** special mappers (SF2, Populous, Tennokoe, Arcade Card, MCGenjin), CD-ROM², SuperGrafx, multitap/turbo, save states, accuracy or broad-compatibility claims, and Bonk's black-screen core triage. The plain mapper only.

</details>

<details>
<summary>Completed milestone record: v1.4 Native macOS Local Play</summary>

**Goal:** A user can open one locally selected HuCard image in a small native macOS host using the installed C package, see the guest run, and control it with keyboard input, while automated acceptance remains limited to the project-authored fixture.

**Delivered:** A separate Objective-C/AppKit host that builds and runs through the relocated installed C package with source/build trees absent. It opens a native one-file panel, boots a fresh machine read-only, delivers bounded keyboard input with zero-mask focus-loss release, validates and presents complete DSVR frames, routes raw PCM through a bounded lock-free ring to an `AVAudioSourceNode`, and resets/quits with full resource teardown. A fail-closed `native-host` gate plus negative controls and a mutation selftest exercise it using only the 0BSD fixture. Verification passed 25/26 must-haves; the rendered system `NSOpenPanel` interaction remains unverified and was owner-waived as a labelled platform limitation. The milestone audit found no blocker and recorded tech debt.

**Exclusions:** Owner-game acceptance, external content, physical capture/qualification, signing, notarization, distribution packaging, publication, and release remain separate authority gates. No stable API/ABI or compatibility claim is made.

</details>

<details>
<summary>Completed milestone record: v1.2 Owner-first Host Workflow Discovery</summary>

**Goal:** Document the owner-approved local HuCard play workflow for the existing `pce-hucard-2btn@r1` profile and define the host, content, interaction, and evidence boundaries needed to guide a later consumer milestone.

**Delivered:** A source-linked scenario and evidence handoff. The exact image, provenance, declarations, named input, expected response, and bound remain unresolved prerequisites for later owner-content acceptance.

**Exclusions:** No host, platform, dependency, API/ABI change, game/firmware payload, hosted CI, hardware capture, physical qualification, or publication was implemented or authorized by this milestone.

</details>

<details>
<summary>Completed milestone record: v1.3 Installed Consumer Input and Raw Video Feasibility</summary>

**Goal:** Prove provisional post-step input and raw video through an independent consumer of the installed C package, using authored-fixture evidence.

**Delivered:** A relocated C consumer can observe fixture input outcomes and selected raw-video fields, exercise bounded loss and refusals, and preserve schedule identity through compaction and snapshots. Verification and the milestone audit passed all eight requirements. Owner resolutions kept content fixture-only and the API/ABI provisional. No native host, owner-game session, hosted CI run, or hardware capture occurred.

</details>

## Requirements

### Validated

- ✓ HuCard content loading with explicit validation and refusal of malformed,
  oversized, or unsupported content — Phase 2 (typed refusals, 22-member enum;
  evidence tier E0, repeatability only; no accuracy claim)
- ✓ A test harness that keeps outcomes distinct (pass, guest failure, timeout,
  harness failure, skip, cancellation, missing artifact) and fails closed on
  missing required checks, calibrated with negative controls — Phase 2
- ✓ One documented local command (`sh scripts/check`) that matches the fast PR
  gate, plus CI that runs the same gate — Phase 2 (first green CI run on
  PR 1; gcc/clang/mawk/gawk evidence is CI plus a one-off local container run)
- ✓ A portable emulation core with explicit per-instance state, no host UI,
  wall-clock, filesystem or device dependence — Phase 2 and 3 (fixed-size
  instance in caller memory, no malloc; machine time in master clocks)
- ✓ Deterministic execution: scripted per-port logical input stamped in machine
  time, fresh isolated instances, bounded runs with absolute deadlines, and
  repeatable outputs, including chunked runs and snapshot/restore that match
  an uninterrupted run — Phase 3 (evidence tier E0, repeatability only)
- ✓ Raw emulated video before host scaling or colour conversion: per-scanline
  records with VCE values and indices, dot-clock divisor, active window, line
  start in master clocks and frame line count, for the background, VRAM
  register interface, both DMAs, palette and dot-clock scope; guest-recorded
  interrupt positions agree with the model — Phase 4 (evidence tier E0
  repeatability; positions are E2 self-consistency and a labelled modelling
  assumption)
- ✓ Sprites drawn from the sprite attribute table into the same raw video
  record (widths, heights, flips, palette bank, priorities, clipping, a
  per-line limit of 16 with the overflow and collision flags reaching guest
  RAM through the status register) — Phase 4.1 (evidence tier E0
  repeatability; no sprite ledger entry is supported, the sprite statements
  are labelled assumptions with their page disagreements recorded)
- ✓ Raw PSG audio: six channels, wave RAM, noise and DDA, a 30-step volume curve, a
  timestamped PSG event log and PCM at one point sample per 192 master clocks,
  judged by hand-written literals in the audio-check stage with a fault sweep and
  toy controls — Phase 5 (evidence tier E0 repeatability; LED-AUD-0005 and
  LED-AUD-0008 are supported at E1 documentary, the other audio entries are
  labelled assumptions; the PSG clock divisor stays an open profile field)
- ✓ PSG LFO: select 1 modulates select 0 by the page-level shifts, with the
  12-bit wrap, the TRG hold and the coupled select-1 step, judged by hand
  literals in a third audio fixture with a shift toy that turns red — Phase 5.1
  (evidence tier E0; only the manual-literal rows are claimed, under divisor 6;
  the restart, the wrap and LED-AUD-0011 are labelled assumptions and no LFO
  rate, depth or timing claim is made)

- ✓ A headless runner and an installed package any outside consumer can use: a
  `.dsin` script format, per-observation artifact files with a manifest that
  `--verify` re-checks, an installed prefix with a C header and `.pc` file, an
  independent C consumer built outside the tree, and a staged fuzz and benchmark
  workflow that stays out of the fast gate; plus the LibFuturo fit record
  (11 assumed-side mismatches, five with a reproducer) — Phase 6 (evidence tier
  E0 repeatability and negative controls; the 540 s CI projection sits at its
  limit and is an estimate until the first real CI run; the LibFuturo side is
  assumed, contract access deferred, decision 7)
- ✓ **WF-01:** A maintainer can follow a documented owner-operated local HuCard
  play scenario through an observable guest result — v1.2 Phase 10; exact
  owner-content acceptance values remain unresolved.
- ✓ **HOST-01:** The discovery record recommends a host direction and maps host
  and core responsibilities — v1.2 Phase 10; native macOS remains a
  recommendation, not an implementation approval.
- ✓ **CONSUMER-01:** The runner and installed C consumer are mapped to the
  scenario with concrete gaps — v1.2 Phase 10; live input and public raw video
  still need an installed-consumer proof.
- ✓ **CONTENT-01:** Local content handling and separate repository/CI rights
  boundaries are documented — v1.2 Phase 10; no image or provenance finding was
  made.
- ✓ **EVID-01:** Guest progress, machine time, raw output, and presentation have
  separate evidence paths and claim limits — v1.2 Phase 10.
- ✓ **HANDOFF-01:** The downstream consumer recommendation records outcome,
  proof order, costs, failure cases, and owner gates — v1.2 Phase 10.
- ✓ **PKG-01, INPUT-01, INPUT-02, VIDEO-01, EVID-01, EVID-02, RIGHTS-01,
  GATE-01:** The relocated installed C consumer proves fixture-bounded input,
  raw-video, rights, and gate behavior — v1.3 Phase 11; see the archived
  [requirements](.planning/milestones/v1.3-REQUIREMENTS.md) and
  [verification](.planning/milestones/v1.3-phases/11-installed-consumer-input-and-raw-video-proof/11-VERIFICATION.md).
- ✓ **HOST-02, FILE-01, HOST-03, INPUT-03, VIDEO-02, AUD-04, HOST-04, HOST-05,
  EVID-03, RIGHTS-02, GATE-02:** A native macOS AppKit host opens, plays, and
  resets one local HuCard image through the installed C package, with
  fixture-bounded input, complete raw-video presentation, bounded audio,
  lifecycle teardown, and a fail-closed native gate — v1.4 Phase 12; rendered
  system `NSOpenPanel` automation remains an owner-waived platform limitation.
  See the archived [requirements](.planning/milestones/v1.4-REQUIREMENTS.md) and
  [audit](.planning/v1.4-MILESTONE-AUDIT.md).
- ✓ **GATE-03, EVID-04, DOC-01, CODE-01, LR-01..LR-06, LF-01..LF-04, EVID-05,
  DOC-02, RIGHTS-03, BUILD-01:** v1.5 Host Integration Breadth delivered the
  adapter-ready hygiene, the libretro core, the LibFuturo fit-check, and the
  integration evidence and documentation. Every adapter result is E0
  repeatability/integration evidence only; no support, compatibility, accuracy,
  or adoption claim is made. See the
  [integration report](docs/integration/v1.5-integration-report.md) and the
  [requirements](.planning/REQUIREMENTS.md).
- ✓ **LOAD-01..LOAD-04, EVID-01, EVID-02, FIX-01..FIX-03, INT-01, INT-02,
  DOC-01, DOC-02:** v1.6 HuCard Size-Class Coverage added the 128 KiB and
  512 KiB plain-mapper classes with `b % 16` / `b % 64` mirror rules,
  deterministic tagged fixtures and oracle-backed conformance, both adapters
  verified with independent frame/audio digests, and `v1.6-preview.1`
  published. Every result is E0 repeatability/integration evidence only. See
  the [audit](.planning/milestones/v1.6-MILESTONE-AUDIT.md) and
  [requirements](.planning/milestones/v1.6-REQUIREMENTS.md).

### Active

(None — the next milestone's requirements will be created by `/gsd-new-milestone`.)

### Out of Scope

The following remain unselected or gated; they are not permanent product
exclusions. Each needs a named user outcome and enough source and test evidence
before it gets a roadmap slot.

- Commercial ROMs, BIOS/system-card firmware, disc images, or private saves in
  the repository or CI — rights boundary; a hash does not grant redistribution
  rights.
- Unqualified "accuracy" or "compatibility" claims (e.g. game lists,
  title-screen screenshots, emulator-to-emulator hash agreement presented as
  correctness) — violates the core value; evidence must be tied to an
  independent oracle or labeled as repeatability only.
- Stable API/ABI and compatibility commitments before a native host exercises
  the provisional input/video candidate — the v1.3 fixture consumer does not
  establish general host needs or compatibility policy.
- Adopting LibFuturo as a dependency or contract before a real DuoSpool
  core/consumer proof — it is an integration candidate only.
- Owner-game acceptance before the owner supplies the exact entitled image,
  provenance, declarations, action, expected response, and machine-time bound.
- Copying a sibling project's license, CI machinery, release policy, or field
  layouts — sibling projects are engineering evidence, not inherited policy.
- Physical-hardware qualification claims without recorded setup and
  uncertainty — not available yet; requires explicit owner gate.

## Context

**Domain (source-backed, to be refined by research).** The PC Engine family is
built around the HuC6280 CPU (a 65C02 derivative with an MMU, timer, I/O port
and integrated PSG), the HuC6270 VDC (video display controller) and the HuC6260
VCE (video colour encoder). HuCards are the base content format; some special
cartridges carry extra hardware. The family extends to CD-ROM² and Super CD-ROM²
(system-card firmware, disc tracks, CD-DA and ADPCM audio, extra RAM, persistent
backup memory), Arcade Card, SuperGrafx (a second HuC6270 plus a HuC6202 VPC
for priority/mixing), multitap and other peripherals. Regional variants
(PC Engine vs TurboGrafx-16) differ at least in physical form and in reported
signal and content-protection behavior; the exact differences that matter for
emulation are a research item.

**Engineering lessons (from `.planning/bootstrap/EMULATOR-DNA.md`).** These
practices transfer from sibling emulator projects and LibFuturo: explicit
per-instance state, early headless consumer, installed-package proof, named
profiles, independent oracles, fixture manifests, distinct test outcomes,
fail-closed inventories, staged CI, and source-attributed profiling. These are
engineering evidence, not PC Engine hardware facts.

**Research leads and evidence limits.** Manufacturer HuC6280/HuC6270/HuC6260
manual scans are available through a community mirror; verify each page and
claim and do not infer redistribution rights from the mirror. MAME's current
PC Engine driver is implementation evidence, while MiSTer's SuperGrafx notes
and TurboSharp's console measurements are reverse-engineering leads with
stated uncertainty. Rights-cleared test programs must be assessed individually
before use as fixtures. See `.planning/ROLLING-ROADMAP.md` for the dated source
links and current decision-specific provenance.

**LibFuturo.** The reviewed C interface is experimental and in-process. It
offers opaque instances, content plus a config ID, a 32-bit logical-button
mask, bounded frame/tick advance with input sampled at advance start,
caller-owned video (gray8/RGB24/index8) and S16 interleaved audio buffers,
profile/capability queries, and optional persistent media. It has no PC Engine
profile or adapter. Potential mismatches to test: input sample point vs
raster-timed behavior, multitap/turbo input, single content span vs HuCard +
system card + CD tracks, PC Engine palette/geometry/variable timing, audio
cadence.

**Project state.** v1, v1.1, v1.2, v1.3, v1.4, v1.5, and v1.6 are complete. The repository has a C11/CMake/Ninja core, the named base HuCard profile, HuC6280 execution and input, raw VCE/VDC video and PSG audio outputs, authored diagnostics, snapshot/restore, a headless runner, a relocated installed-consumer proof for provisional input/video, staged fuzzing and benchmarking, a libretro core, and a LibFuturo fit-check. The plain HuCard mapper covers five sizes (128 KiB, 256 KiB, 384 KiB, 512 KiB, 1 MiB). A native macOS AppKit host in `consumer/macos/` builds against the installed package and demonstrates fixture-bounded local play (selection, input, raw-video presentation, bounded audio, reset/quit); it is not a release, compatibility, or stable-API/ABI claim. Claim evidence and fixture provenance live in `ledger/`, `profiles/`, `fixtures/`, and `docs/decisions/`; `sh scripts/check` is the local fail-closed gate. Treat profile and milestone records as the authority for exact support claims, and `.planning/ROLLING-ROADMAP.md` as the dated source for changing remote integration status.

## Constraints

- **Rights**: No commercial ROMs, firmware, system cards, disc images, private
  saves, or credentials committed or used in public CI. Fixture admission
  requires recorded provenance and redistribution terms. Why: legal/security
  boundary that a hash or public mirror does not resolve.
- **Core boundary**: Deterministic machine behavior lives in the core; hosts
  own physical input mapping, file selection, wall-clock pacing, audio/video
  devices, UI, and persistent-storage policy. Why: reproducibility and
  portability.
- **Dependencies**: Small, flat, well-justified dependency tree; a small copied
  helper with recorded provenance can beat a new dependency. Why: owner
  preference; lower maintenance and supply-chain cost.
- **Evidence**: Support claims must name the profile and the evidence tier.
  Matching hashes prove repeatability only, unless tied to an independent
  oracle. Why: core value.
- **CI**: The fast PR path stays fast. Fuzzing, broad compatibility matrices,
  and noisy performance tests are staged by measured value. Why: owner
  preference for efficient CI without weakening evidence.
- **Content as attack surface**: Game images, firmware, disc images, save files,
  and archive parsers are security boundaries. Why: untrusted input.
- **Authority gates**: Licensing, repository visibility, public release, game
  and firmware rights, physical-hardware qualification, and external
  publication require explicit owner decisions. Routine reversible work
  advances autonomously.

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| Project name is DuoSpool (working name, not trademark-cleared) | Owner-selected | ✓ Owner decision |
| Target is a PC Engine / TurboGrafx-16 emulator | Owner-selected | ✓ Owner decision |
| Run a source-grounded sibling/LibFuturo review at startup and at each milestone discussion | Owner-selected | ✓ Owner decision |
| Automate useful verification; favor small dependencies; keep CI efficient without reducing evidence | Owner-selected | ✓ Owner decision |
| Close milestones cleanly; target frequent releases when rights, qualification and authority permit | Owner-selected | ✓ Owner decision |
| First vertical slice: base PC Engine/TG-16 profile + HuCard + original diagnostic fixture + headless runner + installed-consumer proof | Established the initial bounded product slice without making it a permanent capability ceiling | ✓ Delivered in v1 |
| Exact first profile (region, console revision, CPU revision HuC6280 vs HuC6280A, video timing) | Requires research and owner input | → docs/decisions/0002-first-profile.md (owner-recorded scope; disputed fields open) |
| SuperGrafx, CD-ROM²/Super CD-ROM², Arcade Card, multitap/peripherals in product scope | Each changes architecture, timing, media, rights, and testing cost; must earn a roadmap slot via a named user outcome | — Open (not in v1; not excluded from the North Star) |
| Language and build system | C11 with CMake and Ninja selected after the recorded spike | → docs/decisions/0001-language-build.md (owner-recorded) |
| Owner-first local HuCard play as the primary workflow | The owner selected the scenario; exact content and acceptance values remain unresolved | ✓ Owner decision; documented in v1.2 |
| Host/platform targets, package format | The fixture consumer proved the installed seam; the next bounded host recommendation uses native macOS AppKit and the installed C package | ✓ Delivered in v1.4 as a fixture-bounded native macOS AppKit host; no release or API/ABI commitment |
| Core API/ABI shape and evolution policy | The provisional post-step input and raw-video calls passed a fixture-bounded installed-consumer proof; broader host use and compatibility policy remain unproven | → docs/decisions/0003-api-abi.md; no ABI freeze |
| Installed consumer proof | Prove provisional live input/raw video through the installed package with an authored fixture | ✓ Delivered in v1.3; fixture-bounded, API/ABI remains provisional |
| Native macOS local-play host | An AppKit host over the installed C package proved fixture-bounded local play with automated acceptance | ✓ Delivered in v1.4; rendered system `NSOpenPanel` automation waived as a platform limitation (WINDOWS.md #6) |
| LibFuturo adoption | Candidate only; requires a prototype adapter or a named concrete mismatch | — Open |
| License and repository visibility | Owner authority; do not copy a sibling's or LibFuturo's provisional license | → docs/decisions/0004-licence-visibility.md (owner-recorded) |
| CPU/video/audio timing fidelity targets, performance budget | Requires research and measurement | — Open |
| Save-state, replay, debugger scope | Not selected | — Open |
| First homebrew/game and fixture rights | Owner/rights decision; authored fixtures preferred for the fast suite | → docs/decisions/0005-fixture-rights.md (owner-recorded) |
| Release policy details | Owner authority | — Open |
| CI provider | Thin wrapper around scripts/check; workflow is Phase 2 | → docs/decisions/0006-ci-provider.md (owner-recorded) |
| Copied-code provenance rule | Owner principle: small flat dependency tree, copy with provenance over a new dep | → docs/decisions/0007-copied-code-provenance.md (owner-recorded principle) |
| Evidence-tier policy (E4 triage only) | Emulator agreement can triage disagreements but cannot establish correctness | → docs/decisions/0008-evidence-tier-policy.md (owner-recorded and settled 2026-12-01) |
| GSD config: existing `.planning/config.json` preserved; `granularity: standard` added because it was unset (consistent with `nyquist_validation: true`) | Routine, reversible | ✓ Applied at init |
| Adapter-ready hygiene (v1.5 Phase 13) | Closed the v1.4 gate/record gaps; LibFuturo local pin `f13f3a8` recorded as verified-but-non-durable (no public ref, re-verify before reliance) | ✓ Phase 13 complete |
| Libretro core (v1.5 Phase 14) | A loadable core over the installed C package: 25 `retro_*` entry points, 256×240 XRGB8888, 111,862 Hz s16 stereo, 2-button pad, no save states, a dlopen harness and fail-closed gate stages; E0 integration evidence only | ✓ Phase 14 complete |
| LibFuturo adapter fit (v1.5 Phase 15) | A thin adapter over the public C API against the pinned non-durable `f13f3a8` contract; media/snapshot `LF_UNSUPPORTED`; fit-check matches direct runs; E0 only, no adoption claim | ✓ Phase 15 complete |
| Evidence and documentation (v1.5 Phase 16) | One durable v1.5 integration report indexes both adapters' evidence, limits, and owner gates under the E0 label; README and docs describe them without a support claim; the vendored notices are enforced in the existing stages; the added stage cost is measured (13 of 599 s) and no CI job or dependency was added | ✓ Phase 16 complete |
| 128K/512K mirror rules (v1.6 Phase 17) | Both rules are assumed/E0 ledger entries with cited sources and the 512K partial-mirror disagreement recorded; the oracle guards each clause literally and re-derives `b % 16` / `b % 64` independently; the open 768K/192K conflict is narrowed and pinned | ✓ Phase 17 complete |
| Size classes in the loader and mapper (v1.6 Phase 18) | `DS_SIZE_128K` = 4 and `DS_SIZE_512K` = 5 are appended so existing serialized values and digests are unchanged; `mirror_128k` / `mirror_512k` are table-selected at runtime; every unsupported size and boundary stays a typed refusal under size-lenient and size-cap controls | ✓ Phase 18 complete |
| Size-class fixtures and conformance (v1.6 Phase 19) | Tagged synthetic `plain-128k` / `plain-512k` recipes with manifest hashes; banksig cases compare against a freshly generated 640-row oracle; four red-capable controls; both ledger pins resolve as `TEST:` in both directions | ✓ Phase 19 complete |
| Adapter verification and preview release (v1.6 Phase 20) | Both adapters load the emitted bytes twice and compare independent frame/audio digests; README, rolling roadmap, integration report, and release notes state the five-size E0 scope; `v1.6-preview.1` published from the verified commit. The Phase 18 review flags the two-load comparison as able to pass without hashing output (WR-01) — recorded tech debt for the next milestone | ✓ Phase 20 complete |
| Release policy | Owner-recorded cadence: a preview release at the end of each milestone, after the audit and archive, from the merged `main` commit, as a `vX.Y-preview.N` GitHub pre-release; built and published locally by `scripts/release-preview`; no CI release job; E0 only | → docs/decisions/0010-release-policy.md (owner-recorded 2026-12-10) |

## Evolution

This document evolves at phase transitions and milestone boundaries.

**After each phase transition** (via `/gsd-transition`):
1. Requirements invalidated? → Move to Out of Scope with reason
2. Requirements validated? → Move to Validated with phase reference
3. New requirements emerged? → Add to Active
4. Decisions to log? → Add to Key Decisions
5. "What This Is" still accurate? → Update if drifted

**After each milestone** (via `/gsd-complete-milestone`):
1. Full review of all sections
2. Core Value check — still the right priority?
3. Audit Out of Scope — reasons still valid?
4. Update Context with current state
5. Refresh only the sibling/LibFuturo evidence that could change the live decision
6. Keep the active GSD milestone closed until `$gsd-new-milestone` creates its
   requirements and phase roadmap; a rolling-roadmap candidate is not approval

---
*Last updated: 2026-12-11 after completing and archiving milestone v1.6 (HuCard Size-Class Coverage).*
