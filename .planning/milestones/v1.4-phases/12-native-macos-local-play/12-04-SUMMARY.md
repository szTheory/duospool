---
phase: 12-native-macos-local-play
plan: "04"
subsystem: host
tags: [macos, objective-c, dsvr, audio-callback, realtime-ring, sanitizers, installed-consumer]
status: complete

# Dependency graph
requires:
  - phase: 12-native-macos-local-play
    provides: Relocated installed AppKit host, native tracer, app-side picker proof and fixture input oracle
provides:
  - Whole-batch DSVR validation with complete-frame-only publication and loss-only resynchronisation
  - Pure C audio producer, fixed 8192-frame lock-free ring, high-pass and generation-latched render leaf
  - Isolated ASan/UBSan media oracle with video, PCM, ring, callback and teardown cases
  - Bounded callback whitelist with a planted-forbidden-call mutation control
affects: [12-05, native-host, consumer-proof, scripts-check]

# Actuals (#2632), measured from the plan ledger at summary authoring time.
actuals:
  tokens: 30438
  tasks: 2
  commits: 2
  plan_head_before: 7a69187aa4e978a4286a2a66300ade329326238a
  plan_head_after: 26c37f2d713b98e4457eaf504be524f609a8a463

# Tech tracking
tech-stack:
  added: []
  patterns:
    - A DSVR batch is structurally validated end to end before any staging or publication, so a bad record cannot publish the complete frames before it.
    - A lossy batch drops the staged partial frame and resynchronises only at a valid new line zero; a lossless discontinuity is a typed refusal.
    - The producer validates PCM sink counters before conversion; the device callback calls one pure C leaf that copies or zero-fills with lock-free atomics only.
    - The ring generation token latches every callback to one session; a stopped generation only silences and never reuses storage.
    - A bounded compile/import/call whitelist is proven by mutating the exact leaf and block with a planted forbidden call.

key-files:
  created:
    - consumer/macos/AudioRender.c
    - consumer/macos/AudioRender.h
    - consumer/macos/MediaTests.m
  modified:
    - consumer/macos/HostMedia.m
    - consumer/macos/PlayerHost.h
    - consumer/macos/MachineSession.m
    - consumer/macos/FixtureTests.m
    - consumer/build-macos.sh
    - scripts/consumer-proof
    - scripts/check

key-decisions:
  - "A malformed DSVR batch is refused as a whole and never replaces the previous published frame; a structurally clean lossy batch drops only the affected staged frame."
  - "The letterbox beyond a narrow row is opaque black (0,0,0,255), matching the black presentation canvas rather than transparent zero bytes."
  - "PCM counters are validated as bytes == count x 8, count <= 192, seq == count + lost, first == ceil(start/192) and seq == ceil(end/192) - ceil(start/192)."
  - "The producer applies a documented nominal 20 Hz first-order high-pass per channel before the ring; the render leaf never converts or filters."
  - "The callback's storage is not freed while a callback can run; the generation token invalidates a stopped session and a bounded quiescence wait precedes any clear."

patterns-established:
  - "Shared C media types live in AudioRender.h so the Objective-C host and the pure C leaf agree without importing AppKit into the leaf."
  - "The isolated media binary is built with ASan and UBSan and runs without XCUI or a device, so parser and callback proof stays fast and callable."
  - "The media proof keeps render-block, ring, PCM-format and device-callback evidence distinct; a passing offline block does not claim device output."

requirements-completed: [VIDEO-02, AUD-04, HOST-05, EVID-03]

