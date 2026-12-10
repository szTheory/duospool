# Phase 15: LibFuturo Adapter Fit - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

Build a DuoSpool LibFuturo adapter against the pinned local contract (`f13f3a8`,
re-verified before use) and a fit-check harness that demonstrates the basic
profile, exercises the media and snapshot refusals, and compares its frame and
audio observations with direct DuoSpool runs. Recorded as E0
integration/repeatability evidence only — no LibFuturo adoption, no contract
change, no compatibility claim.

</domain>

<decisions>
## Implementation Decisions

### Adapter Build
- The adapter lives in `hosts/libfuturo/` as a CMake target behind
  `DUOSPOOL_BUILD_LIBFUTURO`, linking the DuoSpool archive; no new dependency.
- The adapter is a thin host layer over the public C API; it does not change the
  core API or add a core dependency.

### Contract Source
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

### Video Format
- Present RGB24 from the 9-bit VCE palette (8-bit RGB), no palette table —
  **Reversibility:** costly — the fit-check frame digests and the adapter
  contract depend on it; changing it re-pins the evidence.
- DSVR active-window records are placed at the left edge of a 256×240 surface
  with black fill, matching the libretro core's presentation.

### Input and Time
- LibFuturo samples one button mask at each advance start. The adapter quantizes
  the frame-boundary mask to one DuoSpool input event at that machine time; an
  intra-frame change is recorded as the first contract gap, not hidden by
  narrowing the evidence.
- `lf_advance` advances one DuoSpool frame to the next frame boundary; the
  adapter reports frame-granular time.

### Refusals and Evidence
- Media import and snapshots report `LF_UNSUPPORTED`, and the fit-check exercises
  those refusals so they are observed, not just declared.
- The fit-check compares frame and audio observations against direct DuoSpool
  runs on the same fixture and machine time; every result is labelled E0
  integration/repeatability, not accuracy.
- No LibFuturo adoption, no contract change, no compatibility claim.

### Decided autonomously
- [Adapter] Q: "Where does the adapter live?" → Selected: "hosts/libfuturo/ CMake target behind DUOSPOOL_BUILD_LIBFUTURO, linking the DuoSpool archive; no new dependency" — one CMake option and directory.
- [Input] Q: "How is input sampled?" → Selected: "Quantize the frame-boundary mask to one event at each advance start; record intra-frame changes as the first contract gap" — one adapter helper; no core change.
- [Refusals] Q: "Media and snapshots?" → Selected: "Report LF_UNSUPPORTED and exercise the refusals" — prescribed by LF-02.
- [Evidence] Q: "What does the fit-check claim?" → Selected: "E0 integration/repeatability only; no adoption or compatibility claim" — label change only.
- [Fit-check] Q: "What is the comparison baseline?" → Selected: "Direct DuoSpool runs on the same fixture and machine time, not a sibling emulator" — harness choice.
- [Build] Q: "How is the contract consumed?" → Selected: "Build against the pinned header (vendored)" — header swap.

### Claude's Discretion
- The adapter file layout and the fit-check harness CLI.
- The exact comparison metrics (frame/audio digest equality, observation rows).
- Whether the fit-check links the in-tree archive or the installed package,
  provided it proves the adapter against the public API.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `include/duospool/duospool.h`: the nine public functions and the DSVR/PCM sink
  contract; the adapter uses `boot`, `input_push`, `run`, `digest`,
  `machine_size`, `machine_align`, `refusal_name`.
- `hosts/libretro/`: the closest analog for a host adapter (CMake target,
  vendored header + provenance, dlopen harness, gate stage).
- `consumer/main.c`: the public-API boot/run sequence and sink handling.
- `docs/integration/libfuturo/{README.md,MISMATCHES.tsv}`: the contract-ref rows
  and the non-durable pin record.

### Established Patterns
- Host layers own input mapping, pacing, devices and presentation; the core stays
  deterministic and device-free.
- Vendored third-party files carry provenance and a preserved notice.
- The gate is a fail-closed shell stage with typed markers and negative controls.

### Integration Points
- `CMakeLists.txt` / `CMakePresets.json` (new option and target)
- `scripts/check` (new libfuturo fit stage)
- `PROVENANCE.md` (vendored header entry)
- `fixtures/manifest/consumer_io.toml` (owned 0BSD fixture)
- `.planning/phases/15-libfuturo-adapter-fit/` (fit-check evidence)

</code_context>

<specifics>
## Specific Ideas

- The pinned contract is `f13f3a8`; header SHA-256
  `f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c`;
  `docs/contract.md` SHA-256
  `dab2463445469956236e85a460ae9a9bc1a5b0ceda14e1653f06bb47deb320bc`.
- The basic profile: `lf_create`, `lf_destroy`, `lf_load`, `lf_set_input`,
  `lf_advance`, `lf_get_profile`, `lf_get_capability`.
- Media and snapshot capabilities return `LF_UNSUPPORTED`; the fit-check calls
  them and records the refusal.
- E0 only; no adoption or compatibility claim.

</specifics>

<deferred>
## Deferred Ideas

- LibFuturo adoption and any contract change — out of scope (owner/upstream).
- Snapshot support, media import, non-frame time units — reported as contract
  gaps, not implemented here.
- Additional video formats (INDEX8/GRAY8) — not needed for the fit-check.

</deferred>
