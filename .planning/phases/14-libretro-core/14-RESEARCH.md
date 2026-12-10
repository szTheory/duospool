# Phase 14: Libretro Core - Research

**Researched:** 2026-12-09
**Domain:** Host adapter — a libretro (RetroArch) shared-library core over the DuoSpool public C API
**Confidence:** HIGH on codebase mechanics and libretro ABI; MEDIUM on the few presentation choices left to the planner

## Summary

Phase 14 adds `hosts/libretro/`: a libretro core that a frontend `dlopen`s, boots the owned
0BSD `consumer_io` HuCard fixture from memory, and emits exactly one complete 256×240 XRGB8888
frame plus one s16 stereo audio batch per `retro_run`. It is a pure host adapter: no core API
change, no snapshot/restore, no save states. Every machine fact this adapter needs is already in
the repository and was read in this session; the only external artifact is the canonical MIT
`libretro.h`, which was fetched from upstream at a pinned commit and hash-verified.

The hard mechanics are three: (1) **frame slicing** — the core must turn the public API's
absolute-deadline `duospool_run` into "exactly one complete DSVR frame per `retro_run`" across
262/263-line frame boundaries, with the one-instruction overshoot (≤ 600 master clocks, far less
than one 1365-clock line) handled by carrying the next frame's line-0 record; (2) **DSVR → XRGB8888**
— place each display line's active window at the left edge of a 256-wide row keyed by `active_k`,
black-fill the rest, and expand the 9-bit VCE colour (`RRRGGGBBB`, bits 8-6/5-3/2-0) to 8 bits;
(3) **PCM → s16** — one u32 L/R frame per 192 master clocks, ~1870 frames per 263-line frame,
mapped linearly into s16 interleaved and delivered through the batch callback once per run.

**Primary recommendation:** Build a `MODULE` target `duospool_libretro` in `hosts/libretro/` behind
`DUOSPOOL_BUILD_LIBRETRO` (ON in the `gate` preset), linking the in-tree `duospool` static archive
and the vendored header; implement the 25 `retro_*` entry points over one singleton core state;
drive `retro_run` with a carried line-0 record and a boundary target of `(frame+1)*358995 + 1`;
prove it with a `dlopen` C harness that runs the fixture twice, checks a non-black active colour,
deterministic frame/audio digests, reset, and unload, and gate it with typed markers plus cheap
log-mutation negatives and one source-mutation negative.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
- Fixed geometry 256×240 — **Reversibility:** costly — the `.info` geometry and the harness frame assertions are a frontend-visible contract; changing it later means re-pinning the `.info`, the harness digests and the docs.
- Declared frame rate 59.826 fps (the 263-line NTSC standard) — **Reversibility:** costly — the declared fps is part of the core contract consumed by frontends and the harness.
- DSVR active-window records are presented into the fixed 256×240 surface; the base profile's active width is placed at the left edge with the remaining columns black. The 512-dot mode is not claimed.
- Declared audio sample rate 111,862 Hz native (one sample per 192 master clocks), frontend-owned resampling — **Reversibility:** costly — the declared rate is part of the core contract; the core boundary keeps audio devices and resampling with the host.
- PCM is s16 interleaved stereo through the libretro batch audio callback; the core never blocks.
- One `retro_run` advances to the next complete video-frame boundary (262 or 263 lines), guaranteeing exactly one complete frame per call — **Reversibility:** costly — frame semantics are frontend-visible and evidence-bearing.
- The nominal fps reported to the frontend is 59.826.
- A project-owned C harness `dlopen`s the built shared core and calls the `retro_*` entry points directly, proving frontend-style loadability.
- `hosts/libretro/` is a CMake target behind a `DUOSPOOL_BUILD_LIBRETRO` option (ON in the gate), with a vendored MIT `libretro.h`, an `.info` file, and no new dependency.
- `libretro.h` is vendored from the canonical libretro-common repository at a pinned commit, with the SHA-256 and MIT notice recorded in `PROVENANCE.md`.
- Input: D-pad, I/II, RUN, SELECT map to the r1 2-button pad, polled once per `retro_run`, releasing to a zero mask.
- `retro_serialize_size` returns 0; save states, rewind and run-ahead are explicitly unsupported.
- RetroArch is an optional smoke; the headless harness is the gate.
- Decided autonomously: harness `dlopen`s the built shared library and calls `retro_*` directly; vendor from the canonical libretro-common repo at a pinned commit with SHA-256 + MIT notice in PROVENANCE.md; `hosts/libretro/` CMake target with `DUOSPOOL_BUILD_LIBRETRO`, `.info` file, no new dependency; D-pad/I/II/RUN/SELECT to the r1 pad, poll once per `retro_run`, release to zero; `retro_serialize_size` returns 0; RetroArch optional, harness is the gate.

### Claude's Discretion
- The exact pinned libretro-common commit and the `.info` field wording.
- The harness CLI shape (fixture path, frame count, digest output).
- Whether the core advances by calling `duospool_run` with a video sink per frame or by a bounded loop to the next frame boundary, provided exactly one complete frame is emitted per `retro_run`.

### Deferred Ideas (OUT OF SCOPE)
- In-core audio resampling to a standard rate — deferred; the frontend owns it.
- 512-dot / SuperGrafx geometry — out of scope for this milestone.
- Core options, multitap, turbo, six-button — out of scope (v2 requirements).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| LR-01 | A libretro core target builds as a loadable shared library with a vendored MIT `libretro.h`, a `.info` file, and all required `retro_*` entry points; `retro_api_version` returns 1. | §Standard Stack (vendored header at `ae22debd425c`, SHA-256 `469b0fbe…`), §Architecture Patterns (CMake MODULE target, `.info` fields), §Code Examples (25 entry points) |
| LR-02 | `retro_load_game` boots the owned 0BSD HuCard fixture from memory and `retro_run` produces exactly one complete video frame per call in XRGB8888, with a documented fixed geometry and frame rate. | §Frame Slicing (boundary `358995`, carry-over), §DSVR→XRGB8888 (row = `active_k`, left edge), §Code Examples (frame loop) |
| LR-03 | The core converts DSVR raw-video records to XRGB8888 and PCM to s16 interleaved stereo at a declared frontend rate; audio never blocks and the batch callback is used. | §DSVR→XRGB8888 (9-bit colour expansion), §PCM Cadence (~1870 frames, linear map), §Code Examples (audio batch) |
| LR-04 | The core polls input once per `retro_run` and maps D-pad, I/II, RUN, and SELECT to the r1 2-button pad, releasing to a zero mask; no multitap, turbo, or core options. | §Input Mapping (bit table), §Fixture input effect (palette $0166/$0038/$01C0), §Code Examples (input poll/push) |
| LR-05 | `retro_reset` re-boots from the saved content and `retro_unload_game`/`retro_deinit` release all state; `retro_serialize_size` returns 0 so save states, rewind, and run-ahead are explicitly unsupported. | §Core State and Lifecycle, §Code Examples (serialize stubs), §Validation Architecture |
| LR-06 | A project-owned headless libretro harness loads the core, runs a bounded frame count on the owned fixture, and checks non-black active pixels, deterministic frame and audio digests, reset, and unload; it is a fast-gate stage, and RetroArch is an optional smoke. | §Harness Design, §Validation Architecture (stage + negatives), §Environment Availability |
</phase_requirements>

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Frame boundary slicing (exactly one frame per `retro_run`) | Host adapter (`hosts/libretro/`) | Core (`duospool_run` absolute deadline) | The core only runs to a master-clock bound; the adapter owns the frame contract and the carry-over of the next line-0 record. |
| DSVR → XRGB8888 conversion | Host adapter | — | The core emits raw DSVR records; colour format and surface geometry are frontend-facing presentation, owned by the host layer (project boundary rule). |
| PCM → s16 conversion and audio delivery | Host adapter | Core (raw u32 frames) | The core emits unsigned u32 L/R; the adapter owns the signed conversion and the batch callback. |
| Input polling and mask mapping | Host adapter | Core (`duospool_input_push` schedule) | The frontend's joypad IDs are a host concept; the core takes an absolute pad mask at a machine time. |
| Content validation and boot | Core (`duospool_boot`) | Host adapter (bounds the copy) | Untrusted content is validated by the core loader; the adapter only bounds the bytes it copies. |
| Reset / unload / lifecycle | Host adapter | Core (`duospool_boot` re-run) | The adapter owns the singleton state and re-boots from its saved content copy; the core owns machine state. |
| Save states | — (unsupported) | — | `retro_serialize_size` returns 0; no snapshot API exists in v1.5. |

