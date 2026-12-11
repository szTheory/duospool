# DuoSpool Rolling Roadmap

Updated: 2026-12-11
Status: v1.4 is complete and archived, and v1.5 **Host Integration Breadth** is complete and archived (a libretro core plus a bounded LibFuturo fit-check, all E0). Under the owner's standing delegation, v1.6 **HuCard Size-Class Coverage** is complete locally: Phases 17–20 recorded the 128 KiB and 512 KiB plain-mapper mirror rules with ledger evidence, added the two size classes to the loader and mapper, proved them with synthetic fixtures and an independent oracle, verified both host adapters, and prepared `v1.6-preview.1 is prepared for publication from the verified commit`. This is a directional record, not an approval of a public compatibility promise or of any release beyond the prepared preview. Requirements and the phase roadmap are created by the GSD milestone workflow under the owner's standing delegation.

This document tracks direction across milestones. `.planning/ROADMAP.md` tracks
the phase plan for the active GSD milestone. Routine candidate selection and
scope advance under the owner's standing delegation; the recommendation does
not settle public compatibility, rights, hardware qualification, or publication
authority.

## Current footing and evidence freshness

- **v1.6 start (2026-12-10):** The Deck smoke tests of the v1.5 previews
  confirmed the GGGRRRBBB palette fix and the libretro load/black-screen
  diagnostics, and exposed the next compatibility gap: 128 KiB and 512 KiB
  plain HuCards are refused by `ds_size_classify`. v1.6 (Phases 17–20) adds
  those size classes with ledger evidence, synthetic fixtures, an independent
  oracle, adapter verification, and `v1.6-preview.1`. Bonk's black-screen core
  triage remains open and is not in this milestone.
- **Owner decisions:** The base profile remains pce-hucard-2btn@r1. Its selected
  and open values remain unchanged. E4 remains differential triage only. The
  core remains independent of host devices, clocks, filesystems and UI; public
  API/ABI shape remains provisional. See decision 0002, decision 0003 and
  decision 0008.
- **v1.4 code and test observations:** Phase 12 shipped a separate
  Objective-C/AppKit host that builds against the relocated installed C package
  with source and build trees absent. It opens a one-file panel, boots a fresh
  read-only machine, delivers bounded keyboard input with zero-mask focus-loss
  release, validates and presents complete DSVR frames, routes raw PCM through a
  bounded lock-free ring to an `AVAudioSourceNode`, and resets/quits with full
  teardown. A fail-closed `native-host` gate, negative controls, a mutation
  selftest, and a non-proof production-build stage exercise it using only the
  project-owned 0BSD fixture. Verification passed 25/26 must-haves; the rendered
  system `NSOpenPanel` interaction is owner-waived as a labelled platform
  limitation. The milestone audit recorded tech debt but no blocker. See the
  [v1.4 audit](milestones/v1.4-MILESTONE-AUDIT.md), [archived
  roadmap](milestones/v1.4-ROADMAP.md), and
  [requirements](milestones/v1.4-REQUIREMENTS.md).
- **Host integration observations (2026-12-09):** `libretro.h` is MIT with
  `RETRO_API_VERSION` 1 and 25 exported entry points; the latest upstream commit
  read is `ae22debd425c` (2026-11-21). RetroArch is GPLv3, but a dynamically
  loaded core keeps its own licence; DuoSpool is `MIT OR Apache-2.0`. A minimal
  libretro core is roughly 400–800 lines and needs no core API change. The
  sibling `nesturbator` repository has a 17,865-byte `libretro/libretro.c`
  adapter with a vendored header, `.info`, XRGB8888, `need_fullpath = false`,
  and save-state translation.
- **LibFuturo observations (2026-12-09):** `github.com/szTheory/libfuturo` is
  public and Apache-2.0. `main` (`fa1908a`, 2026-11-01) is still the
  synthetic-only candidate: 7 functions and `synthetic-v1`. The expanded
  contract (content load, RGB24/INDEX8, `LF_TIME_FRAME`, snapshots, media
  import, real adapters, macOS/Linux players) lives on feature branches
  `automation/phase3-browser-host` (`51a639c`, 2026-11-10) and
  `automation/phase10-linux-player` (`694ccf8`, 2026-12-06). There are no tags,
  no releases, no stable ABI, and no PCE/TG-16 profile. The current local header
  is `f13f3a8`, on unpushed branch `gsd/phase-01-executable-synthetic-session`;
  it is subject to rewrite, so re-verify the header before relying. There is no
  durable public ref yet: local `main` is `1d62f26` and is far behind, and the
  earlier `fa1908a`/`694ccf8` refs do not carry the expanded contract.
