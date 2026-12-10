# Phase 10: Owner-first Host Workflow Discovery - Research

**Researched:** 2026-12-04  
**Domain:** Desktop emulator host workflow, consumer boundary, and acceptance evidence  
**Confidence:** MEDIUM

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Host direction
- Recommend a native macOS desktop host first for the later interactive consumer, based on the existing arm64 macOS build and test evidence and the owner-selected Linux/macOS static package targets. The owner asked to follow this evidence-based recommendation. This approves the Phase 10 recommendation only; it does not authorize a frontend implementation, package change, API/ABI change, external publication, or hardware qualification.
- Treat AppKit for the window, file selection and event loop, and AVFAudio for device output as candidate system frameworks. Record their roles and current official documentation; leave language, internal adapter shapes, exact minimum macOS version and build packaging to the later implementation plan.
- Keep SDL3 as a documented portability alternative if the owner later prioritizes a shared Linux/macOS/Windows UI; do not add it as a dependency in this phase.

#### Local content path and handling
- For the play scenario, recommend that the owner select an image already on the local device and entitled for local use. The exact file, provenance, byte order, header state, and remaining open profile values are unresolved; no content source or rights beyond the owner's statement is inferred.
- The future host should use a fixed-size bounded read, report unsupported or ambiguous content clearly, and leave the source file untouched. It should not guess byte order, strip headers, pad or rewrite content. Keep any run artifacts local and user-removable; do not log the selected path or copy a game/firmware payload into the repository or CI.
- Use the project's authored diagnostic fixtures for unattended checks. They test narrow emulator behavior and do not substitute for the owner's selected play content. A hash identifies bytes; it does not grant permission, establish provenance, or prove correctness.

#### Core and host responsibilities
- The host owns file selection and bounded I/O, physical-device discovery and mapping to logical pad events, focus-loss input release, wall-clock pacing, pause/resume/reset/exit policy, frame assembly and presentation, audio conversion/resampling and device queues, and local evidence handling.
- The deterministic core owns admitted-content/profile validation, logical pad behavior at machine timestamps, machine time, CPU and device execution, and raw machine observations. Do not put filesystem access, physical-device discovery, UI, device output or host-clock scheduling into the core.
- The current public C API is provisional. Its pad input is a complete schedule of at most 1,024 timestamped events declared before the first run; it cannot feed new live events once execution starts. It exposes PSG and PCM sinks but no public raw-video sink. An installed-consumer proof cannot exercise both missing operations without a candidate interface. Its separately approved scope must therefore include the smallest explicitly provisional interface candidate needed for the proof; evidence can inform whether to retain or revise that candidate before any stable contract decision.

#### Existing consumer and evidence
- Use the headless runner as the bounded scripted reference: it accepts a content path, profile and explicit input schedule, runs to an absolute machine-time bound, and can write guest progress, machine time, raw DSVR video, PSG events and PCM artifacts. A normal observation-only run is not a guest pass.
- Use the installed C consumer as the package and public-boundary example: it loads a fixture, runs a bounded call and independently judges its DSV1 guest-progress block. It has no interactive event loop, submits no input, and cannot present raw video through the current public API.
- Keep acceptance dimensions separate. Guest progress needs a named content-specific response after an explicit input, confirmed by the owner for the selected image; automated fixtures use their independent DSV1 judge and correct/no-input/wrong-input controls. Machine-time claims use explicit bounds and documented or independently counted expectations. Raw video and audio claims use cited literal expectations or independently judged authored diagnostics. Host presentation is checked separately with known synthetic video and PCM inputs. Hashes establish repeatability only; emulator agreement is triage only.
- Do not describe a boot, title screen, screenshot, nonzero audio buffer, matching digest or emulator agreement as broad game compatibility or hardware accuracy. Hardware capture and physical qualification require a separate owner-authorized scope.

### the agent's Discretion
- In the downstream recommendation, propose a local macOS-native consumer with no third-party host runtime dependency and a bounded local image path. Keep the recommendation distinct from implementation approval.
- Leave the exact owner image and its content-specific success action unresolved where the phase criteria explicitly allow an unresolved source decision; state the owner confirmation needed before later consumer acceptance can be finalized.
- Prefer existing deterministic fixture, runner, package and gate paths. Do not add dependencies or recurring CI jobs without consumer evidence and a distinct failure class.