coverage:
  - id: D1
    description: "Only a complete ordered DSVR frame with preserved source dimensions, known colours and an opaque black letterbox is published."
    requirement: VIDEO-02
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local media-video"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D2
    description: "Truncated, oversized, unsupported, duplicate, skipped, bad-origin, bad-payload and lossy batches are refused or resynchronised without a partial image; canaries and sanitizers stay intact."
    requirement: VIDEO-02
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local media-video (video-malformed, video-order, video-loss, video-canary)"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D3
    description: "PCM alignment, capacity, sequence, first index and expected offers are validated before conversion; stereo order, loss, empty, partial, full and wrapped rings are observable."
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local media (audio-counters, audio-ring, audio-overfill, audio-wrapped)"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D4
    description: "The production source-node block calls only the pure C leaf; the callback whitelist rejects a planted forbidden call and a stopped generation only silences."
    requirement: HOST-05
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local media (NATIVE_MEDIA_CALLBACK_SAFETY and NATIVE_MEDIA_CALLBACK_SAFETY_CONTROL)"
        status: pass
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local media (audio-stop, audio-block, audio-start-failure)"
        status: pass
      - kind: integration
        ref: "sh scripts/check"
        status: pass
    human_judgment: false
  - id: D5
    description: "The full local gate stays green with the new media modes registered and the previous fail-closed expectations replaced by passing marker checks."
    requirement: EVID-03
    verification:
      - kind: integration
        ref: "sh scripts/check (CHECK RESULT PASS)"
        status: pass
    human_judgment: false

metrics:
  duration: "33 min"
  started: "2026-12-09T04:02:50Z"
  completed: "2026-12-09T04:36:01Z"
  tasks: 2
  files: 10
---

# Phase 12 Plan 04: Native macOS Local Play Summary

**Whole-batch DSVR validation with complete-frame-only publication, and a bounded lock-free audio leaf with an installed ASan/UBSan media oracle**

## Performance

- **Duration:** 33 min.
- **Started:** 2026-12-09T04:02:50Z.
- **Completed:** 2026-12-09T04:36:01Z.
- **Tasks:** 2.
- **Files modified:** 10 (3 created, 7 modified).

## Accomplishments

- Replaced the incremental DSVR append path with three passes: structural validation of every record, a dry run of the ordered-coverage cursor, then staging and publication. A malformed record anywhere in a batch refuses the whole batch before the complete frames that preceded it can publish.
- Added the named malformed and lossy controls: truncated header and payload, invalid count and sequence, invalid first index, bytes over capacity, unsupported version, nonzero reserved bytes, bad frame-line count, bad line, bad divider, bad active window, out-of-range index or colour, nonzero padding, duplicate and skipped lines, bad origin, and a lossy batch that drops the staged frame and resynchronises only at a valid new line zero.
- Added the pure C `AudioRender.c` boundary: producer-side counter validation, unsigned little-endian stereo decode, a documented nominal 20 Hz first-order high-pass per channel, a fixed 8192-frame power-of-two ring, drop-newest overflow accounting and generation-latched render leaf. The leaf copies or zero-fills with lock-free atomics only.
- Moved the OS `AudioBufferList` boundary and render math out of the Objective-C block. The installed `AVAudioSourceNode` block now calls only `DSAudioRender` with a captured stable C pointer; the block and leaf are analysed by a bounded call whitelist whose planted `malloc` and `dispatch_async` mutations are rejected.
- Added `MediaTests.m`, a standalone installed media oracle built with AddressSanitizer and UndefinedBehaviorSanitizer. It constructs literal DSVR headers and colours, asserts known pixels and geometry, checks canaries around the exact record bytes, constructs literal PCM frames, and exercises the real leaf, the production source-node block and the engine-start unwind.
- Extended the relocated consumer proof and the gate: the native source copy now includes the media test and audio sources, the `media-video` and `media` modes build and run the isolated oracle, and the previous fail-closed mode expectations are replaced by passing marker inventories.

## Task Commits

1. **Task 12-04-01: Prove DSVR validity and frame publication** — `8c6fd5e` (feat). This commit also carries the bounded audio boundary because the shared media binary links it and the full gate runs both `media-video` and `media`.
2. **Task 12-04-02: Prove bounded playback and safe real-time callback teardown** — `26c37f2` (feat). Adds the wrapped-ring FIFO coverage that completes the audio ring matrix.

