---
phase: 12-native-macos-local-play
plan: "03"
subsystem: host
tags: [macos, objective-c, installed-consumer, input-fifo, fixture-oracle, appkit]
status: complete

# Dependency graph
requires:
  - phase: 12-native-macos-local-play
    provides: Relocated installed AppKit host, native tracer, and app-side picker proof
provides:
  - Independent guest pad, outcome, palette and software-tone cues in the owned 0BSD fixture
  - Bounded generation-scoped worker input FIFO with focus-loss priority and newest-level reconciliation
  - Installed fixture oracle covering neutral, Button I, II, release, chord, ordering, queue pressure and reset
affects: [12-04, 12-05, native-host, consumer-proof, scripts-check]

# Actuals (#2632), measured from the plan ledger at summary authoring time.
actuals:
  tokens: 15400
  tasks: 2
  commits: 2
  plan_head_before: 89f36a07a1c7e65663787e93ef7106992e809c6c
  plan_head_after: 52a518ff025dc74d8d0587a8b06c50d1b72ff48e

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Generation-scoped 64-entry input FIFO applies one port-1 mask per positive run at the returned machine time.
    - Proof-only guest RAM, input acknowledgement, raw palette and raw PCM observations travel through DSHostObservation.
    - A standalone fixture oracle drives the production session with a proof-only counter audio sink.

key-files:
  created:
    - consumer/macos/FixtureTests.m
  modified:
    - fixtures/src/consumer_io.s
    - fixtures/src/consumer_io.checks
    - fixtures/manifest/consumer_io.toml
    - consumer/macos/MachineSession.m
    - consumer/macos/PlayerHost.h
    - consumer/macos/PlayerApp.m
    - consumer/build-macos.sh
    - scripts/consumer-proof
    - scripts/check

key-decisions:
  - "The worker FIFO preserves arrival order and dedupes repeated levels; ordinary saturation keeps the newest desired level and reconciles it after the queue drains."
  - "Focus loss clears abandoned queued masks and forces a zero at the next positive boundary even when the FIFO is full."
  - "The fixture oracle stubs only the audio device with a frame counter; the production session, FIFO, peeks and frame assembly are unchanged, and device audio evidence stays with plans 12-04/12-05."
  - "Guest RAM, raw palette and PCM observations are compiled only under DS_HOST_PROOF, so normal game code has no fixture-dependent checks."

patterns-established:
  - "Proof-only observations are attached to the existing generation-guarded DSHostObservation rather than a new public API."
  - "A standalone native test runs the production worker under dispatch_main so the main queue services start/stop barriers without an AppKit application."

requirements-completed: [INPUT-03, HOST-04, EVID-03, RIGHTS-02]

coverage:
  - id: D1
    description: "The owned 0BSD fixture exposes distinct neutral, Button I, other-mask and release-after-hold outcomes with palette and software-tone cues, and keeps its Phase 11 readiness, raw pad and video literals."
    requirement: INPUT-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage fixtures; sh scripts/check --stage consumer-proof"
        status: pass
    human_judgment: false
  - id: D2
    description: "The production worker applies a bounded generation-scoped input FIFO with order preservation, repeat dedupe, queue-pressure reconciliation, focus-loss priority and fresh-generation clearing."
    requirement: HOST-04
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local fixture"
        status: pass
    human_judgment: false
  - id: D3
    description: "The installed fixture oracle asserts literal guest RAM outcomes, input acknowledgement times, raw palette changes and nonzero raw PCM, with a fail-first wrong-expected control."
    requirement: EVID-03
    verification:
      - kind: integration
        ref: "sh consumer/build-macos.sh --proof-local fixture; sh scripts/check"
        status: pass
    human_judgment: false
  - id: D4
    description: "The fixture manifest tracks the regenerated image identity and 0BSD terms with the existing source recipe; no generated image is committed."
    requirement: RIGHTS-02
    verification:
      - kind: integration
        ref: "sh scripts/fixture-check --partial --root . --used <scratch>/fixtures-authored.used"
        status: pass
    human_judgment: false

metrics:
  duration: "Not captured in this continuation; focused fixture proof and the full gate completed"
  completed: 2026-12-08
  status: complete
---

# Phase 12 Plan 03: Native macOS Local Play Summary

**Bounded installed-worker input delivery with an authored 0BSD fixture oracle for neutral, I, II, release, chord, ordering, queue and reset evidence**

## Performance

- **Duration:** Not captured in this continuation.
- **Completed:** 2026-12-08.
- **Tasks:** 2.
- **Files modified:** 10 (1 created, 9 modified).

## Accomplishments

- Extended `consumer_io.s` with an authored outcome byte at work-RAM `$0411` and a complete SEL direction byte at `$0412`, plus distinct palette entries (`$0166`/`$0038`/`$0007`/`$01C0`) and a low-gain software PSG cue for neutral, Button I, another nonzero mask and release-after-hold. Fixture id 30, `DSV_CHECKS=1`, the `$1F00` readiness block and the `$0410` raw pad byte remain.
- Replaced the last-mask atomic in `DSMachineSession` with a 64-entry generation-scoped FIFO. It preserves arrival order, dedupes repeated levels, applies one port-1 mask per positive run at the returned `machine_time`, reconciles the newest desired level after ordinary saturation, and prioritizes a zero after focus loss.
- Added proof-only observations for guest pad/outcome/direction bytes, input acknowledgement time/generation/mask, queue and lost transition counters, raw palette and raw PCM. Normal builds compile none of them.
- Added `FixtureTests.m`, a standalone installed oracle that drives the production session through neutral, correct I, wrong II, release, chord, unknown/empty batch, rapid same-boundary ordering, queue pressure, focus loss and generation reset, with a fail-first wrong-expected control.
- Wired `consumer/build-macos.sh --build-fixture-test`, the `consumer-proof` fixture dispatch, and the `scripts/check` native-host fixture assertions.