### Deferred Ideas (OUT OF SCOPE)
- Confirm the exact owner-entitled image, source/provenance, supported encoding and content-specific input/result used to call a local session complete.
- In a separately approved consumer-proof scope, exercise the smallest candidate live-input update boundary and public raw-video sink through the installed package. Treat that interface as provisional test material, not a compatibility commitment; use the proof results before any stable contract decision.
- Implement the macOS host, select a concrete GUI language/framework shape, add platform packaging or dependencies, broaden to Windows/SDL3, or add hosted CI.
- Any repository/CI use or redistribution of third-party game or firmware payloads, hardware capture, physical qualification, release or publication.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| WF-01 | “A maintainer can follow a documented start-to-finish scenario for owner-operated local play, from selecting a HuCard image through an observable guest result, including user actions and scenario assumptions.” [VERIFIED: .planning/REQUIREMENTS.md:19-21] | Use one scenario document with entry, success, refusal/cancel, and unresolved owner-content steps. |
| HOST-01 | “The discovery record recommends one target host with a rationale and maps content loading, input, video/audio output, and lifecycle responsibilities across host and core. Any host or platform decision that needs owner approval is called out without implementing it.” [VERIFIED: .planning/REQUIREMENTS.md:22-25] | AppKit and AVFAudio are the documented native direction; separate host and core ownership, then preserve implementation and platform gates. |
| CONSUMER-01 | “The scenario is mapped to the existing headless runner and installed C consumer, with concrete integration gaps and later consumer needs recorded. The public API remains provisional and unchanged in v1.2.” [VERIFIED: .planning/REQUIREMENTS.md:26-28] | Document current runner artifacts and installed-consumer fixture verdict, plus live-input and public-video gaps. |
| CONTENT-01 | “The owner-authorized content source and handling limits for the scenario are documented. Game and firmware payloads stay out of the repository and CI unless the required rights are explicitly established; a hash or public link is not treated as permission.” [VERIFIED: .planning/REQUIREMENTS.md:32-35] | Recommend a bounded local selection path, explicit content/profile declarations, refusal of ambiguous input, and no path/payload persistence. |
| EVID-01 | “The scenario has an acceptance and verification plan that distinguishes guest progress, machine time, raw video/audio, and host presentation, states the independent oracle for any correctness claim, and treats hashes or emulator agreement as repeatability/triage only.” [VERIFIED: .planning/REQUIREMENTS.md:36-39] | Provide an evidence matrix with a separate oracle and negative control for each observable. |
| HANDOFF-01 | “A downstream consumer recommendation records the user outcome, candidate host and content path, acceptance evidence, automated checks, dependencies, major failure cases, cost considerations, and owner gates. It is direction-setting input; no downstream consumer is implemented in v1.2.” [VERIFIED: .planning/REQUIREMENTS.md:40-44] | Keep all handoff decisions in a single discovery artifact and make platform/API/content gates explicit. |
</phase_requirements>

## Summary

**Primary recommendation:** produce one phase discovery document for an owner-operated HuCard play scenario and recommend a native macOS desktop consumer using AppKit for the window, event handling, and file selection, with AVFAudio for host audio output. This is the owner-approved Phase 10 direction only; the owner has not approved a host implementation, package change, minimum macOS version, API/ABI change, or publication. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:24-27]

The native direction fits the already selected Linux/macOS static package targets and repeated local arm64 macOS gate evidence. That evidence proves the existing C package and gate on macOS; it does not prove a desktop UI, audio-device workflow, or macOS application package. Keep SDL3 as a bounded future portability option if multi-platform UI becomes a goal. [VERIFIED: docs/decisions/0009-host-package-format.md:29-38; .planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md:69-79] [CITED: developer.apple.com/documentation/appkit/nsapplication; developer.apple.com/documentation/appkit/nsopenpanel; developer.apple.com/documentation/avfaudio/avaudioengine]

The owner-approved scenario is to select a local HuCard image the owner is entitled to use, but the actual image, provenance, byte order, copier-header state, and content-specific guest response remain unresolved. The profile lists the content declaration fields and other binding fields as open, with proposals but no selected default; a name, extension, or hash cannot resolve them. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32; profiles/pce-hucard-2btn/r1.toml:51-96]

The headless runner is the scripted evidence reference. The installed consumer is the package boundary example and independently judges an authored DSV1 guest-progress block. An interactive consumer cannot be honestly scoped until an installed-consumer proof evaluates candidate input-update and public raw-video surfaces; today's public input is predeclared and the public sinks expose PSG and PCM only. Because no current API exposes the two missing operations, the separately approved proof scope must include the smallest explicitly provisional interface candidate, without freezing compatibility. [VERIFIED: src/runner/main.c:44-52, 779-833, 923-969; consumer/main.c:4-20, 106-125, 381-449; include/duospool/duospool.h:70-83, 165-183]

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Pick and read the local image | Desktop Host / Client | OS file services | The host owns file selection and bounded I/O; the core receives declared bytes and does not open files. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37; src/core/boot.c:4-10] |
| Content/profile validation and refusal | Deterministic Core | Desktop Host | The host supplies bytes and explicit declarations; core boot checks profile bindings and refuses undeclared, mismatched, unsupported, empty, short, oversized, or invalid input. [VERIFIED: include/duospool/duospool.h:96-116; src/core/boot.c:177-248; src/core/refusals.def:9-29] |
| Physical controls, focus loss, logical input | Desktop Host / Client | Core input and machine-time execution | Host discovers and maps physical controls and releases them on focus loss; the core consumes logical pad levels at machine timestamps. The public interface currently requires a complete schedule before the first step. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37; include/duospool/duospool.h:125-130, 174-176] |
| Pacing and bounded machine execution | Desktop Host / Client | Deterministic Core | The host uses wall time for interactive pacing; each core run advances to an absolute machine-time bound and can finish the current instruction past it. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37; include/duospool/duospool.h:146-163] |
| Raw video and frame presentation | Core observation boundary, then Desktop Host | Runner today; public API later | The runner drains the private raw-video sink and writes DSVR; the public header has no video sink. Frame assembly, scaling/color conversion, window drawing, and presentation remain host responsibilities. [VERIFIED: src/runner/duospool_run.h:4, 96-99; src/runner/artifact.c:24-25; include/duospool/duospool.h:70-83, 165-183; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37] |
| Raw audio and device playback | Core observation boundary, then Desktop Host | AVFAudio | The public API offers PSG/PCM records; conversion, resampling, queueing, and audio-device lifecycle belong to the host. AVAudioEngine connects audio nodes to an output node/device. [VERIFIED: include/duospool/duospool.h:70-83; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37] [CITED: developer.apple.com/documentation/avfaudio/avaudioengine; developer.apple.com/documentation/avfaudio/avaudioengine/outputnode] |
| Pause/resume/reset/exit and evidence storage | Desktop Host / Client | Core lifecycle calls, where exposed | The host owns interaction and artifact policy. The current function list has no public pause, reset, unload, or live-input update function, so each is a consumer-proof issue rather than an assumed current capability. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37; include/duospool/duospool.h:165-183] |