- **Public-boundary observations:** The installed C package exposes 9 functions
  (`abi_version`, `machine_size`, `machine_align`, `boot`, `input_push`, `run`,
  `peek_ram`, `digest`, `refusal_name`). Internal `ds_snapshot`/`ds_restore` is
  complete (92,553 bytes at serial version 9) but not public. PCM is one frame
  per 192 master clocks, about 111,861.8 Hz. A frame is 1,365 master clocks per
  line times 262 or 263 lines, about 60.054 or 59.826 fps.
- **Evidence state (2026-12-09):** 15 ledger entries are `supported` (E1), 55
  are `assumed`, 3 are `open`, and 2 are `deferred`. The v1.4 audit records
  tech debt W-1 to W-5 and code-review items IN-01 to IN-05. `WINDOWS.md` #5 is
  stale (VRAM-to-VRAM DMA and the SATB copy are implemented in
  `src/core/vdc.c`). `12-VERIFICATION.md` frontmatter says `passed` while its
  body says `human_needed`. `consumer-proof all` omits the `ui-shell` app-seam
  mode, so `NATIVE_APP_PICKER_*` is not gate-enforced.
- **Historical reports:** The Dec. 1 v1 audit and 2026-12-03 branch/CI notes are
  snapshots, not current remote status. No hosted CI run, push, or staged
  workflow dispatch occurred in v1.1 through v1.4. Recheck remote state before
  any external action.
- **Unknowns:** Whether a libretro frontend behaves well with a 111,861 Hz
  declared sample rate; whether LibFuturo's expanded contract lands on `main` or
  a tag; whether a PCE profile is scoped there; whether manual publisher,
  edition, scan provenance and redistribution rights can be established; and
  whether any adapter can obtain an oracle independent of DuoSpool's own fixture
  for behaviour beyond repeatability.

## Completed milestone record — v1.2

### v1.2 Owner-first Host Workflow Discovery

**Status:** Phase 10 and the v1.2 milestone audit passed. The record preserves
the original candidate selection and scope. Its implementation scope ended with
documentation; the future directions below are not approved by that milestone.

**Completed goal:** Document the owner-approved local HuCard play workflow for
DuoSpool, with a concrete start-to-finish scenario and enough host, content,
input/output, and evidence detail to guide a later consumer milestone.

**Delivered:** A source-linked scenario and evidence handoff. The exact image,
provenance, declarations, named input, expected response, and bound remain
unresolved prerequisites for later owner-content acceptance.

**Exclusions:** No host, platform, dependency, API/ABI change, game/firmware
payload, hosted CI, hardware capture, physical qualification, or publication was
implemented or authorized.

## Completed milestone record — v1.3

### Installed-consumer feasibility proof for interactive seams

**Status:** Agent recommendation under the owner's standing delegation, approved
for v1.3 planning and implemented in Phase 11. Verification and the milestone
audit passed all eight requirements with no integration gaps.

**User outcome:** A maintainer can determine whether an interactive host can use
DuoSpool through the installed C package for post-step input and raw-video
observation, with a narrowly judged authored fixture and explicit evidence.

**Delivered:** A relocated C consumer can observe fixture input outcomes and
selected raw-video fields, exercise bounded loss and refusals, and preserve
schedule identity through compaction and snapshots. Verification and the
milestone audit passed all eight requirements. Owner resolutions kept content
fixture-only and the API/ABI provisional.

**Exclusions:** No native host, owner-game session, hosted CI run, hardware
capture, stable API/ABI, or compatibility commitment.

## Completed milestone record — v1.4

### Native macOS local-play slice

**Status:** Delivered and archived 2026-12-09. Verification passed 25/26
must-haves; the rendered system `NSOpenPanel` interaction is owner-waived as a
labelled platform limitation. The milestone audit recorded tech debt but no
blocker.

**User outcome:** A user can open one locally selected HuCard image in a small
native macOS app, see the running guest, and control it with keyboard input. The
owned 0BSD fixture is the automated end-to-end example.

**Delivered:** A separate Objective-C/AppKit host in `consumer/macos/` that
builds against the relocated installed C package with source and build trees
absent. It exercises transient read-only selection, fresh machine start, bounded
input with focus-loss release, complete DSVR frame presentation, bounded audio
through a lock-free ring, reset, and quit. A fail-closed `native-host` gate plus
negative controls and a mutation selftest exercise it using only the owned
fixture.