## Files Created/Modified

- `consumer/macos/HostMedia.m` — whole-batch DSVR validation, loss resynchronisation, opaque black letterbox, audio output ownership and generation-latched teardown.
- `consumer/macos/AudioRender.c` — producer counter validation, decode, high-pass, ring, render leaf and quiescence.
- `consumer/macos/AudioRender.h` — shared C audio types and constants.
- `consumer/macos/MediaTests.m` — isolated video and audio media oracle with sanitizers and canaries.
- `consumer/macos/PlayerHost.h` — assembler and audio interfaces, proof-only render and start-failure seams.
- `consumer/macos/MachineSession.m` — passes sink counters to the audio producer and the sink struct to the assembler; loss is accounted rather than treated as a session failure.
- `consumer/macos/FixtureTests.m` — matches the new audio push signature.
- `consumer/build-macos.sh` — media test build, sanitizer flags, callback whitelist and mutation control, AudioRender linkage.
- `scripts/consumer-proof` — media mode dispatch, source copy and count, marker inventory.
- `scripts/check` — native-host media mode runs and marker checks.

## Decisions Made

- A lossy batch drops the staged partial frame and accounts the loss; the next batch resynchronises only at a valid new line zero. A lossless discontinuity remains a typed refusal.
- The letterbox is opaque black, not transparent zero bytes, so the presentation canvas and the unused row extent agree.
- The producer validates the full PCM contract (`bytes`, `count`, `seq`, `lost`, `first` and expected offers) before converting anything; core loss and host ring overflow are separate counters.
- The high-pass is presentation policy at a nominal 20 Hz cutoff; it is not a hardware or analog claim.
- A stopped ring generation is never reused: the leaf returns silence and zero-fills, and the ring is cleared only after a bounded in-flight quiescence wait.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Added a shared C audio header and the audio boundary with task 1**
- **Found during:** Task 12-04-01.
- **Issue:** The plan's task 1 verify command builds the shared `MediaTests` binary, which links the audio leaf and host object; `PlayerHost.h` imports AppKit/AVFoundation and cannot be included from the pure C leaf.
- **Fix:** Added `consumer/macos/AudioRender.h` for the C-only ring, context, constants and function declarations, and landed the audio boundary in task 1 so the shared binary and the full gate's `media` mode build and pass.
- **Files modified:** `consumer/macos/AudioRender.h`, `consumer/macos/PlayerHost.h`, `consumer/macos/AudioRender.c`, `consumer/macos/HostMedia.m`.
- **Verification:** `sh consumer/build-macos.sh --proof-local media-video`, `--proof-local media`, and the full gate.
- **Committed in:** `8c6fd5e`.

**2. [Rule 3 - Blocking] Wired the media modes through the proof and the gate**
- **Found during:** Task 12-04-01.
- **Issue:** The plan's verify commands use `--proof-local media-video` and `--proof-local media`, but `scripts/consumer-proof` still failed those modes closed and `scripts/check` expected that failure.
- **Fix:** Added the media dispatch, the relocated media build and run, the source copy and count (13 files), the callback-safety markers, and the gate's passing marker checks.
- **Files modified:** `scripts/consumer-proof`, `scripts/check`.
- **Verification:** The focused proofs and `sh scripts/check` passed.
- **Committed in:** `8c6fd5e`.

**3. [Rule 3 - Blocking] Updated the session and fixture callers for the new signatures**
- **Found during:** Task 12-04-01.
- **Issue:** The assembler now takes the sink struct and the audio producer takes the full counter set; the old callers could not compile or silently dropped the counters.
- **Fix:** Updated `MachineSession.m` to pass `duospool_sink` to the assembler and the PCM counters to the audio producer, and to let loss be accounted instead of failing the session. Updated the fixture audio sink override to the new signature.
- **Files modified:** `consumer/macos/MachineSession.m`, `consumer/macos/FixtureTests.m`.
- **Verification:** The tracer, fixture and media proofs and the full gate passed.
- **Committed in:** `8c6fd5e`.

