# Phase 12: Native macOS Local Play - Context

**Gathered:** 2026-12-05
**Status:** Ready for planning

<domain>
## Phase Boundary

Build a separate native Objective-C/AppKit host over the existing installed C package for one local HuCard image. The host selects a file, starts a fresh `pce-hucard-2btn@r1` machine, advances it in bounded work while remaining responsive, maps keyboard input and focus loss to logical button levels, prepares complete raw-video frames for display, sends prepared audio to macOS output, and supports reset and quit. Automated acceptance uses only the project-owned 0BSD fixture and generated negative inputs. It does not accept an owner-selected game, change the selected hardware profile, freeze the provisional API/ABI, add a dependency or recurring CI job, or authorize signing, notarization, publication, release, or hardware qualification.

</domain>

<decisions>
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
- Choose concrete Objective-C types, target layout, queue capacity, frame conversion, and test harness structure during planning, using the existing package and local-gate patterns. Keep memory/work bounds explicit and exercise the callback and parser independently.
- Prefer the least complex automated route that exercises the real single-file selection flow. Do not silently replace it with an internal-only loader test or claim UI coverage if macOS GUI automation cannot run.
- Preserve all phase scope limits and evidence labels. No new owner-only decision was found during fan-out.
</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `include/duospool/duospool.h` exposes boot, bounded run, post-step input, PSG/PCM/video sinks, and caller-owned aligned machine memory.
- `consumer/main.c`, `consumer/build-cc.sh`, `scripts/pkg-install`, and `scripts/consumer-proof` prove a separate consumer can use the relocated install after source/build removal.
- `src/core/boot.c` copies admitted ROM bytes into fixed machine storage; the host need not retain its read buffer after successful boot.
- The installed public API exposes boot/run/input/sinks but no reset or snapshot call; the opaque machine block and private core snapshot format are not host reset contracts.
- The project-owned 0BSD consumer fixture, fixture manifest, build tools, and rights checks provide the acceptance content path.

### Established Patterns
- The core is synchronous, non-reentrant per machine, host-memory-owned, and has no callbacks, host clock, file access, or device output.
- Public PCM is little-endian stereo unsigned 32-bit samples, one frame per 192 master clocks. Public DSVR video is a provisional whole-record byte stream with variable record lengths and byte capacity.
- Refused calls preserve machine and caller buffers; fixture verdicts and source/build relocation checks are already independent consumer patterns.
- Existing success criteria distinguish guest outcome, machine time, raw video/audio, and host presentation. Matching hashes establish repeatability only.

### Integration Points
- The native target must compile/link only with the installed package and system frameworks after source/build removal.
- The machine worker joins the installed public boot/run/input/sink APIs; the main thread owns AppKit controls and drawing; the audio render callback reads only prepared host samples.
- Host stages must be inventoried by `scripts/check`, fail closed when absent or silent, include negative controls, and report timing without expanding hosted CI.

</code_context>

<specifics>
## Specific Ideas

- Build one local native player surface: Open, guest view, concise status/refusal, Reset, and Quit.
- Use the project-owned diagnostic ROM through the same selected-file and normal-loader path used by a local HuCard.
- Keep the selected source file untouched. During an active guest session retain only its URL in memory for Reset; on each boot release temporary file access/read bytes, and on quit discard the URL. No bookmark, recent entry, path log, or persistent payload copy is created.
- Report raw PCM, ring underflow/overflow, raw DSVR validation, prepared-frame changes, guest result, machine time, and host event responsiveness as separate evidence.
- Current primary Apple references are listed in the decision sections above; they define host APIs, not PC Engine hardware behavior.

</specifics>

<deferred>
## Deferred Ideas

- Acceptance of an owner-selected game, including its exact image/provenance, action, expected response, and machine-time bound.
- Stable API/ABI or compatibility policy, changes to hardware/profile values, expansion content, extra controllers, and physical hardware capture.
- Signing for distribution, notarization, packaging for distribution, publication, release, and hosted CI.
- Any additional dependency or third-party game/firmware/system-card payload.

</deferred>