## Task Commits

1. **Task 12-03-01: Give the existing 0BSD guest independent pad, presentation and tone cues** — `984153d`.
2. **Task 12-03-02: Exercise the worker's bounded input path with literal guest observations** — `52a518f`.

## Files Created/Modified

- `fixtures/src/consumer_io.s` — authored outcome/direction bytes, palette transitions and software tone.
- `fixtures/src/consumer_io.checks` — independent state/palette/tone rationale and model-assumption labels.
- `fixtures/manifest/consumer_io.toml` — regenerated size/SHA identity, meaning and 0BSD terms.
- `consumer/macos/MachineSession.m` — bounded generation-scoped FIFO, focus-loss priority, proof-only observations.
- `consumer/macos/PlayerHost.h` — `enqueueFocusLoss` and proof-only observation properties.
- `consumer/macos/PlayerApp.m` — distinct focus-loss handler wiring.
- `consumer/macos/FixtureTests.m` — standalone installed fixture input oracle.
- `consumer/build-macos.sh` — `--build-fixture-test` mode.
- `scripts/consumer-proof` — fixture proof mode, source copy and marker inventory.
- `scripts/check` — native-host fixture run and fail-closed mode updates.

## Decisions Made

- The FIFO dedupes only repeated levels, so a rapid press-then-release sequence still reaches the guest in arrival order.
- Ordinary saturation drops the newest transition from the bounded queue but keeps it as the authoritative desired level for post-drain reconciliation, counting the loss.
- Focus loss is a distinct signal (`enqueueFocusLoss`) from an ordinary key release, so it can discard abandoned masks and force zero even under queue pressure.
- The fixture test uses a proof-only counter audio sink: this task owns input, guest RAM and raw cue evidence, while the device render path belongs to plans 12-04 and 12-05.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Wired the focus-loss seam and the installed fixture proof mode beyond the plan's task file list**
- **Found during:** Task 12-03-02.
- **Issue:** The plan's must-haves require a focus-loss zero distinct from an ordinary release and a runnable `--proof-local fixture` mode, but the task file list named only `MachineSession.m` and `FixtureTests.m`.
- **Fix:** Added `enqueueFocusLoss` and the proof-only observation properties to `PlayerHost.h`, wired the guest view's distinct focus-loss handler in `PlayerApp.m`, added `--build-fixture-test` to `consumer/build-macos.sh`, dispatched the fixture mode in `scripts/consumer-proof`, and updated the native-host fixture assertions in `scripts/check`.
- **Files modified:** `consumer/macos/PlayerHost.h`, `consumer/macos/PlayerApp.m`, `consumer/build-macos.sh`, `scripts/consumer-proof`, `scripts/check`.
- **Verification:** `sh consumer/build-macos.sh --proof-local fixture` and the full `sh scripts/check` passed.
- **Committed in:** `52a518f`.

**2. [Rule 1 - Bug] Observed the neutral palette before changing the input state**
- **Found during:** Task 12-03-02 fixture-proof run.
- **Issue:** The first fixture-proof run pressed Button I before the first complete raw frame exposed the neutral `$0166` palette, so the neutral-palette assertion failed even though the fixture was correct.
- **Fix:** Added a bounded wait for `proofRawPaletteValid && proofRawPalette == $0166` before the first input transition, and corrected the palette summary print.
- **Files modified:** `consumer/macos/FixtureTests.m`.
- **Verification:** The focused fixture proof then passed all cases.
- **Committed in:** `52a518f`.

---

**Total deviations:** 2 auto-fixed (1 blocking wiring, 1 test-timing bug).
**Impact on plan:** The wiring deviations are required for the planned focus-loss semantics and the plan's own verify commands. No core behavior, public API or fixture scope was added.

## Issues Encountered

- The fixture oracle's audio device is intentionally a counter sink; device audio remains unverified by this plan and is owned by plans 12-04 and 12-05. This is evidence scoping, not a failure.
- The full gate ran on the combined task-1 and task-2 tree; both task commits are ancestors of the passing tree.

## User Setup Required

None — no external service, package installation, owner content, signing or publication was used.

## Next Phase Readiness

- The native host can depend on a literal guest outcome and media source cue with a bounded ordered input path.
- Plan 12-04 can build the device media tests on the same production session and proof-only observation seam.

---
*Phase: 12-native-macos-local-play*
*Completed: 2026-12-08*

## Self-Check: PASSED

- Summary file exists at the planned path.
- Task commits `984153d` and `52a518f` are ancestors of `HEAD`.
- Full `sh scripts/check` exited 0 with `fixtures PASS`, `consumer-proof PASS`, `consumer-negatives PASS`, `native-host PASS` and `CHECK RESULT PASS`.
- The focused `sh consumer/build-macos.sh --proof-local fixture` exited 0 with `CONSUMER_PROOF_NATIVE_RESULT ok mode=fixture`.