## Standard Stack

### Core

| Library / Artifact | Version | Purpose | Why Standard |
|--------------------|---------|---------|--------------|
| `libretro.h` (vendored, MIT) | libretro-common commit `ae22debd425c33fe355ac2e51d9a140d7e8b3fa6`, 2026-11-21, 384,327 bytes, SHA-256 `469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da` | The libretro ABI: 25 `retro_*` entry points, callbacks, enums | The canonical header; MIT; `RETRO_API_VERSION` 1. Verified by fetching the pinned commit and matching SHA-256, and by byte-identity with `<home>/projects/superfriendo/libretro/third_party/libretro.h`. |
| DuoSpool public archive (`libduospool.a`, ABI 3) | in-tree `duospool` target | The nine `duospool_*` functions the adapter calls | The adapter is a host over the installed/public API; it must not reach private headers. The archive is PIC and hidden-visibility; linking it into a MODULE works. |
| C11 + CMake `MODULE` library | CMake ≥ 3.25 (preset schema v6) | Build the loadable core | The libretro convention: a loadable module the frontend `dlopen`s. `MODULE` + `PREFIX ""` + `SUFFIX ".dylib"` on Apple matches the sibling `nesturbator` shape. |
| POSIX `dlopen`/`dlsym` | system (`${CMAKE_DL_LIBS}`) | Harness loads the core | The harness proves frontend-style loadability without linking the core. |

### Supporting

| Artifact | Version | Purpose | When to Use |
|----------|---------|---------|-------------|
| `scripts/check` stage registry | in-tree | Register the new `libretro` stage and negatives | One shell gate; fail-closed; typed markers. |
| `scripts/control-mutate` | in-tree | One-line rule-tagged source mutation | The source-mutation negative (plant a wrong geometry or black frame in a scratch copy of `libretro.c`). |
| `src/core/sha256.c` | in-tree | SHA-256 for frame/audio digests in the harness | Compile it into the harness directly; it is project-owned, no new dependency. |
| `fixtures/src/consumer_io.s` → `build/gate/fixtures/consumer-io.pce` | in-tree 0BSD | The owned fixture the harness runs | Built by `fixture-build`; size 262,144; SHA-256 `76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb`. |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Link the in-tree `duospool` archive | Recompile `src/core/*.c` into the module | Recompiling duplicates the core build and bypasses the public API; the phase's point is a host over the public boundary. Link the archive. |
| `MODULE` library | `SHARED` library | A `SHARED` library implies link-time consumers and versioning; libretro cores are loadable modules. Use `MODULE`. |
| dlopen harness | Link the core into the harness | Linking would not prove frontend-style loadability (the explicit LR-01/LR-06 requirement). dlopen is the proof. |
| SHA-256 digest | FNV-1a 64 | SHA-256 matches the project's evidence culture and `src/core/sha256.c` is already in-tree; FNV would need a justification. Use SHA-256. |

**Installation:** none. No package manager runs. The only third-party artifact is the vendored
header, copied from a pinned upstream commit.

**Version verification:** the header was fetched this session from
`https://raw.githubusercontent.com/libretro/libretro-common/ae22debd425c/include/libretro.h` and
hashed (`469b0fbe…`, 384,327 bytes). `RETRO_API_VERSION` is 1.

## Package Legitimacy Audit

> No npm/PyPI/crates installs occur in this phase. The one third-party artifact is a **file copy**
> (the MIT header), so the package-legitimacy seam does not apply; the project's **provenance gate**
> applies instead.

| Artifact | Registry | Age | Downloads | Source Repo | Verdict | Disposition |
|----------|----------|-----|-----------|-------------|---------|-------------|
| `libretro.h` | not a package | upstream commit 2026-11-21 | n/a | `github.com/libretro/libretro-common` | OK (MIT, canonical, hash-verified) | Approved — vendor with `Provenance: PROV-NNNN` marker and PROVENANCE.md entry |

**Packages removed due to [SLOP] verdict:** none.
**Packages flagged as suspicious [SUS]:** none.

*The vendored header is a copy, not a dependency. It must carry a line-start
`Provenance: PROV-NNNN` marker and a full `PROVENANCE.md` entry (see §Vendoring Provenance).*

## Architecture Patterns

### System Architecture Diagram

```
 RetroArch / any frontend
        │  dlopen("duospool_libretro.dylib"); dlsym 25 retro_*
        ▼
 ┌───────────────────────────── hosts/libretro/libretro.c (singleton) ─────────────────────────────┐
 │ retro_load_game(game)                                                                           │
 │   copy game->data (≤1 MiB) ──► duospool_boot(profile pce-hucard-2btn:1, 7 bindings, PCE, none)  │
 │ retro_run()                                                                                     │
 │   input_poll_cb() ─► input_state_cb(port,JOYPAD,0,id) ─► mask ─► duospool_input_push(mask@T)     │
 │   duospool_run(until = (frame+1)*358995 + 1, sinks = [VIDEO 1 MiB, PCM 2048 frames])            │
 │      │                                                                                          │
 │      ├─ VIDEO sink: DSVR v1 line records (64-byte header + u16 index[] + u16 colour[])          │
 │      │     parse in order; carry the next frame's line-0 record; assemble frame `frame`          │
 │      │     display line active_k 0..239 ─► row active_k; active_w pixels at x=0; black fill      │
 │      │     9-bit colour RRRGGGBBB ─► u32 0x00RRGGBB ─► video_refresh_cb(256×240, pitch 1024)     │
 │      └─ PCM sink: u32 L/R per 192 mclk (~1870/frame) ─► s16 interleaved ─► audio_batch_cb()      │
 │ retro_reset()   ─► duospool_boot(saved content) + clear frame/carry/input state                  │
 │ retro_unload_game() ─► free machine block + content copy; retro_deinit() clears the singleton     │
 │ retro_serialize_size() = 0; serialize/unserialize = false (no save states)                        │
 └─────────────────────────────────────────────────────────────────────────────────────────────────┘
        ▲
        │  dlopen + dlsym the same 25 symbols; callbacks capture frames/audio; SHA-256 digests
 ┌──────┴──────────────────────── hosts/libretro/libretro_harness.c (gate) ────────────────────────┐
 │ 2 cycles: load → N frames → reset → N frames → unload; non-black active colour; digest compare   │
 └─────────────────────────────────────────────────────────────────────────────────────────────────┘
```

### Recommended Project Structure
```
hosts/libretro/
├── CMakeLists.txt            # MODULE duospool_libretro + harness, guarded by DUOSPOOL_BUILD_LIBRETRO
├── libretro.c                # the 25 retro_* entry points and the singleton state
├── libretro.h                # vendored canonical header + Provenance marker (unmodified otherwise)
├── duospool_libretro.info    # RetroArch core info (savestate=false, core_options=false)
├── libretro_harness.c        # dlopen harness, typed markers, digest/non-black/reset/unload checks
└── README.md                 # optional: how to load in RetroArch (optional smoke only)
scripts/
└── libretro-check            # validates the harness log (required markers exactly once, values)
tests/gate/libretro/          # optional mini-root if a log-mutation control is expressed as a case
```

