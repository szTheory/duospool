<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# macOS player (deprecated)

This page covers the old AppKit player and its checks, which are kept for on-demand use. To play DuoSpool, use [RetroArch](../README.md#try-it) instead.

## Checks

The custom AppKit player is deprecated. Its macOS checks run on demand
using `--stage native-host` for relocated fixtures and media without an app
window, `--stage native-host-negatives` for marker and callback controls, and
`--stage native-production-build` to compile the app. The stages report a
platform skip outside macOS. The source-only `--stage appkit-console` and
`--stage appkit-console-negatives` run on any gate platform. For the full
legacy desktop suite, run:

```sh
DUOSPOOL_NATIVE_DESKTOP=1 sh scripts/check --stage native-host
```

For a focused desktop check, use `sh consumer/build-macos.sh --proof-local tracer`, `ui-shell`, or `ui`.
See the [player migration coverage map](integration/player-migration.md)
for the LibFuturo Player and RetroArch verification.

## Local play

The native host is a separate Objective-C/AppKit application built only against the installed package and macOS system
frameworks. It is not part of the portable gate's tool prerequisites.

Normal local use:

```
sh scripts/pkg-install --out DIR          # make an installed prefix
PKG_CONFIG_LIBDIR=DIR/prefix/lib/pkgconfig sh consumer/build-macos.sh --build OUT
open OUT/DuoSpool.app
```

`build-macos.sh --build` needs an installed prefix through `PKG_CONFIG_LIBDIR`; it does not link the repository's source or
build trees. In the window, **Open HuCard…** (⌘O) selects one file, **Reset Guest** (⌘R) reboots the same volatile selection,
and **Quit** (⌘Q) ends the session. **Z** is Button I, **X** is Button II, the arrow keys are directions, and window or app
focus loss releases every held button. The selected file is read-only and is never modified; its path is not displayed or
logged, and no bookmark, recent entry or payload copy is stored.

The native proof runs the same installed build through `sh consumer/build-macos.sh --proof-local MODE`, where `MODE` is
`tracer`, `fixture`, `pacing`, `pacing-app`, `media-video`, `media`, `ui-shell`, `ui`, `headless` or `all`. It installs the package and builds the fixture into a
private `/private/tmp/duospool-macos-proof.*` scratch, then runs `scripts/consumer-proof native` against that relocated copy.
The `ui` mode runs the XCTest lifecycle: real keyboard events, a proof-only held key released by window focus loss, a fresh
reset generation, a deleted-selection refusal and recovery, startup failure, quit during the session, and three
launch/open/reset/quit cycles. The rendered system `NSOpenPanel` window is not controllable by XCUIAutomation on this host;
the proof exercises the production app-side panel configuration and completion path and labels rendered-panel interaction
unverified. The UI interval takes a bounded `/private/tmp/duospool-macos-ui-lock`, so concurrent invocations serialize or
report a named timeout.

Prerequisites for the native proof: macOS, Xcode with `xcrun` and a macOS SDK,
`pkgconf` or `pkg-config`, and `ca65`/`ld65` for the fixture build. Desktop modes also need an
interactive GUI session. A missing harness is a typed error, distinct from
a content refusal.

Evidence limits: the acceptance content is the project-authored 0BSD `consumer_io` fixture only. Every native result is E0
repeatability for that fixture and the software render path. A complete frame, a device callback or a matching hash does not
establish hardware accuracy, analog output, pitch or timing, game compatibility, or rendered-panel coverage. No owner game,
firmware, disc image or third-party payload is used, and no signing, notarization, packaging for distribution, publication or
release is performed.

## Pacing diagnostics

Run `sh consumer/build-macos.sh --proof-local pacing` for fresh headless
fixture traces and semantic controls. Run `sh consumer/build-macos.sh
--proof-local pacing-app` in a GUI session for a bounded background run
through the ordinary AppKit draw and source-node audio paths. Each trace
records build and fixture identity, bindings, and the one-shot input
schedule. Host times are monotonic nanoseconds and emulated times are
master clocks. Set `DUOSPOOL_PACING_RUNS=5` to compare five fresh app sessions.
The report attributes the first responsive frame, first
responsive receipt, and first responsive draw separately.

The headless sink is synthetic. AppKit draw and source-node callback
observations are E0 host evidence. Physical display and audible output
are outside these diagnostics. See the [fixture pacing evidence](evidence/v1.10/native-pacing.md).
