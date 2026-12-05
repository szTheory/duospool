# Phase 12: Native macOS Local Play - Research

**Researched:** 2026-12-05  
**Domain:** Objective-C/AppKit host for installed C emulator package  
**Confidence:** HIGH for repo contract; MEDIUM for Apple API guidance; LOW for GUI automation and host audio/pixel conversion.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

Source: [VERIFIED: .planning/phases/12-native-macos-local-play/12-CONTEXT.md:14-50]

## Implementation Decisions

### Native shell and file access
- Use one small AppKit window with native Open HuCard, Reset Guest, and Quit actions, a guest presentation view, and visible status/refusal text. Keep the host in Objective-C as required by the phase; use system frameworks only.
- Present `NSOpenPanel` asynchronously for one file and no directories. Treat extension/type filtering as a convenience only; pass the bytes through the normal bounded loader and explicit profile declarations. Cancel leaves the host idle.
- Open the selected file read-only, enforce a size bound before allocation, and pass its bytes to `duospool_boot`. The boot path copies admitted bytes into fixed machine-owned ROM storage, so after each boot the host can close the descriptor, release the temporary byte buffer, and stop temporary security-scoped access. The public package has no reset operation; keep the selected URL only in volatile active-session memory so Reset can reacquire short read access and boot a fresh machine through the normal loader. Discard the URL on quit. Store no bookmark, recent-file entry, or persistent payload copy; do not display or log the selected path. The source remains unchanged.
- Keep failed or unsupported loads transactional from the user's view: report a bounded visible refusal and leave no guest or stale output running. Reset rereads the active-session URL, boots a fresh machine, and clears queued host input, video, and audio; if the reread or boot fails, show the refusal and leave no guest running. Quit stops and joins host work before releasing the machine and view/audio resources.
- Platform references: [NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel/allowsmultipleselection), [macOS sandbox file access](https://developer.apple.com/documentation/security/accessing-files-from-the-macos-app-sandbox), [NSDocumentController open-panel completion](https://developer.apple.com/documentation/appkit/nsdocumentcontroller?changes=_2%2C_2).

### Machine scheduling, input, and video
- Keep all AppKit calls on the main thread. One host worker owns a machine instance and serializes every core call. It advances in bounded `duospool_run` chunks; UI events, redraw, reset, and quit remain serviceable while guest work proceeds.
- Send key and focus changes to the machine worker through bounded host-owned state. Map them to the existing logical-button mask and submit changes at the actual returned `machine_time`; focus loss submits a zero mask. Never enter one machine concurrently from the UI, worker, or audio callback.
- Decode provisional DSVR records in host code. Validate version, record lengths, dimensions, offsets, and complete-frame coverage before publishing a new immutable frame to the main thread. Draw only a fully prepared frame; reject malformed input without a partial update or out-of-bounds access. Keep raw guest records and host presentation as separate observations.
- Keep frame assembly and timing policy in the host. Do not add a core callback or expand the public C interface unless implementation proves a concrete unmet requirement; any such need is a stop-and-reassess point because the phase excludes an API/ABI decision.
- The installed public API has no reset or snapshot operation. Reboot from the transient active-session URL rather than copying or inspecting the opaque machine block or depending on the private core snapshot format.
- Do not change CPU, bus, VDC, VCE, PSG, or profile behavior for this host phase. Displayed output is fixture-bounded software evidence, not a hardware-accuracy claim.

### Audio output
- Use the existing public PCM sink. The producer validates returned counts/bytes/loss and converts the documented little-endian unsigned stereo samples outside the render callback into a fixed-capacity, host-owned single-producer/single-consumer ring.
- Use an `AVAudioSourceNode` render block that only copies ready samples and fills missing output with silence. It does not lock, allocate, access files, message Objective-C objects, or advance the emulator. Drop newest samples on a full ring and count overflow; count underflow when silence is inserted. Report counters outside the callback.
- Coordinate reset and teardown outside the callback: stop or quiesce producer and engine, clear ring state, and only then free callback storage. Do not claim an analog output or hardware sample-rate result.
- Platform references: [AVAudioSourceNode render block](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1), [Apple QA1715](https://developer.apple.com/library/archive/qa/qa1715/_index.html).

### Build and evidence
- Build the Objective-C host separately against the relocated installed header/archive and macOS system frameworks, with emulator source and build trees unavailable. Extend the existing package/consumer-proof path rather than linking runner-private code.
- Extend `sh scripts/check` with focused host checks and negative controls before the full gate. Keep native UI selection, event-loop, input/release, presentation, audio-ring, reset/quit, and malformed-media outcomes observable. A screenshot, hash, process-alive check, or emulator agreement alone is not a guest correctness oracle.
- Keep test inputs in per-run scratch. Verify the fixture manifest and source/recipe/identity/terms, ensure the source image is unchanged, and scan repository/package/reports for forbidden content. Record stage timing. Do not add hosted CI or dependencies without measured evidence of a distinct failure class.
- Apple documents UI automation through XCTest/XCUIAutomation, but the host proof must remain usable through the existing local gate and must report a clear harness failure if the required macOS GUI automation environment is unavailable. Keep all tests deterministic and fixture-only.

### Decided autonomously
- [AppKit shell] Q: "What host/framework boundary should Phase 12 implement?" → Selected: "A small Objective-C/AppKit app using system frameworks" — the phase already fixes this direction and the host can be replaced without changing the core.
- [File handling] Q: "How should the host select and retain local content?" → Selected: "Async single-file panel, bounded read-only loads, keep only the active-session URL for reset, release temporary bytes and scoped access after each boot, no bookmark or persistent copy" — this is a local host policy and can be adjusted without changing stored data or the public API.
- [Scheduling] Q: "Where should bounded machine execution run?" → Selected: "A single worker owns and serializes each machine while AppKit remains on the main thread" — this is an internal host implementation detail.
- [Input] Q: "How does the host apply keyboard and focus changes?" → Selected: "Queue logical masks to the worker at returned machine time and send zero on focus loss" — existing public calls and semantics already support the behavior.
- [Video] Q: "Where are frames assembled and validated?" → Selected: "Validate complete public DSVR records and prepare immutable complete frames in the host" — this preserves the existing core boundary and is reversible within the host.
- [Audio] Q: "How does device output consume core PCM?" → Selected: "Preconvert on the worker into a bounded SPSC ring; the callback only copies or silences" — the ring is host-owned and replaceable without changing the core contract.
- [Verification] Q: "Where should the installed host proof run?" → Selected: "Extend the local package/consumer proof and `sh scripts/check`; do not add recurring CI" — the existing relocated-install seam is reusable and no macOS CI runner has been qualified.

### the agent's Discretion

Source: [VERIFIED: .planning/phases/12-native-macos-local-play/12-CONTEXT.md:52-55]

- Choose concrete Objective-C types, target layout, queue capacity, frame conversion, and test harness structure during planning, using the existing package and local-gate patterns. Keep memory/work bounds explicit and exercise the callback and parser independently.
- Prefer the least complex automated route that exercises the real single-file selection flow. Do not silently replace it with an internal-only loader test or claim UI coverage if macOS GUI automation cannot run.
- Preserve all phase scope limits and evidence labels. No new owner-only decision was found during fan-out.

### Deferred Ideas (OUT OF SCOPE)

Source: [VERIFIED: .planning/phases/12-native-macos-local-play/12-CONTEXT.md:93-98]

- Acceptance of an owner-selected game, including its exact image/provenance, action, expected response, and machine-time bound.
- Stable API/ABI or compatibility policy, changes to hardware/profile values, expansion content, extra controllers, and physical hardware capture.
- Signing for distribution, notarization, packaging for distribution, publication, release, and hosted CI.
- Any additional dependency or third-party game/firmware/system-card payload.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research support |
|---|---|---|
| HOST-02 | Native Objective-C/AppKit app uses relocated installed package. | Build as independent consumer. |
| FILE-01 | One local image, read-only, session-only access. | Async panel and bounded loader. |
| HOST-03 | Bounded refusal and responsive UI. | Transactional load on worker. |
| INPUT-03 | Keyboard and focus release validated by fixture. | Timestamp masks at returned machine time. |
| VIDEO-02 | Complete validated frame only. | Reuse DSVR framing and line-completeness reasoning. |
| AUD-04 | Bounded callback audio with observable loss. | Preconvert to fixed SPSC ring. |
| HOST-04 | Bounded machine progress; fresh reset state. | Sole worker and URL-based reboot. |
| HOST-05 | Startup/quit release all resources across cycles. | Ordered stop, quiesce, join, free. |
| EVID-03 | Automated fixture covers host path and separates evidence. | Extend local installed-consumer gate. |
| RIGHTS-02 | Project-owned 0BSD fixture only. | Reuse provenance and scratch hygiene. |
| GATE-02 | Focused host checks and negatives in full local gate. | Follow existing stage and timing conventions. |
</phase_requirements>

## Summary

Build a separate Objective-C/AppKit consumer over the relocated package. Keep AppKit on the main thread, all core calls on one machine worker, video as immutable complete frames, and audio as prepared samples consumed by a callback. Reboot for reset; do not add a core API or infer hardware accuracy. [VERIFIED: 12-CONTEXT.md:16-41; include/duospool/duospool.h:18-26, 70-80, 151-182]

**Primary recommendation:** Extend `scripts/consumer-proof` and `sh scripts/check`; use fixture-only automated checks and keep raw guest evidence separate from presentation. [VERIFIED: 12-CONTEXT.md:37-41; scripts/check:2516-2555]

## Architectural Responsibility Map

| Capability | Primary tier | Secondary | Owner |
|---|---|---|---|
| File panel/status/drawing | AppKit main thread | OS file access | Native UI |
| Boot/run/input | Host worker | Installed C package | Worker serializes core calls |
| DSVR assembly | Host worker | Guest view | Only complete frame crosses boundary |
| PCM | Worker producer | AVAudioSourceNode | Callback copies or silences |
| Acceptance | `scripts/check` | consumer proof | Isolated installed package |

## Standard Stack

| Technology | Version | Use |
|---|---|---|
| Objective-C, AppKit | macOS SDK | Required native shell. [VERIFIED: CONTEXT; [Apple NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel/allowsmultipleselection)] |
| AVFoundation | System | `AVAudioSourceNode` output callback. [CITED: [Apple docs](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1)] |
| Installed DuoSpool C package | Provisional | Boot/run/input/observation sinks. [VERIFIED: include/duospool/duospool.h:70-88, 92-188] |
| Existing local gate | Existing | `sh scripts/check`; no third-party packages. [VERIFIED: AGENTS.md:66-71; CONTEXT:37-41] |

No external packages are recommended, so package legitimacy checks are not applicable. Build against the relocated install and system frameworks only. [VERIFIED: 12-CONTEXT.md:16-18, 37-41]

## Architecture Patterns

```mermaid
flowchart LR
  panel[Async open panel] --> read[Bounded read-only load]
  read -->|bytes + declarations| worker[Single machine worker]
  read -->|refusal| clear[Clear guest/output; status]
  keys[Keys/focus] --> queue[Bounded input state]
  queue -->|returned machine time| worker
  worker --> core[Installed C package]
  core --> video[Validate/assemble DSVR]
  video --> view[Immutable full frame to AppKit]
  core --> pcm[Validate/preconvert PCM]
  pcm --> ring[Fixed SPSC ring]
  ring --> callback[Copy or silence]
  callback --> output[macOS audio]
  reset[Reset/quit] --> teardown[Stop, quiesce, join, clear, free]
```

Use a sole worker owner for the machine, absolute bounded `until_mclk` calls, and `result.machine_time` for input timestamps. Preserve partial DSVR bytes only in a capped assembler; publish a frame only after matching ordered line coverage. [VERIFIED: include/duospool/duospool.h:18-24, 130-182; consumer/main.c:465-516]

### Don't Hand-Roll

| Problem | Use |
|---|---|
| Machine reset/snapshot | Reboot through public boot path from active-session URL. |
| Content-format guesses | Explicit loader declarations and refusal status. |
| Realtime audio | Bounded ring; callback consumes only. |
| UI/audio dependency | AppKit and AVFoundation. |

## Code Examples

The public header’s exact constants and contract are: [VERIFIED: include/duospool/duospool.h:47-50, 70-88, 181-182]

```c
#define DUOSPOOL_OK 0u
#define DUOSPOOL_SINK_PCM 2u
#define DUOSPOOL_SINK_VIDEO 4u
#define DUOSPOOL_SINK_ALIGN 8u
#define DUOSPOOL_PCM_FRAME_BYTES 8u
#define DUOSPOOL_PCM_MCLK_PER_FRAME 192u
/* PCM: one 8-byte frame (left, then right, each a little-endian u32) for every 192 master clocks. */
/* result.machine_time is authoritative for subsequent input timestamps. */
```

Existing record checks establish safe parsing order before host frame assembly. [VERIFIED: consumer/main.c:443-462]

```c
if (length - offset < (uint64_t)VIDEO_HEADER_BYTES) return 0;
record = bytes + (size_t)offset;
record_bytes = (uint32_t)video_u16(record + 16u);
line = (uint32_t)video_u16(record + 12u);
frame_lines = (uint32_t)video_u16(record + 14u);
active_w = (uint32_t)video_u16(record + 24u);
if (active_w > VIDEO_MAX_DOTS || frame_lines == 0u || line >= frame_lines) return 0;
payload_bytes = (4u * active_w + 7u) & ~7u;
if (record[35] != 1u || record_bytes != VIDEO_HEADER_BYTES + payload_bytes ||
    (uint64_t)record_bytes > length - offset) return 0;
```

The header’s exact sink declarations are `DUOSPOOL_SINK_PCM 2u`, `DUOSPOOL_SINK_VIDEO 4u`, `DUOSPOOL_SINK_ALIGN 8u`, `DUOSPOOL_PCM_FRAME_BYTES 8u`, `DUOSPOOL_PCM_MCLK_PER_FRAME 192u`; cite the read header verbatim beside any later example using them. [VERIFIED: include/duospool/duospool.h:82-88]

## Common Pitfalls

- Treating `until_mclk` as a duration; it is an absolute bound and returned machine time is authoritative. [VERIFIED: header:151-182]
- Calling the same machine from UI, worker, or callback concurrently. [VERIFIED: header:18-24]
- Publishing partial frames or trusting lengths before bounds checks. [VERIFIED: consumer/main.c:425-516]
- Leaving stale output after refusal/reset, or freeing callback storage before audio is quiescent. [VERIFIED: CONTEXT:19-20, 33-34]
- Treating fixture hashes/screenshots as compatibility or hardware evidence. [VERIFIED: AGENTS.md:49-59]
- Logging selected paths or persisting private payloads. [VERIFIED: CONTEXT:19; AGENTS.md:53-56]

## State of the Art

The installed public C surface is provisional, host-memory-owned, and has no reset call; keep this replaceable host outside the core. Apple documents AVAudioSourceNode render blocks as the PCM source seam and cautions against blocking on device-render threads. [VERIFIED: include/duospool/duospool.h:1-26, 170-188; CITED: [Apple AVAudioSourceNode](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1)]

## Project Constraints (from AGENTS.md)

- Preserve owner scope and provenance: seed is not frozen spec; distinguish decisions, facts, observations, proposals, and unknowns; keep undecided hardware/revisions/content separate. [VERIFIED: AGENTS.md:12-21]
- Keep core host-independent; do not freeze API/ABI or assume libfuturo; minimize dependencies and record copied-code provenance. [VERIFIED: AGENTS.md:30-35, 139-141]
- Automate useful repeatable checks; add CI only for a distinct recurring failure; keep expensive matrices/fuzz/perf out of fast PR absent evidence. [VERIFIED: AGENTS.md:36-39, 143-158]
- Use fresh state and deterministic inputs; report guest progress, machine time, raw video/audio, and host presentation separately. [VERIFIED: AGENTS.md:49-52]
- Treat game/firmware/system-card/save/parser data as rights/security boundaries; do not commit commercial payloads, private saves, or credentials. [VERIFIED: AGENTS.md:53-56]
- A fixture, boot, screenshot, hash, or emulator agreement does not prove broad compatibility or accuracy; use current primary PC Engine sources for hardware decisions. [VERIFIED: AGENTS.md:57-64]
- Full `sh scripts/check` precedes commits; stage/selftest/timing options do not replace it. [VERIFIED: AGENTS.md:66-71]
- Keep milestone roadmaps distinct and provenance-labeled; do not promote recommendations to owner decisions. Ask only for material authority/direction or one-way actions. [VERIFIED: AGENTS.md:78-114]
- At discussions fan out around real decisions, challenge leading recommendations, and synthesize. At verification automate useful paths, report coverage, and avoid human UAT except owner-only judgment. [VERIFIED: AGENTS.md:116-158]
- After CI, record measured low-risk efficiency improvements; use Codex for OpenGSD. [VERIFIED: AGENTS.md:160-171]

## Assumptions Log and Open Questions

| Assumption / gap | Risk and handling |
|---|---|
| Native UI automation can drive the actual panel on this host. [ASSUMED] | Xcode exists, but GUI runner/permission was not exercised; fail clearly if unavailable, never claim UI coverage from loader-only checks. |
| Device format/resampling for core unsigned `u32` PCM is not fixed by the public contract. [ASSUMED] | Select bounded software conversion in planning; do not claim hardware sample rate. |
| Fixture-specific index/color conversion is not fully specified by record framing. [ASSUMED] | Keep first view fixture-bounded; retain raw records separately. |
| Suggested native source directory and exact queue capacities are discretionary. [ASSUMED] | Choose explicit memory/work bounds in plans. |

## Environment Availability

| Dependency | Available | Version | Fallback |
|---|---|---|---|
| macOS/Xcode SDK | Yes | Xcode 26.6; SDK 26.5 | None for native acceptance |
| Apple clang | Yes | 21.0.1 | None identified |
| CMake / Make | Yes | 4.4.3 / 3.81 | None identified |
| pkg-config | Yes | 3.0.9 | `pkgconf` is installed |
| GUI automation runner | Unknown | Not probed | Report harness unavailable |

Probed locally via `xcode-select`, `xcrun`, `xcodebuild`, and version commands. [VERIFIED: local tool probe]

<validation_architecture>
## Validation Architecture

| Area | Plan |
|---|---|
| Framework | Existing shell stage harness; XCTest/XCUIAutomation only for the real native UI if available. |
| Focused command | `sh scripts/check --stage <host-stage>` after stage is added. |
| Full command | `sh scripts/check` before commit. |
| Wave 0 gaps | Native target; relocated-prefix build; real selection/event-loop harness; parser and ring unit seams; negative controls; scratch cleanup/timing. |
| Coverage | HOST-02/FILE-01 selection+installed build; HOST-03 refusal/responsiveness; INPUT-03 fixture outcomes; VIDEO-02 parser/frame/presentation; AUD-04 ring callback; HOST-04/05 reset/quit cycles; EVID-03/RIGHTS-02 separate evidence+content hygiene; GATE-02 stage+negative controls. |

Automate the real single-file path; a missing macOS GUI environment is a harness error, not a pass. Do not run commit work from a focused stage alone. [VERIFIED: CONTEXT:37-41; AGENTS.md:66-71]
</validation_architecture>

## Security Domain

Config enables enforcement and ASVS level 1: [VERIFIED: .planning/config.json:49-50 — `"security_enforcement": true`, `"security_asvs_level": 1`]. V4 access control and V5 input validation apply: scoped read-only files, no path logging, pre-allocation caps, checked parser arithmetic, complete-frame validation. V3 is limited to volatile local session; V2 auth and V6 host cryptography are out of scope. Quiesce audio/worker before freeing callback state. [VERIFIED: CONTEXT:19-20, 33-34; AGENTS.md:53-56]

## Sources and Metadata

- Repo primary sources: `include/duospool/duospool.h`, `src/core/boot.c`, `consumer/main.c`, `scripts/check`, `12-CONTEXT.md`, `AGENTS.md`.
- Apple primary docs: [NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel/allowsmultipleselection), [sandbox file access](https://developer.apple.com/documentation/security/accessing-files-from-the-macos-app-sandbox), [NSView drawing](https://developer.apple.com/documentation/appkit/nsview/draw%28_%3A%29?changes=latest_major), [AVAudioSourceNode](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1), [XCTest](https://developer.apple.com/documentation/xctest).
- **Confidence:** stack HIGH (locked direction/local toolchain); architecture HIGH (header and parser read); pitfalls HIGH for core bounds/threading, MEDIUM for callback guidance; automation/conversion LOW pending host implementation.
- **Research date:** 2026-12-05. **Review by:** 2027-01-04 or earlier if Apple SDK target changes.
