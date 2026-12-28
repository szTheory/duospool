<!-- SPDX-License-Identifier: Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# Preview releases

`scripts/release-preview` builds and publishes a Linux x86_64 libretro preview
for RetroArch and Steam Deck. It is a local, owner-authenticated action, not a CI
job: the `workflow` gate forbids write permissions, secret references, and any
action other than `actions/checkout`, so the release path stays outside the
least-privilege CI definition.

## Cadence

A preview release is cut at the end of each milestone, after the milestone audit
and archive, from the merged `main` commit. This is the owner-recorded policy in
`docs/decisions/0010-release-policy.md`. While the project is experimental the
tag is `vX.Y-preview.N`; a rebuild of the same milestone gets a new `N`, and a
stable release is a separate owner decision.

## Command

```
sh scripts/release-preview v1.6-preview.1
sh scripts/release-preview v1.6-preview.2 --build-only
```

- `<version>` must look like `vX.Y-preview.N`.
- The working tree must be clean.
- If the tag already exists it must point at `HEAD`; otherwise the script creates
  and pushes the tag at `HEAD`.
- Publishing refuses before the build unless all of these hold: `HEAD` is on
  `origin/main`; `scripts/platform-gate` accepts it; `scripts/linux-gate` accepts
  it; and no release, published or draft, exists for the tag.
- `--build-only` builds and packages under a temp directory without tagging or
  publishing, so the artifacts can be inspected first.
- A release is never replaced. It is created as a draft, its assets are
  downloaded and compared byte for byte with the built files, and only then is it
  published. If that fails the draft stays; use the next `-preview.N`.

## What it builds

The build runs with `--platform linux/amd64` in `ubuntu:24.04`, named by the
digest of its linux/amd64 manifest (recorded as `image:` in `REVISION`; the
digest in `scripts/release-preview` is refreshed deliberately, never by the
floating tag), with
`build-essential`, CMake, Ninja, cc65 and pkgconf. It runs
`scripts/fixture-build` for the owned 0BSD `consumer-io.pce` fixture and builds
`duospool_libretro` with the `preview` preset (`-O2`, test diagnostic off).

Before anything is packaged, tagged or published, `scripts/preview-guard` judges
the uploaded module file. It refuses a module that is not x86-64 ELF, not
optimised, test-enabled, carries the test diagnostic or lacks the `preview`
build stamp. `REVISION` records the stamp, the compiler and the flags.

In the same container, `scripts/preview-digest` compares the frame and audio
digests of the shipped module with those of a gate build on three owned fixtures
(`consumer-io`, `spr-basic` and `psg-tone`), and the script stops before the tag
and the upload without that result. The gate module is not uploaded. Equal
digests of one implementation are E0 repeatability only, not correctness.

In the same container, `scripts/console-runs` and `scripts/console-check` run
the seven console runs on the shipped module with the owned `io_probe` fixture.
`REVISION` records the result as `console_check:`, and the script stops before
the tag and the upload without the ok result. Equal results of one
implementation are E0 repeatability only.

## Assets

| Asset | Purpose |
|-------|---------|
| `duospool_libretro.so` | Linux x86_64 libretro module |
| `duospool_libretro.info` | RetroArch core metadata |
| `consumer-io.pce` | The owned 0BSD HuCard fixture |
| `LICENSE-APACHE`, `LICENSE-0BSD` | Licence texts of the code and the fixture |
| `PROVENANCE.md` | Register of code copied from other projects |
| `THIRD-PARTY-NOTICES.txt` | The MIT notice of the libretro API header compiled into the module |
| `SHA256SUMS` | SHA-256 of every other asset (the copy inside the tarball has no tarball line) |
| `REVISION` | Tag, full commit, build environment, build stamp, module SHA-256, the preview digest and time results, compiler, flags, scope, evidence tier |
| `PREVIEW.md` | Release notes and fixture test card |
| `duospool-<version>-linux-x86_64.tar.gz` | All of the above in one file |

Releases published before [decision 0013](decisions/0013-apache-only-and-logo-licence.md) also attach
`LICENSE-MIT` and are offered under MIT or Apache-2.0; they keep that choice.

The script stops if the built set differs from this table. The module is built
with the release id `<version>+<short commit>`; RetroArch shows it in the core
version and in a `duospool-release id=...;` log line. No save state holds it.

## Scope and limits

