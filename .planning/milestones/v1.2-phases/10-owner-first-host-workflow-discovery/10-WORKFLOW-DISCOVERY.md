# Owner-operated local HuCard workflow and host handoff

**Purpose:** Give a maintainer a source-linked local-play scenario and the bounded evidence path needed to scope a later interactive consumer for `pce-hucard-2btn@r1`.

**Scope:** This is discovery and direction-setting input. It does not implement a host, settle a public API/ABI, add a package or dependency, admit a game image to the repository or CI, or qualify hardware.

## How to read the claims

- **Owner decision:** A choice recorded by the owner in project context or a decision record.
- **Verified repository observation:** Behavior visible in current source or project evidence; it does not imply hardware accuracy.
- **Official-source fact:** A framework role documented by its platform owner.
- **Agent recommendation:** A proposed direction based on the evidence. The owner asked to follow the macOS-first recommendation for this discovery; that does not approve implementation details.
- **Unknown:** A value or decision that remains open and must not be guessed.

Repository paths and line references below are relative to the repository root.

## WF-01: Proposed owner-operated play scenario

### User outcome

In a later native desktop consumer, the owner selects a HuCard image already on the local device and entitled for local use, sees clear content/profile declarations, starts a fresh `pce-hucard-2btn@r1` machine, presses a named logical input, and observes the expected guest response before an explicitly chosen machine-time bound. A session counts as accepted only after the image, declarations, named action, expected visible response, and bound have been confirmed for that particular image. Until then, the result is **not evaluated**, not a pass.

The owner has not supplied the exact image, its provenance or encoding, the action, the expected response, or the bound. No title-screen sighting, boot, nonzero output buffer, matching hash, or emulator agreement fills those gaps. Phase 10 therefore describes the steps and stop behavior without claiming that an owner-content session occurred.

### Start-to-finish steps

