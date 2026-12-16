# Player migration

DuoSpool’s player priorities are LibFuturo Player and RetroArch. The routine
macOS gate keeps the custom player's isolated fixture and media coverage and
runs without an app window. The hosted gate already runs on Ubuntu. The native
fixture proof binds the PC Engine I/O value, while the custom app defaults to
TurboGrafx-16. Run any
remaining custom-player desktop coverage on demand and only when it answers
a question about an affected path.

| Custom-player check | What it proves today | Where coverage belongs |
| --- | --- | --- |
| `fixture` and `pacing` | Authored `consumer-io` guest sees neutral, I and II transitions, asserts expected raw cues and PCM, and exercises queue, focus-release, reset and frame-delivery behavior with synthetic audio | Carry guest-visible input, complete frame and raw PCM expectations into headless checks. Keep queue, polling, held-button release and reset at each player seam. |
| `media-video` | Checks malformed and lost DSVR records, decoded pixel values and complete frames | Keep format and raw-video checks headless. Exercise the actual player's pixel format, dimensions, full-frame delivery and output in both console modes. |
| `media` | Checks PCM counter validation, conversion, bounded ring and render behavior with synthetic requests, including underflow and overflow | Keep the guest PCM oracle headless. At each actual player, assert audio format, meaningful nonempty output and correct behavior through stop or reload. AppKit ring-specific checks follow the custom player out only after its retirement. |
| `tracer` and `pacing-app` | Checks a relocated installed build, authored fixture identity, a complete native frame, a real audio callback, teardown and bounded timing diagnostics | Verify installed LibFuturo Player and isolated RetroArch produce video and audio and stop cleanly. Keep AppKit timing on demand until the new paths have equivalent player-level evidence. |
| `ui-shell` and `ui` | App-side picker admission, cancellation, refusal/recovery, real keyboard event mapping, release on focus loss, reset, startup failure, quit while busy, and repeated launch/open/reset/quit | Prove content lifecycle and input at the respective player entry point. Keep AppKit picker and lifecycle checks on demand during migration. The old suite exercises the app-side picker seam. |

## Installed-player verification

| Route | Evidence | Remaining coverage |
| --- | --- | --- |
| LibFuturo Player 0.2.0 on macOS arm64 | The installed executable links its built-in cores and has no DuoSpool profile or loadable adapter entry point. The public player source likewise has no HuCard dispatch. A separate macOS headless adapter check linked against a fresh installed DuoSpool archive and matched video and nonzero stereo PCM against the direct C path. The authored fixture showed neutral, Button I, and release in that adapter check. | Register DuoSpool in the player and its matching relocated SDK. Expose and verify explicit PC Engine and TurboGrafx-16 choices. The current DuoSpool LibFuturo adapter selects TurboGrafx-16 only. |
| RetroArch 1.22.2 on Linux arm64 | The actual RetroArch frontend loaded the optimized DuoSpool libretro module in an isolated container using SDL dummy video/audio and the test joypad driver. In both modes, the authored `consumer-io` fixture recorded 105 complete 256×240 frames and 196,326 stereo sample frames, with nonzero, time-varying PCM. The recording showed Button I, Button II, Right, and release in order. Reset restored the neutral frame after input. Close unloaded the core, quit exited cleanly, and a fresh process reopened the fixture. A malformed-size HuCard was refused. | Workstation focus transitions and a physical controller were outside the headless run. The coverage comparison does not require a physical observation for the current LibFuturo integration gap. |

The RetroArch run selected the two console values through `duospool_console`
before launch. A separate `io-probe` capture in each mode produced distinct
whole-frame video digests with equal PCM digests. The `consumer-io` PCM was
nonempty and time-varying. These observations are E0 for the named fixtures and
software capture path. There was no visible workstation window or Deck run.
[RetroArch command-line guide](https://docs.libretro.com/guides/cli-intro/) ·
[RetroArch test joypad source](https://github.com/libretro/RetroArch/blob/v1.22.2/input/drivers_joypad/test_joypad.c) ·
[LibFuturo player routing source](https://github.com/szTheory/libfuturo/blob/2ccbab43f35119ed3d374e9c799a386bf0401d56/src/macos-host/LFHostSession.m)

The legacy picker failure occurred when the custom AppKit test opened its
picker with the keyboard before quit. RetroArch completed using its own
content entry point. LibFuturo Player has a separate picker implementation.
Its DuoSpool verification is blocked by the missing profile and package
integration before picker behavior can be exercised. The legacy desktop suite
stays on demand. Formal deprecation and removal wait for a working LibFuturo
Player route and closure of any remaining player-level acceptance gaps.

## Sequence

1. Reuse `consumer-io`, `psg-tone`, and existing refusal controls. Cross-reference
   portable `headless`, `consumer-proof`, and conformance results against the
   table. Add focused headless assertions only where the current tests leave
   gaps. Compare nonempty output under explicit PC Engine and TurboGrafx-16
   bindings. The libretro console gate already exercises both values, media
   and option application on reset. Preserve those assertions as baselines.
2. Exercise the actual LibFuturo Player against its installed DuoSpool
   module, including boot/reset/close, content refusal, video, audio and
   controller input. The current LibFuturo fit-check proves a pinned adapter
   contract with a TurboGrafx-16 default. The player path and an explicit
   PC Engine selection still need evidence.
3. Exercise isolated RetroArch with temporary configuration and saves.
   Script each console selection, controller press and release, content
   load/reset/unload/reload, and process termination. Verify nonempty video
   and PCM against the corresponding fixture expectations. The libretro
   harness verifies the module boundary. RetroArch must prove the frontend
   path. Prefer headless drivers. If a visible test needs a window, label it
   DuoSpool and close it at teardown. Run physical controller, display and
   device checks in the Deck session.
4. Deprecate the custom player after the supported player checks cover the
   remaining acceptance behavior. Then remove its AppKit entry point, native
   build wrapper, picker and lifecycle XCTest project, and host-only pacing
   and audio diagnostics and gate hooks. Preserve the portable fixtures,
   migrated assertions, and historical evidence. Any custom-only checks still
   needed before deprecation stay available through the documented on-demand
   commands.

Use a relevant path filter or manual invocation for any remaining
player-specific verification during migration. Add recurring hosted work
only where it provides distinct evidence.
