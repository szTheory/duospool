# Player migration

DuoSpool’s player priorities are LibFuturo Player and RetroArch. The routine
macOS gate keeps the custom player's isolated fixture and media coverage and
runs without an app window. The hosted gate already runs on Ubuntu. The native
fixture proof binds the PC Engine I/O value, while the custom app defaults to
TurboGrafx-16. Run focused desktop coverage on demand with
`sh consumer/build-macos.sh --proof-local tracer`, `ui-shell` or `ui`. Use
`DUOSPOOL_NATIVE_DESKTOP=1 sh scripts/check --stage native-host` for the
full legacy desktop check.

| Custom-player check | What it proves today | Where coverage belongs |
| --- | --- | --- |
| `fixture` and `pacing` | Authored `consumer-io` guest sees neutral, I and II transitions, asserts expected raw cues and PCM, and exercises queue, focus-release, reset and frame-delivery behavior with synthetic audio | Carry guest-visible input, complete frame and raw PCM expectations into headless checks. Keep queue, polling, held-button release and reset at each player seam. |
| `media-video` | Checks malformed and lost DSVR records, decoded pixel values and complete frames | Keep format and raw-video checks headless. Exercise the actual player's pixel format, dimensions, full-frame delivery and output in both console modes. |
| `media` | Checks PCM counter validation, conversion, bounded ring and render behavior with synthetic requests, including underflow and overflow | Keep the guest PCM oracle headless. At each actual player, assert audio format, meaningful nonempty output and correct behavior through stop or reload. AppKit ring-specific checks follow the custom player out only after its retirement. |
| `tracer` and `pacing-app` | Checks a relocated installed build, authored fixture identity, a complete native frame, a real audio callback, teardown and bounded timing diagnostics | Verify installed LibFuturo Player and isolated RetroArch produce video and audio and stop cleanly. Keep AppKit timing on demand until the new paths have equivalent player-level evidence. |
| `ui-shell` and `ui` | App-side picker admission, cancellation, refusal/recovery, real keyboard event mapping, release on focus loss, reset, startup failure, quit while busy, and repeated launch/open/reset/quit | Prove content lifecycle and input at the respective player entry point. Keep AppKit picker and lifecycle checks on demand during migration. The old suite exercises the app-side picker seam. |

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

The on-demand `media-video` suite still exercises AppKit's own malformed
record parser. The portable checks cover the raw stream, sink contract and
record loss. The frontend run below covers the complete software recording.

## Installed-player verification

| Route | Evidence | Remaining coverage |
| --- | --- | --- |
| Local LibFuturo Player candidate on macOS arm64 | The relocated Player and matching SDK were built from a pinned source with the opt-in DuoSpool route. The Console and Open actions delivered a visible TurboGrafx-16 cue and eight complete black PC Engine frames for the authored probe. [Installed candidate evidence](../evidence/v1.13/libfuturo-player.md) | Full Player media, logical input and content lifecycle acceptance remain pending. The stock Player 0.2.0 is a separate build without the DuoSpool route. |
| RetroArch 1.22.2 on Linux arm64 | The isolated actual frontend recorded complete frames, meaningful stereo PCM and logical Button I, II and Right presses and releases in both modes. Both modes reset, closed, quit, reopened and refused malformed-size content. The guest's PC Engine probe stayed black and the TurboGrafx-16 probe drew. [Reproduction and observed results](../evidence/v1.13/retroarch-fixture.md) | The software capture leaves workstation focus transitions and physical controller behavior outside this run. |

The legacy picker failure occurred when the custom AppKit test opened its
picker with the keyboard before quit. RetroArch completed using its own
content entry point. The installed LibFuturo candidate's authored probe
used the Player's Open action with a fixture URL supplied at its picker
response boundary. The broader cancellation, failure and retry behaviors
remain part of acceptance. The legacy desktop suite stays on demand.

## Remaining migration work

1. Verify installed Player video, audio, logical input and content lifecycle
   in both modes. Retain the on-demand AppKit desktop checks until the
   supported routes meet equivalent acceptance.
2. After acceptance, deprecate AppKit, remove redundant routine gate wiring,
   and inventory the AppKit entry point, build wrapper, picker and lifecycle
   XCTest project, and host-only pacing and audio diagnostics for later removal.
   Preserve the portable fixtures and historical evidence.

Use a relevant path filter or manual invocation for player-specific checks.
Add recurring hosted work only where it provides distinct evidence.