## Standard Stack

### Core

| Framework / component | Version | Purpose | Why standard |
|-----------------------|---------|---------|--------------|
| AppKit, especially NSOpenPanel | macOS SDK; deployment minimum not selected | Native window/event loop and local file selection | NSApplication owns the app event loop and event dispatch; NSOpenPanel selects a file and exposes selected URLs. Apple documents sandbox integration for selected files on macOS 10.15 and later; this is not a decision about the future app's minimum OS. [CITED: developer.apple.com/documentation/appkit/nsapplication; developer.apple.com/documentation/appkit/nsopenpanel] |
| AVFAudio, especially AVAudioEngine | macOS SDK; deployment minimum not selected | Host-side device playback and audio graph lifecycle | AVAudioEngine manages connected audio nodes and performs real-time output through an output node; its start can fail and its stop releases prepared resources. [CITED: developer.apple.com/documentation/avfaudio/avaudioengine; developer.apple.com/documentation/avfaudio/avaudioengine/outputnode; developer.apple.com/documentation/avfaudio/avaudioengine/stop%28%29] |
| Existing runner and installed C package | Repository-owned; no new version | Scripted reference and package-boundary proof | The runner supports bounded script-based runs and raw artifacts; the independent consumer builds against the installed header/archive. Keep these as references rather than routing a production host through runner internals. [VERIFIED: src/runner/main.c:44-52, 779-833; consumer/main.c:4-20; CMakeLists.txt:98-104] |

### Supporting

| Component | Version | Purpose | When to use |
|-----------|---------|---------|-------------|
| SDL3 | No dependency/version selected | Bounded portability alternative across multiple desktop platforms | Consider only if a later owner-approved outcome prioritizes a shared Linux/macOS/Windows UI. Official docs describe event polling, audio streams/conversion, windows, and open-file dialogs; they also note platform feature variance and that not all listed platforms are tested. [CITED: wiki.libsdl.org/SDL3/README-platforms; wiki.libsdl.org/SDL3/SDL_PollEvent; wiki.libsdl.org/SDL3/CategoryAudio; wiki.libsdl.org/SDL3/SDL_ShowOpenFileDialog] |

### Alternatives Considered

| Instead of | Could use | Tradeoff |
|------------|-----------|----------|
| AppKit + AVFAudio for the first host | SDL3 | SDL3 could reuse one event/audio/file-dialog layer across more platforms, but it adds a dependency and its file dialog is asynchronous with callback threading and per-platform option differences. Existing DuoSpool package targets do not include Windows, so the portability benefit is not needed for this owner-first macOS scope. Keep this option documented; do not add or install it in Phase 10. [CITED: wiki.libsdl.org/SDL3/SDL_ShowOpenFileDialog; wiki.libsdl.org/SDL3/README-platforms] [VERIFIED: docs/decisions/0009-host-package-format.md:31-38] |

**Installation:** None for this documentation-only phase. AppKit and AVFAudio are candidate Apple system frameworks; no third-party package is recommended for installation. SDL3 is not selected. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:24-27, 45-48]

## Project Constraints (from AGENTS.md)

- Treat the project seed as direction and research input, not a frozen specification; label owner decisions, source-backed facts, code observations, historical reports, proposals, and unknowns distinctly. Use current PC Engine/TG-16 sources at material hardware decisions; sibling projects are engineering evidence only, not hardware facts or workflow authority, and do not rely on another private workspace for project context. [VERIFIED: AGENTS.md:19-21, 61-64]
- Keep the core independent of filesystems, host clocks, physical-device discovery, UI, windowing, and device output; do not freeze public API/ABI or assume LibFuturo before a real consumer proof. [VERIFIED: AGENTS.md:30-32]
- Keep dependencies few and justified; record provenance and maintenance cost for any copied helper. [VERIFIED: AGENTS.md:33-35]
- Use deterministic scripts and fresh machine state; observe guest progress, machine time, raw video, raw audio, and host presentation separately. A hash is repeatability evidence unless tied to an independent oracle. [VERIFIED: AGENTS.md:49-52]
- Treat game images, firmware, system cards, disc images, saves, and archive parsing as security/rights boundaries. Do not commit commercial ROMs, firmware bytes, private saves, or credentials; a hash does not grant redistribution rights. [VERIFIED: AGENTS.md:53-56]
- Do not promote a test card, vector, boot, title screen, or emulator-to-emulator agreement into a broad gameplay-compatibility or hardware-accuracy claim. Use current PC Engine/TG-16 sources when hardware facts could change the decision. [VERIFIED: AGENTS.md:57-64]
- The local full verification command is `sh scripts/check`; it must be green before any commit. The command's narrowing flags do not replace a full run before commit. [VERIFIED: AGENTS.md:66-71]
- Keep routine reversible workflow work autonomous, but preserve owner gates for direction, rights, material risk/cost, hardware capture, publication, and irreversible actions. Do not convert an agent recommendation into an owner decision. [VERIFIED: AGENTS.md:45-48, 96-114]
- Prefer useful automated checks and distinct CI failure classes; do not add broad/noisy/expensive checks without evidence. Inspect measured CI costs after runs. [VERIFIED: AGENTS.md:36-44, 147-157]
- Keep phase verification automated where it yields useful feedback, avoid human UAT for machine-observable behavior, and record any owner-only judgment separately. Do not add a recurring CI job unless it covers a distinct recurring failure class at reasonable cost. [VERIFIED: AGENTS.md:36-39, 143-155]

