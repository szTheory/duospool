# Phase 15: LibFuturo Adapter Fit - Research

**Researched:** 2026-12-09
**Domain:** Host adapter — a LibFuturo C-source-API core (`lf_*`) over the DuoSpool public C API, plus a fit-check harness
**Confidence:** HIGH on the pinned contract, the DuoSpool public API, the DSVR/PCM rules, and the gate mechanics (all read in this session); MEDIUM on a few profile-value choices left to the planner (profile id, declared audio/frame rate rationals, concurrent-use capability)

## Summary

Phase 15 adds `hosts/libfuturo/`: a thin host layer that implements the pinned LibFuturo basic profile
(`lf_create`, `lf_destroy`, `lf_load`, `lf_set_input`, `lf_advance`, `lf_get_profile`, `lf_get_capability`)
over the nine-function DuoSpool public C API, returns `LF_UNSUPPORTED` for media and snapshot operations,
and is proven by a project-owned fit-check harness that compares its RGB24 frames and S16 audio against an
independent direct `duospool_*` run on the same 0BSD `consumer_io` fixture and machine time. It is a
fit-check only: no LibFuturo adoption, no contract change, no compatibility claim. Every result is E0
integration/repeatability.

The pin is verified this session: `<libfuturo-clone>` has no remotes; `f13f3a8` exists and is an
ancestor of HEAD; `git show f13f3a8:include/libfuturo/libfuturo.h` hashes to
`f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`; `git show f13f3a8:docs/contract.md`
hashes to `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc`. Both match the CONTEXT.
`[VERIFIED: git + shasum, <libfuturo-clone>, 2026-12-09]`

The mechanics are the phase-14 mechanics re-expressed in the `lf_*` calling convention: (1) **frame slicing** —
`lf_advance` with `work_units = 1` runs `duospool_run` to `(frame_index + 1) * 358995 + 1`, presents the
frame whose DSVR `frame` field equals `frame_index`, and carries the next frame's line-0 record; the boot
frame (DSVR frame 0) is skipped once at load; (2) **DSVR → RGB24** — 64-byte record header, `active_k` row,
`active_w` 9-bit colours expanded by the integer `(v*255+3)/7` rule, left edge of a 256×240 surface, black
fill; (3) **PCM → S16** — one 8-byte u32 L/R frame per 192 master clocks, mapped by `(sample*32767)/6094848`
into interleaved S16; (4) **refusals** — `lf_get_capability` returns `LF_UNSUPPORTED` with `supported=0` for
`LF_CAP_IN_MEMORY_MEDIA_COPY` and `LF_CAP_SNAPSHOT`, and the five media/snapshot operations return
`LF_UNSUPPORTED`; the fit-check calls each one so the refusal is observed.

**Primary recommendation:** Vendor `libfuturo.h` into `hosts/libfuturo/` with a `Provenance: PROV-0002`
marker and an Apache-2.0 notice, add a `duospool_libfuturo` static library and a `libfuturo_fitcheck`
executable behind `DUOSPOOL_BUILD_LIBFUTURO` (ON in the `gate` preset), implement the 12 declared functions
with per-instance state and no globals, and gate it with a `libfuturo` stage plus a `libfuturo-negatives`
stage (log mutations + one source mutation) mirroring `stage_libretro` / `stage_libretro_negatives`.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

- The adapter lives in `hosts/libfuturo/` as a CMake target behind
  `DUOSPOOL_BUILD_LIBFUTURO`, linking the DuoSpool archive; no new dependency.
- The adapter is a thin host layer over the public C API; it does not change the
  core API or add a core dependency.
- Vendor the pinned Apache-2.0 `libfuturo.h` from `f13f3a8` with a
  `Provenance: PROV-NNNN` marker, the Apache-2.0 notice, and a README warning
  that the pin is local/unpushed and must be re-verified before reliance —
  **Reversibility:** costly — the vendored header hash is recorded in
  `PROVENANCE.md` and the adapter builds against that exact copy; changing it
  later means re-pinning the provenance row, the adapter build and the fit-check
  evidence.
- Re-verify the pin before building: `f13f3a8` must exist, be an ancestor of the
  local HEAD, and the header/contract SHA-256 must match `f02dfea3…` and
  `dab24634…`. A mismatch stops the phase rather than bending the evidence.
- Present RGB24 from the 9-bit VCE palette (8-bit RGB), no palette table —
  **Reversibility:** costly — the fit-check frame digests and the adapter
  contract depend on it; changing it re-pins the evidence.
- DSVR active-window records are placed at the left edge of a 256×240 surface
  with black fill, matching the libretro core's presentation.
- LibFuturo samples one button mask at each advance start. The adapter quantizes
  the frame-boundary mask to one DuoSpool input event at that machine time; an
  intra-frame change is recorded as the first contract gap, not hidden by
  narrowing the evidence.
- `lf_advance` advances one DuoSpool frame to the next frame boundary; the
  adapter reports frame-granular time.
- Media import and snapshots report `LF_UNSUPPORTED`, and the fit-check exercises
  those refusals so they are observed, not just declared.
- The fit-check compares frame and audio observations against direct DuoSpool
  runs on the same fixture and machine time; every result is labelled E0
  integration/repeatability, not accuracy.
- No LibFuturo adoption, no contract change, no compatibility claim.

### Claude's Discretion

- The adapter file layout and the fit-check harness CLI.
- The exact comparison metrics (frame/audio digest equality, observation rows).
- Whether the fit-check links the in-tree archive or the installed package,
  provided it proves the adapter against the public API.

### Deferred Ideas (OUT OF SCOPE)

- LibFuturo adoption and any contract change — out of scope (owner/upstream).
- Snapshot support, media import, non-frame time units — reported as contract
  gaps, not implemented here.
- Additional video formats (INDEX8/GRAY8) — not needed for the fit-check.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| LF-01 | A DuoSpool LibFuturo adapter implements the basic profile (`lf_create`, `lf_destroy`, `lf_load`, `lf_set_input`, `lf_advance`, `lf_get_profile`, `lf_get_capability`) against the pinned local contract (`f13f3a8`, re-verified before use) and builds against the matching header. | §The Pinned Contract Surface (exact signatures, enums, structs), §Adapter Mapping, §Standard Stack (vendored header + PROV-0002), §Pin Re-verification |
| LF-02 | The adapter reports media and snapshot capabilities unsupported (`LF_UNSUPPORTED`), and the fit-check exercises those refusals. | §Capability and Refusal Semantics (the `lf_get_capability` pattern returns `LF_UNSUPPORTED`/`supported=0`), §Fit-check Design (calls all five operations), §Code Examples |
| LF-03 | A fit-check harness runs the adapter against the owned fixture and compares its frame and audio observations with direct DuoSpool runs, recording the result as E0 integration evidence. | §Fit-check Design (two independent paths, SHA-256 comparison), §DSVR → RGB24, §PCM → S16, §Validation Architecture |
| LF-04 | The adapter documents the frame-boundary input limit, the HuCard-only content limit, and the no-stable-ABI pin; no LibFuturo adoption or compatibility claim is made. | §Adapter README Content (LF-04), §Common Pitfalls (claim words), §Sources |
</phase_requirements>

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| LibFuturo basic-profile surface (`lf_*`) | Host adapter (`hosts/libfuturo/`) | — | LibFuturo is a host-facing C API; the adapter owns the profile, the instance lifecycle, and the call translation. |
| Content validation and boot | Core (`duospool_boot`) | Host adapter (bounds and copies the span) | Untrusted content is validated by the core loader; the adapter only bounds and copies it (LC-OWN-01). |
| Frame-boundary slicing and input quantization | Host adapter | Core (`duospool_run` absolute deadline, `duospool_input_push`) | The core runs to a master-clock bound; the adapter owns the frame contract and the one-mask-per-advance sampling. |
| DSVR → RGB24 presentation | Host adapter | — | The core emits raw DSVR; RGB24 geometry/colour are host presentation (project boundary rule). |
| PCM → S16 conversion | Host adapter | Core (raw u32 L/R frames) | The core emits unsigned u32; the adapter owns the signed map and interleaving. |
| Profile and capability queries | Host adapter (static) | — | `lf_get_profile` / `lf_get_capability` take profile/config strings, not an instance; they are static table lookups. |
| Media and snapshot operations | — (unsupported) | — | The adapter returns `LF_UNSUPPORTED`; no persistent media or snapshot API exists in v1.5. |
| Determinism and evidence | Core + harness | — | Same fixture and machine time must produce the same bytes; E0 only. |

## Standard Stack

### Core

