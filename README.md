# DuoSpool

DuoSpool is an emulator project for the NEC / Hudson Soft PC Engine, sold in North America as the TurboGrafx-16. Its
support claims are tied to named hardware and content profiles and to recorded evidence. It makes no accuracy or
compatibility claim today.

DuoSpool is a working name and is not trademark-cleared.

## Status

Scope profile: `pce-hucard-2btn@r1`. [Full claim inventory](docs/claim-inventory/pce-hucard-2btn-r1.md)

Phases 1 to 3 are complete locally. The core is a deterministic machine shell that accepts or refuses plain HuCard bytes under a named
profile, and it executes the authored fixture suite through a bounded run measured in master clocks. Every outcome comes from a
fresh, headless, repeatable run, and a matching hash proves repeatability only.

Phase 4 (raw video from the VDC and the VCE) is complete locally for its background, interrupt, DMA, palette and dot-clock scope. Sprites
were split off at the cut line into Phase 4.1, described in the next paragraph. DuoSpool now executes the authored VDC/VCE diagnostic fixtures and emits a per-scanline raw video record (9-bit values and indices,
dot-clock divisor, active window, line start in master clocks, frame line count) before any colour conversion or scaling. A hash of that record is repeatability evidence (E0) and never a verdict; every expected literal in a video case
comes from a manual page, from an in-guest computation or from a named ledger entry, and each literal group is turned red by a fault
sweep, a mutation sweep or a toy control.

Phase 4.1 (sprites) is complete locally for the authored sprite fixtures. DuoSpool draws sprites from the sprite attribute table into the
same per-scanline raw record: both widths, three heights, flips, the palette bank, priority against the background and against other
sprites, clipping, a per-line limit of 16 sprites (the entries searched follow the display width and the slot count follows the
horizontal blanking fields HDS, HSW and HDE), and the overflow and collision flags, which are written into the record and, through the
status register, into guest RAM. Every sprite check is E0 repeatability and no sprite entry is supported: the sprite statements are
labelled assumptions in LED-VID-0011 (decode, addressing and slots, level R2) and LED-VID-0012 (overflow and collision, level R1), each
with its page disagreement recorded. Rows taken from manual pages are tagged as such in the fixtures: origin, index, plane offsets,
priority, the 16 and 18 sprite lines, and the collision rows that read the CR status bit with its enable set and its clear on read (`spr_limit` check 7, `vdc_stat` checks 26 and 27) or the COLLISION flag of the 18 sprite lines. The
leftmost-pixel bit order, flips, the CGY field value 2, the 12-slot and 17th sprite rows, the two-slot count, the narrow-display counts, a
flag that stays clear while its enable is clear and every other collision row are assumptions. Withheld for sprites: overflow timing,
collision timing, collision of transparent pixels, the sprite width modes (SM and VM other than 0) and sprite pattern addressing for CGY 2.

The authored SATB fixtures show the final documented word through sprite
63's palette and preserve the pre-write scene after a low-byte-only DVSSR
write. The earlier internal checks compare all 256 words under three
power-on policies. [Raw video evidence](docs/evidence/v1.15/satb-visible.md) ·
[Internal checks](docs/evidence/v1.11/satb-count-and-trigger.md)

The repeat-on SATB fixture rewrites sprite 63's source attribute after its
initial copy. Under zero power-on state, the settled raw index changes from
305 to 321 with DCR bit 4 set and stays 305 with it clear. This is a scoped
model observation, not a hardware claim. [Repeat evidence](docs/evidence/v1.16/satb-repeat.md) ·
[Claim disposition](ledger/entries/LED-VID-0022.toml)

