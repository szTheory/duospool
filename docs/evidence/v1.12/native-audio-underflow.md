# Native macOS fixture audio underflow

One of five device sessions had a steady short fill of 154 source frames,
about 1.38 ms at the declared source rate. All five had a startup short fill,
four of 169 frames and one of 681 frames. The steady short fill occurred at a normal
request size shortly before the next PCM push. The observed timing did not
establish a repeatable worker or output fault. Playback behavior stays as it was.

## Capture

The installed-consumer proof uses a fresh process and machine, AppKit without
activation, and the project-authored 0BSD consumer-io HuCard. The sampled
build was the arm64 proof app on macOS 26.6.2, executable SHA-256
`58001a12a35e9aa845af22372df5c869680d16aa828dbfd180117fa9baa20aa8`.
The 262,144-byte fixture SHA-256 was
`76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb`.

The proof bound `pce-hucard-2btn@1` and the plain mapper with
`io_1000_d6_value=1`, `io_1000_d7_value=1`, `lines_per_frame=262`,
`psg_tick_divisor=6`, `content_byte_order=pce`,
`content_copier_header=refuse` and `powerup_policy=zero`. Input I followed
the first neutral frame receipt. The startup and steady windows use 100 ms
and the following 400 ms of guest time. In these runs the worker's adjacent
PCM publications bracketed the startup boundary near master clocks 2,130,258
and 2,163,036, and the horizon near 10,716,279 and 10,749,060. Decision
brackets that straddle a boundary are counted separately.

All five sessions had matching start and stop snapshots of the same
stereo output route at 48 kHz. The source rate was 111,860.781250 Hz. Each
session had nine startup callbacks and 37–38 steady callbacks. Four sessions
had one callback after the horizon. Requests were 1,193–1,194 source frames, with HAL rendering
scheduled every 10.667 ms. Each of the 47 callbacks per session supplied a
valid HAL host time. The observation reaches the AVAudioSourceNode render
decision. [Apple render-block contract](https://developer.apple.com/documentation/avfaudio/avaudiosourcenoderenderblock)

| Trial | Window | Zero-filled | Deficit callback | Requested / available | Next PCM push |
| --- | --- | ---: | ---: | --- | ---: |
| 1, 2, 3, 5 | Startup | 169 each | 1 | 1,194 / 1,025 | 7 |
| 4 | Startup | 681 | 1 | 1,194 / 513 | 4 |
| 4 | Steady | 154 | 11 | 1,193 / 1,039 | 73 |

There was no guest sink loss, ring overflow, render rejection or stale callback
in the five runs. Each deficit callback consumed all frames visible at its
acquire snapshot. In trial 4 the steady deficit callback observed write cursor
12,290. Producer push 73 started from that cursor and published 171 additional
frames about 6.5 microseconds after the callback's acquire bracket. The adjacent
producer publications were about 1.64 ms apart, within the observed steady
worker interval range of 0.41–3.13 ms. The earlier exploratory three-run
capture also had a steady short fill in one run, followed by a PCM publication
about 22 microseconds later. The traces establish insufficient queued frames
when the callback read the ring. The cause of that timing remains unresolved.

| Trial | Input push MCLK | End MCLK | Raw video FNV-1a | Raw PCM FNV-1a |
| --- | ---: | ---: | --- | --- |
| 1, 2, 4, 5 | 1,048,812 | 10,749,060 | `d44c7241f8394a14` | `2e40ec8c011db585` |
| 3 | 1,016,031 | 10,749,057 | `77eb4ca49dcc96b4` | `2e40ec8c011db585` |

Each raw capture contained 7,853,472 video bytes and 447,880 PCM bytes. The
four runs with equal input and end clocks reproduced both digests. A matched
playback intervention comparison was unnecessary for the no-change disposition.

## Run limits and reproduction

The first exploratory attempt returned no AppKit trace after installed build
and fixture verification. The next trace was rejected because a repeated
stop overwrote the clock bracket for the route snapshot. After correcting
that diagnostic issue, the remaining three traces validated. The owner
authorized a fresh five-session cohort on the final build. All five sessions
in that cohort validated and are the basis of the table.

On macOS with a desktop session:

```sh
sh consumer/build-macos.sh --proof-local media
sh scripts/native-audio-check --selftest
DUOSPOOL_AUDIO_DIAG=1 DUOSPOOL_PACING_RUNS=5 sh consumer/build-macos.sh --proof-local pacing-app
```

The first two commands exercise deterministic synthetic controls. The third
builds the proof app from the relocated installed package, checks fixture
identity and attempts five bounded non-activating device sessions. The checker
separates valid short fills from sink loss, overflow, render rejection and
stale callbacks. It rejects incomplete or arithmetically inconsistent traces
and identifies typed endpoint limits. Device identifiers are compared within
scratch and omitted from the report. This is E0 evidence for an authored
fixture on one observed route. Acoustic output and other content were outside
the measurement.