## Architecture Patterns

### System Architecture Diagram

Proposed later consumer flow; the dotted runner path is the current scripted reference, not a host API:

```mermaid
flowchart TD
    Owner[Owner selects entitled local HuCard image] --> Panel[AppKit NSOpenPanel]
    Panel -->|cancel| Stop[No image loaded; no session starts]
    Panel -->|selected URL| Read[Host performs bounded read]
    Read -->|unreadable, oversized, or ambiguous| Refuse[Report refusal; source remains unchanged]
    Read --> Declare[Host provides explicit profile and content declarations]
    Declare --> Proof[Approved proof scope includes a minimal provisional input and video interface]
    Proof --> Core[Deterministic core validates and runs to machine-time bounds]
    Controls[Physical controls and focus changes] --> Map[Host maps controls; releases held input on focus loss]
    Map --> Proof
    Core --> Raw[Raw progress, machine time, video/audio observations]
    Raw -->|raw video access must first be proven publicly| Frame[Host assembles and presents frame]
    Raw -->|PCM conversion and queueing are host work| Audio[AVFAudio output]
    Frame --> Display[macOS window/display]
    Audio --> Speaker[Selected system audio device]
    Core -. scripted fixtures .-> Runner[Existing headless runner]
    Runner --> Artifacts[Separate progress, time, DSVR, DSPE, DSPA artifacts]
```

The dotted runner line is supported now; the interactive line remains a proposal until an installed consumer proves live input and public raw-video access. The current C run is synchronous and bounded, and each machine is single-thread-at-a-time; keep a future UI event loop responsive and verify any worker/pacing design as a host/core seam. [VERIFIED: include/duospool/duospool.h:15-17, 146-177; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-42]

### Recommended Project Structure

Keep the Phase 10 artifact under the current phase directory; do not add application source, package files, public API changes, or an owner decision record:

```text
.planning/phases/10-owner-first-host-workflow-discovery/
├── 10-RESEARCH.md
├── 10-WORKFLOW-DISCOVERY.md   # proposed single scenario/handoff record
├── 10-PLAN.md                # GSD plan
└── 10-VERIFICATION.md        # GSD verification report
```

Use `docs/decisions/0009-host-package-format.md` only as a pattern for explicitly labeling an owner-recorded decision; the macOS-native direction is an accepted recommendation for Phase 10, not approval to implement or publish a desktop app. Use `09-GATE-EVIDENCE.md` and `docs/claim-inventory/pce-hucard-2btn-r1.md` as patterns for bounded evidence and unresolved-claim reporting. [VERIFIED: docs/decisions/0009-host-package-format.md:1-7, 29-44; .planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md:67-87; docs/claim-inventory/pce-hucard-2btn-r1.md:1-18]

### Pattern 1: One Scenario Record with Separate Evidence Columns

**What:** Keep one durable document that starts with user outcome and actions, then maps host/core responsibilities, current runner/consumer coverage, evidence criteria, refusal/lifecycle cases, and owner gates. Mark owner statements, repository observations, official-source facts, recommendations, and unresolved values separately. [PROPOSED, grounded in .planning/REQUIREMENTS.md:19-44 and AGENTS.md:19-21]

**When to use:** The phase selects a workflow and hands off a recommendation without implementing the UI or stabilizing an API. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:7-17]

**Document outline:**

1. User outcome and start-to-finish steps, including cancellation and failure branches.
2. Local content handling and unresolved profile declarations.
3. Host/core responsibility table and current consumer map.
4. Separate acceptance rows for guest response, machine time, raw video, raw audio, host presentation, and lifecycle/refusal handling.
5. Automated checks, dependency/cost notes, and owner gates before later implementation.

### Anti-Patterns to Avoid

