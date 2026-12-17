<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/duospool-logo-on-dark.svg">
  <img src="docs/brand/duospool-logo-on-light.svg" alt="DuoSpool" width="320">
</picture>
<br>
<br>

DuoSpool is an open-source emulator for the PC Engine, sold in North America as the TurboGrafx-16.
It is an early preview, still spooling up. You can try it as a RetroArch core on Linux, including the Steam Deck.

[Try it](#try-it), [build it](#build-it) or [read how it is checked](#status).

## What works today

- HuCard (game card) images as `.pce` files: 128, 256, 384 or 512 KiB, or 1 MiB
- Picture and stereo sound
- One two-button pad
- RetroArch save slots and auto states
- A Console setting: TurboGrafx-16 (the default) or PC Engine

No particular game is promised to run well.

768 KiB cards load if you [build from source](#build-it), but not in the current download. How they are mapped
is an assumption, tested only with test images made for this project.

## What does not work yet

- CD games (CD-ROM² and Super CD-ROM²) and system cards
- SuperGrafx games
- Other card sizes and cards with special mapping hardware
- Six-button pads, multitap and turbo switches
- Keeping the saves a game makes itself. Save states work, but they do not replace those.
- Rewind, run-ahead and netplay
- Pictures wider than 256 pixels, which are cut off on the right
- Downloads for Windows and macOS

## Try it

These steps are for RetroArch installed as a Flatpak, which is how the Steam Deck's Discover store installs it.
On a Steam Deck, do them in Desktop Mode.

1. Download `duospool-v1.19-preview.2-linux-x86_64.tar.gz` from
   [preview v1.19-preview.2](https://github.com/szTheory/duospool/releases/tag/v1.19-preview.2) and extract it.
2. Open your home folder and show hidden files. Then open
   `.var/app/org.libretro.RetroArch/config/retroarch/`.
3. Copy `duospool_libretro.so` into the `cores` folder.
4. Copy `duospool_libretro.info` into the `info` folder.
5. If you are replacing a DuoSpool build that had no save states, delete `core_info.cache` from the `info` folder.
6. In RetroArch, choose **Load Core**, then **NEC - PC Engine / TurboGrafx-16 (DuoSpool)**.
7. Choose **Load Content** and open `consumer-io.pce` from the download. It is a small test card, not a game.
8. You should see a lavender screen and hear a steady low tone. Holding Button I (RetroPad B) turns the screen red.
9. Now use **Load Content** to open your own `.pce` file. DuoSpool includes no games.

If you use RetroArch from Steam instead, choose **Manage**, then **Browse local files** on RetroArch in your
library. Its `cores` and `info` folders are there.

### Good to know

- The Console setting applies after a restart of the content.
- Files must be in PC Engine byte order. Bit-reversed dumps are not detected or converted.
- A save state loads only with the same content, the same Console setting and a build that behaves the same.
- [More about save states](hosts/libretro/README.md#save-states). Read it before you upgrade with auto save on.

## Build it

You need a C11 compiler, CMake 3.25 or later and Ninja.

```sh
cmake --preset preview
cmake --build --preset preview
```

The core is written to `build/preview/hosts/libretro/`, as
`duospool_libretro.so` on Linux or `duospool_libretro.dylib` on macOS.
Copy it with `hosts/libretro/duospool_libretro.info`.

To embed DuoSpool in your own program, start with the
[public header](include/duospool/duospool.h). It is provisional and may change in any release.

## Documentation

- [libretro core](hosts/libretro/README.md): video, audio, controls, save states and the test harness
- [What has been checked](docs/status.md): each area, its evidence and its limits
- [Claim inventory](docs/claim-inventory/pce-hucard-2btn-r1.md): every hardware claim and its state
- [Development](docs/development.md): the local gate, tools, CI and the layout of the repository
- [Host adapters](docs/host-adapters.md): libretro and LibFuturo
- [Preview releases](docs/releases.md): what is in a download and how it is built
- [Decision records](docs/decisions/README.md): why things are the way they are
- [macOS player](docs/macos-player.md): deprecated

## Status

DuoSpool ties each claim to a named set of hardware and content, and to recorded evidence.
It makes no accuracy or compatibility claim today.

Scope profile: `pce-hucard-2btn@r1`.
[Full claim inventory](docs/claim-inventory/pce-hucard-2btn-r1.md)

Evidence comes in tiers. E0 means a run repeats with the same result. E1 means the behaviour equals what a cited
manual page says. E2 is a verdict from a test program written for this project, E3 a measurement on real hardware,
and E4 a comparison with another emulator.

Supported entries (bounded evidence): LED-CPU-0001, LED-CPU-0002, LED-CPU-0005, LED-CPU-0014, LED-CPU-0016,
LED-IRQ-0002, LED-IRQ-0004 (part a only), LED-VID-0006, LED-VID-0008, LED-VID-0009, LED-VID-0014, LED-VID-0016,
LED-VID-0017, LED-VID-0020, LED-VID-0021, LED-VID-0022, LED-AUD-0005 and LED-AUD-0008.

Supported here means the model equals the cited manual page: a documentary comparison, not a hardware measurement.

Support applies only to the behavior covered by the recorded evidence. E0 establishes repeatability only. E4 is differential triage only. Neither qualifies a claim for support. DuoSpool claims neither physical hardware accuracy nor broad game compatibility. Assumed, open, and deferred entries are shown in the full claim inventory linked above.

[What each entry covers](docs/status.md#what-each-supported-entry-covers)

## Contributing

Run the local gate before you commit:

```
sh scripts/check
```

A change that touches only documentation can run `sh scripts/check --docs-only` instead.

Other flags:

- `--stage NAME` runs one stage.
- `--selftest [NAME]` proves that removing a rule turns the gate red.
- `--timing` prints how long each stage took.
- `--base REV` sets the starting commit for `--docs-only`.

Exit code 0 means every stage passed, 1 means a check failed, and 2 means the gate could not run.

The gate needs `cmake`, `ninja`, a C11 compiler as `cc`, `nm`, `perl`, `iconv`, `awk`, `git`,
`sha256sum` or `shasum`, `pkgconf` or `pkg-config`, and `ca65` and `ld65` from cc65.
[Development](docs/development.md) has the details.

Changes reach `main` through a pull request. Do not add commercial ROMs, firmware, system cards, disc images
or private saves ([decision 0005](docs/decisions/0005-fixture-rights.md)).

## License

Licensed under either of Apache License, Version 2.0 ([LICENSE-APACHE](LICENSE-APACHE)) or MIT license
([LICENSE-MIT](LICENSE-MIT)) at your option.

Unless you explicitly state otherwise, any contribution intentionally submitted for inclusion in DuoSpool by you, as
defined in the Apache-2.0 license, shall be dual licensed as above, without any additional terms or conditions.

Authored fixture directories are 0BSD ([LICENSE-0BSD](LICENSE-0BSD)), declared per directory.
Fixture manifests under `fixtures/manifest/` declare 0BSD per entry; no ROM-like binary is committed, and each
later fixture directory declares 0BSD in its own directory.

DuoSpool is a working name and is not trademark-cleared.