1. **Confirm the acceptance inputs before the session.** Have an owner-entitled local image available and confirm the explicit mapper/byte-order/header declarations accepted by the project, a named logical input, the visible response expected from that content, and an absolute machine-time deadline `B`. Keep those values only in active session context; do not write the selected path into persistent state, logs, recent-file entries, or evidence. The exact values remain **unknown** until the owner confirms them. If the image or expected response is unavailable, do not label the session complete.
2. **Open the future host and choose the file.** The proposed macOS app opens a native file-selection panel. Selecting a file returns a local URL to the host. Cancel returns to idle with no boot and no run artifacts; it is not an emulator failure. `NSOpenPanel` supplies file selection, not evidence of content format or rights (official source: [Apple AppKit `NSOpenPanel`](https://developer.apple.com/documentation/appkit/nsopenpanel)).
3. **Read a bounded amount without altering the source.** The host checks the size against a fixed policy bound before allocating or handing bytes to the core. It does not strip a 512-byte prefix, pad, reorder, unpack, rewrite, or infer declarations from the path, extension, or hash. An unreadable, oversized, truncated, malformed, or unsupported file produces a clear refusal and returns to idle. The source file remains unchanged. The installed C consumer sets a 1 MiB accepted-image cap and a read cap 513 bytes larger. It reads at most one byte beyond that read cap to refuse longer files by length; inputs within the margin are passed to the core, which refuses image lengths above 1 MiB. Neither layer inspects bytes to identify or validate a copier header, and neither strips one. The consumer separately pins its header declaration to no-header (`consumer/main.c:42-43, 335-359, 432-444`; `src/core/boot.c:198-215`). These are current consumer/profile limits, not a finalized general host policy.
4. **Show and submit explicit declarations.** The host supplies the declared profile, revision, mapper, byte order, copier-header policy, content bytes, and bindings. It does not silently turn profile proposals into defaults. The current core refuses missing, mismatched, unsupported, or invalid requests (`include/duospool/duospool.h:96-116`; `src/core/boot.c:177-248`; `src/core/refusals.def:9-29`). A refusal is shown with the field/reason where available; no machine starts.
5. **Boot fresh state.** On an admitted request, create a new machine rather than reusing state from a previous session. Keep reset policy in the host; reset repeats the declaration and boot path from fresh state. The core owns admitted-content/profile validation and deterministic machine initialization, not file access or UI (`src/core/boot.c:4-10, 177-248`).
6. **Connect controls and establish the observation window.** The future host maps a physical two-button controller or keyboard to logical pad events. Before interactive acceptance is called complete, a later installed-consumer proof must demonstrate that an input can be submitted after machine execution begins. The current public API only accepts a complete schedule of up to 1,024 timestamped events before the first machine step (`include/duospool/duospool.h:174-177`).
7. **Run to the bound and judge the response.** Use a fresh machine and deterministic mapping. Run until absolute machine time `B`; observe the named action and its owner-confirmed guest response. The session passes only if that response is present within the agreed bound and no relevant input/output loss was reported. If there is no response, the guest fails, the bound expires, or the acceptance values were never confirmed, report the result as failed or not evaluated with the reason; do not substitute a screenshot or host audio for a guest verdict.
8. **Exit and clean local session state.** Release held logical input, stop presentation/audio queues, stop the audio engine if one was started, free session buffers, and return to idle. Keep any diagnostic evidence local and user-removable. Do not persist the selected path, create a managed copy of a game/firmware image, or upload artifacts by default.

### Branch outcomes

| Branch | User-visible result | Machine/evidence result | Required cleanup |
|---|---|---|---|
| File dialog cancelled | Return to idle; allow another selection | No boot; no guest pass/fail | Release any temporary URL/security access; no path or payload copy |
| File unreadable, oversized, malformed, ambiguous, or unsupported | Explain the refusal and ask for a supported, explicitly declared file | No boot; record a typed local refusal if the future host has a local evidence option | Close file handle; free bounded buffer; preserve source unchanged |
| Declaration mismatch or core boot refusal | Show the field/reason; do not guess a value or retry with transformed bytes | No machine run and no guest result | Free request/buffer; no stale machine or output artifacts |
| Expected response or owner image not confirmed | Mark acceptance **not evaluated** | No compatibility claim | Retain no private payload or path; wait for owner confirmation in the later consumer setup |
| Guest response absent by `B` | Report timeout/no expected response | Failed acceptance for that confirmed scenario; do not convert an observation-only run into a pass | Stop run/device queues, release inputs, remove disposable evidence if requested |
| Display/audio device unavailable | Report host presentation failure separately from guest state | Preserve any already-observed machine result as a separate dimension | Stop any started device graph and free buffers |
| Normal exit or reset | Return to idle or restart from fresh state | End current result; reset starts a new run | Release held input and queues; keep or remove local evidence according to the future host policy |

## HOST-01: Host recommendation and responsibility boundary

### Direction

**Agent recommendation accepted for discovery:** start a later interactive consumer as a native macOS desktop host, using AppKit as the candidate window/event/file-selection layer and AVFAudio as the candidate audio-device layer. The rationale is the existing arm64 macOS gate evidence and the owner-selected static package targets for Linux and macOS (`.planning/milestones/v1.1-phases/09-profile-inventory-and-support-verification/09-GATE-EVIDENCE.md:67-79`; `docs/decisions/0009-host-package-format.md:25-38`). Those facts prove the current C package/gate on macOS, not an AppKit app, device workflow, application bundle, or GUI performance.

Apple documents `NSApplication` as managing the application event loop ([NSApplication](https://developer.apple.com/documentation/appkit/nsapplication)), `NSOpenPanel` for native file selection (linked above), and `AVAudioEngine`/its output node for an audio graph and output device ([AVAudioEngine](https://developer.apple.com/documentation/avfaudio/avaudioengine), [output node](https://developer.apple.com/documentation/avfaudio/avaudioengine/outputnode), [stop](https://developer.apple.com/documentation/avfaudio/avaudioengine/stop%28%29)). These are candidate system-framework roles, not selected implementation APIs.

SDL3 remains a portability alternative if a shared Linux/macOS/Windows UI later becomes an owner goal. Its official platform, event, audio-stream, and file-dialog docs show broad mechanisms ([SDL3 platforms](https://wiki.libsdl.org/SDL3/README-platforms), [event polling](https://wiki.libsdl.org/SDL3/SDL_PollEvent), [audio](https://wiki.libsdl.org/SDL3/CategoryAudio), [file dialog](https://wiki.libsdl.org/SDL3/SDL_ShowOpenFileDialog)); that route adds a third-party dependency and a wider package, input, display, and audio validation matrix. No SDL dependency is proposed now.

The macOS recommendation does **not** decide the minimum supported macOS version, application language, adapter types, packaging, release/publication, or API/ABI shape. The C header remains provisional 0.x; package record 0009 says nothing is published and permits consumer-proven shape changes (`docs/decisions/0009-host-package-format.md:33-43`).

### Host/core ownership map

| Capability | Future host owns | Deterministic core owns | Current boundary/evidence |
|---|---|---|---|
| Selection and file I/O | Native picker, URL access, bounded read, refusal presentation, closing handles | No filesystem access; receives declared bytes | Core boot receives content bytes and length (`src/core/boot.c:4-10, 177-248`) |
| Content/profile | Display declarations and request typed values; never infer from filename | Validate profile, bindings, mapper, header, byte order, size and content admission | Current refusal set is in `src/core/refusals.def:9-29`; open r1 proposals are listed in `profiles/pce-hucard-2btn/r1.toml:51-96` |
| Physical controls | Discover keyboard/controller, map to logical buttons, release held input on focus loss | Apply logical pad state at machine timestamps | Public API currently accepts only pre-run absolute events (`include/duospool/duospool.h:174-177`) |
| Time and lifecycle | Wall-clock pacing, pause/resume policy, reset/exit, cancellation, responsiveness | Deterministic machine time, CPU/device execution, whole-instruction run behavior | Public run uses an absolute master-clock bound and may finish an in-flight instruction past it (`include/duospool/duospool.h:176-177`) |
| Video | Collect public raw output after a future proof, assemble active lines, convert color/geometry, scale and display | Generate raw machine observations; no window or host presentation | Runner has a private DSVR writer; the public API currently has no raw-video sink (`src/runner/artifact.c:24-25, 150-157`; `include/duospool/duospool.h:70-83, 165-183`) |
| Audio | Convert/resample samples to the chosen device format, schedule queues, surface device underruns/start failures, stop engine | Generate PSG events and raw PCM records with machine-time counters | Public sink kinds are PSG and PCM; neither proves device playback quality (`include/duospool/duospool.h:70-83`) |
| Evidence | Retain optional local/removable machine and host evidence without paths/payloads by default | Expose machine-time result, sink counters, and documented raw observations | Keep core sink loss distinct from host device underrun; do not make evidence persistence part of machine behavior |

## CONSUMER-01: Existing consumer coverage and gaps

| Step | Headless runner | Installed C consumer | Proposed native host / remaining proof |
|---|---|---|---|
| Select/read content | Accepts `--rom FILE`; uses a bounded read before creating output (`src/runner/main.c:779-786`) | Accepts `--rom FILE`; has a 1 MiB cap plus a 513-byte refusal margin (`consumer/main.c:42-43`) | Add native selection and bounded I/O later; neither CLI is an interactive picker |
| Declarations/boot | Takes explicit profile/model/bindings/mapper/byte-order/header options and boots a fresh runner machine (`src/runner/main.c:44-52, 779-833`) | Pins r1, plain mapper, PCE byte order, no header, and fixture bindings (`consumer/main.c:55-58, 432-444`) | Show declarations and typed refusal; do not inherit consumer fixture literals as owner-image defaults |
| Input | Reads an optional pre-run `.dsin` schedule and feeds the runner (`src/runner/main.c:779-833`) | Does not submit logical input; runs a fixture without an interactive loop (`consumer/main.c:381-449`) | A later installed-consumer proof must exercise a candidate post-step input surface, including focus-loss release, within its approved scope; keep the candidate provisional until evidence supports a stable shape |
| Bounded run | Runs toward an absolute master-clock limit in chunks; instruction completion can overshoot the requested limit (`src/runner/main.c:588-620`; `include/duospool/duospool.h:176-177`) | Makes one bounded synchronous `duospool_run` call and judges its result (`consumer/main.c:476-505`) | Host owns wall-clock pacing and responsiveness; machine-time bounds remain explicit |
| Guest result | DSV1 verdict is optional. Normal `--verdict none` completion is `observe_only`, not a guest pass (`src/runner/main.c:934-940`) | Independently parses/judges a DSV1 block in guest work RAM (`consumer/main.c:106-125, 488-505`) | Later play needs an owner-confirmed image-specific input/response; automated checks keep the authored fixture oracle and wrong/no-input controls |
| Raw machine outputs | Can produce `progress.tsv`, `time.txt`, private `video.dsvr`, `psg.dspe`, and `pcm.dspa` artifacts; a manifest records outcome and artifact checks (`src/runner/main.c:923-969`; `src/runner/artifact.c:24-25, 140-165`) | Public sinks expose PSG and PCM; no public raw video; consumer does not import runner-private artifacts (`include/duospool/duospool.h:70-83, 165-183`) | A separately approved installed-consumer proof must include a provisional raw-video candidate surface; never use private runner functions as a package contract |
| Packaging | In-tree runner is the scripted reference | `scripts/consumer-proof` installs the package and builds/runs an independent C consumer with source/build trees unavailable (`scripts/consumer-proof:5, 264-286`) | Evaluate minimal provisional candidate additions through an installed consumer; use the result before any stable contract or compatibility decision |

### Concrete integration gaps

- `duospool_input_push` accepts the whole input schedule once, before the first machine step, up to 1,024 events; a newly pressed key during execution cannot be delivered through this call (`include/duospool/duospool.h:174-175`).
- `duospool_run` is synchronous and works in whole instructions to an absolute machine-clock limit. The result can be later than the requested bound by the remainder of an instruction (`include/duospool/duospool.h:176-177`).
- A machine is single-thread-at-a-time; a future host must schedule calls so the UI, input source, and audio/presentation callbacks do not concurrently enter the same machine (`include/duospool/duospool.h:6-10`).
- Public sink declarations cover PSG and PCM but not raw video; the runner's DSVR artifact is private runner behavior (`include/duospool/duospool.h:70-83, 165-183`; `src/runner/duospool_run.h:4, 96-99`).
- The installed sample proves package relocation/API integration and an independent fixture verdict, not interactive control, a desktop event loop, device output, or game compatibility (`scripts/consumer-proof:5-286`; `consumer/main.c:4-20, 106-125, 381-449`).

### Required next consumer proof

The current public API exposes neither post-step live input nor raw video, so an installed-only consumer cannot demonstrate both operations through today's interface. A later, separately approved consumer-proof scope must include the smallest candidate interface needed to expose them, explicitly as provisional proof material rather than a compatibility commitment. Then use an installed-only consumer to evaluate that candidate:

1. Boot an authored diagnostic fixture, step it, then submit a live logical-input change and show an independent guest response; include correct-input, no-input, and wrong-input controls.
2. Obtain raw video through the consumer boundary and judge the relevant values with a cited literal or independently judged fixture. Do not read the runner's private sink.
3. Keep package/source separation, machine-time bounds, sink-loss reporting, and fresh-state lifecycle observable. Use the proof to retain, revise, or reject the candidate surface before any stable public-contract decision. Keep the API provisional; a compatibility freeze or release commitment requires its own scope.

## CONTENT-01: Local content and security boundary

**Owner-stated prerequisite:** Select an image the owner is entitled to use locally. This record does not identify an image, establish its provenance, or make a rights finding beyond that owner statement.

**Agent recommendation:** Use a local owner-selected file for play and project-authored diagnostic fixtures for unattended checks. Those answer different questions: local play exercises the owner's selected content; fixtures provide reproducible, narrow guest oracles. Record 0005 sets authored fixtures as the default for repository/CI and requires a separate recorded exception and owner sign-off for a third-party fixture (`docs/decisions/0005-fixture-rights.md:24-39`).

**Unknown profile/content declarations:** The r1 profile leaves `io_1000_d6_value`, `io_1000_d7_value`, `lines_per_frame`, `psg_tick_divisor`, `content_byte_order`, `content_copier_header`, and `powerup_policy` open with proposal values (`profiles/pce-hucard-2btn/r1.toml:51-96`). In particular, `pce` byte order and refusing a copier header are proposals, not selected defaults (`profiles/pce-hucard-2btn/r1.toml:79-91`). The core currently accepts only the implemented image sizes/mappers and explicit declarations; see admission/refusal paths in `src/core/boot.c:150-248` and `src/core/refusals.def:9-29`. Do not generalize the installed consumer's fixture pins to owner content.

**Required future file-handling controls (design requirements, not Phase 10 runtime mitigations):**

- Determine an upper read bound before allocation; refuse over-bound or short/malformed input without retrying after transformation.
- Require explicit byte order, header policy, mapper, profile and bindings. Do not infer them from a path, suffix, public URL, or SHA-256 digest.
- Read the chosen file without modifying or deleting it. Do not retain the selected path in logs or recent-file state by default, and do not create a managed payload copy.
- Keep optional run evidence local and user-removable. Do not commit or upload game, firmware, system-card, disc, or private-save payloads. Hashes identify bytes; they do not establish permission, provenance, or correctness (`AGENTS.md` rights boundary; `docs/decisions/0005-fixture-rights.md:13-39`).
- Keep `T-10-01` (oversized/ambiguous file or declaration admission) and `T-10-02` (path/payload/evidence escape) as future consumer controls. The plan's ASVS 5 V2/V5 labels are a threat-control lens only; ASVS is primarily a web application/service standard and is not a desktop compliance claim.

## EVID-01: Acceptance and verification matrix

| Dimension | Observable | Oracle or control | Current seam and limit | Status |
|---|---|---|---|---|
| Guest progress | Named logical action followed by the exact expected visible guest response before bound `B` | For unattended checks, independently judge DSV1 on an authored fixture; run correct-input, no-input, and wrong-input controls. For owner play, owner must confirm the exact image/action/response before the session can pass. | Installed C consumer independently judges the fixture's work-RAM block; runner without DSV1 verdict is `observe_only`. A fixture result is not broad game compatibility. (`consumer/main.c:106-125, 488-505`; `src/runner/main.c:934-940`) | Existing fixture oracle; owner-content acceptance deferred |
| Machine time | Requested absolute master-clock bound and returned machine time, including instruction overshoot | A documented literal or independently counted timing case for a named fixture/profile; separate machine clocks from host wall time. `tim_timer` is an existing documented case; use its literal expectations, not a state digest. | Public run is bounded and synchronous; whole-instruction completion may overshoot (`include/duospool/duospool.h:146-163, 176-177`). A clock bound is not hardware timing qualification. | Existing narrow checks; repeat in future host proof |
| Raw video | Raw scanline/window/clock records before crop, conversion, scaling, or display | Cited literal expectations or an independently judged authored diagnostic. `video_vce_pal` provides narrow VCE register literals; its line-grid assumptions must stay labeled as assumptions (`tests/conformance/cases/video_vce_pal.toml`). | Runner writes private DSVR; public API has no raw-video sink (`src/runner/artifact.c:24-25, 150-157`; `include/duospool/duospool.h:165-183`). | Existing runner observation only; public consumer proof deferred |
| Raw audio | PSG register events and raw PCM records before resampling/device output | Cited literal expectations or independently judged authored diagnostic. Keep sink structure checks separate from the musical/hardware claim. | Public API exposes PSG/PCM sinks and loss counters (`include/duospool/duospool.h:70-83`). Phase 8 has bounded E2 evidence for named conditions, while the encompassing audio claim and profile divisor remain assumed/open (`.planning/milestones/v1.1-phases/08-psg-diagnostic-eligibility/08-ELIGIBILITY.md:50-66`; `profiles/pce-hucard-2btn/r1.toml:72-77`). | Existing narrow evidence; wider audio claim deferred |
| Host presentation | Pixels and geometry from synthetic raw video; samples/channels from synthetic PCM; focus-loss and lifecycle handling | Exact expected pixel/sample values and deterministic adapter assertions. Treat host device queue underrun separately from core sink `lost` counters. | No desktop presentation path exists. Raw core data and host conversion/device playback are separate evidence. | Later host-only seam checks |
| Refusal/lifecycle | Cancel, unreadable/oversized/malformed content, declaration mismatch, missing guest response, focus loss, pause/resume/reset/exit, device failure, sink loss | Negative fixtures or refusal controls for machine behavior; deterministic host-adapter assertions for selection, focus and device lifecycle. Reset starts from fresh state. | Core has typed load/input/run refusals (`src/core/refusals.def:9-29`); AppKit/AVFAudio APIs do not decide product lifecycle policy. | Existing core refusal controls; host behavior deferred |

Use deterministic scripts and fresh machine state for repeatable checks. E0 hashes establish repeatability only; E4 emulator agreement is triage only. A correctness claim needs the project's cited E1, independently judged E2, or owner-gated hardware E3 evidence (`docs/decisions/0008-evidence-tier-policy.md:13-42`). A test card, boot, title screen, screenshot, nonzero audio buffer, or emulator match alone does not establish broad compatibility or accuracy (`AGENTS.md`).

## HANDOFF-01: Downstream recommendation

### User outcome and ordered proof path

1. Carry the recommended native macOS direction into the later consumer discussion; it is a recommendation, not an implementation approval.
2. Before owner-content acceptance, confirm the exact locally entitled image, provenance basis, supported encoding and declarations, named action, visible result, and machine-time bound. If this authority or expected result is absent, stop that acceptance path and use authored fixtures for unattended work.
3. In a separately approved scope, use an installed independent consumer and authored fixtures to evaluate the smallest provisional interface candidate for post-step live input and public raw video, with independent controls. Let the evidence decide whether to retain or revise the candidate; do not freeze compatibility as part of the proof.
4. In a later host scope, prove local file selection/refusal and synthetic video/audio presentation, then host lifecycle and device behavior. Keep each result separate from guest correctness and machine evidence.
5. Add recurring CI only for a distinct failure class with evidence of recurring value. Existing `sh scripts/check`, `sh scripts/docs-check`, runner fixtures, and `scripts/consumer-proof` are the paths to reuse; Phase 10 adds no CI job or dependency.

### Failure cases and stop conditions

| Failure case | Stop/report behavior |
|---|---|
| Owner image or local-use basis not confirmed | Do not use or copy a candidate payload; local-play acceptance remains not evaluated |
| File unreadable, malformed, too large, unsupported size/mapper, or ambiguous declaration | Refuse with a clear reason; never strip/pad/reorder to force a boot |
| No expected guest response by the agreed bound | Report the named scenario failure; keep machine time and outputs as separate observations |
| Input is lost on focus loss or cannot reach the guest after stepping | Release logical input on focus loss; stop acceptance until installed live-input proof succeeds |
| Core sink reports lost records | Report machine-observation loss; do not treat it as a device underrun |
| Audio/video device cannot start or underruns | Report host presentation failure separately; do not relabel a valid guest result as a guest failure |
| Reset, pause, or exit leaves stale state or held input | Stop the session; reset must create fresh machine state and release held controls |

### Cost, dependencies, and owner gates

| Choice | Cost and benefit |
|---|---|
| AppKit + AVFAudio candidate | Uses system frameworks and avoids a third-party host runtime dependency; narrows initial UI support to macOS and still requires new event, display, input, audio-device, and packaging evidence. |
| SDL3 portability alternative | Can serve a shared multi-platform UI, but adds dependency, build/package surface, platform-specific validation, and a wider display/input/audio matrix. Keep deferred until portability is a real owner goal. |
| Reuse installed C proof and deterministic fixtures | Smallest current consumer seam for package and fixture behavior; it does not yet prove live input, public raw video, interactive pacing, or actual game content. |
| Recurring CI | No new job is justified for this documentation phase. Later, add only checks for distinct recurring failure classes; keep expensive fuzzing/broad matrices outside the fast path absent evidence. |

Owner confirmation remains required before later acceptance uses a specific content image or expected guest response. A material change to host/platform direction, new content rights or visibility, physical capture/qualification, release, or publication needs a separate authorized scope. The exact deployment target, app language, package, adapters, and public API/ABI stay open until the later consumer proof and plan.

## Verification handoff

Phase 10 is complete when a maintainer can trace each requirement to this document and its cited sources. The full local gate and `scripts/docs-check` establish repository consistency, not an interactive session or the semantic correctness of every claim. The GSD phase verifier checks the six requirement outcomes and source-linked evidence. No human UAT is required for this discovery artifact; the exact owner image and expected result are recorded as downstream acceptance prerequisites, not hidden phase dependencies.