- **Treat package support as GUI support:** Existing macOS package evidence does not exercise an AppKit window, NSOpenPanel flow, focus handling, audio device, or app packaging. Keep the native host as a later proof target. [VERIFIED: docs/decisions/0009-host-package-format.md:31-38; .planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md:69-79]
- **Infer content metadata:** The profile's proposals remain open. The source explicitly says `content_byte_order` has `status = "open"`, `proposal = "pce"`, `allowed = ["pce", "tg16"]`, and `content_copier_header` has `status = "open"`, `proposal = "refuse"`, `allowed = ["refuse", "declared-512"]`; quote is verbatim. [VERIFIED: profiles/pce-hucard-2btn/r1.toml:79-91]
- **Confuse predeclared input with live input:** The header says “declare the whole input schedule before the first run: at most 1024 events, once, never after the machine has taken a step”; a keyboard event after execution starts cannot enter through that call. [VERIFIED: include/duospool/duospool.h:174-175]
- **Present a repeatability digest as correctness:** The header describes the digest as “E0 repeatability evidence only”; correctness needs an independently judged fixture or cited expectation, and hardware qualification remains a separate owner gate. [VERIFIED: include/duospool/duospool.h:180-181; docs/decisions/0008-evidence-tier-policy.md:28-42]
- **Treat private runner output as a public contract:** The runner's private DSVR writer does not give an installed application public video access; exercise a minimal provisional candidate surface through an installed consumer before any stable contract or compatibility decision. [VERIFIED: src/runner/duospool_run.h:4, 96-99; include/duospool/duospool.h:165-183]
- **Block the platform event loop with unbounded work:** AppKit's `NSApplication` manages the main event loop; the core run is synchronous and can finish an in-flight instruction beyond its requested machine-time bound. Keep real-time scheduling and responsiveness host-owned and verify the chosen division. [CITED: developer.apple.com/documentation/appkit/nsapplication] [VERIFIED: include/duospool/duospool.h:146-163]
- **Assume a file dialog proves rights or safe content:** Selection supplies a URL; it does not establish owner rights, byte order, header state, or parser safety. Keep bounded reads and explicit refusals. [CITED: developer.apple.com/documentation/appkit/nsopenpanel] [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32; src/core/boot.c:177-248]

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Native local file selection | A custom path browser or extension-only acceptance | AppKit `NSOpenPanel` | Apple provides the native file-selection panel and selected URLs; a suffix cannot declare byte order/header or prove permission. [CITED: developer.apple.com/documentation/appkit/nsopenpanel] [VERIFIED: include/duospool/duospool.h:96-100] |
| Audio device routing | A device-discovery/output subsystem inside the emulator core | AVFAudio host adapter | AVAudioEngine and its output node are system audio graph/device mechanisms; conversion, resampling and device queues are host responsibilities. [CITED: developer.apple.com/documentation/avfaudio/avaudioengine; developer.apple.com/documentation/avfaudio/avaudioengine/outputnode] [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37] |
| Core verification verdict | A host-side guess from a screenshot or nonzero buffer | Existing authored fixtures, headless runner and independent DSV1 judge | The runner/consumer paths retain separate guest, time and raw-output observations; they are narrow evidence, not broad compatibility proof. [VERIFIED: src/runner/main.c:923-969; consumer/main.c:4-8, 106-125; AGENTS.md:57-59] |
| New interactive contract | A speculative input/video API in Phase 10 | A later approved installed-consumer proof with an explicitly provisional interface candidate | The current API cannot exercise post-step input or public raw video; the proof must test a candidate surface without freezing its compatibility. [VERIFIED: include/duospool/duospool.h:6-10, 165-183; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-42] |

**Key insight:** The project already has a strong deterministic machine and scripted artifact path, but an interactive host is a separate consumer with real-time event, display, and device needs. Keep each observation and its oracle separate; the separately approved installed-consumer proof must include the minimal provisional input/video surface needed to exercise that boundary, then use evidence before any stable contract or compatibility decision. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-42; consumer/main.c:4-8]

## Common Pitfalls

### Pitfall 1: Accepting an Open Profile Proposal as a Default

**What goes wrong:** The host silently assumes one byte order, header policy, or unresolved profile binding based on the filename or apparent image shape.  
**Why it happens:** The r1 profile stores proposals for open fields and the consumer's fixture-specific binding literals are not a user-image declaration.  
**How to avoid:** Keep a workflow branch for unknown/ambiguous declarations and typed refusal; obtain owner confirmation of the actual image and required bindings before later consumer acceptance.  
**Warning signs:** Host logic strips 512 bytes, pads/reorders data, guesses format from extension/hash, or makes a proposed binding invisible. [VERIFIED: profiles/pce-hucard-2btn/r1.toml:51-96; consumer/main.c:22, 55-58; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32]

### Pitfall 2: Treating the Scripted Runner as an Interactive Host

**What goes wrong:** The plan assumes a running emulator can accept a newly pressed key through today's API or assumes the public consumer can draw the runner's raw video.  
**Why it happens:** The runner executes private core sinks and reads `.dsin` before running; the public API's input call accepts a whole pre-run schedule and does not expose video.  
**How to avoid:** Record the gaps explicitly. In a separately approved proof scope, exercise the smallest explicitly provisional input/video interface candidate with an installed consumer, then use the result before any stable API decision.
**Warning signs:** Any frontend plan calls a private core sink, buffers a fixed future input schedule as “live”, or uses runner file formats as a public ABI. [VERIFIED: src/runner/main.c:779-833; src/runner/duospool_run.h:4, 96-99; include/duospool/duospool.h:165-183]

### Pitfall 3: Blending Machine Evidence with Host Presentation

**What goes wrong:** A visually plausible frame or audible device output is used as proof of raw machine behavior.  
**Why it happens:** Host scaling/color conversion and audio resampling/device queues alter presentation after core observations.  
**How to avoid:** Use fixture literal expectations or independent judgments for raw outputs; separately test host presentation using known synthetic video/PCM; label each claim's oracle and tier.  
**Warning signs:** A screenshot, audio playback, or same-core hash is the only acceptance criterion. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:39-43; docs/decisions/0008-evidence-tier-policy.md:28-42]

### Pitfall 4: Letting UI or Device Lifecycle Leak into the Core

**What goes wrong:** Device callbacks, host clock pacing, or presentation logic become machine behavior or make the event loop unresponsive.  
**Why it happens:** The existing C run is a synchronous bounded operation, while AppKit owns event dispatch and AVFAudio has its own output lifecycle.  
**How to avoid:** Keep wall time, physical input, input release on focus loss, pause/reset/exit, frame assembly, audio adaptation, and queues in the host. Test run/refusal/lifecycle seams without claiming a hardware timing oracle.  
**Warning signs:** Core reads a host clock or file, host events determine undocumented machine-time stamps, or audio startup failure is reported as a guest failure. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-37] [CITED: developer.apple.com/documentation/appkit/nsapplication; developer.apple.com/documentation/avfaudio/avaudioengine]

### Pitfall 5: Treating a Local File as a Rights Decision

