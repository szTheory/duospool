---
phase: 12-native-macos-local-play
verified: 2026-12-10T19:55:28Z
status: passed
score: 25/26 must-haves verified + 1 override
covered_files:
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-01-PLAN.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-01-SUMMARY.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-02-PLAN.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-02-SUMMARY.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-03-PLAN.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-03-SUMMARY.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-04-PLAN.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-04-SUMMARY.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-05-PLAN.md
  - .planning/milestones/v1.4-phases/12-native-macos-local-play/12-05-SUMMARY.md
  - README.md
  - consumer/build-macos.sh
  - consumer/macos/AudioRender.c
  - consumer/macos/AudioRender.h
  - consumer/macos/FixtureTests.m
  - consumer/macos/HostMedia.m
  - consumer/macos/MachineSession.m
  - consumer/macos/MediaTests.m
  - consumer/macos/PlayerApp.m
  - consumer/macos/PlayerHost.h
  - consumer/macos/UITests.m
  - consumer/macos/ui-proof.sh
  - fixtures/manifest/consumer_io.toml
  - fixtures/src/consumer_io.checks
  - fixtures/src/consumer_io.s
  - scripts/check
  - scripts/consumer-proof
  - scripts/native-host-check
covered_digest: "v4:sha256:6d75af221f0e2ed0745ce73218f641d71761af439ade8231bd2754117b1a380d"
behavior_unverified: 1
overrides_applied: 1
overrides:
  - must_have: "Automation exercises the rendered native NSOpenPanel single-file selection flow (ROADMAP SC1)"
    reason: "The rendered system panel cannot be driven by XCUIAutomation on this host (no controllable XCUI descendants). The production app-side configuration and completion path are proven by the gated seam, and the limitation is recorded as the owner waiver in .planning/WINDOWS.md #6; the owner accepted it 2026-12-09 with no manual UAT requested."
    accepted_by: "owner"
    accepted_at: "2026-12-09T15:36:43.069Z"
re_verification:
  previous_status: passed
  previous_score: 25/26 must-haves verified + 1 override
  gaps_closed: []
  gaps_remaining:
    - "Rendered system NSOpenPanel selection remains unverified on this host; the app-side completion seam is exercised, the rendered panel is not (owner-waived per .planning/WINDOWS.md #6)."
  regressions: []
behavior_unverified_items:
  - truth: "Automation exercises the rendered native NSOpenPanel single-file selection flow (ROADMAP SC1)."
    test: "Open the app, press Open HuCard…, drive the real system panel (Go to Folder / Open / Cancel), then select a malformed, oversized and unsupported image."
    expected: "The rendered one-file panel appears, accepts the owned fixture, refuses malformed/oversized/unsupported content with the bounded refusal copy, and leaves no stale guest."
    why_human: "The production NSOpenPanel is present and wired and the app-side completion seam exercises the same production configuration/completion path, but this host exposes the system open-panel window without controllable XCUI descendants, so no passing test drives the rendered panel. Recorded open in .planning/WINDOWS.md (item 6) and labelled rendered-panel=unsupported by the gate."
human_verification:
  - test: "Rendered system NSOpenPanel selection"
    expected: "The real one-file panel opens and its Cancel/Open/Go-to-Folder controls drive the production completion handler; a supported fixture boots and a malformed/oversized/unsupported image shows the bounded refusal and recovers."
    why_human: "XCUIAutomation cannot control the system panel's descendants on this host; the gate exercises only the production app-side configuration and completion path and explicitly reports rendered-panel=unsupported. The owner has chosen to record this as a labelled platform limitation in .planning/WINDOWS.md rather than run manual UAT; that is honest documentation but not a verified pass, so roadmap SC1's 'Automation exercises the native single-file selection flow' remains unmet and is owner-waived per .planning/WINDOWS.md #6, covered by the recorded override."
  - test: "Dynamic appearance adaptation of the command row and footer chrome"
    expected: "The command row and footer backgrounds re-resolve NSColor.controlBackgroundColor when macOS appearance changes while the app is open."
    why_human: "The UI review records layer CGColors resolved once at build time (PlayerApp.m:415, 456); this is a UI-SPEC color-role warning, not an explicit plan must-have truth. The minimum-window text-clipping part of the former layout item is automated and passing; only appearance adaptation remains visual."