Phase 5 (PSG raw audio) covers the tone, attenuation, DDA and noise paths; LFO modulation was split off at the cut line into Phase 5.1, which adds it.
DuoSpool executes the authored PSG diagnostic fixtures and emits a timestamped PSG register-event log (DSPE v1) and PCM (DSPA v1: one
point sample per 192 master clocks, 2 x u32 unsigned) before any host resampling. The PSG entries listed as supported below are E1
documentary: they equal the cited PSG manual page, not a hardware measurement. The channel period rows equal the manual formula under the
bound psg_tick_divisor 6; the PSG clock stays an open profile field, so no pitch or timing claim is made. Noise output repeats across
fresh runs under the same power-on policy (E0). Select 1 modulates select 0 through the LFO (P8-6): the manual-literal (MAN) LFO rows (lfo_static,
lfo_ctl1, lfo_needs_sel1 and lfo_dynamic) equal the P8-6 to P8-9 formulas under the bound psg_tick_divisor 6, the PSG clock staying an open profile
field, and the sign extension of w - 16 is the P8-7 reading (P8-8 draws 4 added bits, DX-4 of LED-AUD-0011). The restart after a TRG release
and the 12-bit wrap of the modulated value are labelled assumptions, LED-AUD-0011 is a labelled assumption, and no LFO rate, depth or
timing claim is made. A hash of either stream is repeatability evidence (E0) only, never a verdict. Withheld for
audio: any pitch in Hz, the PSG clock, any absolute period or frequency ratio as a hardware fact, the sample rate as the hardware's, the
noise sequence or spectrum, the volume curve or dB values, DC level or centring, the HuC6280A, leak, filtering, F = 0, NFc = 0 or FLF = 0
behaviour, R6 writes while playing, the key-on phase, LFO timing, an LFO rate or depth, the sum-15 boundary, PSG read values, and how any commercial software sounds.

Phase 6 (headless runner, installed-consumer proof and staged verification) is complete locally, and every result in it is E0 repeatability.
`include/duospool/duospool.h` is a provisional 0.x public header with nine functions and an exact-version pin; nothing in it is frozen. `duospool-run` is a
headless runner that writes raw video, the PSG log and raw audio as separate hashed artifacts with a manifest written last, and an absent, short, long or altered
artifact is the outcome `missing_artifact`, never a pass. A separate C consumer, built against an installed prefix after the source and build trees were
deleted, links the static archive (no shared library) and prints the same machine time and digest as the in-tree runner; that proof runs on Linux and macOS and nothing
is published. The fast gate replays the fuzz seeds and crash inputs under AddressSanitizer and UndefinedBehaviorSanitizer, and `ds_bench` asserts the output of three named workloads
while it times them (the fast gate runs it without timing). A staged weekly workflow runs fuzzing and benchmarks on a hosted Linux runner.
The same workflow, and `sh scripts/vector-check` locally, run the CPU against third-party MIT test vectors generated by another emulator (record 0012; fetched at a pinned commit,
never committed or released). That is differential evidence only: it finds disagreements and says nothing about accuracy.
`docs/integration/libfuturo/MISMATCHES.tsv` records where the public header may differ from an outside C interface that is known here only from one secondhand paragraph,
as reproducible cases on the DuoSpool side: every statement about the outside interface is assumed, nothing from it is in this repository, and a fit is not accuracy,
compatibility or qualification.

Supported entries (bounded evidence): LED-CPU-0001, LED-CPU-0002, LED-CPU-0005, LED-CPU-0014, LED-CPU-0016,
LED-IRQ-0002, LED-IRQ-0004 (part a only), LED-VID-0006, LED-VID-0008, LED-VID-0009, LED-VID-0014, LED-VID-0016,
LED-VID-0017, LED-VID-0020, LED-VID-0021, LED-VID-0022, LED-AUD-0005 and LED-AUD-0008. Supported here means the model equals the cited manual page: a documentary comparison, not a hardware measurement.
Support applies only to the behavior covered by the recorded evidence. E0 establishes repeatability only. E4 is differential triage only. Neither qualifies a claim for support. DuoSpool claims neither physical hardware accuracy nor broad game compatibility. Assumed, open, and deferred entries are shown in the full claim inventory linked above.
Each Phase 4 entry is scoped by its statement to the page-stated part only: LED-VID-0008 covers the RR, DV and VD flags, their
enables and the clear on read (the OR and CR flags are raised by the sprite model, a labelled assumption outside the E1 statement), LED-VID-0009 the next-line statements for BXR and
BYR, LED-VID-0014 the trigger, the length and the DCR bits of the VRAM copy (the cancel at a display start is a modelling reading),
LED-VID-0017 exactly the control register contents 00h and 01h, and LED-VID-0022 the repeat-on/off settled effect in the authored
zero-policy HuCards after one source rewrite. LED-AUD-0005 covers the wave RAM modes with the D/A load stated for
chON 1 and DDA 1 only (a latch load with chON 0 is a labelled assumption), and LED-AUD-0008 covers silence at chON 0, at R1 or R5 $00 and at a P8-10 sum of
16 or more, and a strictly lower level per register step only while that sum stays at most 4.

Guest-recorded interrupt positions agree with the model's position for the profile's line count (E2 self-consistency); the position
is a labelled modelling assumption.

