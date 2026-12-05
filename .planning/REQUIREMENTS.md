# Requirements: DuoSpool

## Milestone v1.4: Native macOS Local Play

**Status:** Planning. This scope follows an agent recommendation under the
owner's standing delegation. It is not a new owner decision, stable API/ABI
promise, compatibility claim, or release authorization.

**Goal:** A user can select one local HuCard image in a small native macOS
host, see the guest run, and control it with a keyboard, while repeatable
acceptance uses only the project-owned 0BSD fixture and the installed C
package.

### Native host and local content

- [ ] **HOST-02:** A separate native macOS host builds against and runs through
  the installed C package with source and build trees unavailable. It uses
  AppKit and Objective-C directly and adds no third-party UI or audio
  dependency.
- [ ] **FILE-01:** The host opens a native file-selection panel for one local
  HuCard image, reads it without modifying it, and starts a fresh machine from
  the selected bytes. Access is limited to the active session; the host stores
  no bookmark or persistent copy.
- [ ] **HOST-03:** Unsupported, malformed, or oversized content produces a
  bounded, visible refusal and leaves no partially initialized or stale guest
  running. The native event loop remains responsive while loading and running.

### Input, presentation, audio, and lifecycle

- [ ] **INPUT-03:** Keyboard controls map to the selected profile's logical
  buttons. Focus loss releases every held button through a zero input mask;
  the authored fixture distinguishes expected input, no input, wrong input,
  and focus-loss release through an independently authored guest result.
- [ ] **VIDEO-02:** The host validates complete raw-video records from the
  installed package and prepares a complete frame before presenting it. A
  truncated, malformed, or unsupported record is refused without drawing
  partial or out-of-bounds data. Raw guest output and host presentation remain
  separate observations.
- [ ] **AUD-04:** Audio passes through bounded host-owned storage to macOS audio
  output. The render callback consumes prepared samples without blocking,
  allocation, filesystem access, or emulator execution; underflow and overflow
  remain bounded and observable.
- [ ] **HOST-04:** Machine execution advances in bounded work while the native
  event loop continues to service input, redraw, reset, and quit. Reset starts
  from fresh machine state and clears stale queued host input, video, and audio.
- [ ] **HOST-05:** Quit and failed startup release host-owned machine, file,
  worker, view, and audio resources. Repeated launch, reset, and quit cycles do
  not reuse stale machine or host-output state.

### Evidence, rights, and local gate

- [ ] **EVID-03:** Automated macOS fixture checks cover file selection/loading,
  bounded guest progress, correct/no/wrong input and focus release, raw-video
  validation and presentation, bounded audio callback output, reset/quit, and
  malformed/unsupported content. Reports keep guest outcome, machine time,
  raw video/audio, and host presentation separate; screenshots, hashes, and
  emulator agreement alone are not correctness oracles.
- [ ] **RIGHTS-02:** Acceptance uses only the project-owned 0BSD fixture; source,
  generation recipe, identity, and terms stay recorded. No commercial image,
  firmware, system card, private save, credential, or unapproved third-party
  payload enters the repository, package, test report, or CI.
- [ ] **GATE-02:** `sh scripts/check` covers the repeatable host checks and
  negative controls, with focused inexpensive consistency checks before the
  full gate where they provide faster feedback. Record measured stage cost;
  add no dependency, recurring CI job, or hosted-CI claim without a measured
  distinct failure class and a verified suitable macOS runner.

## Evidence limits and owner gates

The fixture establishes repeatable behavior for the named software path only.
It does not establish broad game compatibility, hardware accuracy, physical
timing, analog video/audio, or behavior of an owner-selected commercial image.
The selected profile remains `pce-hucard-2btn@r1`; candidate input and video
semantics remain provisional. A matching hash establishes repeatability only.

Owner-game acceptance remains gated on the exact entitled image and its
provenance, declarations, named action, expected response, and machine-time
bound. Signing, notarization, packaging for distribution, publication, release,
external content use, and physical hardware capture or qualification are not
authorized by this milestone.

## Out of scope for v1.4

- Stable public API/ABI or compatibility policy, a general input-history
  contract, or changes to the selected hardware profile.
- Physical controller discovery, multitap, save states, pause policy beyond
  safe host lifecycle, or additional PC Engine hardware/content profiles.
- Owner-game acceptance, commercial ROMs, firmware/system cards, disc images,
  private saves, third-party fixtures without a separate rights decision, or
  redistribution of content.
- Signing, notarization, external publication, release, hardware capture, or
  hardware/analog qualification.
- A third-party UI/audio library, new dependency, or recurring CI job without
  measured evidence that it is needed and catches a distinct failure class.

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| HOST-02 | Phase 12 | Planned |
| FILE-01 | Phase 12 | Planned |
| HOST-03 | Phase 12 | Planned |
| INPUT-03 | Phase 12 | Planned |
| VIDEO-02 | Phase 12 | Planned |
| AUD-04 | Phase 12 | Planned |
| HOST-04 | Phase 12 | Planned |
| HOST-05 | Phase 12 | Planned |
| EVID-03 | Phase 12 | Planned |
| RIGHTS-02 | Phase 12 | Planned |
| GATE-02 | Phase 12 | Planned |

## Primary host references

- [Apple: NSOpenPanel](https://developer.apple.com/documentation/appkit/nsopenpanel?changes=_9)
- [Apple: Accessing files from the macOS App Sandbox](https://developer.apple.com/documentation/Security/accessing-files-from-the-macos-app-sandbox)
- [Apple: NSView drawing](https://developer.apple.com/documentation/appkit/nsview/draw%28_%3A%29?changes=latest_major)
- [Apple: AVAudioSourceNode render block](https://developer.apple.com/documentation/avfaudio/avaudiosourcenode/init%28renderblock%3A%29?changes=_3_1)

These platform references guide the host's file, drawing, and audio integration.
They are not PC Engine specifications or evidence for emulation behavior.
