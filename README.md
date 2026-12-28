<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/duospool-logo-on-dark.svg">
  <img src="docs/brand/duospool-logo-on-light.svg" alt="DuoSpool" width="320">
</picture>
<br>
<br>

DuoSpool is an open-source emulator for the PC Engine, sold in North America as the TurboGrafx-16.
It is an early preview. You can try it as a RetroArch core on Linux, including the Steam Deck.

[Try it](#try-it), [build it](#build-it) or [read how it is checked](#status).

## What works today

- HuCard (game card) images as `.pce` files: 128, 256, 384, 512 or 768 KiB, or 1 MiB
- Picture and stereo sound
- One two-button pad
- RetroArch save slots and auto states
- A Console setting: TurboGrafx-16 (the default) or PC Engine

How the 768 KiB cards are mapped is an assumption, tested only with test images made for this project.
No particular game is promised to run well.

## What does not work yet

- **Saving inside a game.** DuoSpool has no save memory, so what you save from a game's own menu is lost.
  Before you quit, [make a save state](#keep-your-progress).
- CD games (CD-ROM² and Super CD-ROM²) and system cards
- SuperGrafx games
- Other card sizes and cards with special mapping hardware
- Six-button pads, multitap and turbo switches
- Rewind, run-ahead and netplay
- The full width of wider screen modes. In games that use them, the right side of the picture is missing.

## Try it

The download is for Linux, and there is no ready-made one for Windows or macOS yet.
DuoSpool is not in RetroArch's Online Updater, so you copy it in by hand.

These steps are for RetroArch installed as a Flatpak, which is how the Steam Deck's Discover store installs it.
On a Steam Deck, do them in Desktop Mode. Playing in Game Mode has not been tested.

1. Download `duospool-v1.19-preview.3-linux-x86_64.tar.gz` from
   [preview v1.19-preview.3](https://github.com/szTheory/duospool/releases/tag/v1.19-preview.3) and extract it.
2. Open your home folder and show hidden files. Then open
   `.var/app/org.libretro.RetroArch/config/retroarch/`.
3. Copy `duospool_libretro.so` into the `cores` folder.
4. Copy `duospool_libretro.info` into the `info` folder.
5. In RetroArch, choose **Load Core**, then **NEC - PC Engine / TurboGrafx-16 (DuoSpool)**.
6. Choose **Load Content** and open `consumer-io.pce` from the download. It is a small test card, not a game.
7. You should see a lavender screen and hear a steady low tone. Holding Button I (RetroPad B) turns the screen red.
8. Now use **Load Content** to open your own `.pce` file. DuoSpool includes no games.

A black screen with no sound can mean that your file is bit-reversed, as some dumps of US (TurboGrafx-16)
cards are. Reversed files are not detected or converted, and changing the Console setting does not fix them.
Use a copy of the game in PC Engine bit order.

If you use RetroArch from Steam instead, choose **Manage**, then **Browse local files** on RetroArch in your
library. Its `cores` and `info` folders are there.

### Keep your progress

Before you quit, open the RetroArch Quick Menu and choose **Save State**. Next time, load the same game and
choose **Load State**. A state may not load after you update DuoSpool or change the Console setting.
Read [more about save states](hosts/libretro/README.md#save-states) before you rely on auto save.

### Console setting

Some games check which console they are running on. To change it, open **Quick Menu**, then **Core Options**,
then **Console**. The new choice applies after a restart of the game.

### Upgrading

If your old DuoSpool build had no save states, delete `core_info.cache` from the `info` folder.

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
- [Baseline corpus](docs/compatibility-baseline.md): how the corpus works and how to add a title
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

Evidence is graded from E0 to E4. [What the grades mean](docs/status.md#evidence-tiers).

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

<details>
<summary>Other flags, exit codes and tools</summary>

- `--stage NAME` runs one stage.
- `--selftest [NAME]` proves that removing a rule turns the gate red.
- `--timing` prints how long each stage took.
- `--base REV` sets the starting commit for `--docs-only`.

Exit code 0 means every stage passed, 1 means a check failed, and 2 means the gate could not run.

The gate needs `cmake`, `ninja`, a C11 compiler as `cc`, `nm`, `perl`, `iconv`, `awk`, `git`,
`sha256sum` or `shasum`, `pkgconf` or `pkg-config`, `python3` (3.11 or later, for its `tomllib`
module), and `ca65` and `ld65` from cc65.

</details>

[Development](docs/development.md) has the details.

Changes reach `main` through a pull request. Do not add commercial ROMs, firmware, system cards, disc images
or private saves ([decision 0005](docs/decisions/0005-fixture-rights.md)).

## License

The code is licensed under the Apache License, Version 2.0 ([LICENSE-APACHE](LICENSE-APACHE)). Releases published
before this change were offered under MIT or Apache-2.0 at your option, and they keep that choice
([decision 0013](docs/decisions/0013-apache-only-and-logo-licence.md)).

Unless you explicitly state otherwise, any contribution intentionally submitted for inclusion in DuoSpool by you, as
defined in the Apache-2.0 license, shall be licensed under Apache-2.0, without any additional terms or conditions.

Authored fixture directories are 0BSD ([LICENSE-0BSD](LICENSE-0BSD)), declared per directory. Code copied from other
projects keeps its own licence ([PROVENANCE.md](PROVENANCE.md)).

The DuoSpool logo files in [docs/brand](docs/brand/) are licensed under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). That licence grants no trademark rights.

DuoSpool is a working name and is not trademark-cleared.
