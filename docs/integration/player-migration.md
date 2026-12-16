# Player migration

DuoSpool’s player priorities are LibFuturo Player and RetroArch. Both routes
passed the authored-fixture acceptance checks, and the custom AppKit player
is deprecated. Its checks run on demand. The native fixture proof binds the
PC Engine I/O value, while the custom app defaults to TurboGrafx-16. Run
focused desktop coverage with
`sh consumer/build-macos.sh --proof-local tracer`, `ui-shell` or `ui`. Use
`DUOSPOOL_NATIVE_DESKTOP=1 sh scripts/check --stage native-host` for the
full legacy desktop check.

| Legacy custom-player check | What it observes | Replacement coverage |
| --- | --- | --- |
| `fixture` and `pacing` | Authored `consumer-io` guest cues, keyboard mapping, reset, focus-release and synthetic audio | Headless guest input and release checks, plus observed logical transitions and reset in both actual players. AppKit-specific focus and queue checks remain on demand. |
| `media-video` | Malformed and lost DSVR records, decoded pixel values and complete frames | Headless record and raw-video checks. Both actual players observe complete fixture frames with the expected dimensions, formats and cues in both modes. |
| `media` | PCM validation, conversion, bounded ring, render, underflow and overflow | Headless PCM oracle and each actual player's meaningful stereo output. AppKit ring diagnostics remain on demand. |
| `tracer` and `pacing-app` | A relocated installed build with an authored fixture, complete frame, audio callback, teardown and bounded timing diagnostics | Installed LibFuturo and isolated RetroArch verified software output and teardown. Legacy AppKit timing diagnostics remain available on demand. |
| `ui-shell` and `ui` | Picker admission, cancellation and recovery, focus release, reset, and repeated launch/open/reset/quit | Installed LibFuturo verified its own picker completion, refusal continuity, error and retry. RetroArch verified its own content entry and lifecycle. Legacy UI checks remain available on demand. |

## Portable authored-fixture coverage

Run these stages from the repository root, or run the complete `sh scripts/check`.
Each stage can rebuild its own prerequisites.

| Behavior | Command | What the check observes |
| --- | --- | --- |
| Guest input and release | `sh scripts/check --stage consumer-proof` | The relocated C consumer runs fresh `consumer-io` machines and reads guest byte `FE` for Button I and `FF` after release. Absent and wrong input fail the same guest check. |
| Complete raw video and bounded records | `sh scripts/check --stage consumer-proof` | A complete DSVR frame after guest readiness has active x=24, width 256, index 15 and color `0x0166`. The small and invalid sink cases exercise whole-record loss and typed buffer refusal. |
| Meaningful raw stereo PCM | `sh scripts/check --stage conformance` | `audio_tone_sel0` judges the authored `psg-tone` activity, sample levels and cycle. `audio_tone_pan01` checks stereo channel isolation. The audio controls reject empty, silent, constant and swapped output. |
| Format refusals | `sh scripts/check --stage conformance` and `sh scripts/check --stage headless` | Conformance cases such as `ref_size_8192` and `ref_header_copier512` check typed HuCard admission refusals. The headless matrix includes missing, truncated and corrupt captured artifacts and malformed manifests. |
| Both effective I/O bindings | `sh scripts/check --stage conformance` and `sh scripts/check --stage console` | `io_probe_d6_0` observes guest bit value `00` and path marker `01`. `io_probe_d6_1` observes `40` and marker `02`. The libretro harness ties named options and reset application to the expected frame outcomes. |

The shared `console` stage checks the libretro and LibFuturo defaults and
explicit headless bindings. Its runtime matrix exercises both console
outcomes on the gate and preview libretro modules. `console-negatives` checks
source-binding faults, malformed evidence, and a module that ignores the
console choice. The relocated installed C consumer runs separately under
`consumer-proof`, with controls under `consumer-negatives`.

For an absence check, make a fresh disposable checkout of the revision being
tested. Remove `consumer/macos/` and `consumer/build-macos.sh` from that copy,
confirm both paths are absent, and run each stage with `--timing`.

```sh
for stage in console console-negatives libfuturo libfuturo-negatives consumer-proof consumer-negatives; do
  sh scripts/check --stage "$stage" --timing || exit "$?"
done
```

In a separate intact checkout, run `sh scripts/check --timing` for the full
headless gate. Save the receipts before removing the disposable checkouts.

The on-demand `media-video` suite still exercises AppKit's own malformed
record parser. The portable checks cover the raw stream, sink contract and
record loss. The frontend run below covers the complete software recording.

## Installed-player verification

| Route | Evidence | Remaining coverage |
| --- | --- | --- |
| Local LibFuturo Player candidate on macOS arm64 | The pinned, relocated Player and SDK exposed both guest I/O choices. Both modes delivered complete fixture output, meaningful stereo playback, press and release, reset, close and fresh reopen. Cancellation and early refusal preserved progress, and a later core error permitted retry. [Candidate identity and console proof](../evidence/v1.13/libfuturo-player.md) · [Installed acceptance](../evidence/v1.13/libfuturo-player-acceptance.md) | Stock Player 0.2.0 is a separate build. This local candidate's software observations leave physical devices and rendered picker keyboard navigation outside the run. |
| RetroArch 1.22.2 on Linux arm64 | The isolated actual frontend recorded complete frames, meaningful stereo PCM and logical Button I, II and Right presses and releases in both modes. Both modes reset, closed, quit, reopened and refused malformed-size content. The guest's PC Engine probe stayed black and the TurboGrafx-16 probe drew. [Reproduction and observed results](../evidence/v1.13/retroarch-fixture.md) | The software capture leaves workstation focus transitions and physical controller behavior outside this run. |

The legacy keyboard-picker failure occurred when the custom AppKit test
opened its picker before quit. It remains an open behavior of the deprecated
app. RetroArch passed with its own content entry point. LibFuturo passed its
Open action, attached picker sheet, and registered app-side completion with
controlled selections and cancellation, followed by a visible error on a
later core refusal. The earlier AppKit failure is superseded for routine
acceptance by the supported routes' own checks.

## Legacy AppKit removal inventory

The full gate and its Linux CI wrapper dispatch only the retained checks.
Run the legacy source proof with `sh scripts/check --stage appkit-console`
and its fault controls with `sh scripts/check --stage appkit-console-negatives`.
These stages check the AppKit binding selection, product and proof values,
and expected neutral pad bytes (`BF` and `FF`). They need the legacy source
and run without a macOS build or window. The native fixture, marker and
callback controls, production build, and desktop proof also remain on demand.

Full removal would retire the reproducible standalone native macOS fallback.
The DuoSpool route was verified in the pinned local LibFuturo Player candidate.
Stock Player 0.2.0 lacks that route. The adoption and fallback decision stays
open. [Local package handoff](../evidence/v1.14/libfuturo-handoff.md)

Candidates for later removal:

- The standalone app and media layer in `consumer/macos/`, including
  `PlayerApp.m`, `MachineSession.m`, `HostMedia.m` and `AudioRender.c`.
- The native build wrapper in `consumer/build-macos.sh`, its native branch
  in `scripts/consumer-proof`, and the legacy checker and explicit stage
  dispatch in `scripts/native-host-check` and `scripts/check`.
- The picker and lifecycle XCTest project, `consumer/macos/ui-proof.sh`,
  native fixture and media tests, and AppKit-only pacing, ring and tracer
  diagnostics. Keep the portable fixture sources, raw media and conformance
  checks, and published historical evidence.

Use a relevant path filter or manual invocation for player-specific checks.
Add recurring hosted work only where it provides distinct evidence.