| Library / Artifact | Version / Identity | Purpose | Why Standard |
|--------------------|--------------------|---------|--------------|
| Vendored `libfuturo.h` (Apache-2.0) | local pin `f13f3a8`, upstream SHA-256 `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`, read 2026-12-09 | The LibFuturo source API: `lf_status`, enums, structs, 12 functions | The contract is a C source API, not a stable binary ABI; build against the exact pinned header. `[VERIFIED: <libfuturo-clone> at f13f3a8]` |
| DuoSpool public archive (`libduospool.a`, ABI 3) | in-tree `duospool` target | The nine `duospool_*` functions the adapter calls | The adapter is a host over the public boundary; it must not include private headers. `[VERIFIED: include/duospool/duospool.h:38,170-188]` |
| C11 + CMake static library | CMake ≥ 3.25 (preset schema v6) | Build the adapter and the harness | The existing build is C11 + CMake; a `STATIC` library linked into the harness proves the adapter against the public API without a loadable-module requirement (LibFuturo has no dlopen convention). `[VERIFIED: CMakeLists.txt:16-27]` |
| POSIX `sh` gate + C harness | in-tree | Fit-check execution and fail-closed checking | The project gate is one shell script with typed markers; the phase-14 pattern is the closest analog. `[VERIFIED: scripts/check:2742-2941]` |
| `src/core/sha256.c` | in-tree, project-owned | SHA-256 frame/audio digests in the harness | No new dependency; matches the evidence culture and phase 14's harness. `[VERIFIED: hosts/libretro/CMakeLists.txt:23-25]` |

### Supporting

| Artifact | Version / Identity | Purpose | When to Use |
|----------|--------------------|---------|-------------|
| `scripts/libfuturo-check` | new, modeled on `scripts/libretro-check` | Validate the fit-check marker log | The `libfuturo` stage. |
| `scripts/control-mutate` + `tests/gate/libfuturo/source-mutation.rule` | in-tree | One rule-tagged source mutation | The `libfuturo-negatives` stage. |
| `fixtures/manifest/consumer_io.toml` → `build/gate/fixtures/consumer-io.pce` | 0BSD, 262,144 bytes, SHA-256 `76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb` | The owned fixture both paths run | Built by `stage_fixture_build`. `[VERIFIED: fixtures/manifest/consumer_io.toml:7-17]` |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Link the in-tree `duospool` archive | Recompile `src/core/*.c` into the adapter | Recompiling bypasses the public boundary the phase is meant to prove. Link the archive. |
| `STATIC` adapter library | `SHARED`/`MODULE` | LibFuturo is a source API; there is no loadable-module convention to prove. A static library is the honest shape. |
| Live direct-run comparison | Pinned reference digests | A pinned digest is brittle and proves less; a live direct run on the same fixture/time is the E0 integration comparison the phase asks for. Optionally print the digests as markers too. |
| One adapter instance | Multiple instances | The `lf_instance*` handle and per-instance core state permit multiple machines; supporting them is cheap and proves no hidden sharing (see Open Questions). |

**Installation:** none. No package manager runs. The only third-party artifact is the vendored header (a file copy), so the package-legitimacy seam does not apply; the project provenance gate does.

**Version verification:** the pinned header and contract were hashed from `git show f13f3a8:…` this session; both match the CONTEXT values. The vendored copy is a build input, not a fetched dependency.

## Package Legitimacy Audit

> No npm/PyPI/crates installs occur. The one third-party artifact is a **file copy** of an Apache-2.0 header; the project's provenance gate (`scripts/provenance-check`) applies instead of the package-legitimacy seam.

| Artifact | Registry | Age | Downloads | Source Repo | Verdict | Disposition |
|----------|----------|-----|-----------|-------------|---------|-------------|
| `libfuturo.h` | not a package | local pin 2026-12-09, unpushed | n/a | local `<libfuturo-clone>` (no remotes) | OK (Apache-2.0, hash-verified) | Approved — vendor with `Provenance: PROV-0002` marker + Apache-2.0 notice + PROVENANCE.md entry |

**Packages removed due to [SLOP] verdict:** none.
**Packages flagged as suspicious [SUS]:** none.

*The vendored header is a copy, not a dependency. It must carry a line-start `Provenance: PROV-NNNN` marker and a full `PROVENANCE.md` entry (see §Vendoring and Provenance).*

## Architecture Patterns

### System Architecture Diagram

```
 Fit-check harness (hosts/libfuturo/fitcheck.c)
   ├── adapter path: lf_create → lf_load → loop lf_set_input/lf_advance → RGB24 + S16 → SHA-256
   └── direct path:  duospool_boot → skip boot frame → loop duospool_input_push/duospool_run
                     with VIDEO+PCM sinks → RGB24 + S16 → SHA-256
                                   │
                                   ▼  compare per-frame and audio digests
 ┌──────────────────── hosts/libfuturo/libfuturo_adapter.c (per-instance state) ────────────────────┐
 │ lf_get_profile / lf_get_capability  (static table: profile id, geometry, rates, capabilities)    │
 │ lf_create(options)                  → allocate instance + machine block + DSVR/PCM scratch        │
 │ lf_load(request)                    → copy content → duospool_boot(pce-hucard-2btn:1, 7 bindings) │
 │                                       → skip DSVR frame 0 → carry frame 1 line 0                  │
 │ lf_set_input(input)                 → validate mask ⊆ 0xFF; store pending mask                     │
 │ lf_advance(request)                 → preflight output capacity → push mask if changed at T        │
 │                                       → duospool_run(until=(frame+1)*358995+1, VIDEO+PCM)         │
 │                                       → present frame `frame` as RGB24 (left edge, black fill)    │
 │                                       → map PCM to S16 interleaved; fill lf_run_result            │
 │ lf_copy_media / lf_import_media / lf_get_snapshot_size / lf_capture_snapshot /                    │
 │   lf_restore_snapshot               → LF_UNSUPPORTED                                                │
 │ lf_destroy                          → free all buffers, clear the owner handle                     │
 └─────────────────────────────────────────────────────────────────────────────────────────────────┘
                                   │
                                   ▼  duospool_boot / duospool_run / duospool_input_push / duospool_digest
                            libduospool.a (public C API, ABI 3)
```

### Recommended Project Structure

```
hosts/libfuturo/
├── CMakeLists.txt              # adapter STATIC lib + fitcheck executable, behind DUOSPOOL_BUILD_LIBFUTURO
├── libfuturo_adapter.c         # the 12 lf_* functions, per-instance state, no globals
├── libfuturo.h                 # vendored pinned header + Provenance: PROV-0002 + Apache-2.0 notice
├── fitcheck.c                  # adapter path vs direct path, SHA-256 comparison, typed markers
├── ds_libfuturo_limits.h       # adapter-facing content cap (1048576), static-asserted in the harness
└── README.md                   # LF-04 limits + E0 disclaimer + local/unpushed pin warning
scripts/
├── libfuturo-check             # validates the fitcheck marker log (required lines, unique markers)
└── check                       # stage_libfuturo + stage_libfuturo_negatives + two run_stage lines
tests/gate/libfuturo/
└── source-mutation.rule        # one rule-tagged mutation that must make the fitcheck fail
```

### Pattern 1: Per-instance state (no globals)

**What:** Every `lf_instance` owns its machine block, content copy, DSVR/PCM scratch, carry record, frame
index, machine time, pending/last mask, and allocator. `lf_get_profile` / `lf_get_capability` are static and
read a `const` table.
**When to use:** always. LibFuturo passes an explicit `lf_instance *` and the contract says "Calls are not
reentrant on one machine" but distinct machines are independent.
**Why:** DuoSpool's public header says "Distinct machines on distinct threads are safe, because the library
has no writable global." `[VERIFIED: include/duospool/duospool.h:15-16]` Per-instance state lets the adapter
support multiple instances and lets the fit-check prove two-instance isolation if the planner wants it.

### Pattern 2: Boundary + carry-over frame slicing (phase-14 rule)

**What:** Each `lf_advance(work_units = 1)` runs to `(frame_index + 1) * 358995 + 1` with VIDEO + PCM sinks,
presents the records whose `frame` field equals `frame_index`, and stores the extra next-frame line-0 record
as the carry for the next call.
**When to use:** every advance after a successful load.
**Why:** `duospool_run` stops on an instruction boundary and may overshoot the deadline; `+1` forces the fold
to process the next line-0 event, and the carry restores it to the next frame. The exact rule is proven in
`hosts/libretro/libretro.c:480,507-531`. `[VERIFIED: hosts/libretro/libretro.c:462-554]`

### Pattern 3: Left-edge RGB24, black fill

**What:** For each display-line record, row = `active_k` (clipped to 0..239), columns 0..`min(active_w,256)-1`
receive the record's 9-bit colours expanded by `(v*255+3)/7` into 8-bit RGB; the remaining bytes are black.
**When to use:** every presented frame.
**Why:** the locked decision fixes 256×240 and left-aligns the active window; the fixture's `active_x` is
intentionally discarded. `[VERIFIED: hosts/libretro/libretro.c:108-119,213-231]`