The block-transfer cost entry, LED-CPU-0007, stays assumed. The inventory preserves each other entry's actual status, rather than classifying all of them as assumptions. The gate makes no second-assembler claim (the optional WLA-DX cross-check is a local one-off recorded in `docs/ci-timings.md`).

Withheld claim words: "accurate", "cycle-accurate", "interrupt-accurate", "pad-accurate", "hardware-verified", "compatible", "supports TG-16/PC Engine", "boots", "passes the CPU tests". None of them is used here without an evidence class, and the gate rejects each one anywhere else in this file.

Withheld claim words: "pixel-accurate", "raster-accurate", "scanline-accurate", "dot-accurate", "sprite-accurate", "scroll-accurate", "colour-accurate", "timing-accurate", "DMA-accurate", "VRAM-timing-accurate", "renders correctly", "displays correctly", "plays games", "video-compatible". None of them is used here without an evidence class.

Withheld claim words: "pitch-accurate", "sound-accurate", "audio-accurate", "sample-accurate", "noise-accurate", "LFO-accurate", "volume-accurate", "band-limited", "sounds correct", "plays music", "authentic sound", "audio-compatible". None of them is used here without an evidence class.

## Local gate

```
sh scripts/check
```

This is the one documented local command. It runs every gate stage and ends with `CHECK RESULT PASS` or
`CHECK RESULT FAIL`; run it before every commit that changes anything outside the documentation allowlist (below).

CI runs the same command: sh scripts/check.

Pull requests and pushes to `main` run Linux jobs only. macOS and Windows run in `.github/workflows/platforms.yml`, weekly (the work is skipped when
`main` has no commit from the last eight days) and by manual dispatch, and are not required checks. The macOS job runs the full gate and the deprecated
player's production build. The Windows job (MinGW gcc, `scripts/platform-windows`) does not run the full gate and does not build the headless runner;
`tests/platform/windows.tsv` names what it runs and leaves out. Both compare the frame and audio digests of three fixtures with
`tests/platform/digests.tsv`, which is repeatability only (E0).

`scripts/release-preview` publishes only a commit that is on `origin/main` and for which the newest platform run passed both jobs. For a commit without
one, run `gh workflow run platforms.yml --ref` with a branch or tag at that commit. `--build-only` needs no platform run. A release made by hand with
`gh` does not pass through this check.

The gate prints one line per stage (`CHECK <stage> PASS|FAIL|ERROR`) and writes the same verdicts to `build/gate/results.tsv`.

Flags (usage: `sh scripts/check [--selftest [NAME] | --stage NAME | --docs-only [--base REV]] [--timing]`):

- `--selftest [NAME]` mutates a temporary copy of `scripts/` and proves that a removed rule turns the gate red; with `NAME`
  it runs only the mutation printed as `SELFTEST NAME`.
- `--stage NAME` runs only the stage `NAME` and exits with that stage's verdict.
- `--timing` prints the seconds each stage took, and a warning for a stage over 20 s. Time is a record, never a failure.
- `--docs-only [--base REV]` is the documentation fast path. It first runs `scripts/change-class` (the working tree against `HEAD`, or `REV..HEAD`
  with `--base`) and refuses with `CHECK RESULT FAIL (docs-only fast path refused)` unless every changed path is on the documentation allowlist
  (`README.md`, `AGENTS.md`, `PLANNING.md`, `PROVENANCE.md` and `docs/**/*.md`; a deletion, a rename, any other path, an empty diff or a classifier
  failure is a full run). It then runs only the static stages a documentation edit can change, lists the stages it skipped, and ends with
  `CHECK RESULT PASS (docs-only fast path)`, never the bare line of the full gate. Its verdicts go to `build/gate/results-docs-only.tsv`.
  CI runs the same classifier first and takes this path only for such a change. A documentation-only commit runs this; every other commit runs the full gate.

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
See the [player migration coverage map](docs/integration/player-migration.md)
for the LibFuturo Player and RetroArch verification.

## Native macOS pacing diagnostics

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
are outside these diagnostics. See the [fixture pacing evidence](docs/evidence/v1.10/native-pacing.md).

## Deprecated native macOS local play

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

Exit codes: 0 every stage passed, 1 a stage failed or a control was broken, 2 a harness error (an unknown stage or
mutation name, a dead checker, a missing tool).

