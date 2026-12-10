# Requirements: DuoSpool

**Defined:** 2026-12-09
**Core Value:** For every hardware/content profile DuoSpool claims to support, a fresh, deterministic, headless run can reproduce the machine's behavior and show the evidence — guest progress, machine time, raw video, raw audio — that backs the claim.

## v1 Requirements

Requirements for milestone v1.5 Host Integration Breadth. Each maps to a roadmap phase.

### Adapter-Ready Hygiene

- [x] **GATE-03**: The gate closes the v1.4 coverage holes — `consumer-proof all` runs the `ui-shell` app-seam mode and enforces the `NATIVE_APP_PICKER_*` markers, and the `native-host` device-callback assertion waits deterministically for the first callback instead of racing frame publication.
- [x] **EVID-04**: The stale `WINDOWS.md` #5 entry is closed as fixed with code evidence, and the `12-VERIFICATION.md` frontmatter status and `covered_files` paths agree with its body and the archived location.
- [x] **DOC-01**: `docs/integration/libfuturo/` is refreshed against the current local header pin (`f13f3a8`, unpushed and subject to rewrite; re-verify before relying) and records that no durable public ref exists, replacing the assumed/no-repo framing with contract-ref rows.
- [x] **CODE-01**: The bounded IN-01..IN-05 code-review items are fixed or explicitly deferred with a recorded reason, with no behaviour change beyond the listed defects.

### Libretro Core

- [x] **LR-01**: A libretro core target builds as a loadable shared library with a vendored MIT `libretro.h`, a `.info` file, and all required `retro_*` entry points; `retro_api_version` returns 1.
- [x] **LR-02**: `retro_load_game` boots the owned 0BSD HuCard fixture from memory and `retro_run` produces exactly one complete video frame per call in XRGB8888, with a documented fixed geometry and frame rate.
- [x] **LR-03**: The core converts DSVR raw-video records to XRGB8888 and PCM to s16 interleaved stereo at a declared frontend rate; audio never blocks and the batch callback is used.
- [x] **LR-04**: The core polls input once per `retro_run` and maps D-pad, I/II, RUN, and SELECT to the r1 2-button pad, releasing to a zero mask; no multitap, turbo, or core options.
- [x] **LR-05**: `retro_reset` re-boots from the saved content and `retro_unload_game`/`retro_deinit` release all state; `retro_serialize_size` returns 0 so save states, rewind, and run-ahead are explicitly unsupported.
- [x] **LR-06**: A project-owned headless libretro harness loads the core, runs a bounded frame count on the owned fixture, and checks non-black active pixels, deterministic frame and audio digests, reset, and unload; it is a fast-gate stage, and RetroArch is an optional smoke.

### LibFuturo Adapter Fit

- [x] **LF-01**: A DuoSpool LibFuturo adapter implements the basic profile (`lf_create`, `lf_destroy`, `lf_load`, `lf_set_input`, `lf_advance`, `lf_get_profile`, `lf_get_capability`) against the pinned local contract (`f13f3a8`, re-verified before use) and builds against the matching header.
- [x] **LF-02**: The adapter reports media and snapshot capabilities unsupported (`LF_UNSUPPORTED`), and the fit-check exercises those refusals.
- [x] **LF-03**: A fit-check harness runs the adapter against the owned fixture and compares its frame and audio observations with direct DuoSpool runs, recording the result as E0 integration evidence.
- [x] **LF-04**: The adapter documents the frame-boundary input limit, the HuCard-only content limit, and the no-stable-ABI pin; no LibFuturo adoption or compatibility claim is made.

### Evidence and Documentation

- [x] **EVID-05**: A v1.5 integration report records each adapter's evidence, limits, and owner gates; every result is labelled E0 repeatability/integration, not accuracy.
- [x] **DOC-02**: README and ledger/docs are updated to describe the two adapters and their limits without adding a support or compatibility claim.
- [x] **RIGHTS-03**: The vendored `libretro.h` preserves its MIT notice, no GPL core code is copied, LibFuturo's Apache-2.0 notice is preserved, and only the owned 0BSD fixture is used.
- [x] **BUILD-01**: The new host targets and gate stages add no third-party dependency to the core and no recurring CI job; the added stage cost is measured and recorded.

## v2 Requirements

Deferred to a future release. Tracked but not in the current roadmap.

### Adapter Evolution

- **SNAP-01**: Public snapshot/restore functions expose the internal 92,553-byte state.
- **LR-07**: libretro `retro_serialize*` and LibFuturo `LF_CAP_SNAPSHOT` use the public snapshot API.
- **LR-08**: Rewind and run-ahead become available once save states exist.
- **INP-05**: Multitap, turbo, and six-button support under a separate input profile.
- **OPT-01**: Core options for the open profile fields, only if evidence policy can keep fixed bindings for tests.

### Other

- **FID-01**: Host-side pacing, audio-buffer, and input-to-present latency measurements.
- **EVID-06**: Evidence hardening and selective claim promotion (SATB count/trigger, E4 triage over `SingleStepTests/huc6280`).
- **LF-05**: LibFuturo adoption after its expanded contract lands on `main` or a tag and a PCE profile is scoped.

## Out of Scope

Explicitly excluded from v1.5. Documented to prevent scope creep.

| Feature | Reason |
|---------|--------|
| Public snapshot/restore and save states | Deferred to v2; libretro returns `serialize_size = 0` and LibFuturo reports snapshots unsupported |
| Rewind and run-ahead | Depend on save states |
| Multitap, turbo, six-button, mouse | Need a separate input profile and an owner multiplayer outcome |
| Core options | Would make behaviour user-dependent; bind fixed profile values for evidence |
| LibFuturo adoption or contract changes | Its owner's decision; v1.5 is a fit-check only |
| Release, signing, notarization, distribution, publication | Owner authority gates |
| Accuracy, compatibility, or hardware-qualification claims | Core value requires evidence tied to an independent oracle; adapters are integration only |
| SuperGrafx and CD-ROM² | Separate profiles and rights decisions |
| Commercial ROMs, firmware, system cards, disc images, private saves | Rights boundary |

## Traceability

Which phases cover which requirements. Filled during roadmap creation.

| Requirement | Phase | Status |
|-------------|-------|--------|
| GATE-03 | Phase 13 | Complete |
| EVID-04 | Phase 13 | Complete |
| DOC-01 | Phase 13 | Complete |
| CODE-01 | Phase 13 | Complete |
| LR-01 | Phase 14 | Complete |
| LR-02 | Phase 14 | Complete |
| LR-03 | Phase 14 | Complete |
| LR-04 | Phase 14 | Complete |
| LR-05 | Phase 14 | Complete |
| LR-06 | Phase 14 | Complete |
| LF-01 | Phase 15 | Complete |
| LF-02 | Phase 15 | Complete |
| LF-03 | Phase 15 | Complete |
| LF-04 | Phase 15 | Complete |
| EVID-05 | Phase 16 | Complete |
| DOC-02 | Phase 16 | Complete |
| RIGHTS-03 | Phase 16 | Complete |
| BUILD-01 | Phase 16 | Complete |

**Coverage:**
- v1 requirements: 18 total
- Mapped to phases: 18
- Unmapped: 0 ✓

---
*Requirements defined: 2026-12-09*
*Last updated: 2026-12-09 after roadmap creation (18/18 requirements mapped)*