### Pattern 1: Singleton core state
**What:** libretro cores are singletons — one static instance per process, fully reset in
`retro_deinit`. The core holds one machine block, one content copy, one video buffer, one PCM
buffer, the carry record, the frame index, the last input mask, and the loaded flag.
**When to use:** always; the frontend calls `retro_init` once and `retro_run` many times.
**Why:** libretro provides no per-instance handle; two machines would need two cores (not this phase).

### Pattern 2: Boundary + carry-over frame slicing
**What:** Each `retro_run` runs to `(frame_index + 1) * FRAME_MCLK + 1` with VIDEO+PCM sinks, parses
the records, presents the frame whose `frame` field equals `frame_index`, and stores the extra
next-frame line-0 record as the carry for the next call.
**When to use:** every `retro_run` after a successful load.
**Why:** the public API stops on an instruction boundary and can overshoot the deadline; `+1`
forces the fold to process the next line-0 event, and the carry restores it to the next frame.

### Pattern 3: Left-edge placement, black fill
**What:** For each display-line record, row = `active_k` (clipped to 0..239), columns 0..`min(active_w,256)-1`
receive the record's colour values, columns beyond are black. `active_x` and `rowWidth` are ignored.
**When to use:** every frame.
**Why:** the locked decision fixes 256×240 and left-aligns the active window; the 512-dot mode is
not claimed. The fixture's `active_x=24` is intentionally discarded.

### Anti-Patterns to Avoid
- **Re-running from an absolute time each call.** `duospool_run` takes an absolute deadline; the
  adapter must track the returned `machine_time` and advance by frame periods, never re-run a
  past bound (the core would return zero steps).
- **Presenting the next frame's line 0 as part of this frame.** Without the carry, the next
  `retro_run` would miss its line 0 and assemble 263 lines from line 1 onward.
- **Calling `duospool_boot` with the frontend's `game->data` after `retro_load_game` returns.**
  With `need_fullpath = false`, the buffer is valid only for the call; the core must copy it.
- **Using `active_x` or `rowWidth` for the libretro surface.** That is the native host's variable-width
  model; the libretro contract is fixed 256 wide.
- **Blocking or sleeping in `retro_run`.** The frontend paces; the core must return promptly.
- **Any core option or `SET_VARIABLES`.** Behaviour must stay fixed for evidence; return false for
  `GET_VARIABLE`/`GET_VARIABLE_UPDATE`.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Content validation | A ROM header/byte-order parser in the adapter | `duospool_boot` | The core declares and checks; a second parser is a correlated-error and security risk. |
| Machine time / frame timing | A wall clock or frame counter in the adapter | `duospool_run` absolute deadlines + `FRAME_MCLK = frame_lines * 1365` | Determinism is the product; host time is forbidden in machine behaviour. |
| DSVR record parsing | A new binary format | The documented DSVR v1 header offsets | Already fixed and asserted in `vid.c`; reusing the offsets keeps one source of truth. |
| SHA-256 | A new hash | `src/core/sha256.c` (project-owned) | No new dependency; matches the evidence culture. |
| Colour expansion | A float colour pipeline | The native host's integer `(v*255+3)/7` rule | Already proven in `HostMedia.m`; integer-only, deterministic. |
| Gate plumbing | A second gate script | `scripts/check` stage registry + `checker` marker rule | The project gate is one command; a new stage must register and print a typed marker. |

**Key insight:** the adapter is deliberately thin. Every non-trivial behaviour already has one
implementation in the core or the native host; the libretro layer only re-expresses it in the
libretro calling convention.

## Vendoring Provenance (libretro.h)

**Verified facts (this session):**
- Canonical path: `libretro/libretro-common/include/libretro.h`.
- Pinned commit: `ae22debd425c33fe355ac2e51d9a140d7e8b3fa6`, authored `2026-11-21T19:14:34Z`,
  message `Resync`; this is also the current `master` tip at fetch time.
- File: 384,327 bytes, SHA-256 `469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da`.
- Byte-identical to `<home>/projects/superfriendo/libretro/third_party/libretro.h`.
- MIT notice, verbatim from the file header:
  `Copyright (C) 2010-2024 The RetroArch team` … `Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, …`
- `#define RETRO_API_VERSION         1` (line 97).
- The older 289,459-byte copy under `<home>/projects/nesturbator/libretro/libretro.h`
  (SHA-256 `bd3398d2…`, `Copyright (C) 2010-2024`) is **not** the current canonical header; do not
  vendor it. The sibling `nesturbator/libretro/libretro.c` (17,865 bytes) is a shape reference only,
  not copied.

**Project mechanism:** `scripts/provenance-check` requires every copied file to carry a line-start
`Provenance: PROV-NNNN` marker and a `PROVENANCE.md` entry with the fields
`id source-url upstream-ref upstream-path license-spdx license-url upstream-notice local-paths
modifications copied-on copied-by maintenance-owner why-copy-not-dependency sync-policy licence-decision`
(`[VERIFIED: scripts/lib/provenance-register.awk:11-14]`). The vendored header must therefore carry
the marker line (prepended as a comment before the MIT notice); record **both** the upstream SHA-256
and the local SHA-256 in the entry, with `modifications: one marker line prepended; remainder
byte-identical to upstream`. `license-spdx: MIT` is on the allowlist. `sync-policy: frozen`.
Do **not** add the project SPDX header to the vendored file; the file keeps its own MIT notice.

**Rights constraints (RIGHTS-03):** the vendored `libretro.h` preserves its MIT notice; the owned
fixture (`consumer_io`) is 0BSD; the adapter code is MIT OR Apache-2.0. No GPL/AGPL code is copied —
the sibling `nesturbator` adapter is read as a shape reference only, and RetroArch (GPLv3) is not
linked: a dynamically loaded core keeps its own licence. The harness uses only `dlopen`, the C
standard library, and the project-owned `sha256.c`.

## Frame Slicing (the exact mechanics)

**Machine timing (verified):**
- `DS_CONST_line_mclk = 1365` (`[VERIFIED: src/core/constants.def:59]`: `DS_CONST(line_mclk, 1365, "LED-VID-0001")`).
- `DS_CONST_raster_phase_mclk = 0` and `DS_CONST_line_sample_offset_mclk = 0`
  (`[VERIFIED: src/core/constants.def:61-62]`). Line `k` starts at `k * 1365`; its `EV_LINE` is at that origin.
- Frame length is the profile binding `lines_per_frame` ∈ {262, 263}
  (`[VERIFIED: src/core/profile_fields.def:28]`: `DS_FIELD(lines_per_frame, OPEN, "", "262|263", "LED-VID-0001")`;
  `[VERIFIED: src/core/beam.c:297-300]`: `return ds_streq(...value, "263") ? 263u : 262u;`).
- 262 lines = **357,630** mclk; 263 lines = **358,995** mclk. The libretro core binds **263**
  (the declared 59.826 fps), so `FRAME_MCLK = 358995`.

**The run loop (verified):** `ds_run` steps whole instructions and stops at the first step with
`machine_time >= until_mclk`, so it can overshoot
(`[VERIFIED: src/core/run.c:119-129]`: `inst->machine_time = inst->machine_time + (uint64_t)ds_cpu_step_obs(inst, obs); … if (inst->machine_time >= request->until_mclk) { break; }`).
The fold at the end of each step uses stamp `machine_time_after - 1`
(`[VERIFIED: src/core/cpu.c:1105]`: `ds_vdc_advance(inst, start + (uint64_t)total - UINT64_C(1), log);`).
Therefore an `EV_LINE` at time `T` is emitted during the first step that ends at `>= T + 1`.

**Overshoot bound:** `ds_max_step_mclk()` is at most **600** master clocks
(`[VERIFIED: src/core/psg.c:21]`: `/* 600 = ds_max_step_mclk(), a run-time value … */`), which is
less than one 1365-clock line. So a run that crosses a frame boundary can emit **at most one**
extra record — the next frame's line 0 — never two.

