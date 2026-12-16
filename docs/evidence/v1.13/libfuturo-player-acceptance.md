# Installed LibFuturo Player acceptance

The opt-in macOS arm64 Player passed both console probes and four acceptance
journeys, two fresh processes per console mode. The run used macOS 26.6.2
(25G83), Apple Clang 21.0.0, pinned LibFuturo source
`2ccbab43f35119ed3d374e9c799a386bf0401d56`, and DuoSpool source
`a180253ef307930374438dcb0005f98b41ad9d30`. The acceptance patch is layered
over the same SDK and Player patches as the original console proof. The SDK
and app were installed in fresh scratch, and their original source, build
and SDK paths were unavailable at launch. [Original package and source
inventory](libfuturo-player.md)

| Input or artifact | Tested SHA-256 |
| --- | --- |
| Installed Player executable | `fef0b2dd8ef59043d99d0da0ffc6cefa38889d79c1505a8df518f349f205fa99` |
| [Acceptance patch](../../../hosts/libfuturo/player-candidate/acceptance.patch) | `5f1686ea34ef3f014e20adb07f76cf93d67ef84222d806732d2f99fb04244b89` |
| `libduospool.a` | `52e61fe02a0d80a118257ca5dcd415468bde1b58d032d7dff99162a16c2b3151` |
| `liblibfuturo.a` | `64fadbf07729f2b10c7d3faf3d2a32f6c8bba210ccb60fab8bc24db887b88533` |
| `libmuhtari.a` | `ca5024f6c81cd0b4cd039aed05602344a3dd4883bda2dccbaa51769d948a8013` |
| `libgabbaboy_core.a` | `abc2658ea462fc6ed5dee88ee9c768f06cd6cbf47b0e0fde5aa01980b2b94e51` |
| `libnesturbator.a` | `c15d1a2fd16cb1567abd3b1f3053ea15a041388c89b6efc98353d6b310e48283` |
| [Authored consumer-io HuCard](../../../fixtures/manifest/consumer_io.toml) | `76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb` |
| [Authored I/O probe](../../../fixtures/manifest/io_probe.toml) | `6bd914fafd978d4077cef0eb0d179aa6d767f3774a7f8c1b5023a676b96d7f3b` |
| Generated 29-byte invalid HuCard | `d5e1afc439d3fe64f1e7a62a378b19fca86bc2c83c9a653b723149eaabcfa839` |

The link map retained the five listed archives. The installed notice files
matched their installed dependencies. Runtime linkage used macOS system
frameworks and libraries without a custom runtime search path.

## Observations

| Mode | Console probe | Complete consumer-io frames in first launch and reopen | Guest progress after cancel and early refusal, respectively |
| --- | --- | --- | --- |
| TurboGrafx-16 | Guest bit 0, 256 nonblack pixels | 25 and 25 | Cancel 8→35 and 7→35. Refusal 35→51 and 35→51. |
| PC Engine | Guest bit 1, eight complete black frames | 24 and 24 | Cancel 7→37 and 7→35. Refusal 37→53 and 35→51. |

The Player view's native presentation callback received complete 256×240
RGB24 frames. The display surface's RGBA values matched the raw RGB24
values pixel-for-pixel with opaque alpha. The authored guest presented
neutral, Button I, release, Button II, release, Right, release in order.
The Player's key responder gave the exact logical mask for each key and
zero for release. Button II and Right share the fixture's blue guest cue.
[Fixture source and cue definitions](../../../fixtures/src/consumer_io.s)

Each run observed an 803-frame Float32 stereo buffer at 48 kHz scheduled
by the real AVAudioPlayerNode after conversion from 111862 Hz guest PCM.
Each channel had 421 positive samples and varied from 0 to 971 when
converted to Q15 for the receipt. The same buffer's completion reported
`dataPlayedBack` while its session was live. The app's downstream mixer
was muted. The native software playback endpoint was observed.
[Apple playback callback documentation](https://developer.apple.com/documentation/avfaudio/avaudioplayernodecompletioncallbacktype/dataplayedback)

Reset used the original immutable HuCard and effective mode, even after
changing the Console menu to the opposite next-open choice. It cleared
held input and presented the fresh neutral frame in generation 2 with
native audio. The registered AppKit completion received cancellation and
a separate selection that was already missing. Both left generation 2
active and advancing. An existing 29-byte `.pce` passed picker admission
and failed in the core with `LF_INVALID_ARGUMENT` after replacement
began. The attached error sheet appeared and was dismissed. A valid
retry presented the original bytes and mode in generation 4 and produced
native audio. Close completed the window drain with the player and engine
stopped and callbacks quiescent. The process exited and the next process
reopened the fixture through the same menu action.

The controlled selections supply URLs at the app's picker completion
boundary. The evidence covers native presentation, the software audio
queue, and app-side input and content lifecycle. Rendered picker keyboard
interaction, physical output and broad compatibility are outside the run.
The deliberate error writes its usual diagnostic bundle inside each
isolated home.

## Reproduce

Use the normal DuoSpool build tools, Xcode's arm64 macOS SDK, CMake, Python 3,
the pinned LibFuturo checkout, and access to a logged-in Aqua session.

```sh
sh hosts/libfuturo/player-candidate/verify.sh --acceptance /path/to/libfuturo /path/to/scratch
```

The runner uses background DuoSpool windows and fresh temporary homes.
It checks the authored fixtures and exact staged executable before launch.
Each process has a 35-second limit. Use `--acceptance --build-only` for
build and relocation and `--acceptance --observe /path/to/proof-work-directory`
to rerun the same qualified installation. The final receipt is
`PLAYER_ACCEPTANCE_RESULT pass`.

[Supported-player coverage and legacy disposition](../../integration/player-migration.md)