---

# Phase 12: Native macOS Local Play Verification Report

**Phase Goal:** A user can select one local HuCard image, see the guest run, control it with a keyboard, hear its audio, and reset or quit from a responsive native macOS host.
**Verified:** 2026-12-10T19:55:28Z
**Status:** passed
**Re-verification:** Yes — final v1.5 close-out refresh (second `scripts/check` movement)

## Re-verification at v1.5 close-out

This report refreshes the archived v1.4 Phase 12 record against the current tree on 2026-12-10, at the final v1.5 close-out before milestone archival. The prior refresh (`passed`, 25/26 + 1 override, verified `2026-12-10T19:04:40Z` at commit `0e6e8af`) had gone `stale`: `gsd_run query verification.status` reported moved file `scripts/check` after commit `206dace` ("docs(v1.5): milestone audit and close-out fixes") changed it again.

Both `scripts/check` movements are v1.5 Phase 13-16 work and touch no Phase 12 must-have:

- **First movement** — Phases 13-16 added the libretro/libfuturo stages, the report/notice rules, and hardened the native gate (the negatives stage grew to 11 controls; the marker selftest to 4 rule flips). `README.md` gained the `## Host adapters` section and two `Where things are` bullets; the `## Native macOS local play (installed-only)` section stayed byte-identical.
- **Second movement (`206dace`, the change that produced this refresh)** — one hunk in `stage_libretro_negatives` plus three strings in `libretro_readme_ok`: a new refused-feature negative control (dropping the README "Not provided: save states" line must fail the helper) and the matching `rewind` / `run-ahead` / `core options` required strings, with the libretro negatives marker moving `controls=11`→`controls=12`. This is entirely within the libretro-adapter README check and its negative control; it does not reference or alter `stage_native_host`, `stage_native_host_negatives`, `stage_native_production_build`, or the `native-host-results` selftest. It is benign for Phase 12.

`git diff 0e6e8af..HEAD -- README.md` is empty (the native section is unchanged), and `git diff --name-only 0e6e8af..HEAD -- consumer/ fixtures/ scripts/consumer-proof scripts/native-host-check` is empty (the host behavior itself is identical to what was verified). I re-ran the phase-relevant stages on this macOS host against the current tree:

- `native-production-build PASS` (5 s) — non-proof `proof=0` build still compiles and links.
- `native-host PASS` (143 s) — tracer, fixture, media-video, media, ui-shell and ui from one relocated install; `NATIVE_FIXTURE_RESULT ok cases=13`, `NATIVE_MEDIA_VIDEO_RESULT ok cases=7`, `NATIVE_MEDIA_AUDIO_RESULT ok cases=11`, `NATIVE_UI_RESULT ok cases=9 … rendered-panel=unsupported`, and `CONSUMER_PROOF_NATIVE_RESULT ok mode=all steps=44`.
- `native-host-negatives PASS` (1 s) — `NATIVE_HOST_NEG_RESULT ok controls=11`.
- `--selftest native-host-results PASS`.