**Retained limits:** Results remain E0 repeatability for one owned fixture; no
accuracy, hardware, analog, compatibility, or stable API/ABI claim is made.
Owner-game acceptance, external content, physical capture/qualification,
signing, notarization, distribution packaging, publication, and release remain
separate authority gates.

## Immediate — v1.6 HuCard Size-Class Coverage

**Status:** Phases 17–20 are complete locally under the owner's standing delegation on 2026-12-11. The GSD milestone is v1.6, Phases 17–20. The five plain HuCard size classes (128 KiB, 256 KiB, 384 KiB, 512 KiB and 1 MiB) are recorded and gate-tested. Both host adapters load the emitted `plain-128k` and `plain-512k` images twice and compare two independent frame and audio digests (E0), with two red-capable controls per adapter; see [the v1.6 integration report](docs/integration/v1.6-integration-report.md). `v1.6-preview.1 is prepared for publication from the verified commit`. This is not a broad compatibility claim; every result is E0 repeatability/integration evidence for the named plain-mapper profile. After `scripts/release-preview v1.6-preview.1` succeeds, the orchestrator updates this roadmap to `v1.6-preview.1 published`.

**User outcome:** A user can load 128 KiB and 512 KiB plain HuCard images and see
the same deterministic bank mapping, typed refusals, and evidence coverage as the
existing 256K/384K/1M classes. The Deck sample makes this the largest explicit
gap: 512 KiB for Dead Moon, Final Soldier, Dragon Saber, Download, Coryoon,
Cadash and Bonk's Revenge; 128 KiB for Blodia and Boxyboy.

**Bounded goal:** Research and record the 128 KiB and 512 KiB plain-mapper mirror
rules in the ledger, implement the two size classes in `src/core/mapper.c` and
the loader, prove them with tagged synthetic `plain-128k`/`plain-512k` fixtures
and an independent oracle, keep unsupported boundaries typed, verify both host
adapters, and ship `v1.6-preview.1`.

**Out of scope:** special HuCard mappers (SF2, Populous, Tennokoe, Arcade Card,
MCGenjin), CD-ROM², SuperGrafx, multitap/turbo, save states, accuracy or
broad-compatibility claims, and Bonk's black-screen core triage. The plain
mapper only.

## Completed milestone record — v1.5 Host Integration Breadth

**Completed 2026-12-10.** Delivered adapter-ready hygiene, the libretro core, the
LibFuturo fit-check, and the integration report; see [the archived
roadmap](milestones/v1.5-ROADMAP.md), [audit](milestones/v1.5-MILESTONE-AUDIT.md),
and [integration report](docs/integration/v1.5-integration-report.md).

### RetroArch (libretro) core and LibFuturo adapter fit

**Status:** Proposed under the owner's standing delegation on 2026-12-09; awaits
owner confirmation. Requirements and the Phase 13+ roadmap are created by the
GSD milestone workflow after confirmation. This is not a release, compatibility,
or LibFuturo adoption decision.

**User outcome:** A user can load DuoSpool as a libretro core in RetroArch (or
any libretro frontend) and run the owned HuCard fixture with video, audio, and
input. A maintainer can evaluate a DuoSpool LibFuturo adapter against a pinned
public contract, with the fit and its limits recorded, without claiming that
LibFuturo player has adopted DuoSpool.

**Bounded goal:** Add host adapters only. Build a `hosts/libretro/` core
(vendored MIT `libretro.h`, `.info`, CMake target) that boots from memory,
runs one frame per `retro_run`, converts DSVR records to XRGB8888, converts PCM
to s16 stereo (resampled to the frontend target), maps a 2-button pad, re-boots
on reset, and returns `serialize_size = 0` so save states, rewind, and run-ahead
are explicitly unsupported. Add a bounded LibFuturo adapter fit-check against
the current local header `f13f3a8` (unpushed; re-verify before use), implementing the basic profile (`lf_create`,
`lf_load`, `lf_set_input`, `lf_advance`, `lf_get_profile`, `lf_get_capability`)
with media and snapshots reported unsupported. Precede both with a small
adapter-ready hygiene phase: refresh the stale LibFuturo integration record,
close the v1.4 gate gaps that would make adapter evidence untrustworthy, and
record the adapter contract decisions.

**Fan-out synthesis (2026-12-09):**

