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
| LibFuturo Player 0.2.0 on macOS arm64 | The installed executable links its built-in cores and has no DuoSpool profile or loadable adapter entry point. The public player source likewise has no HuCard dispatch. A separate macOS headless adapter check linked against a fresh installed DuoSpool archive and matched video and nonzero stereo PCM against the direct C path. The authored fixture showed neutral, Button I, and release in that adapter check. | Register DuoSpool in the player and its matching relocated SDK. Expose and verify explicit PC Engine and TurboGrafx-16 choices. The current DuoSpool LibFuturo adapter selects TurboGrafx-16 only. |
| RetroArch 1.22.2 on Linux arm64 | The isolated actual frontend recorded complete frames, meaningful stereo PCM and logical Button I, II and Right presses and releases in both modes. Both modes reset, closed, quit, reopened and refused malformed-size content. The guest's PC Engine probe stayed black and the TurboGrafx-16 probe drew. [Reproduction and observed results](../evidence/v1.13/retroarch-fixture.md) | The software capture leaves workstation focus transitions and physical controller behavior outside this run. |

The installed LibFuturo route and the headless fit-check use separate entry
points. [LibFuturo Player routing source](https://github.com/szTheory/libfuturo/blob/2ccbab43f35119ed3d374e9c799a386bf0401d56/src/macos-host/LFHostSession.m)

The legacy picker failure occurred when the custom AppKit test opened its
picker with the keyboard before quit. RetroArch completed using its own
content entry point. LibFuturo Player has a separate picker implementation.
Its DuoSpool verification is blocked by the missing profile and package
integration before picker behavior can be exercised. The legacy desktop suite
stays on demand. Formal deprecation and removal wait for a working LibFuturo
Player route and closure of any remaining player-level acceptance gaps.

## Remaining migration work

1. Register DuoSpool in a matching LibFuturo Player and SDK. Verify a clean
   local installation and guest-visible selection of both console bindings.
2. Verify installed Player video, audio, logical input and content lifecycle
   in both modes. Retain the on-demand AppKit desktop checks until the
   supported routes meet equivalent acceptance.
3. After acceptance, deprecate AppKit, remove redundant routine gate wiring,
   and inventory the AppKit entry point, build wrapper, picker and lifecycle
   XCTest project, and host-only pacing and audio diagnostics for later removal.
   Preserve the portable fixtures and historical evidence.

Use a relevant path filter or manual invocation for player-specific checks.
Add recurring hosted work only where it provides distinct evidence.