The one owner-waived limitation is preserved unchanged: automation cannot drive the rendered system `NSOpenPanel` on this host; the app-side picker seam is proven (`NATIVE_APP_PICKER_CONFIG ok`, `NATIVE_APP_PICKER_RESULT ok cases=5 coverage=app-side-only rendered-panel=unsupported`), the rendered panel is not, and the truth remains `PRESENT_BEHAVIOR_UNVERIFIED` under the recorded override (`.planning/WINDOWS.md` #6, owner-accepted 2026-12-09). No Phase 12 must-have regressed.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Separate ObjC/AppKit host builds and runs through the relocated installed C package with source/build trees absent (HOST-02, SC1) | ✓ VERIFIED | `native-production-build PASS` (non-proof `NATIVE_BUILD ... proof=0`); `native-host.out` carries `CONSUMER_PROOF native-relocated-package/sources-absent/dependencies-contained ok`. |
| 2 | Idle window accepts a selected URL at the shared panel-completion boundary; guest advances to a complete frame and PCM submitted to `AVAudioSourceNode` (SC1) | ✓ VERIFIED | `native-host.out`: `NATIVE_GUEST_READY`, `NATIVE_FRAME_PRESENTED`, `NATIVE_RAW_PCM`, `NATIVE_AUDIO_CALLBACK`; all nine lifecycle markers passed this run. |
| 3 | Follow-up clocks come from `duospool_run` and the main thread remains available while the worker advances (HOST-04) | ✓ VERIFIED | `MachineSession.m` uses absolute `machine_time + 32768` bounds, checks `DUOSPOOL_RUN_UNTIL`/forward progress, paces on the worker; input `event.at = machine_time`; UI lifecycle runs AppKit/XCTest concurrently. |
| 4 | Gate distinguishes macOS execution, harness errors, and a non-macOS skip (GATE-02) | ✓ VERIFIED | `stage_native_host` returns 77 `NATIVE_HOST_SKIP platform=non-macOS`, `HARNESS_ERROR` for a missing harness, and PASS on macOS. |
| 5 | Idle view shows `Ready to play` and `Open a HuCard image to begin.` (12-02) | ✓ VERIFIED | `PlayerApp.m` `showIdleMessage`/`drawRect:`; lifecycle `waitForStatus:@"Ready to play"` and idle accessibility value. |
| 6 | While selecting/booting/rereading: Open+Reset disabled, indeterminate progress, correct status, Quit available, waits for complete frame (HOST-03, HOST-04) | ✓ VERIFIED | `acceptSelectedURL:`/`resetGuest:` disable both actions and set `Opening image…`/`Restarting guest…`; lifecycle boot/reset markers. |
| 7 | A refused selection shows the refusal copy, leaves Open available, clears guest and queued output (HOST-03) | ✓ VERIFIED | `applyObservation:` refusal branch clears the guest, re-enables Open, disables Reset; lifecycle `NATIVE_UI_LIFECYCLE_REFUSAL` asserts `machine_active=0`, `frame_published=0`, `pcm_queued=0`. |
| 8 | Footer wraps fixed status/refusal copy at minimum window size without clipping and keeps paths/parser output out (12-02) | ✓ VERIFIED | `statusCopyRendersUnclipped:` checks full accessibility value, wrapped height vs live field height, and ≤ 4 lines at the 560×420 minimum; 200 pt negative control proves non-vacuity; enforced on the gate-run refusal path (`NATIVE_UI_LIFECYCLE_REFUSAL ok`). |
| 9 | Controls and status text stay fixed and concise across selections and minimum window size (12-02) | ✓ VERIFIED | Fixed strings and Auto Layout constraints in `PlayerApp.m`; no dynamic labels. |
| 10 | Native accessible Open/Reset/guest names, accessible status/refusal announcements, visible keyboard focus (12-02) | ✓ VERIFIED | `PlayerApp.m` sets `Open HuCard`, `Reset Guest`, `Guest screen`, `Host status` labels and posts `NSAccessibilityAnnouncementRequestedNotification`; standard AppKit focus rings. (The label assertions live in the opt-in picker test, not the gate.) |
| 11 | A second Open cannot queue another picker/boot; Cancel makes no state change; quit during selection/load invalidates completion (12-02, HOST-05) | ✓ VERIFIED | `openImage` guards `_panelOpen || _operationInFlight`; `_panelGeneration` invalidates stale completions; lifecycle `QUIT_PHASES`/`QUIT` markers. |
| 12 | Fresh `consumer_io` exposes distinct no-input, correct-I, wrong-button, release-after-hold states (INPUT-03, SC3) | ✓ VERIFIED | `fixtures/src/consumer_io.s` outcomes `$10/$11/$12/$13`; `FixtureTests.m` asserts each. |
| 13 | Guest state and raw palette/PCM cues are distinct and authored; Phase 11 neutral literals remain reproducible (EVID-03, RIGHTS-02) | ✓ VERIFIED | Palette `$0166/$0038/$0007/$01C0`, PSG cue in source/manifest; gate `fixtures` and `consumer-proof` stages PASS. |
| 14 | Empty/irrelevant input stays neutral; one key produces one bit; repeat holds; chord combines; release removes only the affected bit (INPUT-03, SC3) | ✓ VERIFIED | `FixtureTests.m` neutral/i-only/ii-other/chord/released cases; `NATIVE_FIXTURE_RESULT ok cases=13`. |
| 15 | Same-boundary masks apply in arrival order, one port-1 event per positive run; focus-loss zero supersedes (INPUT-03, HOST-04) | ✓ VERIFIED | 64-entry generation-scoped FIFO in `MachineSession.m`; `takeInputMaskForGeneration` focus-loss priority; FixtureTests ordering/queue/focus cases. |
| 16 | Only a validated complete DSVR frame with preserved dimensions is presented, aspect-fit nearest-neighbor, black letterbox (VIDEO-02, SC4) | ✓ VERIFIED | `ds_video_record_validate` bounds/order checks; `DSGuestView drawRect:` uses `MIN` scale, `kCGInterpolationNone`, black fill; `NATIVE_MEDIA_VIDEO_RESULT ok cases=7`. |
| 17 | Unknown-version/truncated/malformed/oversized/out-of-order/lost input never publishes a partial image (VIDEO-02) | ✓ VERIFIED | Three-pass whole-batch validation before staging; `MediaTests.m` malformed/order/loss/canary cases; sanitizer build passes. |
| 18 | Raw PCM counters, converted samples, consumed device frames, underrun/overflow are independently observable (AUD-04, SC4) | ✓ VERIFIED | `AudioRender.c` counters; `NATIVE_AUDIO_CALLBACK` marker; media suite `audio-counters/ring/overfill/wrapped`; `NATIVE_MEDIA_AUDIO_RESULT ok cases=11`. |
| 19 | The render callback only copies/silences ready bounded audio and cannot outlive its storage (AUD-04) | ✓ VERIFIED | `DSAudioRender` uses lock-free atomics only, zero-fills, latches generation; quiescence before clear; callback whitelist rejects planted `malloc`/`dispatch_async`. |
| 20 | Real app has bounded UI response and guest progress; fresh generations clear held keys, video and audio on reset (HOST-04, SC2) | ✓ VERIFIED | Lifecycle boot/keyboard/reset markers; reset asserts new generation, neutral outcome `$10`, no old delivery/stale callback. |
| 21 | Quit during selection/boot/execution/reset/startup failure releases all owned resources; repeated cycles fresh; invalidated work cannot publish (HOST-05, SC2) | ✓ VERIFIED | Ownership counters (`fd_open=0`, `temp_buffer=0`, `scoped_access=0`, `worker_running=0`, `frame_published=0`, `pcm_queued=0`) in quit/startup-failure/repeat markers. |
| 22 | Mac proof records distinguish guest result, machine time, raw DSVR, raw PCM, actual draw, device callback, ring loss and AppKit responsiveness (EVID-03, SC5) | ✓ VERIFIED | Distinct `NATIVE_*` markers in `native-host.out`; checker requires each exactly once. |
| 23 | Concurrent proof invocations have isolated work paths and results; GUI serializes or reports bounded contention; interruption cannot touch another run's files (SC5) | ✓ VERIFIED | Per-run `mktemp -d` roots, run-owned `/private/tmp/duospool-macos-ui-lock` with `desktop_lock_timeout`, trap cleanup limited to owned paths. Structural; no concurrent stress test. |
| 24 | Repeat fixture runs verify the same manifest-linked identity without changing source; parallel/interrupted runs leak no path/payload/credential/result (RIGHTS-02, SC5) | ✓ VERIFIED | `consumer-proof` checks `native-fixture-identity`, `native-source-isolation`, `native-payload-free`, `native-output-sanitized`; gate PASS. |
| 25 | macOS native-host passes only if all positives/negatives have unique required markers; missing harness is separate from refusal; non-macOS SKIP establishes zero coverage (GATE-02, SC5) | ✓ VERIFIED | `scripts/native-host-check` exact-once inventory; `native-host-negatives PASS` (11 controls); `--selftest native-host-results PASS`. |
| 26 | Automation exercises the rendered native single-file selection flow (SC1) | ⚠️ PRESENT_BEHAVIOR_UNVERIFIED | Production `NSOpenPanel` is present and wired; the app-side seam exercises the production configuration/completion path (`NATIVE_APP_PICKER_RESULT ok cases=5 coverage=app-side-only rendered-panel=unsupported`), but the rendered system panel is not controllable by XCUIAutomation on this host. Recorded open in `.planning/WINDOWS.md`; gate reports `rendered-panel=unsupported`. |

**Score:** 25/26 truths verified (1 present, behavior-unverified) + 1 override (WINDOWS.md #6 owner waiver)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `consumer/macos/PlayerApp.m` | AppKit entry, selection, state, keyboard, accessibility, quit | ✓ VERIFIED | Real `NSOpenPanel` + completion, key mapping, focus loss, generation guards, `NSTerminateLater` quit. |
| `consumer/macos/MachineSession.m` | Sole worker, read-only boot, input FIFO, teardown | ✓ VERIFIED | O_RDONLY/O_CLOEXEC/O_NONBLOCK, fstat/S_ISREG, cap + 513 sentinel, absolute run bounds, FIFO, ownership counters. |
| `consumer/macos/HostMedia.m` | DSVR assembly, frame publication, PCM producer, AVAudioEngine | ✓ VERIFIED | Whole-batch validation, complete-only publish, source node; high-pass producer in `AudioRender.c`. |
| `consumer/macos/AudioRender.c` / `.h` | Pure C ring and render leaf | ✓ VERIFIED | Lock-free 8192-frame ring, generation latch, copy/silence, counters, bounded first-order high-pass (`DSHostAudioHighPassCutoffHz 20.0`). |
| `consumer/macos/PlayerHost.h` | Interfaces and constants | ✓ VERIFIED | Max lines 263, width 682, 96 KiB video, 64-entry input FIFO; proof-only observation surface guarded. |
| `consumer/macos/FixtureTests.m` | Installed fixture oracle | ✓ VERIFIED | Neutral/I/II/release/chord/ordering/queue/focus/reset + wrong-expected control; `cases=13`. |
| `consumer/macos/MediaTests.m` | ASan/UBSan video and audio oracle | ✓ VERIFIED | Literal DSVR/PCM vectors, malformed/loss/ring/callback/teardown cases. |
| `consumer/macos/UITests.m` | Native lifecycle, app-side picker seam, clipping assertion | ✓ VERIFIED | 9-case lifecycle; `statusCopyRendersUnclipped:` enforced on the gated refusal path with a negative control; rendered-panel test remains opt-in/unavailable. |
| `consumer/macos/ui-proof.sh` | Bounded XCTest driver | ✓ VERIFIED | Mode selectors (`--run`, `--run-app-seam`, `--run-ui`), desktop lock, watchdog, scratch cleanup. |
| `consumer/build-macos.sh` | Installed build, proof modes, callback whitelist | ✓ VERIFIED | `--build` proof=0 path verified independently. |
| `scripts/consumer-proof` | Relocated native proof | ✓ VERIFIED | Modes tracer/fixture/media-video/media/ui-shell/ui/all; isolation and payload checks. |
| `scripts/check` | Gate stages | ✓ VERIFIED | `native-host`, `native-host-negatives`, `native-production-build`, `--selftest native-host-results` all present and registered; the post-`0e6e8af` change is confined to the libretro README check and its negative control. |
| `scripts/native-host-check` | Combined marker checker | ✓ VERIFIED | Exact-once inventory + shape checks. |
| `fixtures/src/consumer_io.s` / `.checks` / manifest | Authored 0BSD cues, identity, terms | ✓ VERIFIED | Outcomes/palette/tone; SHA-256 and recipe recorded; generated-not-committed. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `PlayerApp.m` | `MachineSession.m` | panel-completion URL and generation-guarded snapshots | ✓ WIRED | `acceptSelectedURL:` → `openURL:`; `drainObservationMailbox` generation check. |
| `MachineSession.m` | `include/duospool/duospool.h` | bounded installed API calls | ✓ WIRED | `duospool_boot/run/input_push/peek_ram` with exact ABI/bindings. |
| `MachineSession.m` | `HostMedia.m` | validated DSVR and PCM producer | ✓ WIRED | `DSFrameAssemblerAppend`, `pushPCMBytes`. |
| `HostMedia.m` | `AudioRender.c` | source-node block delegates to C leaf | ✓ WIRED | `DS_AUDIO_RENDER_BLOCK` → `DSAudioRender`; whitelist passes. |
| `MediaTests.m` | `HostMedia.m` | production parser/ring/callback | ✓ WIRED | Media suite invokes the real code under sanitizers. |
| `PlayerApp.m` | `HostMedia.m` | immutable prepared frame only | ✓ WIRED | `setFrameRGBA:` from `observation.frameRGBA`. |
| `UITests.m` | `PlayerApp.m` | `XCUIApplication initWithURL:` + accessibility selectors | ✓ WIRED | Launches relocated app by URL; `open-hucard`/`reset-guest`/`guest-screen`/`host-status`. |
| `scripts/check` | `scripts/consumer-proof` | required markers and platform status | ✓ WIRED | `stage_native_host` → `consumer-proof native ... all`. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `DSGuestView` | `_guestImage` | `DSFrameAssemblerAppend` → `DSFrameSnapshot` → `observation.frameRGBA` | Yes (`NATIVE_RAW_VIDEO records=265`) | ✓ FLOWING |
| `DSAudioOutput` | ring stereo frames | `duospool_run` PCM sink → `DSAudioPushPCM` | Yes (`NATIVE_RAW_PCM frames=1878`, `NATIVE_AUDIO_CALLBACK` observed) | ✓ FLOWING |
| `DSMachineSession` | `_inputFIFO` | `DSGuestView` key/focus handlers | Yes (ack log masks 1/2/16/32/64/128/0) | ✓ FLOWING |
| `DSHostObservation` | `proofPadByte/outcomeByte/directionByte` | `duospool_peek_ram` on the owner | Yes (outcomes `$10–$13`) | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Non-proof production build compiles and links (CR-01 re-check) | `sh scripts/check --stage native-production-build --timing` | `CHECK native-production-build PASS` (5 s) | ✓ PASS |
| Full native evidence (tracer, fixture, media, UI lifecycle incl. clipping) from one relocated install | `sh scripts/check --stage native-host --timing` | `CHECK native-host PASS` (143 s); all 9 lifecycle markers + `NATIVE_UI_LIFECYCLE_REFUSAL ok` + `mode=all steps=44` | ✓ PASS |
| Native negative controls | `sh scripts/check --stage native-host-negatives --timing` | `CHECK native-host-negatives PASS` (1 s); `controls=11` | ✓ PASS |
| Marker-checker mutation selftest | `sh scripts/check --selftest native-host-results` | `SELFTEST RESULT PASS` | ✓ PASS |

The full `sh scripts/check` was not re-run in this re-verification; the three native stages and the selftest above are the phase-relevant acceptance path and were reproduced against the current tree. The only change since the last digest refresh is the `206dace` libretro-adapter README control in `scripts/check`, and the native stage bodies were re-exercised end to end.

### Probe Execution

No `scripts/*/tests/probe-*.sh` probes are declared for this phase. The native proof modes above are the executable evidence and were run directly.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| HOST-02 | 12-01, 12-05 | Separate native host builds/runs through installed C package, no third-party UI/audio | ✓ SATISFIED | Relocated build proof; non-proof build reproduced; system frameworks only. |
| FILE-01 | 12-01, 12-02, 12-05 | Native one-file panel, read-only, fresh machine, session-scoped, no bookmark/copy | ✓ SATISFIED | `NSOpenPanel` config, O_RDONLY read, `_activeURL` volatile, `restorable=NO`; rendered-panel interaction remains an unverified human item (truth 26). |
| HOST-03 | 12-01, 12-02, 12-05 | Bounded visible refusal, no stale guest, responsive event loop | ✓ SATISFIED | Refusal path clears guest/output; media malformed cases; lifecycle responsive; clipping asserted. |
| INPUT-03 | 12-03, 12-05 | Keyboard→logical buttons, focus-loss zero, authored fixture outcomes | ✓ SATISFIED | Key map, focus loss, fixture `$10–$13`, FixtureTests. |
| VIDEO-02 | 12-01, 12-04, 12-05 | Validate complete records; prepare complete frame; refuse malformed without partial/OOB | ✓ SATISFIED | Whole-batch validator, complete-only publish, MediaTests + sanitizers. |
| AUD-04 | 12-01, 12-04, 12-05 | Bounded host storage, non-blocking callback, observable under/overflow | ✓ SATISFIED | Lock-free ring, C leaf, counters, callback whitelist. |
| HOST-04 | 12-01, 12-03, 12-05 | Bounded work, responsive loop, fresh reset clearing queues | ✓ SATISFIED | Absolute bounds, worker pacing, reset generation + counters. |
| HOST-05 | 12-01, 12-02, 12-04, 12-05 | Quit/startup failure release resources; repeated cycles fresh | ✓ SATISFIED | Ownership counters zero; repeat-cycle marker. |
| EVID-03 | 12-01…12-05 | Separate guest/time/raw/presentation evidence; direct assertions + negatives | ✓ SATISFIED | Distinct markers, negatives stage, selftest. |
| RIGHTS-02 | 12-01, 12-03, 12-05 | Only 0BSD fixture; source/recipe/identity/terms recorded; no disallowed payloads | ✓ SATISFIED | Manifest 0BSD + SHA; payload/source-isolation checks. |
| GATE-02 | 12-01, 12-05 | Gate covers host checks and negatives, focused checks, measured cost, truthful labels | ✓ SATISFIED | Three native stages, selftest, timing, non-Darwin SKIP. |

No orphaned requirements: REQUIREMENTS.md maps exactly these 11 IDs to Phase 12, and every ID appears in at least one plan's `requirements` field (INPUT-03 in 12-03 and 12-05; all others in 12-01 and/or 12-05).

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `consumer/macos/UITests.m` | 651 (assertion), 619-660 | `lifecycle_device_callback` requires `callbacks > 0` at the first boot state | ⚠️ Warning | A prior independent `native-host` run failed here (`callbacks=0`, `consumed=0`, `result=running`) before a re-run passed; this re-verification's run passed cleanly. A transient device-callback race is reported as a native assertion failure rather than a typed harness error. The tracer and media stages independently observe the device callback, so this is a test-timing flake, not a missing feature. |
| `MachineSession.m` | 1307-1308 | Any non-NULL refusal (incl. `audio_start_failed`, `reset_without_url`) shows the image-refusal copy | ⚠️ Warning | Host/device failure is mislabeled as a bad image; UI review recommends a distinct host-error string. Not a must-have truth failure. |
| `PlayerApp.m` | 415, 456 | `layer.backgroundColor = NSColor.controlBackgroundColor.CGColor` resolved once | ⚠️ Warning | Chrome does not re-resolve on appearance change; UI review advisory (recorded in human verification). |
| `PlayerApp.m` | 384-390 | Open lacks default-button/accent emphasis | ℹ️ Info | UI review advisory; no must-have requires it. |
| `MachineSession.m` / `HostMedia.m` | — | Code review IN-01…IN-05 open | ℹ️ Info | Dead frame-assembler fields, partial-init atomics, multi-buffer channel gap, non-atomic observation write, `cases=10` label undercount. Out of the review's fix scope; no observed failure. |
| `PlayerApp.m` | 625, 642 | WR-02 ring-stop race fixed by removing main-thread stop | ℹ️ Info | Fixed; no deterministic race test exists (recorded fixed-with-human-verification). |

No `TBD`/`FIXME`/`XXX` debt markers (the only `XXX` matches are `mktemp` `XXXXXX` templates), no `TODO`/`HACK`/`PLACEHOLDER`, and no stub implementations in the host or proof sources. The post-`0e6e8af` `scripts/check` hunk adds only a comment, a `sed`-based negative control, three required README strings, and the libretro `controls=12` marker — no debt marker and no native-stage change.

### Human Verification Required

#### 1. Rendered system NSOpenPanel selection

**Test:** Launch `OUT/DuoSpool.app`, press **Open HuCard…** (⌘O), and drive the real system panel: select the owned fixture, cancel, and select a malformed, oversized, and unsupported image.
**Expected:** The rendered one-file panel appears; a supported fixture boots and draws; malformed/oversized/unsupported content shows the bounded refusal copy and leaves Open available with no stale guest.
**Why human:** XCUIAutomation cannot control the system open-panel's descendants on this host; the gate exercises the production app-side configuration and completion path and explicitly reports `rendered-panel=unsupported`. The owner has chosen to record this as a labelled platform limitation in `.planning/WINDOWS.md` (item 6) rather than run manual UAT. That is acceptable as honest documentation and consistent with the project's evidence-tier discipline; roadmap SC1's "Automation exercises the native single-file selection flow" truth remains behavior-unverified and is owner-waived per `.planning/WINDOWS.md` #6, covered by the recorded override, so the phase is `passed` with 25/26 verified plus 1 override.

#### 2. Dynamic appearance adaptation of the command row and footer chrome

**Test:** Toggle macOS light/dark appearance with the app open while showing the idle, loading, running, and refusal states.
**Expected:** The command row and footer backgrounds re-resolve `NSColor.controlBackgroundColor`; status/refusal text remains legible and unclipped.
**Why human:** The UI review records layer `CGColor`s resolved once at build time (`PlayerApp.m:415, 456`). This is a UI-SPEC color-role warning, not an explicit plan must-have truth; the minimum-window text-clipping part is automated and passing.

### Gaps Summary

No blocking implementation gap was found. The phase goal is implemented and its automated acceptance is green on this macOS host: the relocated installed-package host, fixture input oracle, DSVR/audio media oracle, integrated UI lifecycle (including a real minimum-window text-clipping assertion), fail-closed marker checker, negative controls and the non-proof production build all pass when reproduced against the current tree. The CR-01 production-build defect remains fixed and independently reproduced (`native-production-build PASS`, proof=0). The text-clipping verification gap closed before this record was archived remains closed: the refusal and loading copy are measured with the production attributes at the live minimum-window field width, with a negative control proving the detector is non-vacuous.

One must-have truth remains unverified: roadmap SC1's requirement that "Automation exercises the native single-file selection flow." The production `NSOpenPanel` exists and is wired, and the app-side seam exercises the same production configuration and completion path, but XCUITest cannot drive the rendered system panel's descendants on this host, so the gate reports `rendered-panel=unsupported`. Recording that as a labelled platform limitation (`.planning/WINDOWS.md` #6) is the honest choice under this project's evidence discipline and is not a missing or broken implementation; it is the sole behavior-unverified truth, and it is owner-waived per `.planning/WINDOWS.md` #6 and covered by the recorded override. The phase is therefore `passed` with 25/26 verified plus 1 override.

A separate robustness warning persists: the `native-host` stage's `lifecycle_device_callback` assertion is timing-sensitive and failed once in an earlier session before passing on re-run (and passed cleanly in this re-verification). It is a test race, not a must-have failure, but it makes the gate occasionally non-deterministic and is worth stabilizing (e.g., wait for the first callback separately from the first frame, or classify a sustained missing device callback as a typed harness error).

Evidence remains E0 repeatability for one owned 0BSD fixture and the software/device render path; no accuracy, hardware, analog, compatibility, signing, or distribution claim is made.

---

_Verified: 2026-12-10T19:55:28Z_
_Verifier: Claude (gsd-verifier)_
