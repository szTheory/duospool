<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# Headless input-to-video latency

The project-authored controller fixture first changed the video callback on
call 30 when Button I was asserted on call 30. Both TurboGrafx-16 and PC Engine
options gave that result on a Deck and on a workstation. The original probe
ran 60 calls per trial, with two neutral controls and two press trials per
mode. All callback digests matched between platforms for these trials.
[The headless fixture checker](../../../hosts/libretro/README.md#fixture-input-delay)
also moves the press to call 31, runs a neutral control and checks that Button
II changes the fixture without producing its Button I signal.

A separate sweep on the authored fixture used 263 raster lines at 1,365
master clocks per line. The first guest button read responded 12–266 clocks
after the scheduled press. The first changed visible line among rows 1–239
arrived 365–34,125 clocks after the press. Late presses reached the next
video frame because the active window had closed. The adapter carries raster
line 0 across calls. Visible row 0 of this fixture starts at raster line 17.

The original fixture's audio stayed equal at matching sample indices. In a
scratch variant that emits an audio cue on Button I, the first changed sample
was 387 master clocks after the input stamp and the same call delivered
1,870 stereo frames. The batch ended 358,998 master clocks after the stamp.

Libretro and LibFuturo added zero whole video frames on the measured fixture
paths. The native macOS headless check verified pad handling and raw output.
Native macOS poll-to-present timing remains unmeasured.

One private gameplay experiment compared the first changed raw frame with
the first changed libretro callback. They occurred in the same run. The
result gave no reason to change adapter timing. The same-call fixture
baseline applies to the authored fixture at call boundaries. It establishes
neither sub-frame behavior nor retail gameplay latency. Physical
button-to-screen latency, including controller, frontend and display delays,
remains unmeasured. These are E0 observations with no hardware, accuracy or
compatibility claim. A new Deck comparison is unnecessary for this finding.
