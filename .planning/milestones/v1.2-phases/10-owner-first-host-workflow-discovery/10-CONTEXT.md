# Phase 10: Owner-first Host Workflow Discovery - Context

**Gathered:** 2026-12-04
**Status:** Ready for planning

<domain>
## Phase Boundary

Document a start-to-finish owner-operated local-play scenario for a HuCard
image the owner is entitled to use, recommend a first host direction for a
later interactive consumer of `pce-hucard-2btn@r1`, map existing consumer
coverage and gaps, and define evidence and automated acceptance. The exact
image, provenance, content-specific action, and expected guest response remain
open until the owner supplies or confirms them. This phase is discovery and
documentation only: it does not add a host, change the public C API or profile,
store game or firmware payloads, freeze an interface, or make a broad
compatibility claim.

</domain>

<decisions>
## Implementation Decisions

### Host direction
- Recommend a native macOS desktop host first for the later interactive consumer, based on the existing arm64 macOS build and test evidence and the owner-selected Linux/macOS static package targets. The owner asked to follow this evidence-based recommendation. This approves the Phase 10 recommendation only; it does not authorize a frontend implementation, package change, API/ABI change, external publication, or hardware qualification.
- Treat AppKit for the window, file selection and event loop, and AVFAudio for device output as candidate system frameworks. Record their roles and current official documentation; leave language, internal adapter shapes, exact minimum macOS version and build packaging to the later implementation plan.
- Keep SDL3 as a documented portability alternative if the owner later prioritizes a shared Linux/macOS/Windows UI; do not add it as a dependency in this phase.

### Local content path and handling
- For the play scenario, recommend that the owner select an image already on the local device and entitled for local use. The exact file, provenance, byte order, header state, and remaining open profile values are unresolved; no content source or rights beyond the owner's statement is inferred.
- The future host should use a fixed-size bounded read, report unsupported or ambiguous content clearly, and leave the source file untouched. It should not guess byte order, strip headers, pad or rewrite content. Keep any run artifacts local and user-removable; do not log the selected path or copy a game/firmware payload into the repository or CI.
- Use the project's authored diagnostic fixtures for unattended checks. They test narrow emulator behavior and do not substitute for the owner's selected play content. A hash identifies bytes; it does not grant permission, establish provenance, or prove correctness.

### Core and host responsibilities
- The host owns file selection and bounded I/O, physical-device discovery and mapping to logical pad events, focus-loss input release, wall-clock pacing, pause/resume/reset/exit policy, frame assembly and presentation, audio conversion/resampling and device queues, and local evidence handling.
- The deterministic core owns admitted-content/profile validation, logical pad behavior at machine timestamps, machine time, CPU and device execution, and raw machine observations. Do not put filesystem access, physical-device discovery, UI, device output or host-clock scheduling into the core.
- The current public C API is provisional. Its pad input is a complete schedule of at most 1,024 timestamped events declared before the first run; it cannot feed new live events once execution starts. It exposes PSG and PCM sinks but no public raw-video sink. A later installed-consumer proof of both missing operations must include the smallest candidate interface that can expose them, explicitly as a provisional part of the proof; the proof can inform whether to retain or revise that candidate before any stable contract decision.

### Existing consumer and evidence
- Use the headless runner as the bounded scripted reference: it accepts a content path, profile and explicit input schedule, runs to an absolute machine-time bound, and can write guest progress, machine time, raw DSVR video, PSG events and PCM artifacts. A normal observation-only run is not a guest pass.
- Use the installed C consumer as the package and public-boundary example: it loads a fixture, runs a bounded call and independently judges its DSV1 guest-progress block. It has no interactive event loop, submits no input, and cannot present raw video through the current public API.
- Keep acceptance dimensions separate. Guest progress needs a named content-specific response after an explicit input, confirmed by the owner for the selected image; automated fixtures use their independent DSV1 judge and correct/no-input/wrong-input controls. Machine-time claims use explicit bounds and documented or independently counted expectations. Raw video and audio claims use cited literal expectations or independently judged authored diagnostics. Host presentation is checked separately with known synthetic video and PCM inputs. Hashes establish repeatability only; emulator agreement is triage only.
- Do not describe a boot, title screen, screenshot, nonzero audio buffer, matching digest or emulator agreement as broad game compatibility or hardware accuracy. Hardware capture and physical qualification require a separate owner-authorized scope.