The release is plain HuCard only, with the plain mapper and one content span
covering the six plain size classes: 128 KiB, 256 KiB, 384 KiB, 512 KiB,
768 KiB and 1 MiB. The 768 KiB mapping is a modelling assumption (ledger entry
LED-LOAD-0008) exercised by synthetic conformance images only.
`v1.19-preview.2` and earlier refuse 768 KiB.
Video is 256x240 XRGB8888 at 59.826 fps, audio is s16 stereo at
111,862 Hz, and input is a 2-button pad. CD-ROM², SuperGrafx, firmware and
persistent media are not supported. The one core option is Console, with
TurboGrafx-16 (the default) and PC Engine. It is read when content loads or
resets and sets what a guest reads from bit 6 of the input-port read. The values
are a modelling assumption (ledger entry LED-IO-0007, assumed, E0), and no
region, compatibility or accuracy claim is made.
The 128 KiB and 512 KiB classes are exercised by deterministic synthetic images
with a two-load digest comparison. Every result is E0 integration/repeatability
evidence only; the release makes no accuracy, compatibility, or support claim
and includes no game content.

### Save states

- RetroArch save slots and auto states exist in builds from commit
  `9147bcd` on; `v1.8-preview.1` has none.
- A state loads only in a build with the same state format and emulator behaviour,
  with the same console setting and content.
- There is no rewind, run-ahead or netplay.
- No cross-platform claim is made: a state is not promised to load on another
  platform.
- Save states are not in-game saves: a save that a game makes itself is not kept.
- Install the module and the `.info` file together.
- When upgrading over a build without save states, delete `core_info.cache` in
  the info directory.
- With auto save and auto load both on, a refused auto state is replaced when
  RetroArch quits, and the earlier auto state is lost. Manual slots are not
  touched.
- The released x86_64 module has a headless save-and-load round trip only and no
  RetroArch run. The RetroArch evidence is
  [retroarch-save-slots.md](evidence/v1.19/retroarch-save-slots.md), from a
  linux/arm64 container (E0).

## Deck session

`scripts/deck-session` turns a downloaded preview into one verified install with a
receipt. It is a host-side helper: installing on a Deck and publishing a preview
remain owner actions.

```
sh scripts/deck-session --release DIR --dry-run
sh scripts/deck-session --release DIR --core-dir DIR --info-dir DIR --backup-dir DIR \
    --state FILE --log FILE [--receipt FILE]
```

- `--dry-run` verifies the exact eleven-name asset set, every `SHA256SUMS` line, the
  tarball member list (listed, never extracted) and the same-build binding, and writes
  nothing. The device paths are ignored.
- The same-build binding is a hash, not a name. The module's SHA-256 must equal
  `module_sha256:` in `REVISION` and its `SHA256SUMS` entry, `REVISION` must carry
  `PREVIEW_DIGEST ok` and `LIBRETRO_TIME ok` lines, and the module must name
  `<version>+<short commit>`. The release claims those results and the module hash is
  self-consistent; nothing is signed, so the lines are not proof of provenance.
- A real session backs up the installed module, the `.info`, the core-info cache and
  each `--state` slot into the backup directory, stages both files in their destination
  directories, verifies the staged bytes, and renames the module and then the `.info`.
  If the second rename fails, both files are restored from the backups.
- The receipt records the release tag, both hashes, a UTC timestamp, the cache state,
  the number of state backups and the `duospool` lines from `--log`. It contains no
  path. `--receipt FILE` writes it elsewhere; the default is `BACKUP_DIR/receipt.txt`.
- The core-info cache is backed up and not invalidated, so a running RetroArch must be
  restarted to see the new `.info`; the receipt records
  `core_info: backed-up, not invalidated`. When upgrading from a build without save
  states, delete `core_info.cache` in the info directory as `PREVIEW.md` says.
- Nothing is published, pushed or uploaded, and no device path is discovered: every
  directory is supplied by the caller.

## Required CI runs

`scripts/linux-gate` takes the newest `push` or `workflow_dispatch` run of
`gate.yml` for the exact commit and requires `gate-gawk`, `gate-mawk` and `gate`
to succeed and the step named `Gate` (the full `scripts/check`) to have run and
succeeded. A documentation-only run does not count; dispatch the workflow on
that commit to get a full run. `scripts/platform-gate` does the same for macOS
and Windows in `platforms.yml`. Run with `--build-only` first and inspect the
artifacts.

## Versioning

Use `vX.Y-preview.N` for previews of milestone `vX.Y`. A new build gets a new
`N`; do not reuse a published preview number for different source. A stable
release, if one is ever made, is a separate owner decision.