### Pattern 4: One mask per advance, quantized to the frame boundary

**What:** `lf_set_input` stores the pending mask; `lf_advance` pushes it as one `duospool_input_push` event at
the current returned `machine_time` only when it changed, then runs.
**When to use:** every advance.
**Why:** LibFuturo samples one mask at each advance start; DuoSpool's input schedule is absolute-time and
immutable, and an equal-time duplicate or an earlier time is refused (`input.order`, `input.late`).
`[VERIFIED: src/core/input_refusals.def]` `[CITED: docs/contract.md LC-INPUT-01]`

### Anti-Patterns to Avoid

- **Using the caller's content pointer after `lf_load` returns.** LC-OWN-01: a successful load must leave the
  host free to release its bytes; the adapter must copy. `[CITED: docs/contract.md LC-OWN-01]`
- **Re-running from an absolute past deadline.** `duospool_run` takes an absolute bound; track the returned
  `machine_time` and advance by frame periods.
- **Presenting the next frame's line 0 as part of this frame.** Without the carry, the next advance misses
  its line 0.
- **Confusing scalar audio samples with sample frames.** `audio_capacity_samples` and
  `audio_produced_samples` are scalar `int16_t` channel values; stereo frames = samples / 2.
  `[CITED: docs/contract.md LC-OWN-01]`
- **Assuming a 768-byte RGB24 stride.** The host supplies `video_stride_bytes`; write row by row at that
  stride and require `>= 768`.
- **Returning `LF_OK` with `supported=0` for an unsupported capability.** The pinned example expects
  `LF_UNSUPPORTED` **and** `supported=0`. `[VERIFIED: <libfuturo-clone>/examples/synthetic/main.c:95-110]`
- **Dropping the previous session on a rejected load.** LC-LOAD-01: a rejected load must not replace the
  active session; boot into a fresh block and swap only on success. `[CITED: docs/contract.md LC-LOAD-01]`
- **Adding claim words to the adapter README.** The project withholds "accurate", "compatible", "supports
  tg-16", "boots", "renders correctly", etc.; use the E0 disclaimer. `[VERIFIED: scripts/docs-check:131]`

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Content validation / profile bindings | A ROM header/byte-order parser in the adapter | `duospool_boot` with the fixed `pce-hucard-2btn:1` bindings | The core declares and checks; a second parser is a correlated-error and security risk. |
| Frame timing | A wall clock or frame counter in the adapter | `duospool_run` absolute deadlines + `358995` mclk/frame | Determinism is the product; host time is forbidden in machine behaviour. |
| DSVR record parsing | A new binary format | The documented DSVR v1 offsets (below) | Already fixed and used by the libretro core; reuse the offsets. |
| SHA-256 | A new hash | `src/core/sha256.c` | No new dependency; matches the evidence culture. |
| Colour expansion | A float colour pipeline | The integer `(v*255+3)/7` rule | Already proven in the libretro adapter. |
| Gate plumbing | A second gate script | `scripts/check` stage registry + `checker` marker rule | The project gate is one command; a new stage must register and print a typed marker. |
| Input schedule | A second event queue | `duospool_input_push` | The core owns the absolute-time schedule and its refusals. |

**Key insight:** the adapter is deliberately thin. Every non-trivial behaviour already has one implementation
in the core or the libretro host; the LibFuturo layer only re-expresses it in the `lf_*` calling convention.

## The Pinned Contract Surface

All signatures and values below are quoted verbatim from
`<libfuturo-clone>/include/libfuturo/libfuturo.h` at `f13f3a8` (the file at HEAD is identical;
SHA verified above). Line ranges are the source of truth.

### Status and enums

```c
typedef enum lf_status {
  LF_OK = 0,
  LF_INVALID_ARGUMENT = 1,
  LF_UNSUPPORTED = 2,
  LF_LIMIT_EXCEEDED = 3,
  LF_BUFFER_TOO_SMALL = 4,
  LF_RESOURCE_EXHAUSTED = 5
} lf_status;
```
`[VERIFIED: libfuturo.h:14-21]`

```c
typedef enum lf_capability {
  LF_CAP_LOGICAL_INPUT = 1,
  LF_CAP_BOUNDED_EXECUTION = 2,
  LF_CAP_SOFTWARE_VIDEO = 3,
  LF_CAP_AUDIO = 4,
  LF_CAP_IN_MEMORY_MEDIA_COPY = 5,
  LF_CAP_SNAPSHOT = 6,
  LF_CAP_HARDWARE_VIDEO = 7,
  LF_CAP_CONCURRENT_USE = 8
} lf_capability;
```
`[VERIFIED: libfuturo.h:23-32]`

The time/input/video/audio enums the adapter uses:

- `LF_TIME_FRAME = 2` ("One completed profile frame-advance interval. The initial interval may be shorter
  than later intervals; this is guest-work progress, not an assertion that every unit has equal elapsed
  duration.") `[VERIFIED: libfuturo.h:34-42]`
- `LF_INPUT_AT_ADVANCE_START = 1` `[VERIFIED: libfuturo.h:44-46]`
- `LF_VIDEO_RGB24 = 2` (also `LF_VIDEO_GRAY8 = 1`, `LF_VIDEO_INDEX8 = 3`) `[VERIFIED: libfuturo.h:48-52]`
- `LF_AUDIO_S16_NATIVE = 1` `[VERIFIED: libfuturo.h:54-56]`
- `LF_AUDIO_INTERLEAVED = 1` `[VERIFIED: libfuturo.h:58-60]`
- `LF_STOP_BUDGET_REACHED = 1`, `LF_STOP_REJECTED = 2`, `LF_STOP_CORE_HALTED = 3`
  `[VERIFIED: libfuturo.h:62-66]`

### The structs

```c
typedef struct lf_create_options {
  size_t struct_size;
  lf_allocate_fn allocate;
  lf_deallocate_fn deallocate;
  void *allocator_context;
} lf_create_options;
```
`[VERIFIED: libfuturo.h:71-76]` — `lf_allocate_fn`/`lf_deallocate_fn` are function-pointer typedefs at
lines 68-69. The options pointer may be `NULL` (the pinned example passes `NULL`).

```c
typedef struct lf_input {
  size_t struct_size;
  uint32_t buttons;
} lf_input;
```
`[VERIFIED: libfuturo.h:82-94]` — the comment says the mask layout is profile-defined; DuoSpool uses bits 0-7.

```c
typedef struct lf_load_request {
  size_t struct_size;
  const void *content_data;
  size_t content_size_bytes;
  const char *configuration_id;   /* NULL selects the profile's default configuration. */
} lf_load_request;
```
`[VERIFIED: libfuturo.h:96-102]`

```c
typedef struct lf_load_result {
  size_t struct_size;
  uint32_t loaded;
  size_t content_size_bytes;
  const char *effective_configuration_id;
} lf_load_result;
```
`[VERIFIED: libfuturo.h:104-109]`

```c
typedef struct lf_run_request {
  size_t struct_size;
  uint32_t work_units;
  uint8_t *video_data;
  size_t video_capacity_bytes;
  size_t video_stride_bytes;
  int16_t *audio_data;
  size_t audio_capacity_samples;
} lf_run_request;
```
`[VERIFIED: libfuturo.h:115-125]` — the comment adds: "Host precondition: the declared video and audio
destination spans must be disjoint from each other, request/result records, and instance storage."

```c
typedef struct lf_run_result {
  size_t struct_size;
  uint32_t requested_units;
  uint32_t actual_units;
  uint32_t overshoot_units;
  uint32_t sampled_buttons;
  uint32_t video_valid;
  uint32_t audio_valid;
  uint64_t cumulative_units;
  uint32_t core_ticks_valid;
  uint64_t cumulative_core_ticks;
  lf_time_unit time_unit;
  lf_time_unit core_tick_time_unit;
  lf_stop_reason stop_reason;
  lf_video_format video_format;
  lf_audio_encoding audio_encoding;
  lf_audio_layout audio_layout;
  uint32_t video_width;
  uint32_t video_height;
  uint32_t audio_rate_numerator;
  uint32_t audio_rate_denominator;
  uint32_t audio_channels;
  size_t video_stride_bytes;
  size_t video_extent_bytes;
  size_t audio_produced_samples;
} lf_run_result;
```
`[VERIFIED: libfuturo.h:127-155]`

`lf_profile` (the `lf_get_profile` output) is at lines 169-204; the fields the adapter must fill are
`struct_size`, `profile_id`, `core_id`, `build_id`, `api_revision`, `behavior_revision`, `input_mask`,
`max_work_units`, `max_guest_units`, `atomic_quantum_units`, `max_overshoot_units`, `time_unit`,
`input_sampling`, `video_format`, `audio_encoding`, `audio_layout`, `video_width`, `video_height`,
`video_bytes_per_pixel`, `audio_rate_numerator`, `audio_rate_denominator`, `audio_channels`,
`min_video_stride_bytes`, `max_audio_samples_per_call`, `media_extent_bytes`, `max_content_bytes`,
`effective_configuration_id`, `frame_rate_numerator`, `frame_rate_denominator`. `[VERIFIED: libfuturo.h:169-204]`

### The functions (12 declared)

| Function | Signature (verbatim) | Line | Adapter behavior |
|----------|----------------------|------|------------------|
| `lf_get_profile` | `lf_status lf_get_profile(const char *profile_id, const char *configuration_id, lf_profile *out);` | 207-208 | Static table lookup; unknown profile/config → `LF_UNSUPPORTED`. |
| `lf_get_capability` | `lf_status lf_get_capability(const char *profile_id, const char *configuration_id, lf_capability capability, uint32_t *supported);` | 213-215 | Static; media/snapshot → `LF_UNSUPPORTED`, `*supported = 0`. |
| `lf_get_snapshot_size` | `lf_status lf_get_snapshot_size(lf_instance *instance, size_t *required_bytes);` | 304-305 | `LF_UNSUPPORTED` (loaded) / `LF_INVALID_ARGUMENT` (unloaded, per contract). |
| `lf_capture_snapshot` | `lf_status lf_capture_snapshot(lf_instance *instance, uint8_t *destination, size_t capacity_bytes);` | 309-310 | `LF_UNSUPPORTED`. |
| `lf_restore_snapshot` | `lf_status lf_restore_snapshot(lf_instance *instance, const uint8_t *source, size_t extent_bytes);` | 315-316 | `LF_UNSUPPORTED`. |
| `lf_create` | `lf_status lf_create(const char *profile_id, const lf_create_options *options, lf_instance **out);` | 318-319 | Allocate instance + machine + scratch; unknown profile → `LF_UNSUPPORTED`. |
| `lf_destroy` | `lf_status lf_destroy(lf_instance **owned);` | 320 | Consume and clear the handle; free all buffers. |
| `lf_set_input` | `lf_status lf_set_input(lf_instance *instance, const lf_input *input);` | 322 | Validate `struct_size` and mask ⊆ `0xFF`; store pending. |
| `lf_load` | `lf_status lf_load(lf_instance *instance, const lf_load_request *request, lf_load_result *out);` | 326-327 | Copy content; boot; skip boot frame; atomic swap. |
| `lf_advance` | `lf_status lf_advance(lf_instance *instance, const lf_run_request *request, lf_run_result *out);` | 330-331 | Preflight, push mask, run one frame, present RGB24 + S16. |
| `lf_copy_media` | `lf_status lf_copy_media(lf_instance *instance, uint8_t *destination, size_t capacity_bytes, lf_media_info *out);` | 341-342 | `LF_UNSUPPORTED`. |
| `lf_import_media` | `lf_status lf_import_media(lf_instance *instance, const char *identity, const uint8_t *source, size_t extent_bytes);` | 348-349 | `LF_UNSUPPORTED`. |

`[VERIFIED: libfuturo.h:207-349]`

### Capability and Refusal Semantics

The pinned synthetic example is the authoritative shape for an unsupported capability: it requires
`LF_UNSUPPORTED` **and** `supported == 0`:

```c
!require_capability("snapshot", profile.profile_id, LF_CAP_SNAPSHOT,
                    LF_UNSUPPORTED, 0U) ||
!require_capability("hardware-video", profile.profile_id, LF_CAP_HARDWARE_VIDEO,
                    LF_UNSUPPORTED, 0U) ||
!require_capability("concurrent-use", profile.profile_id, LF_CAP_CONCURRENT_USE,
                    LF_UNSUPPORTED, 0U)
```
`[VERIFIED: <libfuturo-clone>/examples/synthetic/main.c:95-110]`

So for DuoSpool:

| Capability | `lf_get_capability` result |
|------------|----------------------------|
| `LF_CAP_LOGICAL_INPUT` | `LF_OK`, supported `1` |
| `LF_CAP_BOUNDED_EXECUTION` | `LF_OK`, supported `1` |
| `LF_CAP_SOFTWARE_VIDEO` | `LF_OK`, supported `1` |
| `LF_CAP_AUDIO` | `LF_OK`, supported `1` |
| `LF_CAP_IN_MEMORY_MEDIA_COPY` | `LF_UNSUPPORTED`, supported `0` |
| `LF_CAP_SNAPSHOT` | `LF_UNSUPPORTED`, supported `0` |
| `LF_CAP_HARDWARE_VIDEO` | `LF_UNSUPPORTED`, supported `0` |
| `LF_CAP_CONCURRENT_USE` | planner decision (see Open Questions) |

The operations `lf_copy_media`, `lf_import_media`, `lf_get_snapshot_size`, `lf_capture_snapshot`,
`lf_restore_snapshot` return `LF_UNSUPPORTED` on a loaded instance. Per LC-SNAPSHOT-04, snapshot operations
on an **unloaded** instance return `LF_INVALID_ARGUMENT`; the fit-check can exercise both cases.
`[CITED: docs/contract.md LC-SNAPSHOT-04]`

## Adapter Mapping (LibFuturo call → DuoSpool public API)

### `lf_create(profile_id, options, out)`

- Validate `out != NULL`; reject a NULL/unknown `profile_id` with `LF_UNSUPPORTED`; validate
  `options->struct_size` when `options != NULL`.
- Allocate the instance struct with `options->allocate` if provided, else `malloc`; remember the allocator.
- `duospool_machine_size()` / `duospool_machine_align()` → allocate a rounded, aligned machine block
  (same as `hosts/libretro/libretro.c:165-182`).
- Allocate the DSVR sink (1 MiB) and PCM sink (`2048 * 8` bytes) at `DUOSPOOL_SINK_ALIGN`.
- On any allocation failure: free partials and return `LF_RESOURCE_EXHAUSTED`.
- Set `*out`; no machine is booted yet.

### `lf_load(instance, request, out)`

- Validate `request->struct_size`, `content_data != NULL`, `0 < content_size_bytes <= 1048576`
  (`LF_INVALID_ARGUMENT` for null/zero, `LF_LIMIT_EXCEEDED` for too large).
- Copy the content into an adapter-owned buffer (LC-OWN-01).
- Boot into a **fresh** machine block so a refusal leaves the previous session intact (LC-LOAD-01). Use the
  fixed bindings from `hosts/libretro/libretro.c:48-51`:
  `io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=263`, `psg_tick_divisor=6`,
  `content_byte_order=pce`, `content_copier_header=refuse`, `powerup_policy=zero`; profile
  `pce-hucard-2btn` rev `1`, mapper `plain`, `DUOSPOOL_BYTE_ORDER_PCE`, `DUOSPOOL_HEADER_NONE`.
  `[VERIFIED: hosts/libretro/libretro.c:47-51,138-162]`
- On success, swap in the new machine and free the old one; skip the boot frame (below); clear input state.
- Map a `duospool_boot` refusal to an `lf_status` (document the mapping in the README):
  `load.memory_invalid` → `LF_INVALID_ARGUMENT`; `load.too_large` / `load.size_unsupported` /
  `load.size_not_bank_multiple` → `LF_LIMIT_EXCEEDED`; `load.too_short` / `load.header_unsupported` /
  `load.profile_mismatch` / `load.empty` / `load.buffer_null` → `LF_INVALID_ARGUMENT`.
  `[VERIFIED: src/core/refusals.def]`
- Fill `lf_load_result`: `loaded = 1`, `content_size_bytes`, `effective_configuration_id` = the adapter's
  static default config string (e.g. `"duospool-hucard-default"`).
- **Boot-frame skip** (copy of `ds_skip_boot_frame`): `duospool_run` to `358995 + 1` with a VIDEO sink only,
  scan the records, store the frame-1 line-0 record as the carry, set `frame_index = 1`,
  `machine_time = result.machine_time`. `[VERIFIED: hosts/libretro/libretro.c:236-281]`

### `lf_set_input(instance, input)`

- Validate `struct_size`, `instance != NULL`, `input != NULL`.
- Reject a mask with bits above bit 7 with `LF_INVALID_ARGUMENT` (the profile's `input_mask` is `0xFF`).
- Reject UP+DOWN (`0x50`) or LEFT+RIGHT (`0xA0`) together with `LF_INVALID_ARGUMENT` (the core's
  `input.bits` refusal would otherwise drop the whole event). `[VERIFIED: src/core/input_refusals.def]`
- Store the pending mask; do not advance time.

### `lf_advance(instance, request, out)`

- Validate `instance` loaded, `request->struct_size`, `work_units == 1` (or `1..max_work_units`);
  `work_units == 0` or above the max → `LF_LIMIT_EXCEEDED` / `LF_INVALID_ARGUMENT` with no advance.
- Preflight output capacity (LC-LIMIT-01; no guest advance on failure):
  `video_stride_bytes >= 256*3 = 768`; `video_capacity_bytes >= video_stride_bytes * 240`;
  `audio_capacity_samples >= 2 * 1871 = 3742` (the 263-line frame produces 1869 or 1870 PCM frames; 1871 is
  the safe ceiling). Return `LF_BUFFER_TOO_SMALL` (capacity) or `LF_INVALID_ARGUMENT` (stride) before running.
- If the pending mask changed, push one `duospool_input_event{at = machine_time, port = 1, mask}`.
- Run `duospool_run` to `(frame_index + 1) * 358995 + 1` with VIDEO + PCM sinks (phase-14 rule).
- Present the frame: black-fill the RGB24 buffer, then for each DSVR record with `frame == frame_index`,
  write row `active_k`, columns `0..min(active_w,256)-1`, `(v*255+3)/7` RGB; carry the next frame's line-0
  record. `[VERIFIED: hosts/libretro/libretro.c:480,507-531]`
- Map PCM: for each 8-byte frame, `left = ds_u32(frame)`, `right = ds_u32(frame+4)`,
  `s16 = (sample * 32767) / 6094848`; interleave. `[VERIFIED: hosts/libretro/libretro.c:121-125,540-550]`
- Fill `lf_run_result`: `requested_units = work_units`, `actual_units = 1`, `overshoot_units = 0`,
  `sampled_buttons = mask`, `video_valid = 1`, `audio_valid = 1`, `cumulative_units = frame_index`,
  `core_ticks_valid = 0`, `cumulative_core_ticks = 0`, `core_tick_time_unit = 0`,
  `time_unit = LF_TIME_FRAME`, `stop_reason = LF_STOP_BUDGET_REACHED`, `video_format = LF_VIDEO_RGB24`,
  `video_width = 256`, `video_height = 240`, `video_stride_bytes = request->video_stride_bytes`,
  `video_extent_bytes = stride * 240`, `audio_encoding = LF_AUDIO_S16_NATIVE`,
  `audio_layout = LF_AUDIO_INTERLEAVED`, the profile's audio rate, `audio_channels = 2`,
  `audio_produced_samples = 2 * pcm_frames`.
- `frame_index++`, `machine_time = result.machine_time`.

### `lf_get_profile` / `lf_get_capability`

Static; they take profile/config strings, not an instance. A `NULL` configuration selects the default.
Return `LF_UNSUPPORTED` for an unknown profile or configuration. The profile table is `const`.

### `lf_destroy`

- `owned == NULL` → `LF_INVALID_ARGUMENT`; `*owned == NULL` → `LF_OK` (no-op).
- Free machine block, content copy, DSVR/PCM scratch with the stored deallocator; clear `*owned`.
  `[CITED: docs/contract.md LC-LIFE-01]`

## DSVR → RGB24

Public contract (verbatim): "Each video record has a 64-byte little-endian header; its u16 record size is at
offset 16, active_w is at offset 24, and its version byte is at offset 35. The payload is u16 index[active_w],
then u16 colour[active_w], followed by zero padding; its length is 4 * active_w rounded up to 8 bytes. The
record size is 64 plus that payload length." `[VERIFIED: include/duospool/duospool.h:74-76]`

The adapter also needs `frame` (u32 at offset 8), `line` (u16 at offset 12), and `active_k` (u16 at offset
28) to slice and place records; these are the same offsets the libretro core uses.
`[VERIFIED: hosts/libretro/libretro.c:187-231]` `active_k`/`frame`/`line` are not in the public comment, so
treat them as the documented host-side DSVR layout shared with the libretro core; if the planner wants one
source of truth, add a small project-owned `hosts/dsvr.h` and use it from both hosts (a cross-host refactor,
optional for this phase).

Validation before use (copy the phase-14 guard): version byte `1`, `record_bytes == 64 + round8(4*active_w)`,
`active_w <= 682`, the record fits in `sink.bytes`, reserved u64 at offset 56 is zero. A malformed record
presents black and never reads past the sink. `[VERIFIED: hosts/libretro/libretro.c:187-209]`

Colour expansion (integer, no float): `r = (red*255+3)/7`, same for green/blue, packed `0x00RRGGBB`.
`[VERIFIED: hosts/libretro/libretro.c:108-119]`

## PCM → S16

The public contract: one 8-byte frame (little-endian u32 left, then u32 right) for every 192 master clocks of
machine time; `DUOSPOOL_PCM_MCLK_PER_FRAME = 192`. `[VERIFIED: include/duospool/duospool.h:72-73,88]`

The conversion is the integer unipolar map `(sample * 32767) / 6094848` where `6094848` is the plain
unsigned sum of the six PSG channels. `[VERIFIED: hosts/libretro/libretro.c:44-45,121-125]`

Per 263-line frame (358,995 mclk), `358995 / 192 = 1869 r147`, so one advance produces **1869 or 1870**
PCM frames; the sink's `count` field is authoritative. `[VERIFIED: hosts/libretro/libretro.c:480-554]`
`[VERIFIED: fixtures/manifest/consumer_io.toml:9]` (the fixture's `meaning` line records the same cadence).

## Vendoring and Provenance

- Copy the exact pinned header bytes (`f02dfea3…`) into `hosts/libfuturo/libfuturo.h` and prepend a fixed
  notice block: `/* Provenance: PROV-0002 */`, `/* SPDX-License-Identifier: Apache-2.0 */`, and a short
  Apache-2.0 pointer line. The upstream header has **no** license/copyright line of its own (it starts at
  `#ifndef LIBFUTURO_LIBFUTURO_H`); the repo's `LICENSE` is Apache-2.0. `[VERIFIED: libfuturo.h:1-5]`
- Add a `PROVENANCE.md` entry with the fields the register requires (`id source-url upstream-ref
  upstream-path license-spdx license-url upstream-notice local-paths modifications copied-on copied-by
  maintenance-owner why-copy-not-dependency sync-policy licence-decision`). Record both the upstream SHA-256
  `f02dfea3…` and the measured local SHA-256 after prepending. `license-spdx: Apache-2.0` is on the
  allowlist. `[VERIFIED: scripts/lib/provenance-register.awk:11-14]`
- The marker must be a line-start comment matching `^[[:space:]]*(//|#|;|\*|/\*)[[:space:]]*Provenance: `.
  `[VERIFIED: scripts/provenance-check:58-59]`
- Because the vendored file prepends lines, its full hash differs from the upstream hash. The strongest
  fail-closed check is: `tail -n +N hosts/libfuturo/libfuturo.h | shasum -a 256` must equal `f02dfea3…`
  where `N+1` is the first upstream line (i.e. `tail -n +4` for a 3-line notice block). The gate can also
  verify the measured local hash recorded in `PROVENANCE.md`. `[VERIFIED: the upstream file starts at line 1
  with `#ifndef`, so a fixed prepend count is well-defined]`
- Preserve the Apache-2.0 notice: the repo already ships `LICENSE-APACHE`; the header's SPDX line plus the
  `PROVENANCE.md` `license-url` is the project mechanism. Do not add a project MIT/Apache dual header to the
  vendored file.

## Fit-check Design

The harness must compare the adapter against a **direct** `duospool_*` run on the same fixture and machine
time, and exercise the media/snapshot refusals. Keep the two paths independent so a bug in one is visible.

### Two independent paths

1. **Direct path (reference):** `duospool_boot` with the same 7 bindings, profile `pce-hucard-2btn` rev 1,
   mapper `plain`, PCE, no header; skip the boot frame; loop `duospool_input_push` at each returned
   `machine_time` and `duospool_run` to the same frame boundaries with VIDEO + PCM sinks; convert DSVR →
   RGB24 and PCM → S16 with its own copy of the documented rules; SHA-256 each frame and the audio stream.
2. **Adapter path (subject):** `lf_create` → `lf_load` → loop `lf_set_input` (when the schedule changes) and
   `lf_advance(work_units = 1)`; SHA-256 the adapter's RGB24 buffer and S16 stream.

Compare per-frame SHA-256 and the whole audio SHA-256; require equality. Print the digests as typed markers
so the checker can assert shape and the E0 label. Do **not** share the conversion helper between the two
paths — that would hide an adapter conversion bug behind a shared implementation.

### Suggested CLI and markers

```
usage: libfuturo_fitcheck --rom PATH [--frames N]
exit : 0 pass | 1 a check failed | 2 usage or missing artifact
```

```
LF_PROFILE ok profile=... core=... build=... api=1 behavior=1 config=... geometry=256x240 format=rgb24 bytes-per-pixel=3 audio=s16-native-interleaved rate=111862/1 channels=2 fps=59826/1000 input-mask=255 input-sampling=advance-start work/call=1 guest/session=1000000 quantum=1 overshoot=0 min-stride=768 max-audio-samples=3742 media-extent=0 max-content=1048576
LF_CAPABILITY ok media=unsupported snapshot=unsupported
LF_LOAD ok loaded=1 bytes=262144 config=...
LF_RUN ok requested=1 actual=1 cumulative=1 overshoot=0 sampled=0 stop=budget-reached time-unit=frame core-ticks-valid=0 video=rgb24 256x240 stride=768 extent=184320 audio=s16-native-interleaved rate=111862/1 channels=2 samples=<n>
LF_REFUSAL ok copy_media=unsupported import_media=unsupported snapshot_size=unsupported capture=unsupported restore=unsupported
LF_FRAME frame=1 digest=<64 hex>
LF_AUDIO frames=<n> digest=<64 hex>
LF_COMPARE ok frames=<n> frame_digest_match=1 audio_digest_match=1
LF_RESULT ok evidence=E0-repeatability-only
```

### Input schedule

Run a fixed schedule on both paths, e.g. 30 neutral frames, 10 frames holding `I` (`0x01`), 10 released.
The fixture's palette is neutral `0x0166`, I-only `0x0038`, other `0x0007`, released-after-held `0x01C0`
`[VERIFIED: fixtures/manifest/consumer_io.toml:17]`, so a held-I frame can be spot-checked as `0x0038` and a
release frame as `0x01C0`. This exercises `lf_set_input` and the frame-boundary quantization.

### Refusal exercise

Call, on a loaded instance: `lf_copy_media` (with a valid buffer), `lf_import_media`,
`lf_get_snapshot_size`, `lf_capture_snapshot`, `lf_restore_snapshot`; assert each returns `LF_UNSUPPORTED`
(and snapshot ops on an unloaded instance return `LF_INVALID_ARGUMENT`, per LC-SNAPSHOT-04). Also call
`lf_get_capability` for `LF_CAP_IN_MEMORY_MEDIA_COPY` and `LF_CAP_SNAPSHOT` and assert
`LF_UNSUPPORTED`/`supported=0`. This is LF-02's "observed, not just declared".

### Determinism and E0 labelling

- Use `env -i` with scratch `HOME`/`TMPDIR` in the gate, and reject a log containing the repo/scratch path
  (the phase-14 pattern). `[VERIFIED: scripts/check:2771-2806]`
- Every marker carries or is followed by `evidence=E0-repeatability-only`; the README states the same.
- The comparison proves repeatability/integration (same bytes from two paths over the same core), not
  accuracy.

## Adapter README Content (LF-04)

`hosts/libfuturo/README.md` must document, without claim words:

- **Frame-boundary input limit:** one logical mask is sampled at each `lf_advance` start; intra-frame input
  changes are not representable — this is the first recorded contract gap (do not narrow the evidence to
  hide it).
- **HuCard-only content limit:** one content span up to 1 MiB, profile `pce-hucard-2btn` rev 1; no disc,
  CD-ROM², SuperGrafx, firmware, or persistent media; media import and snapshots are `LF_UNSUPPORTED`.
- **No-stable-ABI pin:** the vendored header is the local/unpushed pin `f13f3a8` (header SHA
  `f02dfea3…`, contract SHA `dab24634…`); LibFuturo's source API has no stable ABI; the adapter is a
  fit-check, not adoption, and must be rebuilt against the matching header after any pin change.
- **E0 only:** no accuracy, compatibility, hardware, or support claim; no LibFuturo adoption or contract
  change.

Avoid the withheld claim words (`accurate`, `compatible`, `boots`, `renders correctly`, `supports tg-16`,
etc.). `[VERIFIED: scripts/docs-check:131]`

## Pin Re-verification

Run before vendoring and before any reliance:

```bash
cd <libfuturo-clone>
git cat-file -t f13f3a8                      # must print: commit
git merge-base --is-ancestor f13f3a8 HEAD && echo ANCESTOR=yes
git show f13f3a8:include/libfuturo/libfuturo.h | shasum -a 256
#   expect f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c
git show f13f3a8:docs/contract.md | shasum -a 256
#   expect dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc
git remote -v                                # must be empty (local/unpushed)
```

If any check fails: **stop**, do not vendor, record the mismatch in the phase evidence, and escalate to the
owner — the pin changed or the clone moved. If the clone is absent (e.g. CI), the gate still verifies the
vendored body (`tail -n +N | shasum -a 256` == `f02dfea3…`) and the provenance marker; the sibling-clone
commit/ancestor check is a documented local pre-build step, not a CI dependency.

## Common Pitfalls

### Pitfall 1: Capability query returns the wrong pair
**What goes wrong:** returning `LF_OK`/`supported=0` for media or snapshot.
**Why it happens:** conflating "the query succeeded" with "the capability is unsupported".
**How to avoid:** return `LF_UNSUPPORTED` **and** `supported=0`, exactly as the pinned synthetic example
requires. `[VERIFIED: examples/synthetic/main.c:95-110]`
**Warning signs:** a fit-check assertion on `LF_UNSUPPORTED` fails while `supported` is `0`.

### Pitfall 2: Audio capacity measured in frames, not scalar values
**What goes wrong:** preflighting `audio_capacity_samples >= 1870` instead of `>= 3742`, or reporting
`audio_produced_samples = frames`.
**Why it happens:** the field names say "samples" but the contract means scalar `int16_t` channel values.
**How to avoid:** stereo samples = `2 * frames`; `audio_produced_samples = 2 * pcm_frames`.
`[CITED: docs/contract.md LC-OWN-01]`

### Pitfall 3: Rejected load wipes the session
**What goes wrong:** freeing the old machine before the new boot succeeds.
**Why it happens:** booting in place.
**How to avoid:** boot into a fresh block and swap only on `LF_OK` (LC-LOAD-01).
`[CITED: docs/contract.md LC-LOAD-01]`

### Pitfall 4: Stale `machine_time` or a missing carry
**What goes wrong:** the first frame after load is short, or the second advance presents line 1..262 only.
**Why it happens:** skipping the boot frame without capturing frame 1's line 0, or re-running a past bound.
**How to avoid:** copy `ds_skip_boot_frame` and the carry handling verbatim in behavior.
`[VERIFIED: hosts/libretro/libretro.c:236-281,507-531]`

### Pitfall 5: Host stride assumed to be 768
**What goes wrong:** writing RGB24 contiguously while the host declared a larger stride.
**Why it happens:** ignoring `video_stride_bytes`.
**How to avoid:** require `>= 768`, write each row at `row * stride`, and report the host stride in the
result. `[VERIFIED: libfuturo.h:115-125]`

### Pitfall 6: Provenance marker/hash mismatch
**What goes wrong:** the vendored file is edited and the gate's hash check fails, or the marker is not
line-start.
**Why it happens:** adding a project SPDX header or reflowing the notice.
**How to avoid:** fixed prepend block, body byte-identical, `Provenance: PROV-0002` as a line-start comment,
and both hashes in `PROVENANCE.md`. `[VERIFIED: scripts/provenance-check:58-59]`

### Pitfall 7: New stage not registered
**What goes wrong:** the full gate prints `CHECK_STAGE_NOT_RUN stage_libfuturo` and fails.
**Why it happens:** adding `stage_*` functions without `run_stage` lines.
**How to avoid:** add both `run_stage libfuturo stage_libfuturo` and
`run_stage libfuturo-negatives stage_libfuturo_negatives`. `[VERIFIED: scripts/check:14-15,5850-5921]`

### Pitfall 8: Claim words in the adapter docs
**What goes wrong:** `docs-check` / `docs-claims` flags a withheld word.
**Why it happens:** describing the adapter as "compatible" or "accurate".
**How to avoid:** use the E0 disclaimer and neutral verbs. `[VERIFIED: scripts/docs-check:131]`

## Code Examples

### Static profile table (adapter)

```c
/* All values are the adapter's profile choices; see §Adapter Mapping. */
static const char LF_PROFILE_ID[] = "duospool-pce-hucard-2btn-v1";
static const char LF_CORE_ID[]    = "duospool";
static const char LF_BUILD_ID[]   = "duospool-libfuturo-fit-v1";
static const char LF_CONFIG_ID[]  = "duospool-hucard-default";

static lf_status fill_profile(lf_profile *p) {
    p->profile_id = LF_PROFILE_ID;
    p->core_id = LF_CORE_ID;
    p->build_id = LF_BUILD_ID;
    p->api_revision = 1u;
    p->behavior_revision = 1u;
    p->input_mask = 0xFFu;              /* I,II,SELECT,RUN,UP,RIGHT,DOWN,LEFT */
    p->max_work_units = 1u;             /* one frame per lf_advance */
    p->max_guest_units = 1000000u;      /* documented session bound */
    p->atomic_quantum_units = 1u;
    p->max_overshoot_units = 0u;        /* overshoot is sub-line, < 1 frame */
    p->time_unit = LF_TIME_FRAME;
    p->input_sampling = LF_INPUT_AT_ADVANCE_START;
    p->video_format = LF_VIDEO_RGB24;
    p->video_width = DS_LF_WIDTH; p->video_height = DS_LF_HEIGHT; p->video_bytes_per_pixel = 3u;
    p->audio_encoding = LF_AUDIO_S16_NATIVE;
    p->audio_layout = LF_AUDIO_INTERLEAVED;
    p->audio_channels = 2u;
    p->audio_rate_numerator = 111862u; p->audio_rate_denominator = 1u; /* see Open Questions */
    p->min_video_stride_bytes = 256u * 3u;
    p->max_audio_samples_per_call = 3742u;
    p->media_extent_bytes = 0u;
    p->max_content_bytes = 1048576u;
    p->effective_configuration_id = LF_CONFIG_ID;
    p->frame_rate_numerator = 59826u; p->frame_rate_denominator = 1000u; /* rounded, mirrors libretro */
    return LF_OK;
}
```

The values above are the adapter's choices, not contract literals; the field names and enum values are
verified at `libfuturo.h:169-204` and `34-60`.

### Capability query

```c
static lf_status capability(const char *cap) {
    if (!known_profile(cap)) return LF_UNSUPPORTED;
    return LF_UNSUPPORTED; /* per capability, supported = 0 */
}
/* media/snapshot: return LF_UNSUPPORTED with *supported = 0 (pinned example) */
```

### Frame advance core (behavioral sketch)

```c
/* preflight */
if (req->video_stride_bytes < 768u) return LF_INVALID_ARGUMENT;
if (req->video_capacity_bytes < req->video_stride_bytes * 240u) return LF_BUFFER_TOO_SMALL;
if (req->audio_capacity_samples < 3742u) return LF_BUFFER_TOO_SMALL;

/* push pending input at the current machine time when changed */
if (changed) { duospool_input_event e = { st->machine_time, 1u, st->pending_mask };
               if (duospool_input_push(st->machine, &e, 1u) != DUOSPOOL_OK) return LF_INVALID_ARGUMENT; }

/* run one frame with VIDEO + PCM sinks (see libretro.c:462-554) */
uint64_t boundary = (st->frame_index + 1u) * UINT64_C(358995) + UINT64_C(1);
/* present DSVR frame `frame_index` as RGB24; map PCM to S16 interleaved */
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Treating a fit check as a compatibility claim | E0 repeatability/integration only, named profile and evidence tier | Project policy (v1.5 roadmap) | The adapter may not claim accuracy, compatibility, or adoption. |
| A single monolithic host | Thin host layers over the public C API (`hosts/libretro`, `hosts/libfuturo`) | Phase 14/15 | Core API stays fixed; hosts own presentation, input, devices. |
| Stable ABI assumptions | Source API rebuilt against the pinned header; no stable ABI | LibFuturo contract | The pin is local/unpushed and must be re-verified. |

**Deprecated/outdated:**
- The old `docs/integration/libfuturo` "assumed/no-repo" framing is already replaced by contract-ref rows
  (DOC-01, phase 13). Phase 15 adds the adapter, not a new mismatch record.
- A `cbindgen`-style generated header is not used; the header is a hash-pinned copy.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The declared audio rate `111862/1` (or the exact `21477272/192`) is acceptable as the profile's `audio_rate_numerator/denominator`. | §Adapter Mapping, Code Examples | A wrong rate is a profile-metadata mismatch; the fit-check asserts the same value on both paths, so it stays E0, but a downstream host could be misled. Prefer the exact rational and record its source. |
| A2 | The exact PC Engine master clock is 21,477,272 Hz (used only if the planner chooses exact rationals). | §Open Questions | Not recorded in-repo; the libretro core declared 111,862.0. Treat as external and cite a source if used. |
| A3 | `LF_CAP_CONCURRENT_USE` may be reported supported (`1`) because DuoSpool supports distinct machines on distinct threads and the adapter has per-instance state. | §Capability and Refusal Semantics | If the adapter accidentally shares state, a concurrent-use claim would be false. Either prove two-instance isolation or report unsupported. |
| A4 | The DSVR `frame`/`line`/`active_k` offsets (8/12/28) are the shared host-side layout even though only `record size`/`active_w`/`version` are in the public comment. | §DSVR → RGB24 | A private-format change would break both hosts; a shared header would reduce drift. |
| A5 | `max_guest_units` and `max_work_units` values (1 frame/call, a documented session bound) are profile choices, not contract requirements. | §Adapter Mapping | A too-small bound could reject a long fit-check; pick a documented, generous bound. |
| A6 | The fit-check may link the in-tree archive (CONTEXT discretion) rather than the installed package. | §Fit-check Design | The installed-package proof is a different requirement (Phase 6); linking the in-tree archive still proves the public boundary. |

## Open Questions (RESOLVED)

1. **Profile id and configuration id strings.**
   - What we know: `lf_get_profile`/`lf_get_capability` are string-keyed; `lf_create`/`lf_load` use the same
     strings; the synthetic example uses `"synthetic-v1"` and `NULL`.
   - What's unclear: the exact names the planner wants.
   - Recommendation: `"duospool-pce-hucard-2btn-v1"` / `"duospool-hucard-default"`; accept `NULL` as the
     default configuration.
   - **RESOLVED:** `profile_id` `"duospool-pce-hucard-2btn-v1"`, `effective_configuration_id`
     `"duospool-hucard-default"`, with `NULL` selecting the default configuration.

2. **Declared audio/frame rate rationals.**
   - What we know: one PCM sample per 192 mclk; 358,995 mclk per 263-line frame; the libretro core declared
     `111862.0` Hz and `59.826` fps.
   - What's unclear: whether to use the exact rationals (`21477272/192`, `21477272/358995`) or the rounded
     libretro values.
   - Recommendation: exact rationals if the planner records the master-clock source; otherwise mirror the
     libretro values for consistency and label them as rounded. Either way, both fit-check paths use the
     same profile values, so the comparison is unaffected.
   - **RESOLVED:** mirror the libretro values: audio `audio_rate_numerator/denominator = 111862/1` and
     frame rate `frame_rate_numerator/denominator = 59826/1000`, labelled as rounded; the exact master-clock
     rationals are not used because the master-clock Hz is not a repository constant.

3. **Multiple instances and `LF_CAP_CONCURRENT_USE`.**
   - What we know: the `lf_instance*` handle and per-instance core state permit multiple machines; the public
     header says distinct machines on distinct threads are safe.
   - What's unclear: whether the fit-check should prove two-instance isolation (a strong E0 result) or keep
     one instance and report concurrent-use unsupported.
   - Recommendation: implement per-instance state and, if cheap, add a two-instance interleaved check;
     report `LF_CAP_CONCURRENT_USE` `1` only if that check passes, else `LF_UNSUPPORTED`/`0`.
   - **RESOLVED:** report `LF_CAP_CONCURRENT_USE` `LF_UNSUPPORTED` with `supported=0`; no two-instance
     interleaved check is added, so no concurrent-use claim is made. Per-instance state is still required.

4. **Shared DSVR header vs duplicated offsets.**
   - What we know: phase 14 hardcoded the offsets in `libretro.c`; phase 15 needs the same offsets.
   - What's unclear: whether to refactor a project-owned `hosts/dsvr.h` now.
   - Recommendation: duplicate the constants with a comment referencing `libretro.c` for this phase; a
     shared header is a small follow-up if a third host appears.
   - **RESOLVED:** duplicate the DSVR offsets (frame at 8, line at 12, record size at 16, active_w at 24,
     active_k at 28, version at 35, reserved at 56) in the adapter and again in the fit-check's direct path,
     each with a comment naming `hosts/libretro/libretro.c`; no shared header in this phase, so a
     shared-helper bug cannot mask an adapter bug.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| CMake | Build | ✓ | ≥ 3.25 (preset schema v6) | — |
| Ninja | Gate build | ✓ | (preset generator) | — |
| C11 compiler (clang) | Build | ✓ | Apple clang (gate runs) | `gcc` preset exists |
| `sh`, `awk`, `sed`, `grep`, `shasum` | Gate stages / pin check | ✓ | POSIX tools | — |
| `cc65` (`ca65`, `ld65`) | Fixture build (`consumer-io.pce`) | ✓ (Homebrew) | V2.19 tag | None — the fixture is required; `stage_fixture_build` fails closed. |
| Local `<libfuturo-clone>` clone | Pin re-verification | ✓ this session | `f13f3a8` ancestor of HEAD | Gate verifies the vendored body hash; the sibling check is local-only. |

**Missing dependencies with no fallback:** none identified for the gate path (the fixture toolchain is
already required by every host stage).
**Missing dependencies with fallback:** the sibling clone (CI): fall back to the vendored-body hash check.

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | POSIX `sh` gate (`scripts/check`) + C fit-check harness + `scripts/libfuturo-check` |
| Config file | `scripts/check` (stage registry), `CMakePresets.json` (gate option) |
| Quick run command | `sh scripts/check --stage libfuturo` |
| Full suite command | `sh scripts/check` |
| Estimated runtime | ~10–20 s for the fit-check stage (build is shared with `stage_build`); ~5–10 s negatives; full gate ~623 s + this phase's added seconds |

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| LF-01 | Adapter builds against the vendored header and implements the 7 basic functions | integration | `sh scripts/check --stage libfuturo` | ❌ Wave 0 |
| LF-02 | Media/snapshot capabilities and operations return `LF_UNSUPPORTED`; the fit-check observes each | integration | `sh scripts/check --stage libfuturo` (refusal markers) | ❌ Wave 0 |
| LF-03 | Fit-check frame and audio digests match a direct `duospool_*` run; E0 label | integration | `sh scripts/check --stage libfuturo` | ❌ Wave 0 |
| LF-04 | README documents the input/content/pin limits with no claim words | docs | `sh scripts/check --stage docs-claims` / `--stage rights-tree` | ❌ Wave 0 |
| LF-01..03 | The checker fails closed on log and source mutations | gate | `sh scripts/check --stage libfuturo-negatives` | ❌ Wave 0 |

### Negative Controls (the `libfuturo-negatives` stage)

Mirror `stage_libretro_negatives` (`scripts/check:2824-2941`):

1. **Log mutations** (each must make `scripts/libfuturo-check` exit 1 with a typed reason):
   remove the `LF_REFUSAL` line; change a frame digest; change `audio_digest_match=1` to `0`; change the
   geometry; remove `LF_CAPABILITY`; change the audio frame count outside the 1862..1872 window; duplicate
   a frame line.
2. **One source mutation** (`tests/gate/libfuturo/source-mutation.rule`): e.g. change the RGB24 expansion
   constant or the frame boundary in a scratch copy; rebuild the adapter and run the harness; the fit-check
   must fail with a typed reason. A compile failure or a harness crash is `CONTROL BROKEN`, not a pass.
3. **A control that passes is broken**, never a pass; exit 2 for a missing artifact/checker.

### Sampling Rate

- **Per task commit:** `sh scripts/check --stage libfuturo`
- **Per wave merge:** `sh scripts/check --stage libfuturo && sh scripts/check --stage libfuturo-negatives`
- **Phase gate:** full suite green before `/gsd-verify-work`

### Wave 0 Gaps

- [ ] `hosts/libfuturo/CMakeLists.txt` — adapter `STATIC` lib + fitcheck executable behind `DUOSPOOL_BUILD_LIBFUTURO`
- [ ] `hosts/libfuturo/libfuturo_adapter.c` — the 12 functions, per-instance state
- [ ] `hosts/libfuturo/libfuturo.h` — vendored header + `Provenance: PROV-0002` + Apache-2.0 notice
- [ ] `hosts/libfuturo/fitcheck.c` — adapter vs direct comparison, refusal exercise, typed markers
- [ ] `hosts/libfuturo/ds_libfuturo_limits.h` — content cap 1048576, static-asserted in the harness
- [ ] `hosts/libfuturo/README.md` — LF-04 limits + E0 disclaimer + pin warning
- [ ] `scripts/libfuturo-check` — marker validator
- [ ] `scripts/check` — `stage_libfuturo` + `stage_libfuturo_negatives` + two `run_stage` lines
- [ ] `tests/gate/libfuturo/source-mutation.rule` — one source mutation
- [ ] `PROVENANCE.md` — `PROV-0002` entry
- [ ] `CMakePresets.json` — `DUOSPOOL_BUILD_LIBFUTURO=ON` in the `gate` (and `sanitize`) presets

## Security Domain

`security_enforcement` is enabled (ASVS level 1). The adapter adds a host-facing content/span boundary.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | — |
| V3 Session Management | no | — |
| V4 Access Control | no | — |
| V5 Input Validation | yes | Validate every `lf_*` request: `struct_size`, NULL pointers, mask bits, content size cap, stride/capacity preflight; the core validates content. |
| V6 Cryptography | no (no crypto in the adapter) | SHA-256 is used only for evidence digests (`src/core/sha256.c`), not authentication. |

### Known Threat Patterns for this stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Oversized/malformed content span | Tampering | Bound to 1 MiB, copy before use, `duospool_boot` validates; a refusal keeps the previous session (LC-LOAD-01). |
| Host output-span overrun | Tampering | Preflight `video_stride_bytes`, `video_capacity_bytes`, `audio_capacity_samples`; never write past them; the disjoint-span rule is a host precondition. |
| Malformed DSVR record | Tampering | Reuse the phase-14 validator (version, size, `active_w <= 682`, inside sink, reserved zero); a malformed record presents black and never reads out of bounds. |
| Input mask injection | Tampering | Reject bits above `0xFF` and contradictory D-pad pairs before any push. |
| Vendored header tampering | Tampering | Hash-pin the upstream body and the local copy; provenance marker + `PROVENANCE.md`; a mismatch stops the task. |
| Log path disclosure | Information disclosure | `env -i` + scratch `HOME`/`TMPDIR`; reject a log containing repo/scratch paths. |
| Allocator misuse | Tampering | Use the caller allocator when provided; free exactly once; clear the owner handle; no hidden globals. |

## Sources

### Primary (HIGH confidence)
- `<libfuturo-clone>/include/libfuturo/libfuturo.h` at `f13f3a8` — full contract surface (lines 14-349); verified SHA-256 `f02dfea3…`.
- `<libfuturo-clone>/docs/contract.md` at `f13f3a8` — LC-LIFE-01, LC-OWN-01, LC-LOAD-01, LC-INPUT-01, LC-TIME-01, LC-LIMIT-01, LC-ERROR-01, LC-SNAPSHOT-04; verified SHA-256 `dab24634…`.
- `<libfuturo-clone>/examples/synthetic/main.c` — the capability/refusal shape (`LF_UNSUPPORTED` + `supported=0`).
- `<repo-root>/include/duospool/duospool.h` — the nine public functions, sink layout, DSVR offsets, PCM cadence.
- `<repo-root>/hosts/libretro/libretro.c` — the frame slicing, DSVR parser, colour expansion, PCM map, boot-frame skip, input push.
- `<repo-root>/hosts/libretro/libretro_harness.c` + `CMakeLists.txt` — harness shape and build pattern.
- `<repo-root>/scripts/check` (2742-2941, 5850-5921) — the stage/negatives pattern and `run_stage` registry.
- `<repo-root>/scripts/libretro-check` — the marker-checker pattern.
- `<repo-root>/PROVENANCE.md` + `scripts/provenance-check` + `scripts/lib/provenance-register.awk` — the vendoring mechanism.
- `<repo-root>/src/core/constants.def` (line 59 `line_mclk=1365`, line 80 `psg_mclk_per_sample=192`), `refusals.def`, `input_refusals.def`, `run_refusals.def`.
- `<repo-root>/fixtures/manifest/consumer_io.toml` — the owned 0BSD fixture identity and colour table.
- `<repo-root>/docs/integration/libfuturo/MISMATCHES.tsv` + `README.md` — the existing contract-ref rows and local pin record.
- `<repo-root>/scripts/docs-check` (131, 233-352) — the claim-word regex and the `local:` contract-ref rules.

### Secondary (MEDIUM confidence)
- Phase 14 artifacts (`14-RESEARCH.md`, `14-04-PLAN.md`, `14-VALIDATION.md`, `14-SECURITY.md`) — the established host-adapter pattern, validation structure, and threat register shape.
- `.planning/STATE.md` — gate budget baseline (72 stages, ~623 s) and phase-14 decisions.

### Tertiary (LOW confidence)
- The exact PC Engine master clock `21,477,272 Hz` (external hardware knowledge; not recorded in-repo). Use only if exact rate rationals are chosen, and cite a source.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — the pinned header, contract, and DuoSpool public API were read and hash-verified this session.
- Architecture: HIGH — the frame slicing, DSVR/PCM rules, and gate pattern are copied from the proven phase-14 code.
- Pitfalls: HIGH — derived from the contract obligations and the phase-14 review/security findings.
- Profile value choices: MEDIUM — profile id, rate rationals, concurrent-use capability, and session bound are planner decisions (Open Questions).

**Research date:** 2026-12-09
**Valid until:** 2026-12-16 (the pin is local/unpushed and may be rewritten; re-verify before reliance). Re-verify `f13f3a8` and both SHA-256 values before building.