**What goes wrong:** A file picker selection or content hash gets rewritten as proof of entitlement, provenance, or redistribution permission.  
**Why it happens:** The system picker controls path selection, not the owner's rights basis.  
**How to avoid:** State that the owner is entitled to local use, leave the exact image/provenance unresolved, keep artifacts local, and keep game/firmware payloads out of the repository and CI without explicit rights.  
**Warning signs:** A public link or digest appears as the license/permission field, or the app logs/copies a selected payload. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32; AGENTS.md:53-56] [CITED: developer.apple.com/documentation/appkit/nsopenpanel]

## Code Examples

No host implementation snippet is recommended in this phase: the approved context leaves the GUI language, adapter shape, deployment minimum, and packaging open. Anchor the plan to the AppKit/AVFAudio official API pages and to the existing C header and runner contracts, but defer runnable host code until a later consumer scope. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:24-27, 85-91]

## State of the Art

| Old approach | Current approach | When changed | Impact |
|--------------|------------------|--------------|--------|
| Treat one desktop library as the default before selecting the user outcome | Recommend AppKit/AVFAudio for the accepted macOS-first outcome; retain SDL3 only as a later portability alternative | Phase 10 discussion, 2026-12-04 | Avoid an unneeded third-party host runtime now; platform implementation and packaging remain future owner gates. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:24-27, 45-48] |
| Treat ASVS 4.x category numbers as current | Use ASVS 5.0.0 labels: V2 Validation and Business Logic, V5 File Handling, V6 Authentication, V7 Session Management, V8 Authorization | ASVS 5.0.0 release, 2025-05-30 | Use V5 File Handling and V2 Validation as relevant desktop-file-input lenses; don't copy the older template's number-to-name mapping. [CITED: asvs.owasp.org; github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] |

**Deprecated/outdated:** SDL2 audio callback assumptions are not suitable if SDL3 is reconsidered; SDL3 centers audio on `SDL_AudioStream` and explicitly changed its audio interface. This is only a bounded alternative detail, not a reason to add SDL3 in Phase 10. [CITED: wiki.libsdl.org/SDL3/README-migration; wiki.libsdl.org/SDL3/CategoryAudio]

## Common Acceptance and Evidence Plan

| Dimension | Phase 10 documentation should define | Oracle / control | Current seam and limit |
|-----------|--------------------------------------|-----------------|------------------------|
| Guest progress | Owner-confirmed, content-specific observable after an explicit action; if no image/action is yet confirmed, record it as unresolved rather than passing a session. | For unattended checks, the independent DSV1 judge on authored fixtures plus correct/no-input/wrong-input controls. Later owner-image acceptance requires owner confirmation of expected guest response. | Installed consumer reads/judges DSV1 from work RAM; it does not demonstrate a commercial or owner image. A runner observation-only run is not a guest pass. [VERIFIED: consumer/main.c:4-8, 106-125; src/runner/main.c:934-940; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:39-42] |
| Machine time | Explicit absolute bounds, observed final machine time, and overshoot behavior. | A documented or independently counted expectation for the named fixture/profile; separate host wall-time pacing from machine clocks. | Public run request is bounded in machine master clocks, and a whole instruction may finish past the bound. [VERIFIED: include/duospool/duospool.h:146-163] |
| Raw video | DSVR/raw record observation before host assembly, scaling, or conversion. | Cited literal expectations or independently judged authored diagnostic; digest equality is repeatability only. | Runner writes private DSVR artifacts; no public raw-video sink exists in the current API. [VERIFIED: src/runner/artifact.c:24-25, 150-157; include/duospool/duospool.h:70-83, 165-183] |
| Raw audio | PSG events and PCM records before host resampling/device playback. | Cited literals or independently judged authored diagnostic. | Public API sink declarations are verbatim `DUOSPOOL_SINK_PSG 1u` and `DUOSPOOL_SINK_PCM 2u`; they do not assert device-output quality. [VERIFIED: include/duospool/duospool.h:70-83] |
| Host presentation | Frame assembly and conversion using fixed synthetic raw-video samples; audio conversion/output using known synthetic PCM input. | Exact expected pixels/samples or a deterministic adapter-level assertion, kept separate from game correctness. | This is a future host/core seam and is not tested by current package evidence. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:39-42] |
| Refusal and lifecycle | Cancel picker, unreadable file, oversized/unsupported file, undeclared or conflicting content values, engine/device start failure, focus loss, pause/resume/reset/exit, and artifact cleanup behavior. | Negative fixtures and API refusal controls where machine behavior is involved; platform seam tests for host-only behavior. | Current source has typed load/input/run refusals; AppKit and AVFAudio provide platform mechanisms but do not settle product lifecycle policy. [VERIFIED: src/core/refusals.def:9-29; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-43] [CITED: developer.apple.com/documentation/appkit/nsopenpanel; developer.apple.com/documentation/avfaudio/avaudioengine] |

Treat hash matches as E0 repeatability and emulator agreement as triage. The owner-approved evidence policy requires a cited E1, independently judged E2, or owner-gated hardware E3 for a supported correctness claim; E0/E4 alone cannot support it. [VERIFIED: docs/decisions/0008-evidence-tier-policy.md:28-42]

## Validation Architecture

Nyquist validation is enabled in `.planning/config.json`; this phase is documentation-only, so do not add a test framework or code tests to satisfy the document requirements. [VERIFIED: .planning/config.json:19-25]

### Test Framework