**Algorithm (carry-over):**
1. After load: `frame = 0`, `carry = empty`, `T = result.machine_time` (0 after boot).
2. On `retro_run`:
   - poll input once; push a pad event at the current `T` if the mask changed (see §Input Mapping);
   - `boundary = (frame + 1) * FRAME_MCLK`; run with VIDEO+PCM sinks to `until = boundary + 1`;
   - parse records in order; the current frame is the records whose `frame` (offset 8) equals `frame`
     and whose `line` (offset 12) runs 0..`frame_lines-1`; a following record with `frame == frame+1`
     and `line == 0` is the carry;
   - present the assembled frame; `frame += 1`; keep the carry.
3. The first call needs no carry: it emits frame 0's lines 0..262 **and** frame 1's line 0.

**Buffer sizing:** the VIDEO sink must hold one frame's records. Worst case is
`(frame_lines + 1) * DS_VID_MAX_REC_BYTES = 264 * 2792 = 737,088` bytes; use **1 MiB**. For the
fixture (`active_w = 256`), each display record is `64 + 1024 = 1088` bytes and the frame is
`240*1088 + 23*64 = 262,592` bytes. The PCM sink must hold `ceil(FRAME_MCLK/192) + 1 = 1871`
frames; use **2048**.

**Why not stop at `boundary` without `+1`:** the stop step may end exactly at `boundary` (fold stamp
`boundary-1`, next line 0 not emitted) or overshoot (fold stamp `>= boundary`, emitted). The result
would be non-deterministic. `+1` + carry is deterministic.

## DSVR → XRGB8888 (exact arithmetic)

**DSVR v1 record header (verified):** 64 bytes, little-endian; one record per frame line.
`[VERIFIED: src/core/vid.c:4-6]`:
`+00 u64 origin  +08 u32 frame  +12 u16 line  +14 u16 frame_lines  +16 u16 rec_bytes  +18 u16 line_mclk  +20 u8 div  +21 u8 vce_cr  +22 u16 active_x  +24 u16 active_w  +26 u16 border  +28 u16 active_k  +30 u8 v_state  +31 u8 flags … +35 u8 version … +56 u64 reserved (zero)`.
The public header states the same:
`[VERIFIED: include/duospool/duospool.h:73-76]`: `its u16 record size is at offset 16, active_w is at offset 24, and its version byte is at offset 35. The payload is u16 index[active_w], then u16 colour[active_w], followed by zero padding; its length is 4 * active_w rounded up to 8 bytes.`

**Payload layout (verified):** `[VERIFIED: src/core/vid.c:351-366]` writes `index[j]` at
`64 + 2*j` and `colour[j]` at `64 + 2*active_w + 2*j`, where `colour[j] = pal_entry(inst, idx)`
(a 9-bit VCE value). A non-display line is the header alone (`rec_bytes = 64`, `active_w = 0`,
`active_x = 0`) and its `active_k` is `0xFFFF` (`[VERIFIED: src/core/vid.c:329]`).

**Colour format (verified):** `[VERIFIED: consumer/macos/HostMedia.m:30-39]`:
```c
uint32_t red   = ((uint32_t)color >> 6u) & 7u;
uint32_t green = ((uint32_t)color >> 3u) & 7u;
uint32_t blue  = (uint32_t)color & 7u;
out[0] = (uint8_t)((red   * 255u + 3u) / 7u);
out[1] = (uint8_t)((green * 255u + 3u) / 7u);
out[2] = (uint8_t)((blue  * 255u + 3u) / 7u);
```
So the 9-bit value is `RRR GGG BBB` (bits 8-6 red, 5-3 green, 2-0 blue). XRGB8888 (native endian,
MSB X ignored) is a `uint32_t` `0x00RRGGBB`; in little-endian memory the bytes are `[B,G,R,0]`.

**Row placement:** for a display-line record, `row = active_k` (the display line index inside VDW;
`0..239` for the fixture's 240-line VDW), clipped to `0..239`. Fill the whole 256-wide row black
first, then write `colour[j]` at column `j` for `j < min(active_w, 256)`. Ignore `active_x` and
`line` for placement (the locked decision left-aligns). Rows with no display line stay black.
The fixture's VDW is 240 lines (`VPR=$0F02`, `VDW=239`, `VCR=4`;
`[VERIFIED: fixtures/lib/bg.inc:27-37]`), so all 240 rows are display lines and the fixture frame is
a solid active colour (palette entry 15 = `$0166`, then `$0038`/`$0007`/`$01C0` by pad outcome).

**Black fill:** `0x00000000`.

**XRGB8888 frame buffer:** 256 × 240 × 4 = 245,760 bytes; `pitch = 256 * 4 = 1024`.
Call `video_refresh_cb(framebuffer, 256, 240, 1024)` once per `retro_run`.

**Pixel format negotiation:** call `environ_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt)` with
`fmt = RETRO_PIXEL_FORMAT_XRGB8888` (`= 1`, `[VERIFIED: libretro.h:5636]`) in `retro_load_game`
(or `retro_init`). If it returns false, `retro_load_game` returns false (the frontend cannot present
the frame). XRGB8888 is the simplest 32-bit format and matches the native host's RGBA conversion.

## PCM Cadence and s16 Conversion

**Source format (verified):** the PCM sink stores one 8-byte frame per 192 master clocks:
`[VERIFIED: src/core/ds_obs.h:23]`: `PCM sink … 8-byte frames … u32 L then u32 R, little-endian, unsigned`.
`[VERIFIED: include/duospool/duospool.h:72-73]`: `PCM: one 8-byte frame (left, then right, each a little-endian u32) for every 192 master clocks of machine time`.
The samples are the **unsigned sums of the six channels**, range `0..6,094,848`
(`[VERIFIED: src/core/ds_psg.h:64]`: `*l and *r are the plain unsigned sums of the six channels (at most 6,094,848)`;
`[VERIFIED: src/core/psg.c:170]`: `6u * 31u * 32768u … (6,094,848)`).

**Samples per frame (computed):** at 263 lines, `FRAME_MCLK = 358,995`; `358995 / 192 = 1869.765625`,
so a frame emits **1869 or 1870** samples (plus at most one with overshoot → 1871 worst case).
The declared pair is consistent: `111862 / 59.826 = 1869.79`, and `111862 * 192 / 358995 = 59.827`
(the declared 59.826 is that rounded). Size the PCM sink for **2048** frames.

**Recommended conversion (integer, deterministic):**
```c
/* 0 -> 0, 6,094,848 -> 32767; unipolar. DC removal is a frontend/presentation concern (the native host
 * applies a first-order high-pass; the libretro core delivers raw signed samples and does not block). */
static int16_t ds_pcm_s16(uint32_t sample)
{
    return (int16_t)(((uint64_t)sample * 32767u) / 6094848u);
}
```
Build `int16_t buf[2 * n]` with `buf[2*i] = l16`, `buf[2*i+1] = r16`, and call
`audio_batch_cb(buf, n)` **once per `retro_run`** with `n = pcm_sink.count`. Ignore a short return
(do not loop or block); optionally count it. Do not use the single-sample `audio_sample_cb`.
An alternative centre map (`sample*65535/6094848 - 32768`) puts silence at `-32768` and is **not**
recommended. A core-side high-pass is deferred (matches the native host but adds state/float).

## Input Mapping

**Core pad mask (verified):** `[VERIFIED: include/duospool/duospool.h:130]`:
`Bits are I, II, SELECT, RUN, UP, RIGHT, DOWN, LEFT from bit 0 to 7, 1 = pressed.`

**libretro joypad IDs (verified):** `[VERIFIED: libretro.h:320-341]`: B=0, Y=1, SELECT=2, START=3,
UP=4, DOWN=5, LEFT=6, RIGHT=7, A=8, X=9.

**Recommended mapping (r1 2-button pad):**