Tool prerequisites: a POSIX `sh`, cmake, ninja, a C11 compiler reachable as `cc` (clang or gcc), `nm`, perl, iconv, awk,
git, a sha256 tool (`sha256sum` or `shasum`), `pkgconf` or `pkg-config` (`brew install pkgconf` locally, `apt-get install pkgconf` in CI and in the Linux container;
it reads the `duospool.pc` file of the installed package), and the cc65 assembler tools `ca65` and `ld65` (`brew install cc65` locally,
`apt-get install cc65` in CI; they build the authored fixtures, which are never committed as binaries). The stage `preflight` reports a missing one by name, `pkgconf` or `pkg-config` included. The `sanitizers` stage
also links the compiler's AddressSanitizer and UndefinedBehaviorSanitizer runtimes: gcc ships them with its libraries, while
Ubuntu's clang needs the separate package `libclang-rt-18-dev` (a link error naming `libclang_rt.asan` means it is missing).

## Host adapters

Two host adapters sit over the public C API, both under `hosts/`. Each is a host
layer: it does no file I/O, never blocks, and spawns no thread.

- `hosts/libretro/` is a loadable libretro core that presents one complete video
  frame per `retro_run` and declares its geometry, frame rate and audio rate to
  the frontend. Its fixed contract, harness and evidence limit are in
  [hosts/libretro/README.md](hosts/libretro/README.md). It has one core option,
  Console, with TurboGrafx-16 (the default) and PC Engine. The choice
  applies after a restart, and images must be in PC Engine byte order, because
  bit-reversed dumps are not detected or converted.
- `hosts/libfuturo/` is a fit-check adapter for the local/unpushed LibFuturo pin
  `f13f3a8`, presenting one fixed frame per `lf_advance`. It is not adoption and
  it has no stable ABI. Its contract, limits and evidence limit are in
  [hosts/libfuturo/README.md](hosts/libfuturo/README.md).

Both adapters run the owned 0BSD `consumer_io` fixture for the fixed 60-frame
integration path, and the deterministic synthetic `plain-128k` and `plain-512k`
images for a two-load size-class repeatability check of those two sizes. The
plain mapper accepts six HuCard sizes: 128 KiB, 256 KiB, 384 KiB, 512 KiB,
768 KiB and 1 MiB. The 768 KiB mapping is a modelling assumption (ledger entry
LED-LOAD-0008, assumed, E0), exercised by synthetic conformance images only.
The synthetic images are determinism-only; they are not
required to draw a meaningful picture. Every adapter result is E0 repeatability
and integration evidence only. A matching digest, a complete frame or a gate
PASS does not establish accuracy, compatibility or a support claim. Adapter
results gain no ledger entry and no claim inventory row of their own, because an
E0 result cannot qualify an entry for `supported` and an adapter result is host
integration, not a named hardware behaviour. The one entry added with the
console option, LED-IO-0007, is about the modelled value of bit 6 of the
input-port read; it is assumed, it is not an adapter result, and that omission
for adapter results is deliberate.

## Where things are

- `docs/decisions/` holds the decision records and their index.
- `include/duospool/` holds the provisional public header and `api/` its reviewed function list and pin; `src/api/` is the wrapper over the private core and `src/runner/` the headless runner.
- `consumer/` and `packaging/` hold the independent installed-package consumer and the pkg-config template; `tests/api/`, `tests/fuzz/` and `tests/bench/` hold the wrapper tests, the fuzz targets with their seeds and the benchmark.
- `hosts/` holds the two host adapters, libretro and LibFuturo, each with its own gate-enforced README; `docs/integration/v1.5-integration-report.md` and `docs/integration/v1.6-integration-report.md` record the v1.5 and v1.6 integration evidence.
- `docs/integration/` holds the mismatch record of the outside C interface and the v1.5 and v1.6 integration reports; `docs/ci-timings.md` records the gate timings.
- `ledger/` holds the claim ledger and its schema.
- `PROVENANCE.md` is the register of any code copied from another project.

## Licensing

Licensed under either of Apache License, Version 2.0 ([LICENSE-APACHE](LICENSE-APACHE)) or MIT license
([LICENSE-MIT](LICENSE-MIT)) at your option.

Unless you explicitly state otherwise, any contribution intentionally submitted for inclusion in DuoSpool by you, as
defined in the Apache-2.0 license, shall be dual licensed as above, without any additional terms or conditions.

Authored fixture directories are 0BSD ([LICENSE-0BSD](LICENSE-0BSD)), declared per directory.
Fixture manifests under `fixtures/manifest/` declare 0BSD per entry; no ROM-like binary is committed, and each later fixture directory declares 0BSD in its own directory.

## Rights

No commercial ROMs, firmware, system cards, disc images or private saves are accepted (decision record 0005).