| Property | Value |
|----------|-------|
| Framework | None needed for a documentation-only deliverable. |
| Config file | Existing `.planning/config.json`; existing static policy checker is `scripts/docs-check`. [VERIFIED: scripts/docs-check:62-80] |
| Quick run command | `sh scripts/docs-check` checks the existing README/gate documentation contract; it does not assert this new workflow document's content. [VERIFIED: scripts/docs-check:74-96] |
| Full suite command | `sh scripts/check` before any commit, as required by project instructions. No commit is in scope for this research task. [VERIFIED: AGENTS.md:66-71] |

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| WF-01 | Start-to-finish owner local-play scenario with observable result | Artifact contract / goal-backward verification | GSD verifier checks the discovery document against the requirement; no new command. | No; proposed `10-WORKFLOW-DISCOVERY.md` |
| HOST-01 | One host recommendation and host/core map | Artifact contract / goal-backward verification | Same | No; proposed |
| CONSUMER-01 | Runner and installed consumer mapped with concrete gaps | Artifact contract / source-linked review | Same | No; proposed |
| CONTENT-01 | Source and handling limits, payload rights boundary | Artifact contract / security review | Same | No; proposed |
| EVID-01 | Separate observables and independent oracles | Artifact contract / evidence review | Same | No; proposed |
| HANDOFF-01 | Downstream outcome, acceptance, cost, failures, and owner gates | Artifact contract / goal-backward verification | Same | No; proposed |

### Sampling Rate

- **Per task commit:** Not applicable; Phase 10 creates a document and no task commit is authorized here.
- **Per wave merge:** Not applicable to a single documentation artifact.
- **Phase gate:** Verify the document against all six requirements; if the phase later commits changes, run the full `sh scripts/check` gate before commit. [VERIFIED: AGENTS.md:66-71]

### Wave 0 Gaps

- None for a documentation-only phase. Do not install a framework or add a bespoke docs checker unless the plan identifies a distinct recurring failure that the existing GSD verification cannot catch.

## Security Domain

ASVS is a web-application verification standard, so use it here as a security lens for local untrusted-file handling, not as a compliance claim. Its 5.0.0 category numbering differs from the older template labels: current V5 is File Handling, V6 Authentication, V7 Session Management, and V8 Authorization. [CITED: asvs.owasp.org; github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml]

### Applicable ASVS Categories

| Current ASVS 5.0.0 category | Applies | Standard control for later host |
|-----------------------------|---------|--------------------------------|
| V2 Validation and Business Logic | Yes | Positively validate declared profile/content values and their combinations; reject unsupported/ambiguous values instead of guessing. [CITED: github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] |
| V5 File Handling | Yes | Define supported local file bounds and refuse sizes the host/core cannot safely process; no archive extraction is in scope. [CITED: github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] [VERIFIED: src/core/boot.c:234-248] |
| V6 Authentication | No | The selected scope is a local desktop workflow with no application accounts or authentication service. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:7-17] [CITED: github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] |
| V7 Session Management | No | The workflow has a local emulator session but no web session token or account lifecycle. Do not transfer web-session controls without a new network/account requirement. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:7-17] [CITED: github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] |
| V8 Authorization | No | No multi-user roles or service authorization are in scope; the OS mediates access to a selected local file. Content rights remain an owner decision, not an app authorization token. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32] [CITED: github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] |
| V12 Secure Communication | No | No network service or remote content path is included in this phase. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:7-17] [CITED: github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml] |

### Known Threat Patterns for a Local macOS Host

| Pattern | STRIDE | Standard mitigation |
|---------|--------|---------------------|
| Oversized or malformed local image causing memory/CPU exhaustion | Denial of Service | Bounded read and fixed cap before core boot; typed refusal and no unbounded allocation proportional to file size. [VERIFIED: consumer/main.c:42-43, 335-359; src/core/boot.c:234-248] |
| Ambiguous byte order/header/profile declaration changing machine behavior | Tampering / Elevation of Privilege | Require explicit declarations and profile bindings; refuse unsupported and mismatched declarations. [VERIFIED: include/duospool/duospool.h:96-100; src/core/boot.c:177-215] |
| Local path or payload copied into logs/artifacts/repository | Information Disclosure / Rights | Do not print the path or copy payloads; keep artifacts local/user-removable and separate provenance/permission from content hashes. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32; consumer/main.c:18-20] |
| Focus loss leaves logical controls pressed | Denial of Service / Tampering | Host releases held logical inputs on focus loss and tests the physical-to-logical mapping seam. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-36] |
| Audio engine or selected device unavailable | Denial of Service | Treat audio-start failure as a host/device failure, stop or report according to the documented lifecycle policy; AVAudioEngine start reports errors and output availability can be checked. [CITED: developer.apple.com/documentation/avfaudio/avaudioengine; developer.apple.com/documentation/avfaudio/avaudioengine/outputnode] |

## Environment Availability

Skipped: Phase 10 execution is documentation-only and requires no external runtime, package, service, or device. Apple framework availability matters only during a separately scoped host implementation.

## Recommended Execution Shape

1. Create one `10-WORKFLOW-DISCOVERY.md` with the six requirement-aligned sections and a concise scenario, responsibility map, consumer-gap table, separate evidence matrix, failure/lifecycle cases, cost notes, and owner gates.
2. Use current official AppKit/NSOpenPanel and AVFAudio references; include SDL3 only as the explicitly bounded portability alternative.
3. Link exact repository sources for the runner/API/profile/package evidence. Quote unresolved profile values as proposals, not defaults; keep the exact game image and response action open.
4. Use automated GSD goal-backward verification for the document and the existing docs checker only for its current README contract. Do not add host code, a dependency, package/CI changes, or a new API decision. Run the project full gate before any future commit, then keep the GSD verification artifact.