**4. [Rule 1 - Bug] Freed the previous published snapshot when a second frame completed in one batch**
- **Found during:** Task 12-04-01.
- **Issue:** The tracer assembler overwrote `snapshot->pixels` for each complete frame in a batch, leaking the earlier allocation.
- **Fix:** `ds_video_publish` frees the previous snapshot buffer before allocating the new one.
- **Files modified:** `consumer/macos/HostMedia.m`.
- **Verification:** The sanitizer media proof and canary cases passed.
- **Committed in:** `8c6fd5e`.

**5. [Rule 1 - Bug] Made the letterbox opaque black**
- **Found during:** Task 12-04-01.
- **Issue:** The old zero-fill wrote alpha 0, so the unused row extent was transparent rather than the black canvas the UI contract describes.
- **Fix:** The publish loop writes `0,0,0,255` beyond each row's staged extent.
- **Files modified:** `consumer/macos/HostMedia.m`.
- **Verification:** The variable-width pixel assertions passed.
- **Committed in:** `8c6fd5e`.

**6. [Rule 2 - Missing Critical] Checked the sink's declared capacity and zero-filled a stale generation**
- **Found during:** Task 12-04-01.
- **Issue:** The assembler trusted only its own staging capacity, and a stale callback returned `isSilence` without clearing the output buffers.
- **Fix:** The batch check also compares `bytes` with the sink's declared capacity; the leaf zero-fills every output buffer on the stale and invalid paths.
- **Files modified:** `consumer/macos/HostMedia.m`, `consumer/macos/AudioRender.c`.
- **Verification:** The over-capacity video case and the blocked-after-stop audio case passed.
- **Committed in:** `8c6fd5e`.

---

**Total deviations:** 6 auto-fixed (3 blocking, 2 bug, 1 missing critical).
**Impact on plan:** The wiring deviations are required by the plan's own verify commands and the shared media binary. No core, public API or hardware behavior changed; the media proof remains E0 repeatability for one owned fixture and the software render path.

## Issues Encountered

- The fixture test build initially omitted `AudioRender.o`, and the fixture audio override still had the old `void` return type; both were fixed before the native-host stage passed.
- The `-Wconversion`/`-Wsign-conversion` build treated the media test's `int` returns as signed-to-unsigned conversions; the int-valued assertions use a dedicated `ds_media_assert_int` helper.
- The first wrapped-ring assertion assumed the high-pass preserved a constant level; the step response decays and inverts across the fill boundary, so the assertion now checks the step polarity of the newest frames.
- The plan's two tasks share one media binary and one build path. Task 1 therefore landed the audio boundary and its tests so the full gate could run both modes; task 2 added the wrapped-ring coverage that completes the ring matrix.

## User Setup Required

None — no package installation, owner content, signing, notarization, publication or hardware capture was used.

## Next Phase Readiness

- Plan 12-05 can build the integrated lifecycle suite on the same media seams: the source-node block, the ring counters, the generation latch and the proof-only engine-start failure.
- Device audio and the changing drawn image remain for 12-05; this plan proves the software render and ring path only and makes no speaker, pitch, analog or hardware-timing claim.

---

*Phase: 12-native-macos-local-play*
*Completed: 2026-12-09*

## Self-Check: PASSED

- Summary file exists at the planned path.
- Task commits `8c6fd5e` and `26c37f2` are ancestors of `HEAD`.
- Full `sh scripts/check` exited 0 with `CHECK RESULT PASS`, including `native-host PASS`, `consumer-proof PASS` and `consumer-negatives PASS`.
- Focused `sh consumer/build-macos.sh --proof-local media-video` and `--proof-local media` both exited 0 with `CONSUMER_PROOF_NATIVE_RESULT ok`.
