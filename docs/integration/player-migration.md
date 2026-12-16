# Player migration

DuoSpool’s player priorities are LibFuturo Player and RetroArch. The routine
macOS gate keeps the custom player's isolated fixture and media coverage and
runs without an app window. The hosted gate already runs on Ubuntu. The native fixture proof binds the PC
Engine I/O value, while the custom app defaults to TurboGrafx-16. Run any
remaining custom-player desktop coverage on demand and only when it answers
a question about an affected path.

| Custom-player check | What it proves today | Where coverage belongs |
| --- | --- | --- |
| `fixture` and `pacing` | Authored `consumer-io` guest sees neutral, I and II transitions, asserts expected raw cues and PCM, and exercises queue, focus-release, reset and frame-delivery behavior with synthetic audio | Carry guest-visible input, complete frame and raw PCM expectations into headless checks. Keep queue, polling, held-button release and reset at each player seam. |
| `media-video` | Checks malformed and lost DSVR records, decoded pixel values and complete frames | Keep format and raw-video checks headless. Exercise the actual player's pixel format, dimensions, full-frame delivery and output in both console modes. |
| `media` | Checks PCM counter validation, conversion, bounded ring and render behavior with synthetic requests, including underflow and overflow | Keep the guest PCM oracle headless. At each actual player, assert audio format, meaningful nonempty output and correct behavior through stop or reload. AppKit ring-specific checks follow the custom player out only after its retirement. |
| `tracer` and `pacing-app` | Checks a relocated installed build, authored fixture identity, a complete native frame, a real audio callback, teardown and bounded timing diagnostics | Verify installed LibFuturo Player and isolated RetroArch produce video and audio and stop cleanly. Keep AppKit timing on demand until the new paths have equivalent player-level evidence. |
| `ui-shell` and `ui` | App-side picker admission, cancellation, refusal/recovery, real keyboard event mapping, release on focus loss, reset, startup failure, quit while busy, and repeated launch/open/reset/quit | Prove content lifecycle and input at the respective player entry point. Keep AppKit picker and lifecycle checks on demand during migration. The old suite exercises the app-side picker seam. |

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