Estimated work is one discovery document plus its regular phase verification record. No external package, new CI job, GUI build, or test framework is needed in this phase; future macOS host builds and GUI/device tests require a separate approved consumer scope. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:7-17, 85-91; AGENTS.md:36-44, 66-71]

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| | None. Recommendations are labeled as proposals; unresolved image, API, deployment, and packaging decisions remain explicit. | — | — |

## Open Questions (RESOLVED)

The research questions are resolved for this discovery phase by explicitly deferring details that belong to a later consumer scope. They remain prerequisites or decisions for that future work; deferral here does not resolve owner authority or select implementation details.

1. **Which exact owner-entitled image and observable guest response complete the later local-play scenario?**
   - RESOLVED: defer exact selection and acceptance to the later consumer setup; do not treat the scenario as passed before owner confirmation.
   - What we know: local play is the approved scenario, and authored fixtures can supply unattended diagnostics.
   - What's unclear: exact image, source/provenance, supported encoding, content-specific input, and expected guest result.
   - Recommendation: leave unresolved in Phase 10; owner confirms before a later host consumer's game-specific acceptance is finalized. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:29-32, 45-48]
2. **What exact macOS deployment target, language, and app packaging does a host implementation need?**
   - RESOLVED: defer those implementation choices to the later consumer plan; the Phase 10 recommendation does not select them.
   - What we know: native macOS is the accepted recommendation for this phase and current package evidence exists.
   - What's unclear: minimum OS, internal adapter shape, language, app package and any publication details.
   - Recommendation: defer to the later consumer plan and its owner gates; Apple API pages do not select these project values. [VERIFIED: .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:24-27, 85-91]
3. **How will an installed consumer support live logical input and raw-video observation?**
   - RESOLVED: require an installed-consumer proof before any stable API decision. The proof must include the smallest candidate interface needed to expose post-step input and public raw video because today's API exposes neither; keep that candidate explicitly provisional.
   - What we know: today's public input schedule must be declared before run; the API declares PSG/PCM sinks; runner-only raw video exists.
   - What's unclear: the minimum API changes and buffering/presentation contract a real host proves necessary.
   - Recommendation: in a separately approved scope, use a focused installed-consumer proof to exercise a minimal provisional interface candidate; use its results before deciding whether to retain or revise a stable public contract, and preserve the provisional 0.x posture. [VERIFIED: include/duospool/duospool.h:6-10, 70-83, 165-183; .planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md:34-42, 85-91]

## Sources

### Primary (official docs; MEDIUM confidence via web search)

- [Apple AppKit: NSApplication](https://developer.apple.com/documentation/appkit/nsapplication) — app event loop and event dispatch.
- [Apple AppKit: NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel) — native file selection, selected URLs, and sandbox file access notes.
- [Apple AVFAudio: AVAudioEngine](https://developer.apple.com/documentation/avfaudio/avaudioengine), [outputNode](https://developer.apple.com/documentation/avfaudio/avaudioengine/outputnode), and [stop](https://developer.apple.com/documentation/avfaudio/avaudioengine/stop%28%29) — device output graph and lifecycle.
- [SDL3 platform support](https://wiki.libsdl.org/SDL3/README-platforms), [event polling](https://wiki.libsdl.org/SDL3/SDL_PollEvent), [audio streams](https://wiki.libsdl.org/SDL3/CategoryAudio), and [open file dialog](https://wiki.libsdl.org/SDL3/SDL_ShowOpenFileDialog) — bounded portability comparison.
- [OWASP ASVS](https://asvs.owasp.org/) and [ASVS 5.0.0 source](https://github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml) — current release and category mapping; standard scope is web apps/services, used here only as a threat-control lens.

### Repository sources read (direct code/document observations)

- Phase decisions and scope: `.planning/phases/10-owner-first-host-workflow-discovery/10-CONTEXT.md`, `.planning/REQUIREMENTS.md`, `.planning/ROADMAP.md`, `.planning/STATE.md`.
- API contract and implementation: `include/duospool/duospool.h`, `src/api/duospool.c`, `src/core/boot.c`, `src/core/refusals.def`.
- Runner/consumer/evidence artifacts: `src/runner/main.c`, `src/runner/duospool_run.h`, `src/runner/artifact.c`, `consumer/main.c`, `scripts/consumer-proof`, `docs/claim-inventory/pce-hucard-2btn-r1.md`.
- Profile/package/CI: `profiles/pce-hucard-2btn/r1.toml`, `docs/decisions/0003-api-abi.md`, `docs/decisions/0008-evidence-tier-policy.md`, `docs/decisions/0009-host-package-format.md`, `CMakeLists.txt`, `.github/workflows/gate.yml`, `docs/ci-timings.md`.
- Closest phase-document patterns: `.planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md`, `09-PATTERNS.md`, and `09-VERIFICATION.md`; project constraints: `AGENTS.md`.

## Metadata

**Confidence breakdown:**
- Standard stack: MEDIUM — official Apple docs confirm framework roles, but no deployment target, language, adapter design, or application build has been chosen.
- Architecture: MEDIUM — repository code and phase decisions were read directly; interactive operation is still a future consumer proof.
- Pitfalls/evidence: MEDIUM — existing runner/API behavior is source-backed, while the specific owner's image and guest response remain unresolved.

**Research date:** 2026-12-04  
**Valid until:** 2027-01-03 for repository decisions; recheck Apple/SDL/OWASP documentation before a later implementation plan.
