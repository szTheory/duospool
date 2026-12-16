# Local LibFuturo Player handoff

The macOS arm64 handoff provides an opt-in staged LibFuturo Player using the
matching relocated SDK. The [package record](libfuturo-package.md) identifies
the exact pinned source, the production and disabled packages, notices and
their background startup checks.

## Reproduce both observations

From the DuoSpool root on macOS arm64, use the Xcode SDK, CMake, Python 3,
the usual fixture tools and a writable scratch parent. The two build-only
commands print the names of their fresh stage directories. Run the observation
commands from the logged-in Aqua session with those directories. The test
launches run in the background with isolated application state and time limits.

```sh
verify=hosts/libfuturo/player-candidate/verify.sh
sh "$verify" --acceptance --build-only LIBFUTURO_CHECKOUT SCRATCH_PARENT
sh "$verify" --production --build-only LIBFUTURO_CHECKOUT SCRATCH_PARENT
sh "$verify" --acceptance --observe QUALIFICATION_STAGE
sh "$verify" --production-smoke PRODUCTION_STAGE
```

Both builds use the SDK and Player integration from v1.13. The [production
overlay](../../../hosts/libfuturo/player-candidate/production-boundary.patch)
retains fresh-state Reset, early picker refusal and the qualified controller
mapping while removing compiled proof APIs and flags. The full
[qualification overlay](../../../hosts/libfuturo/player-candidate/acceptance.patch)
has separate code for feeding picker and button events, measuring stereo PCM
and verifying lifecycle transitions.

The production smoke uses no Player-specific command-line arguments. An
external [test driver](../../../hosts/libfuturo/player-candidate/production-smoke.m)
loads only into the test child. It selects the ordinary Console item, returns
the fixture URL to the attached sheet's normal completion, and observes the
ordinary presentation callback. The fixture URL is supplied programmatically
at that boundary, so the result is scoped to file admission, guest boot and
Player presentation. The staged bundle contains no driver, fixture or
instrumentation, and its file manifest is checked before and after launch.
[AppKit sheet completion](https://developer.apple.com/documentation/appkit/nswindow/endsheet(_:returncode:))

## Evidence from the qualification build

The acceptance executable SHA-256 was
`bf98c8aadcd5c17185b67b87f2ed8217dedde8edaaedfd9924aac90bdb752a5b`.
Both installed console modes passed the authored I/O probe. TurboGrafx-16
presented its visible 256×240 cue. PC Engine delivered eight complete black
frames, consistent with the guest taking its alternate I/O path.

Both modes also passed the consumer fixture in an initial and a reopened
process. Each fresh run observed ordered neutral, Button I, release,
Button II, release, Right and release frames. Native software playback
completed a 48 kHz stereo buffer with varying nonzero values in both
channels. The acceptance driver checked fresh Reset, continued progress
through early cancel and refusal, a visible error after a late refusal, a
successful retry and drained close. The subsequent run reopened from fresh
state. [Fixture manifests](../../../fixtures/manifest/io_probe.toml) · [Consumer fixture](../../../fixtures/manifest/consumer_io.toml)

The results are E0 observations for these authored fixtures and the named
software endpoints. Physical output, manual picker keyboard navigation,
distribution signing and upstream adoption are outside the handoff.

## Production smoke result

The production executable SHA-256 was
`a147e15e5627cc4b758e3801b4089e56fdbee7d19781be7472027b76187b2a17`.
Both tests used the authored `io-probe.pce` SHA-256
`6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b`
and the same checked staged manifest.

| Console selection | Ordinary open sheet | Player presentation |
| --- | --- | --- |
| TurboGrafx-16 | Completed in background | Complete 256×240 frame with 256 nonblack pixels |
| PC Engine | Completed in background | Eight complete 256×240 frames with zero nonblack pixels |

The view's opaque RGBA pixels matched its raw RGB24 pixels. The runner
rejected a PC Engine frame receipt relabelled as TurboGrafx-16. It also
refused a qualification stage supplied to the production smoke command.
The external driver restored the picker and presentation observations and
closed its own background process. The separate acceptance runs establish
the lifecycle evidence.