- **Product and consumer:** RetroArch is the largest independent frontend and
  gives an external consumer without adding a dependency to the core. LibFuturo
  is strategically important to the owner but its contract is moving and it has
  no PCE profile, so a pinned fit-check is the honest first step.
- **Architecture and API:** Both adapters are host layers. No core API change is
  required for the libretro path. Public snapshot/restore is deferred; save
  states are explicitly unsupported in v1.5. The adapter owns a singleton
  instance and must fully reset in `retro_deinit`.
- **CPU, video, and audio:** Keep the r1 profile. Use XRGB8888 and a fixed
  canvas or `SET_GEOMETRY`. Declare the real frame rate (59.826 or 60.054 fps by
  line count) and either declare 111,861 Hz or resample to the frontend target.
  Make no accuracy, analog, or hardware-timing claim.
- **Security and rights:** `libretro.h` is MIT; preserve its notice. RetroArch's
  GPLv3 does not force the core's licence. LibFuturo is Apache-2.0-compatible.
  Use only the owned 0BSD fixture; no commercial content, firmware, or disc
  images.
- **Testing and evidence:** Add a project-owned headless libretro harness
  (load, run N frames, non-black active pixels, deterministic frame and audio
  digests, reset, unload) and a LibFuturo fit-check harness that compares
  adapter output with direct DuoSpool runs. RetroArch is an optional independent
  smoke, not a fast-gate dependency. Label all results E0 repeatability and
  integration evidence, not correctness.
- **Build, performance, and DevOps:** Add host targets and gate stages; add no
  core dependency and no recurring CI job until a distinct failure class and a
  suitable runner are measured.
- **Adversarial challenge:** An adapter validated only by a same-owner harness
  can be "validated by construction." The libretro path has an independent
  frontend; the LibFuturo path has a same-owner oracle and must be labelled as a
  fit-check, not independent validation. Do not let adapter convenience widen
  the public API or freeze a provisional shape.

| Candidate | Evidence and trade-off | Direction |
|---|---|---|
| RetroArch / libretro core | Stable API v1, MIT header, adapter-only, independent frontend, ~400–800 lines; `serialize_size = 0` defers the snapshot gap; frame slicing and audio resampling are the main work | **Recommended first** |
| LibFuturo adapter fit | Public Apache-2.0 but `main` is synthetic-only, the expanded contract is branch-specific, no tags, no PCE profile; frame-quantized input and HuCard-only content; medium basic adapter | **Bounded second**, pinned commit |
| Evidence hardening / claim promotion | Highest direct Core Value alignment and no authority gate; roughly 5–10 assumed entries may be promotable by re-scoping; the new MIT HuC6280 single-step corpus is E4 triage only | Strong alternate; fold a hygiene slice into Phase 13 |
| Local-play fidelity | Measurable host-side (pacing, audio buffer, input-to-present); no hardware claim | Later |
| Multitap / 5-player | Smallest capability expansion; needs a named multiplayer outcome and a community-grade protocol oracle | Later, owner scope gate |

**Proposed scope:**

- **Include:** Phase 13 adapter-ready hygiene (refresh
  `docs/integration/libfuturo/` against the current local header pin; close W-4, W-1,
  `WINDOWS.md` #5 and the `12-VERIFICATION.md` contradiction; bound IN-01 to
  IN-05); Phase 14 libretro core plus headless harness and gate; Phase 15
  LibFuturo adapter fit-check plus harness; Phase 16 evidence, limitations,
  README/ledger, and integration report.
- **Exclude:** Public snapshot/restore and save states; rewind and run-ahead;
  multitap, turbo, six-button, mouse; core options beyond fixed bindings;
  LibFuturo contract changes or adoption; commercial content, firmware, disc
  images; release, signing, notarization, distribution, publication; accuracy,
  compatibility, or hardware qualification claims; SuperGrafx and CD-ROM².
- **Evidence path:** The libretro core is loaded by a project-owned headless
  libretro harness that uses the owned 0BSD fixture and checks frame count,
  non-black active pixels, deterministic frame and audio digests, reset, and
  unload; RetroArch is an optional independent smoke. The LibFuturo adapter is
  exercised by a fit-check harness against the pinned local contract and
  compared with direct DuoSpool runs; media and snapshot operations must return
  `LF_UNSUPPORTED`. Every result is E0 repeatability and integration evidence.
- **Cost:** Medium-large. Two host adapters, one hygiene phase, and two new gate
  stages. No new core dependency. Measure the added stage cost before any CI
  expansion.