| libretro ID | r1 bit | mask |
|-------------|--------|------|
| `RETRO_DEVICE_ID_JOYPAD_B` | I | `1u << 0` |
| `RETRO_DEVICE_ID_JOYPAD_A` | II | `1u << 1` |
| `RETRO_DEVICE_ID_JOYPAD_SELECT` | SELECT | `1u << 2` |
| `RETRO_DEVICE_ID_JOYPAD_START` | RUN | `1u << 3` |
| `RETRO_DEVICE_ID_JOYPAD_UP` | UP | `1u << 4` |
| `RETRO_DEVICE_ID_JOYPAD_RIGHT` | RIGHT | `1u << 5` |
| `RETRO_DEVICE_ID_JOYPAD_DOWN` | DOWN | `1u << 6` |
| `RETRO_DEVICE_ID_JOYPAD_LEFT` | LEFT | `1u << 7` |

Query each with `input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, id)` after one `input_poll_cb()` per
`retro_run`. The B→I / A→II assignment is a presentation choice (the CONTEXT says only "I/II");
the common PC Engine layout is B=I, A=II. The harness can pin whichever is chosen via the
fixture's I-only outcome.

**Push semantics (verified):** `[VERIFIED: include/duospool/duospool.h:179-180]`:
`merge up to 1024 pending events, ordered by (at, port), at or after the latest returned machine_time. … duplicate pending keys and earlier times are refused. … Each accepted run folds events at or before its returned machine_time into held levels`.
Push **only when the mask changes** from the last pushed mask, at the current `machine_time` (the
start of the frame, which is the previous run's returned time and therefore allowed). This releases
to a zero mask when all buttons are released and never duplicates a pending key. The fixture polls
the pad in a loop, so the held mask applies for the whole frame.

**Fixture input proof (verified):** the fixture changes palette entry 15 by outcome
(`[VERIFIED: fixtures/src/consumer_io.s:120-174]`): neutral `$0166`, I-only `$0038`, other `$0007`,
released-after-held `$01C0`. The harness can press B for a few frames, expect `$0038`, release,
expect `$01C0` — a video-visible proof that input drives the game, without linking the API.

## Core State and Lifecycle

**Singleton state:**
```c
static struct {
    int loaded;
    void *machine_mem;          /* duospool_machine_size(), aligned to duospool_machine_align() */
    duospool_machine *machine;
    uint8_t *content;           /* copy of game->data, length content_len (≤ 1 MiB) */
    size_t content_len;
    uint8_t *video_sink;        /* ≥ 1 MiB, DUOSPOOL_SINK_ALIGN */
    uint8_t *pcm_sink;          /* 2048 * 8 bytes, DUOSPOOL_SINK_ALIGN */
    uint8_t frame[256*240*4];   /* XRGB8888 */
    uint8_t carry[2792]; uint32_t carry_len;  /* next frame's line-0 record */
    uint64_t frame_index;
    uint64_t machine_time;      /* last duospool_run result.machine_time */
    uint32_t last_mask;
    int have_last_mask;
} g;
```

**Lifecycle:**
- `retro_init`: clear the singleton; obtain the log interface if offered.
- `retro_load_game(game)`: require `game != NULL`, `game->data != NULL`, `0 < game->size <= 1048576`;
  copy the content (bounded); allocate the machine block and buffers; `duospool_boot` with
  `profile_id = "pce-hucard-2btn"`, `profile_rev = 1`, `mapper = "plain"`,
  `byte_order = DUOSPOOL_BYTE_ORDER_PCE`, `header = DUOSPOOL_HEADER_NONE`, and the seven open-field
  bindings (`io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=263`,
  `psg_tick_divisor=6`, `content_byte_order=pce`, `content_copier_header=refuse`,
  `powerup_policy=zero`); call `SET_PIXEL_FORMAT` XRGB8888 (require) and `SET_INPUT_DESCRIPTORS`;
  set `frame_index = 0`, clear the carry, `machine_time = boot_result` machine time (0).
  Return false on any refusal, freeing everything.
- `retro_run`: if not loaded, return; do the boundary+carry frame; present video and audio.
- `retro_reset`: if loaded, `duospool_boot` again from the saved `content` copy into the same
  machine block; reset `frame_index`, `machine_time`, carry, and input state. (The machine block is
  overwritten by boot; a fresh boot is deterministic because `powerup_policy=zero`.)
- `retro_unload_game`: free the machine block, content, and buffers; clear `loaded`.
- `retro_deinit`: clear the singleton (idempotent).

**Content cap:** `DS_ROM_CAP` is 1 MiB (`[VERIFIED: src/core/ds_core.h:16]`: `#define DS_ROM_CAP 1048576u`) and
`ds_boot` copies the content into `inst->rom`
(`[VERIFIED: src/core/boot.c:363]`: `__builtin_memcpy(inst->rom, request->content, request->len);`).
`DS_ROM_CAP` is **not** in the public header, so the adapter defines its own
`#define DS_LIBRETRO_MAX_CONTENT 1048576u` with a comment citing the loader cap, and rejects larger
content before allocating. The boot will also refuse `load.too_large`, but the adapter must not
allocate unbounded memory first.

**Alignment:** `duospool_machine_align()` returns `_Alignof(struct ds_instance)`
(`[VERIFIED: src/core/boot.c:36-39]`: `return _Alignof(struct ds_instance);`), which is 8 for a
`uint64_t`-bearing struct; `malloc`/`aligned_alloc` with the returned value is correct. Use a small
portable wrapper (`aligned_alloc` on POSIX, `_aligned_malloc` on MSVC).

**Serialization stubs:** `retro_serialize_size()` returns `0`; `retro_serialize`/`retro_unserialize`
return `false`; `retro_cheat_reset`/`retro_cheat_set` are no-ops; `retro_load_game_special` returns
`false`; `retro_get_memory_data` returns `NULL`; `retro_get_memory_size` returns `0`;
`retro_get_region` returns `RETRO_REGION_NTSC` (`0`); `retro_set_controller_port_device` is a no-op.

**Environment commands (what a minimal core must handle):**

| Command | Action |
|---------|--------|
| `RETRO_ENVIRONMENT_SET_PIXEL_FORMAT` (10) | Accept only `RETRO_PIXEL_FORMAT_XRGB8888`; return true. Reject others. |
| `RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS` (11) | Send the pad descriptor array once; ignore the result. |
| `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` (27) | Store `struct retro_log_callback *`; return true. |
| `RETRO_ENVIRONMENT_GET_CAN_DUPE` (3) | `*(bool*)data = true; return true;` (the core always supplies a frame). |
| `RETRO_ENVIRONMENT_GET_VARIABLE` (15), `GET_VARIABLE_UPDATE` (17) | Return false (no core options). |
| `RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY` (9), `GET_SAVE_DIRECTORY` (31) | Return false (no file I/O). |
| `RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO` (32), `GET_SYSTEM_AV_INFO` | Optional; return false (geometry is fixed). |
| anything else | Return false. |

Constants verified: `SET_PIXEL_FORMAT 10` (`[VERIFIED: libretro.h:865]`),
`SET_INPUT_DESCRIPTORS 11` (`[VERIFIED: libretro.h:882]`), `GET_VARIABLE 15`
(`[VERIFIED: libretro.h:966]`), `GET_LOG_INTERFACE 27` (`[VERIFIED: libretro.h:1243]`),
`SET_SYSTEM_AV_INFO 32` (`[VERIFIED: libretro.h:1365]`), `GET_CAN_DUPE 3`
(`[VERIFIED: libretro.h:763]`).

**AV info:** `retro_get_system_av_info` fills
`geometry = {256, 240, 256, 240, aspect}` and `timing = {59.826, 111862.0}`. `aspect_ratio` is a
presentation choice: `0.0` lets the frontend use `256/240`; `4.0/3.0` states the PCE display aspect.
Recommend `4.0/3.0` and record it in the `.info`/README as fixed. This is the one open presentation
value (see Open Questions).

**`.info` fields (canonical names verified against `libretro-core-info/00_example_libretro.info`):**
`display_name = "NEC - PC Engine / TurboGrafx-16 (DuoSpool)"`, `corename = "duospool"`,
`supported_extensions = "pce"`, `license = "MIT OR Apache-2.0"`, `permissions = ""`,
`authors = "The DuoSpool Authors"`, `categories = "Emulator"`, `manufacturer = "NEC"`,
`systemname = "NEC PC Engine / TurboGrafx-16"`, `systemid = "pce"`,
`supports_no_game = "false"`, `savestate = "false"`, `libretro_saves = "false"`,
`memory_descriptors = "false"`, `core_options = "false"`, `disk_control = "false"`,
`needs_fullpath = "false"`, `input_descriptors = "true"`, `is_experimental = "true"`,
`single_purpose = "true"`, and a `description` that states E0 integration only, no accuracy claim.
Note the field is **`needs_fullpath`**, not `need_fullpath` (the struct field is `need_fullpath`).
Omit `savestate_features`, `database`, `firmware*`.

## Harness Design

**Shape:** a C program `hosts/libretro/libretro_harness.c` built by CMake, linked with
`${CMAKE_DL_LIBS}` and `src/core/sha256.c` (project-owned). It `dlopen`s the module path, `dlsym`s all
25 `retro_*` symbols, installs callbacks, and runs the checks.

**CLI (Claude's discretion):** `libretro_harness --core PATH --rom PATH [--frames N] [--plant NAME]`.
Default `N = 60`. It prints typed markers, e.g.:
```
LIBRETRO_API ok version=1
LIBRETRO_SYSTEM_INFO ok need_fullpath=false
LIBRETRO_AV_INFO ok width=256 height=240 fps=59.826 sample_rate=111862
LIBRETRO_FRAME ok frame=0 width=256 height=240 pitch=1024 nonblack=<n> digest=<sha256>
...
LIBRETRO_AUDIO ok frames=<n> digest=<sha256>
LIBRETRO_INPUT ok i=1 outcome_color=0038 released_color=01C0
LIBRETRO_RESET ok digest_match=1
LIBRETRO_SERIALIZE ok size=0
LIBRETRO_UNLOAD ok
LIBRETRO_RESULT ok frames=60 cycles=2 evidence=E0-repeatability-only
```

**Callbacks:**
- `environment`: handle the commands above; record `SET_PIXEL_FORMAT` acceptance.
- `video_refresh`: check `width==256 && height==240 && pitch==1024 && data!=NULL`; copy/hash the
  frame; count non-black pixels; record the active colour at a known pixel (e.g. `[120][0]`).
- `audio_sample_batch`: check the frame count is in `1862..1872`; hash the s16 stream.
- `input_poll`: increment a poll counter (assert one per `retro_run`).
- `input_state`: return a scripted level for the chosen test (0, then B held, then 0).

**Checks (LR-02..LR-06):**
1. `retro_api_version() == 1`; `retro_get_system_info().need_fullpath == false`.
2. AV info exactly 256×240, 59.826, 111862.
3. Exactly one `video_refresh` per `retro_run`; every frame 256×240×pitch 1024; non-black pixels > 0.
4. Frame digest and audio digest are equal across **two** load→run→unload cycles in one process
   (determinism + unload releases state).
5. Input: press B → active colour becomes `$0038`; release → `$01C0` (fixture-proven input path).
6. `retro_serialize_size() == 0`; `retro_serialize`/`retro_unserialize` return false.
7. `retro_reset()` → the post-reset first frame digest equals the pre-reset first frame digest.
8. `retro_unload_game` + `retro_deinit` then a second cycle succeeds with equal digests.
9. The stage can also run the harness **twice** (two processes) and compare the `LIBRETRO_RESULT`
   digest fields, proving process-to-process determinism (the core value).

**Negative controls (gate):**
- Log mutations re-run through `scripts/libretro-check`: remove a required marker; change the
  geometry; set `nonblack=0`; duplicate a `LIBRETRO_FRAME` line; change a digest; remove the reset
  match. Each must make the checker fail with a typed reason.
- One **source mutation**: copy `hosts/libretro/libretro.c`, apply a one-line rule-tagged change
  (e.g. `base_width = 256` → `255`, or zero the framebuffer before `video_refresh`), build a scratch
  module with the same compile flags, run the harness, and require failure. `scripts/control-mutate`
  is the existing one-line, exactly-one-anchor tool for this. This proves the harness observes the
  real core rather than passing vacuously.

## Common Pitfalls

### Pitfall 1: Non-deterministic frame boundary
**What goes wrong:** stopping at `boundary` without `+1` yields 262/263 records depending on step
alignment; a frame can be one line short or have the next line 0 prepended.
**Why it happens:** the run stops on an instruction boundary and folds at `machine_time_after - 1`.
**How to avoid:** target `boundary + 1` and carry the next line-0 record. Assert `lost == 0` on the
video sink.
**Warning signs:** the harness's frame count is 262 for a 263-line binding, or a frame's first row is
row 1 instead of row 0.

### Pitfall 2: Content lifetime after `retro_load_game`
**What goes wrong:** the core keeps `game->data` and boots again on reset; the frontend has freed it.
**Why it happens:** `need_fullpath = false` means `data` is valid only during `retro_load_game`.
**How to avoid:** copy the content (bounded to 1 MiB) at load; re-boot from the copy.
**Warning signs:** reset produces garbage or a boot refusal; ASan flags a use-after-free.

### Pitfall 3: Sink capacity too small for one frame
**What goes wrong:** the native host's 96 KiB video / 192 PCM-frame sizing is for 32,768-clock
chunks, not full frames; a full frame needs ~263 records and ~1870 PCM frames.
**Why it happens:** copying the native host's chunk sizing.
**How to avoid:** size VIDEO ≥ 1 MiB and PCM ≥ 2048 frames; assert `lost == 0`.
**Warning signs:** `sinks[0].lost > 0`; missing lines; short audio.

### Pitfall 4: Wrong colour order
**What goes wrong:** red/blue swapped; the fixture's `$0166` renders as `$6610`.
**Why it happens:** assuming RGB instead of the VCE's `RRRGGGBBB`.
**How to avoid:** use the verified `(color>>6)&7` red / `(color>>3)&3` green / `color&7` blue rule;
assert the fixture's active colour is `$0166` (neutral), `$0038` (I), `$01C0` (released).
**Warning signs:** the harness's expected colour never matches.

### Pitfall 5: Duplicate or refused input events
**What goes wrong:** pushing an event at a time earlier than the last returned `machine_time`, or a
duplicate `(at, port)` key, is refused; the core then silently drops input.
**Why it happens:** pushing at a stale time, or pushing every frame with the same key.
**How to avoid:** push at the current `machine_time` (the previous return), only on a mask change;
check the `duospool_input_push` status.
**Warning signs:** `input.late` / duplicate refusals; the fixture never leaves neutral.

### Pitfall 6: Frame rate / sample rate mismatch
**What goes wrong:** declaring 59.826 fps but binding `lines_per_frame=262`, or a sample rate that
does not match the frame timing.
**Why it happens:** mixing the consumer's 262 binding with the libretro 59.826 decision.
**How to avoid:** bind `lines_per_frame=263`; declare 59.826 and 111862; the pair is consistent
(`111862/59.826 ≈ 1870 ≈ 358995/192`).
**Warning signs:** audio drift; the harness sees ~1863 samples/frame instead of ~1870.

### Pitfall 7: Exporting extra symbols / losing `retro_*`
**What goes wrong:** the module hides `retro_*` (frontend cannot load) or exports the `duospool_*`
symbols (untidy, not fatal).
**Why it happens:** visibility flags. `libretro.h` marks `retro_*` with `RETRO_API`
`visibility("default")` (`[VERIFIED: libretro.h:78-82]`); the static archive's `duospool_*` are also
default-visible.
**How to avoid:** set `C_VISIBILITY_PRESET hidden` on the module and include `libretro.h` so
`RETRO_API` overrides. Optionally add a linker export list if a clean table is wanted. The harness
dlsyms by name, so only `retro_*` must be present.
**Warning signs:** `dlopen` succeeds but `dlsym("retro_run")` is NULL.

### Pitfall 8: Reset that does not reset the adapter
**What goes wrong:** after `retro_reset`, `frame_index`, the carry, or the input mask is stale, so
the first post-reset frame differs from the first post-load frame.
**Why it happens:** only the machine is re-booted, not the adapter state.
**How to avoid:** reset `frame_index=0`, clear the carry, clear the input state, and re-boot.
**Warning signs:** the harness's reset digest match fails.

## Code Examples

### The 25 `retro_*` entry points (signatures verified in `libretro.h`)
```c
/* [VERIFIED: libretro.h:7511-7840] — the ABI requires every symbol to exist. */
void retro_set_environment(retro_environment_t cb);
void retro_set_video_refresh(retro_video_refresh_t cb);
void retro_set_audio_sample(retro_audio_sample_t cb);
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb);
void retro_set_input_poll(retro_input_poll_t cb);
void retro_set_input_state(retro_input_state_t cb);
void retro_init(void);
void retro_deinit(void);
unsigned retro_api_version(void);
void retro_get_system_info(struct retro_system_info *info);
void retro_get_system_av_info(struct retro_system_av_info *info);
void retro_set_controller_port_device(unsigned port, unsigned device);
void retro_reset(void);
void retro_run(void);
size_t retro_serialize_size(void);
bool retro_serialize(void *data, size_t len);
bool retro_unserialize(const void *data, size_t len);
void retro_cheat_reset(void);
void retro_cheat_set(unsigned index, bool enabled, const char *code);
bool retro_load_game(const struct retro_game_info *game);
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num);
void retro_unload_game(void);
unsigned retro_get_region(void);
void *retro_get_memory_data(unsigned id);
size_t retro_get_memory_size(unsigned id);
```

### `retro_run` frame slicing
```c
static void run_one_frame(void)
{
    duospool_sink sinks[2];
    duospool_run_request req;
    duospool_run_result res;
    uint64_t boundary = (g.frame_index + 1u) * FRAME_MCLK; /* 358995 for 263 lines */

    memset(sinks, 0, sizeof sinks);
    sinks[0].struct_size = sizeof sinks[0];
    sinks[0].kind = DUOSPOOL_SINK_VIDEO;
    sinks[0].capacity = VIDEO_CAP;          /* >= 1 MiB */
    sinks[0].data = g.video_sink;
    sinks[1].struct_size = sizeof sinks[1];
    sinks[1].kind = DUOSPOOL_SINK_PCM;
    sinks[1].capacity = PCM_CAP;            /* 2048 frames */
    sinks[1].data = g.pcm_sink;

    memset(&req, 0, sizeof req);
    req.struct_size = sizeof req;
    req.until_mclk = boundary + 1u;         /* force the next line-0 fold */
    req.sink_count = 2u;
    req.sinks = sinks;
    if (duospool_run(g.machine, &req, &res) != DUOSPOOL_OK) return; /* present black / keep last */
    g.machine_time = res.machine_time;

    assemble_and_present(sinks[0].data, sinks[0].bytes, sinks[0].count);
    convert_and_emit_audio(sinks[1].data, sinks[1].count);
    g.frame_index++;
}
```

### DSVR record walk (offsets verified in `vid.c`)
```c
/* header: +08 frame u32, +12 line u16, +14 frame_lines u16, +16 rec_bytes u16,
 * +24 active_w u16, +28 active_k u16, +35 version u8, +56 reserved u64 = 0 */
static uint16_t u16le(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t u32le(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24); }
/* per record: active_w = u16le(rec+24); colours = rec + 64 + 2*active_w;
 * if active_k != 0xFFFF and active_k < 240: row = active_k, write colours at x=0.. */
```

### 9-bit colour → XRGB8888
```c
static uint32_t xrgb8888(uint16_t c)
{
    uint32_t r = ((uint32_t)c >> 6u) & 7u;
    uint32_t g = ((uint32_t)c >> 3u) & 7u;
    uint32_t b = (uint32_t)c & 7u;
    return ((r * 255u + 3u) / 7u) << 16 | ((g * 255u + 3u) / 7u) << 8 | ((b * 255u + 3u) / 7u);
}
```

### Input poll and push
```c
static void poll_and_push_input(void)
{
    uint32_t mask = 0u;
    input_poll_cb();
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_B))      mask |= 1u << 0;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_A))      mask |= 1u << 1;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_SELECT)) mask |= 1u << 2;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_START))  mask |= 1u << 3;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_UP))     mask |= 1u << 4;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_RIGHT))  mask |= 1u << 5;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_DOWN))   mask |= 1u << 6;
    if (input_state_cb(0, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT))   mask |= 1u << 7;
    if (!g.have_last_mask || mask != g.last_mask) {
        duospool_input_event ev = { g.machine_time, 1u, mask };
        if (duospool_input_push(g.machine, &ev, 1u) == DUOSPOOL_OK) {
            g.last_mask = mask;
            g.have_last_mask = 1;
        }
    }
}
```

### Harness `dlopen`
```c
void *h = dlopen(core_path, RTLD_NOW | RTLD_LOCAL);
#define SYM(name) (*(void **)(&p.name) = dlsym(h, #name), p.name != NULL)
/* dlsym all 25 retro_* symbols; fail if any is missing; then retro_set_* + retro_init ... */
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| `RETRO_PIXEL_FORMAT_0RGB1555` default | `XRGB8888` for 32-bit cores | long-standing; XRGB8888 is `= 1` | Simpler, byte-aligned, matches the native host's 4-byte pixels. |
| `SET_SYSTEM_AV_INFO` for geometry changes | `SET_GEOMETRY` for dynamic geometry | current header | The core geometry is fixed, so neither is needed; return false for the AV_INFO query. |
| `SET_VARIABLES`/`GET_VARIABLE` core options | `SET_CORE_OPTIONS_V2` | current header | The core has **no** options; return false for `GET_VARIABLE`. |
| Save states assumed | `retro_serialize_size = 0` disables save/rewind/run-ahead | core contract | Explicitly unsupported; matches LR-05. |

**Deprecated/outdated:**
- The 289,459-byte `libretro.h` copy in some siblings is older than the pinned canonical header;
  do not vendor it.
- Do not use `retro_audio_sample_t` (single-sample) when the batch callback exists.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | `aspect_ratio = 4.0/3.0` is the documented fixed display aspect. | AV info | Low; frontend-visible but easily changed; 0.0 is a valid alternative. |
| A2 | B→I, A→II is the chosen libretro button mapping. | Input Mapping | Low; the harness pins whichever is chosen; only real-user ergonomics. |
| A3 | The linear unipolar s16 map (`sample*32767/6094848`) is acceptable; DC removal is deferred. | PCM Cadence | Low for E0 evidence; a frontend without AC-coupling may show a DC offset. |
| A4 | The `.info` `display_version`/`authors` wording is free. | `.info` | None; documentation only. |
| A5 | A one-line `Provenance` marker prepended to the header is acceptable (the file is otherwise byte-identical). | Vendoring | Low; the provenance gate requires it; the MIT notice is preserved. |

**If this table is empty:** not applicable — five low-risk presentation choices remain; none blocks planning.

## Open Questions (RESOLVED)

1. **Aspect ratio (A1). RESOLVED: state `4.0/3.0`.** What we know: the surface is 256×240 and the PCE displays at 4:3.
   What's unclear: whether the owner wants the frontend to assume `256/240` (`aspect_ratio = 0`) or a
   stated `4/3`. Resolution: state `4.0/3.0` in `retro_get_system_av_info` and the `.info`,
   documented as fixed; trivially reversible before the `.info` is pinned.
2. **Button assignment (A2). RESOLVED: B=I, A=II.** What we know: the CONTEXT says only "I/II". What's unclear: B=I vs A=I.
   Resolution: B=I, A=II; the harness proves the I-only path with B.
3. **Where the libretro core source lives (gate scope). RESOLVED: `hosts/` stays out of the SPDX scan.** `licence-check` scans `src/`, `tests/`,
   `scripts/`, `include/`, `api/`, `consumer/`, `packaging/` — not `hosts/`
   (`[VERIFIED: scripts/licence-check:8-12]`). Resolution: keep `hosts/libretro/` out of the
   SPDX scan (the vendored header must keep its own MIT notice), but add SPDX headers to the
   project-authored `libretro.c`/`harness.c`/`CMakeLists.txt`/`README.md` by convention. If `hosts/` is added to `licence-check`,
   exclude `libretro.h` explicitly.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| CMake | Build the module/harness | ✓ | ≥ 3.25 (preset schema v6) | — |
| Ninja | Gate build | ✓ | used by the gate preset | — |
| C11 compiler (clang/gcc) | Module + harness | ✓ | Apple clang / gcc (gate) | — |
| `dlopen`/`dlsym` | Harness | ✓ | POSIX (`${CMAKE_DL_LIBS}`) | Windows: `LoadLibrary` (not a gate platform) |
| `ca65`/`ld65` (cc65) | Build `consumer_io` fixture | ✓ | used by `fixture-build` | — |
| `shasum`/`sha256sum` | Header hash, digests | ✓ | used by the gate | — |

**Missing dependencies with no fallback:** none.
**Missing dependencies with fallback:** none.

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`; this section is required.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | POSIX `sh` gate (`scripts/check`) + C harness + `scripts/libretro-check` |
| Config file | `scripts/check` (stage registry) |
| Quick run command | `sh scripts/check --stage libretro` |
| Full suite command | `sh scripts/check` |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| LR-01 | Module loads; `retro_api_version()==1`; 25 symbols present; `.info` present | integration | `sh scripts/check --stage libretro` (harness dlsym + `libretro-check`) | ❌ Wave 0 |
| LR-02 | One complete 256×240 XRGB8888 frame per `retro_run`; geometry/fps | integration | same | ❌ Wave 0 |
| LR-03 | DSVR→XRGB8888; PCM→s16 batch; non-blocking | integration | same | ❌ Wave 0 |
| LR-04 | Poll once per run; D-pad/I/II/RUN/SELECT; release to zero | integration | same (fixture colour `$0038`/`$01C0`) | ❌ Wave 0 |
| LR-05 | Reset re-boots; unload/deinit free; `serialize_size==0` | integration | same (digest match + second cycle) | ❌ Wave 0 |
| LR-06 | Harness proves the above; fast gate; negatives fail-closed | gate | `sh scripts/check --stage libretro` and `--stage libretro-negatives` | ❌ Wave 0 |

### Sampling Rate
- **Per task commit:** `sh scripts/check --stage libretro`
- **Per wave merge:** `sh scripts/check --stage libretro && sh scripts/check --stage libretro-negatives`
- **Phase gate:** `sh scripts/check` (full) green before `/gsd-verify-work`

### Wave 0 Gaps
- [ ] `hosts/libretro/CMakeLists.txt` — MODULE + harness behind `DUOSPOOL_BUILD_LIBRETRO`
- [ ] `hosts/libretro/libretro.c` — the 25 entry points and singleton state
- [ ] `hosts/libretro/libretro.h` — vendored header + Provenance marker
- [ ] `hosts/libretro/duospool_libretro.info` — core info
- [ ] `hosts/libretro/libretro_harness.c` — dlopen harness + typed markers
- [ ] `scripts/libretro-check` — log validator
- [ ] `scripts/check` — register `libretro` and `libretro-negatives` stages
- [ ] `PROVENANCE.md` — new entry for the vendored header
- [ ] `CMakePresets.json` — `DUOSPOOL_BUILD_LIBRETRO=ON` in the `gate` preset

## Security Domain

> `security_enforcement: true`, `security_asvs_level: 1`. Content is an untrusted input boundary.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | — |
| V3 Session Management | no | — |
| V4 Access Control | no | — |
| V5 Input Validation | yes | Bound `game->size` (≤ 1 MiB) before allocating/copying; require non-NULL `data`; pass content to `duospool_boot` which validates size/header/byte-order/mapper/profile and refuses with typed `load.*` codes; reject NULL environment/`game`/callback data. |
| V6 Cryptography | no | The boot's SHA-256 is an identity check, not a security control; no crypto in the adapter. |

### Known Threat Patterns for this stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Oversized/truncated ROM | Tampering | Cap the copy at 1 MiB; let `duospool_boot` refuse `load.too_large`/`load.too_short`; return false from `retro_load_game`. |
| Malformed DSVR from the core (should not happen) | Tampering | Validate each record (`version==1`, `rec_bytes` matches `4*active_w` rounded, `reserved==0`, `active_w` bound); a malformed record is a harness failure, not a silent read. |
| Out-of-bounds frame write | Tampering | Row = `active_k` clipped to `0..239`; column clip to `0..255`; fixed 256×240×4 buffer. |
| Use-after-free on reset | Tampering | Copy content at load; never retain `game->data`. |
| Reentrancy / concurrent `retro_run` | Denial of service | Document single-threaded frontend contract; the core has no locks and no blocking. |
| Extra/forged `retro_*` symbols | Spoofing | dlsym by exact name in the harness; the module's export table is checked by the harness. |
| Hidden file I/O / network in the core | Information disclosure | The core performs no file or network I/O; `GET_SYSTEM_DIRECTORY`/`GET_SAVE_DIRECTORY` return false. |

## Sources

### Primary (HIGH confidence)
- Repository source read this session: `include/duospool/duospool.h`, `src/core/run.c`,
  `src/core/cpu.c`, `src/core/beam.c`, `src/core/vid.c`, `src/core/ds_vdc.h`, `src/core/ds_obs.h`,
  `src/core/psg.c`, `src/core/ds_psg.h`, `src/core/ds_core.h`, `src/core/boot.c`,
  `src/core/constants.def`, `src/core/profile_fields.def`, `consumer/macos/HostMedia.m`,
  `consumer/macos/MachineSession.m`, `fixtures/src/consumer_io.s`, `fixtures/lib/bg.inc`,
  `fixtures/manifest/consumer_io.toml`, `scripts/check`, `scripts/licence-check`,
  `scripts/provenance-check`, `scripts/lib/provenance-register.awk`, `CMakeLists.txt`,
  `CMakePresets.json`.
- `libretro.h` at `libretro/libretro-common` commit `ae22debd425c33fe355ac2e51d9a140d7e8b3fa6`
  (fetched and hash-verified this session; `RETRO_API_VERSION` 1; MIT notice).
- `libretro-core-info/00_example_libretro.info` (fetched this session; `.info` field names).

### Secondary (MEDIUM confidence)
- `github.com/libretro/libretro-common` commit API (`ae22debd425c`, 2026-11-21; current `master` tip).
- Sibling `nesturbator/libretro/{CMakeLists.txt,libretro.c,nesturbator_libretro.info}` — shape
  reference only, not copied.

### Tertiary (LOW confidence)
- WebSearch summary of the `.info` format (field semantics), cross-checked against the fetched
  canonical example file.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — header hash-verified; build shape matches the sibling and the repo's CMake.
- Architecture: HIGH — every machine value (offsets, timings, limits, colour format) was read in the
  repository this session and quoted.
- Pitfalls: HIGH — derived from the verified run/fold semantics and buffer sizes.
- Presentation choices (aspect, B/A): MEDIUM — low-risk, recorded as assumptions.

**Research date:** 2026-12-09
**Valid until:** 2027-01-08 (30 days; the libretro ABI is stable and the header is frozen/pinned)
