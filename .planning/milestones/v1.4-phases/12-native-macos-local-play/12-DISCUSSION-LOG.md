# Phase 12: Native macOS Local Play - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-05
**Phase:** 12-Native macOS Local Play
**Areas discussed:** Native shell and file access, machine scheduling/input/video, audio output, build and evidence

## Native shell and file access

| Option | Description | Selected |
|--------|-------------|----------|
| AppKit Objective-C | Native one-window host required by Phase 12; uses existing system frameworks. | ✓ |
| SDL3 or another UI library | Could support more platforms but adds a dependency and changes the approved host direction. | |
| Internal runner only | Reuses headless behavior but does not deliver the required native local-play path. | |

**User's choice:** No new owner choice was requested; the phase direction was already approved and reversible host details were delegated.
**Notes:** Use asynchronous single-file `NSOpenPanel`, bounded read-only loading, and temporary access only. Keep the selected URL in memory only for the active session so Reset can reread the same file; after each boot, close the descriptor, free temporary bytes, and stop scoped access. Discard the URL on quit. Apple documents that open-panel selections extend access to chosen URLs and that security-scoped access should be relinquished when file use ends: [macOS sandbox file access](https://developer.apple.com/documentation/security/accessing-files-from-the-macos-app-sandbox).

## Machine scheduling, input, and video

| Option | Description | Selected |
|--------|-------------|----------|
| Main-thread machine stepping | Simple call path, but a long or slow guest step can stop AppKit event service. | |
| Single worker owns machine | Keeps API calls serialized and lets AppKit handle input, redraw, reset, and quit. | ✓ |
| Core callback into host | Could return frames directly, but breaks the established no-callback core boundary. | |

**User's choice:** No new owner choice was requested; the host boundary and fixture-only scope were already approved.
**Notes:** Decode the provisional public DSVR stream in the host, publish only complete prepared frames, and submit keyboard/focus changes at actual returned machine time. Focus loss releases the pad with a zero mask. The worker owns every call to a given machine. The public package has no reset or snapshot call, so Reset rereads the active-session file URL and boots a fresh machine through the public loader; it does not inspect opaque machine memory or use private snapshot internals.

## Audio output

| Option | Description | Selected |
|--------|-------------|----------|
| Call emulator from render callback | Couples device timing to machine execution and risks blocking the real-time path. | |
| Preallocated SPSC ring | Worker converts bounded PCM batches; callback only copies ready samples or writes silence. | ✓ |
| Third-party audio framework | Adds a dependency when AVFAudio is already the selected platform framework. | |

**User's choice:** No new owner choice was requested; AVFAudio is the existing host direction and the ring is an internal host implementation.
**Notes:** Count underflow and overflow outside the callback. Reset and teardown quiesce producer and engine before clearing/freeing the ring. Apple says an `AVAudioSourceNode` block may run on a real-time thread and should avoid blocking calls: [AVAudioSourceNode](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1).

## Build and evidence

| Option | Description | Selected |
|--------|-------------|----------|
| Compile against source/build trees | Easier local linking, but cannot prove the installed package boundary. | |
| Compile after relocation against installed package | Matches the separate-consumer acceptance boundary already proven in Phase 11. | ✓ |
| Add hosted macOS CI now | No runner or distinct recurring failure class has been qualified for this phase. | |

**User's choice:** No new owner choice was requested; Phase 12 authorizes the local host and automated local acceptance only.
**Notes:** UI automation is a platform tool, not a new third-party dependency. Keep results fixture-bounded and report automation-environment failures distinctly from guest failures.

## the agent's Discretion

- The owner delegated routine host and verification details through the project workflow. The phase goal, requirements, evidence boundaries, and excluded authority gates remain fixed.
- The read-only fan-out covered AppKit/file scope, audio callback behavior, package relocation, GUI automation, build/test trade-offs, rights, and local gate cost. The leading worker/ring approach survived an adversarial comparison with main-thread stepping and emulator callbacks.

## Deferred Ideas

- Owner-game acceptance, stable compatibility commitments, hardware capture, distribution signing/notarization, external publication/release, additional dependencies, and hosted macOS CI remain outside Phase 12.