- **Success / stop:** Pass if the libretro core loads, runs the owned fixture,
  produces a moving image, audio, and input response under a headless harness,
  and resets/unloads cleanly; and if the LibFuturo adapter completes the basic
  profile against the pinned contract with documented input and content limits.
  Stop if either adapter requires a core API change, a public snapshot API, a
  new dependency, a stable ABI promise, commercial content, or a recurring CI
  job; stop if LibFuturo's contract changes faster than the pin can be held.
- **Owner gates:** The libretro core and the LibFuturo fit-check are routine,
  reversible work. LibFuturo adoption or merge is its owner's decision. Release,
  signing, notarization, distribution, publication, external content use,
  physical capture, and qualification remain separate authority gates.

**References used for the host boundary:**

- [libretro.h](https://raw.githubusercontent.com/libretro/libretro-common/master/include/libretro.h)
  (MIT, `RETRO_API_VERSION` 1, 25 exports; latest read `ae22debd425c`,
  2026-11-21).
- [libretro core development](https://docs.libretro.com/development/cores/developing-cores/)
  and [licensing](https://docs.libretro.com/development/licenses/).
- [LibFuturo public repository](https://github.com/szTheory/libfuturo) (public
  `main` `fa1908a`; branch `694ccf8`; current local header `f13f3a8` on an
  unpushed branch, re-verify before use; no durable public ref).
- [Sibling Nesturbator libretro adapter](https://github.com/szTheory/nesturbator/tree/main/libretro)
  as a shape reference, not copied code.

These references constrain host integration only. They establish no PC Engine
hardware behaviour, audio sample-rate claim, compatibility level, or packaging
decision.

## Process and evidence improvements (adopted 2026-12-09)

Source: owner-supplied cross-project advice, verified by five read-only lenses and
recorded in [CROSS-PROJECT-ADVICE.md](research/CROSS-PROJECT-ADVICE.md). These are
adopted candidates, not milestone commitments; each still needs a roadmap slot.

- **Real-time floor in the staged bench job:** derive `mclk/s ÷ 21,477,235` from the
  existing bench data and assert a low floor (e.g. 2×). Never add wall-clock
  thresholds to `bench-check` or the libretro fast-gate stage.
- **Plan-count checkpoint at ~12 plans per phase:** split earlier than v1's Phase 03
  (38 plans) and Phase 02 (22). Apply at Phase 15 planning.
- **Re-baseline the gate budget:** the current gate is 72 stages and ~623 summed
  stage-seconds (not the stale 67 / 505 s); keep focused-stage iteration and one full
  run per commit.
- **Hosted full gate once per milestone (owner-gated):** seven stages have zero
  hosted evidence (`profile-inventory`, `profile-inventory-negatives`, `native-host`,
  `native-host-negatives`, `native-production-build`, `libretro`, `libretro-negatives`).
- **Owner-local diagnostic lane:** a sanctioned, uncommitted `evidence: none`
  investigation that localizes a defect, with a rights-clean twin for any claim.
  No new authority; it never counts as support evidence.
- **Diagnostics:** carry first-fault PC/opcode/stage and keep the last N events, not
  the first N.
- **Routine hygiene:** refresh README and the stale handoff; prune `build/` (~360 MB,
  regenerable). Push/merge of the unpushed line remains an owner decision.

## Near term

- **Evidence hardening / claim promotion:** The strongest non-integration
  candidate. Re-scope a small set of assumed entries to page-literal sentences,
  add MAN-tagged guest rows in the same pinning test, record a per-entry "why
  not promotable" register, and add an E4 differential triage runner over
  `SingleStepTests/huc6280` (MIT, Mesen-generated) that never counts toward
  `supported`. SATB count and high-byte trigger are the clearest narrow
  promotions; duration and DS timing stay assumed.
- **Public snapshot/restore and save states:** Expose the internal 92,553-byte
  snapshot/restore pair as public functions, then add libretro
  `retro_serialize*` and LibFuturo `LF_CAP_SNAPSHOT`. This is the next bounded
  API addition after the adapters, and it is the prerequisite for rewind,
  run-ahead, and cross-process restore.
- **Local-play fidelity:** Measure `CADisplayLink` presentation timestamps,
  audio render-block jitter and underruns, and input-to-present latency; tune
  pacing and ring sizing against numeric bounds. Label results as host-side
  observations, not hardware latency.
- **Multitap:** Only after a named multiplayer outcome and an owner profile-scope
  decision. The protocol facts are community-grade, so an authored fixture and
  explicit assumptions are required.
- **LibFuturo adoption:** Revisit after the expanded header lands on `main` or a
  tagged contract and a PCE profile is scoped. Refresh
  `docs/integration/libfuturo/` from the current local header pin rather than the
  old assumed record.

## Mid term

- **Consumer feedback and API evolution:** Use real RetroArch and LibFuturo
  integration findings to decide whether the provisional API needs a stable
  policy. Keep compatibility open until a second independent consumer
  demonstrates a need.
- **Claim evidence:** Continue only where a source-backed statement and an
  independent observation change a useful support boundary. The inventory is
  complete; avoid generic bookkeeping without a measured gap.
- **Multitap:** A separate input profile only for a concrete multiplayer
  outcome and with an independent protocol oracle; do not extend r1's
  owner-selected two-button scope silently.

## Long term

- **SuperGrafx:** A separate profile only with a named user outcome and a test
  plan for the second HuC6270, HuC6202 VPC mixing, IRQ behaviour, and raw-video
  composition. There is no official HuC6202 datasheet; community notes are
  leads, not oracles.
- **CD-ROM² / Super CD-ROM² / Arcade Card:** Separate media, firmware, storage,
  security, and fixture-rights decisions. The OpenSCD-BIOS clean-room
  replacement improves the rights picture but is immature; original system-card
  firmware remains user-dumped only, and disc images remain a rights gate.
- **Regional and CPU revisions:** Add profiles only when a concrete user outcome
  and evidence path justify them. A selected profile does not prove which
  physical console contains a particular chip revision.
- **Physical qualification:** Requires explicit owner authorization, a defined
  setup, calibration, and an uncertainty record. No claim is made from model
  evidence.

## Provenance and source limits

| Evidence | Classification | Use | Limit |
|---|---|---|---|
| Decision 0002 and the r1 profile | Owner decision | Base HuCard scope and selected/open values | Scope is not a hardware fact |
| Decision 0008 and ledger schema | Owner decision | Evidence-tier meanings and support rules | Structural validation does not prove source interpretation |
| v1.1 through v1.4 verification reports and audits | Code/test observations | Completed source review, bounded evidence, host proof, and local gate | No physical hardware qualification or hosted CI evidence |
| `libretro.h` | MIT header, `RETRO_API_VERSION` 1, 25 exports; latest read `ae22debd425c` 2026-11-21 | Adapter boundary and callback contract | Not a DuoSpool compatibility or accuracy claim |
| RetroArch | GPLv3 frontend | Optional independent smoke | A dynamically loaded core keeps its own licence; not legal advice |
| LibFuturo public repository | Apache-2.0; public `main` `fa1908a` 2026-11-01; branch `694ccf8` 2026-12-06; current local header `f13f3a8` on an unpushed branch, re-verify before use | Adapter fit-check and mismatch record | Experimental, no tags/releases/stable ABI, no PCE profile, no durable public ref; adoption is its owner's decision |
| `SingleStepTests/huc6280` | MIT, Mesen-generated (2025-07) | E4 differential triage only | Emulator agreement is not correctness; never counts toward `supported` |
| Mesen2 hardware-capture fixes | Emulator commit/release observations | Evidence that shared emulator assumptions can be wrong | Captures are not published; not a PCE oracle |
| HuC6280/HuC6270/HuC6260/PSG/HuC62 manuals | Primary manual content in third-party mirrors | Source-backed hardware statements | Publisher, edition, scan provenance, and redistribution rights remain unknown |
| OpenSCD-BIOS v0.11 | Clean-room Super System Card replacement, zlib-style, 2026-11-29 | Future CD rights lead | Very new, incomplete, validated only against a few titles on emulators |
| Apple notarization, Gatekeeper, and Homebrew distribution rules | Apple and Homebrew documentation | Future packaging and distribution | Signing identity, release, and publication are owner gates |

## Milestone update rule

At each milestone boundary, refresh this roadmap before opening the next GSD
milestone. Reconcile the latest evidence and shipped work, update all four
horizons, fan out on the live decision, challenge and select the strongest
candidate under the owner's standing delegation, then scope its outcome,
boundaries, evidence path, costs, and owner gates. Keep the rolling roadmap
directional; let the GSD requirements and phase-roadmap stages create their
formal artifacts, and leave implementation to phase execution.