### the agent's Discretion
- In the downstream recommendation, propose a local macOS-native consumer with no third-party host runtime dependency and a bounded local image path. Keep the recommendation distinct from implementation approval.
- Leave the exact owner image and its content-specific success action unresolved where the phase criteria explicitly allow an unresolved source decision; state the owner confirmation needed before later consumer acceptance can be finalized.
- Prefer existing deterministic fixture, runner, package and gate paths. Do not add dependencies or recurring CI jobs without consumer evidence and a distinct failure class.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `include/duospool/duospool.h` and `src/api/duospool.c` define the provisional public C boundary.
- `src/runner/main.c` provides bounded scripted runs and separate raw artifacts; `consumer/main.c` and `scripts/consumer-proof` exercise an installed package from an independent C consumer.
- `tests/conformance/` and `fixtures/` contain authored diagnostics and existing input, timer, video and audio cases.
- `profiles/pce-hucard-2btn/r1.toml` and the claim inventory define the current bounded profile and its evidence limits.

### Established Patterns
- The core is deterministic and host-independent; hosts own clocks, files, devices and presentation.
- Inputs are timestamped absolute held masks; machine-time bounds are explicit, and instruction execution may finish past a bound.
- Refusals, guest failures, timeouts, harness failures and observation-only results remain distinct.
- The installed static C package targets Linux and macOS with GCC/Clang. The public interface remains 0.x and unfrozen.

### Integration Points
- The headless runner drains private raw DSVR scanline output, PSG events and PCM. The public API exposes PSG and PCM only.
- Both the runner and public API currently require all pad events before the first machine step. The installed consumer does not exercise pad input.
- Current consumer fixtures pin several still-open r1 bindings. A future local image must have its supported size and relevant profile values confirmed; the host must not infer them from a filename or hash.
- Any future interactive implementation must test host input mapping, raw-video assembly and presentation, audio conversion and device queueing, lifecycle, and refusal handling as host/core seams.

</code_context>

<specifics>
## Specific Ideas

- First host recommendation: native macOS desktop consumer, grounded in the available arm64 macOS evidence and existing macOS package support. This is a Phase 10 direction, not a commitment to implement or publish a Mac application.
- Primary platform references: [AppKit](https://developer.apple.com/documentation/appkit), [NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel), and [AVAudioEngine](https://developer.apple.com/documentation/avfaudio/avaudioengine). SDL3's official platform, event, audio and file-dialog documentation can inform a later portability decision.
- Preserve the owner's local-only content boundary. Exact image, provenance, rights basis, format declarations and a title-specific observable response require owner confirmation before a later consumer is scoped for acceptance.
- Existing evidence and the package target decision are documented in [Phase 9 gate evidence](../../milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md) and [decision 0009](../../../docs/decisions/0009-host-package-format.md).

</specifics>

<deferred>
## Deferred Ideas

- Confirm the exact owner-entitled image, source/provenance, supported encoding and content-specific input/result used to call a local session complete.
- In a separately approved consumer-proof scope, exercise the smallest candidate live-input update boundary and public raw-video sink through the installed package. Treat that interface as provisional test material, not a compatibility commitment; use the proof results before any stable contract decision.
- Implement the macOS host, select a concrete GUI language/framework shape, add platform packaging or dependencies, broaden to Windows/SDL3, or add hosted CI.
- Any repository/CI use or redistribution of third-party game or firmware payloads, hardware capture, physical qualification, release or publication.

</deferred>
