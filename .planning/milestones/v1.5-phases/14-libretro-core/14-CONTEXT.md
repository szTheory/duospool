# Phase 14: Libretro Core - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

Add a libretro core in `hosts/libretro/` that a frontend (e.g. RetroArch)
loads as a shared library, boots the owned 0BSD HuCard fixture from memory, and
produces exactly one complete XRGB8888 frame per `retro_run`, with s16 stereo
audio, a 2-button pad, reset by re-boot, no save states, and a project-owned
headless gate harness. No core API change, no public snapshot/restore, no
multitap/turbo/core options, no accuracy or compatibility claim.

</domain>

<decisions>
## Implementation Decisions

### Video Contract
- Fixed geometry 256×240 — **Reversibility:** costly — the `.info` geometry and
  the harness frame assertions are a frontend-visible contract; changing it later
  means re-pinning the `.info`, the harness digests and the docs.
- Declared frame rate 59.826 fps (the 263-line NTSC standard) — **Reversibility:**
  costly — the declared fps is part of the core contract consumed by frontends
  and the harness.
- DSVR active-window records are presented into the fixed 256×240 surface; the
  base profile's active width is placed at the left edge with the remaining
  columns black. The 512-dot mode is not claimed.

### Audio Contract
- Declared audio sample rate 111,862 Hz native (one sample per 192 master
  clocks), frontend-owned resampling — **Reversibility:** costly — the declared
  rate is part of the core contract; the core boundary keeps audio devices and
  resampling with the host.
- PCM is s16 interleaved stereo through the libretro batch audio callback; the
  core never blocks.

### Frame Advance
- One `retro_run` advances to the next complete video-frame boundary (262 or 263
  lines), guaranteeing exactly one complete frame per call — **Reversibility:**
  costly — frame semantics are frontend-visible and evidence-bearing.
- The nominal fps reported to the frontend is 59.826.

### Harness and Build
- A project-owned C harness `dlopen`s the built shared core and calls the
  `retro_*` entry points directly, proving frontend-style loadability.
- `hosts/libretro/` is a CMake target behind a `DUOSPOOL_BUILD_LIBRETRO` option
  (ON in the gate), with a vendored MIT `libretro.h`, an `.info` file, and no new
  dependency.
- `libretro.h` is vendored from the canonical libretro-common repository at a
  pinned commit, with the SHA-256 and MIT notice recorded in `PROVENANCE.md`.
- Input: D-pad, I/II, RUN, SELECT map to the r1 2-button pad, polled once per
  `retro_run`, releasing to a zero mask.
- `retro_serialize_size` returns 0; save states, rewind and run-ahead are
  explicitly unsupported.
- RetroArch is an optional smoke; the headless harness is the gate.

### Decided autonomously
- [Harness] Q: "How does the headless harness load the core?" → Selected: "dlopen the built shared library and call retro_* directly" — one C harness; no build coupling.
- [Provenance] Q: "Where does libretro.h come from?" → Selected: "Vendor from the canonical libretro-common repo at a pinned commit; record SHA-256 + MIT notice in PROVENANCE.md" — header swap with a new provenance row.
- [Build] Q: "How is the core built?" → Selected: "hosts/libretro/ CMake target, DUOSPOOL_BUILD_LIBRETRO option, .info file, no new dependency" — CMake option toggle.
- [Input] Q: "Input mapping?" → Selected: "D-pad, I/II, RUN, SELECT to the r1 pad; poll once per retro_run; release to zero" — prescribed by LR-04.
- [Save states] Q: "Snapshot support?" → Selected: "retro_serialize_size returns 0; explicitly unsupported" — prescribed by LR-05.
- [Harness scope] Q: "Is RetroArch required?" → Selected: "No — the headless harness is the gate; RetroArch is an optional smoke" — reversible.

### Claude's Discretion
- The exact pinned libretro-common commit and the `.info` field wording.
- The harness CLI shape (fixture path, frame count, digest output).
- Whether the core advances by calling `duospool_run` with a video sink per
  frame or by a bounded loop to the next frame boundary, provided exactly one
  complete frame is emitted per `retro_run`.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `include/duospool/duospool.h` exposes the nine installed functions and the
  DSVR/PCM sink contract: PCM is one 8-byte frame per 192 master clocks; VIDEO
  is a DSVR v1 stream of 64-byte-header line records (active_w at offset 24,
  version at 35, payload `u16 index[]` + `u16 colour[]`).
- `consumer/main.c` and `consumer/build-macos.sh` are the existing installed-
  consumer patterns (pkg-config, relocation, env -i).
- `scripts/check` stage registry and `tests/` mini-root patterns are the model
  for the new libretro harness stage and its negative controls.

### Established Patterns
- The gate is one shell command with fail-closed stage checkers and negative
  controls; a new stage must print a typed marker and be registered in
  `scripts/check`.
- Host layers own input mapping, pacing, audio/video devices and resampling; the
  core stays deterministic and device-free.
- Vendored third-party files carry provenance and a preserved license notice.

### Integration Points
- `CMakeLists.txt` / `CMakePresets.json` (new target and option)
- `scripts/check` (new libretro stage)
- `PROVENANCE.md`, `LICENSE-MIT` (vendored header notice)
- `fixtures/manifest/consumer_io.toml` (owned 0BSD fixture)
- `README.md` and `ledger/` (Phase 16 will update claims; Phase 14 leaves them)

</code_context>

<specifics>
## Specific Ideas

- The owned fixture is the 0BSD `consumer_io` HuCard; the core boots it from
  memory with no file I/O in the core.
- The frontend contract: `retro_api_version` 1, XRGB8888, 256×240, 59.826 fps,
  111,862 Hz, 2-button pad, `serialize_size` 0.
- No claim beyond E0 repeatability/integration evidence.

</specifics>

<deferred>
## Deferred Ideas

- In-core audio resampling to a standard rate — deferred; the frontend owns it.
- 512-dot / SuperGrafx geometry — out of scope for this milestone.
- Core options, multitap, turbo, six-button — out of scope (v2 requirements).

</deferred>
