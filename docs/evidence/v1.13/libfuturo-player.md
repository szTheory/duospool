# Local LibFuturo Player candidate

The DuoSpool route is an opt-in local build of the macOS arm64 LibFuturo
Player and matching SDK. The source pin is
`2ccbab43f35119ed3d374e9c799a386bf0401d56`. The SDK patch registers
the adapter through the existing profile dispatcher and adds its static
dependency to the relocated SDK. The Player patch connects the selected
Console menu entry to the same file-open and session flow used by the
installed Player. [Pinned SDK source](https://github.com/szTheory/libfuturo/blob/2ccbab43f35119ed3d374e9c799a386bf0401d56/src/synthetic.c)
· [Pinned Player source](https://github.com/szTheory/libfuturo/tree/2ccbab43f35119ed3d374e9c799a386bf0401d56/src/macos-host)

## Reproduce

On macOS arm64, use Xcode's macOS SDK, CMake, the normal DuoSpool gate
toolchain, Python 3, and a LibFuturo checkout containing the pin. Run the
qualification command from the DuoSpool root with a writable scratch parent
and access to the logged-in Aqua session. The proof uses a bounded accessory
window labeled DuoSpool. To repeat the presentation checks on the exact
already staged artifact, run `sh hosts/libfuturo/player-candidate/verify.sh
--observe /path/to/proof-work-directory`. That checks the same binary digest
and uses fresh temporary home directories.

```sh
sh hosts/libfuturo/player-candidate/verify.sh /path/to/libfuturo /path/to/scratch
```

The script builds the SDK, relocates it before linking, and installs the
product app into a new invocation directory. It records the exact input
versions, patched inputs, binary identities, retained static archives,
notices and dynamic load dependencies. The installed app proof uses fresh
home and temporary settings, with the build, source and SDK directories
moved out of their original locations. The generated HuCard is verified
against the tracked manifest and stays outside the bundle.

The Console menu determines the mode for the next HuCard open. TurboGrafx-16
is selected at startup. In the authored I/O probe, TurboGrafx-16 reads bit 6
clear and programs the visible path. PC Engine reads bit 6 set and leaves
the display black. A complete frame is required in both modes.
[Authored fixture](../../../fixtures/src/io_probe.s) ·
[Fixture receipt](../../../fixtures/manifest/io_probe.toml)

## Installed observation

The tested macOS arm64 Player ran on macOS 26.6.2 with Apple Clang 21.0.0.
The executable in the freshly staged `DuoSpool.app` had SHA-256
`80fbab4e941b68e5eac8cb7e51d48cddb39ea3d8c24b8588fa7cbf1185b23e4e`.
Its identity and load commands were checked after relocation. The application
entered its ordinary Console and File Open actions and published the
authored probe frame through its visible view presentation callback. The
automated Open action supplies the fixture URL at the app's picker response
boundary. The Player process exits after each bounded observation.

| Console action | Guest bit-6 cue | Complete Player presentation |
| --- | --- | --- |
| TurboGrafx-16 | 0, visible VCE path | 256×240 RGB24, 256 nonblack pixels in the first presented frame |
| PC Engine | 1, black VCE path | Eight consecutive complete 256×240 RGB24 frames, zero nonblack pixels |

The raw RGB24 and Player display surface agreed on the cue. Each observation
came from a fresh launch after moving the build, source and SDK paths.
A sandboxed process initially aborted during AppKit registration. The same
relocated executable then completed both modes in the logged-in Aqua session.
The result is E0 evidence for the authored fixture at the Player's presentation
callback.

## Linked archive and notice inventory

The actual Player link map retained the five archives below. Their digests
identify the archives offered to the linker. Runtime dependencies were Apple
system frameworks and libraries, and the installed executable had no custom
runtime search path.

| Static archive | Tested SHA-256 | Notices in the app |
| --- | --- | --- |
| `libduospool.a` | `37182b00a00487396b41ff9e65dc0949558c5b2c8dc2f6e77b1d661147498393` | DuoSpool MIT and Apache-2.0 license files |
| `liblibfuturo.a` | `324994c9d65855ae0f85d021807293c4a59387988803bbc8d4441fe734473525` | LibFuturo LICENSE |
| `libmuhtari.a` | `0630389c995c024fc6359b16c6cf0f05711e9acecc723811cddb3d5203f58b28` | Muhtari license, third-party and palette notices |
| `libgabbaboy_core.a` | `4a8f23af0a51788c567a79d2cc1b7cef13a151eea047d79fdaff2ed621d47850` | GabbaBoy license and third-party notices |
| `libnesturbator.a` | `89e53dc25837921e454ae1b5f13ca019e1cda4953f445d317c346405398adda5` | Nesturbator license and third-party notices |

The SDK used Muhtari API 7 at `d5fd241e3f4d701d73867cc2e465c56a6fe6793d`,
GabbaBoy at `a3f3390451f9a893aa47475f15a722ada86daaa6` and
Nesturbator at `2338608ab184f040620a30d17756f5e06a42d4e3`. The
DuoSpool release core input was built from
`f1734892a420de8c95138fed36cb999f9b11f5a5`. The candidate built with
the accompanying adapter source at SHA-256
`b04ba0f73ac0788c71c3ad8f7bceca97bb6e01f4e72e5ff8db222363f7e47090`.
The [SDK patch](../../../hosts/libfuturo/player-candidate/sdk.patch) and
[Player patch](../../../hosts/libfuturo/player-candidate/player.patch) used
for this run had SHA-256
`7cd502600a1fc81a653070f188a7e884d3512c0f988354764d7595affc4ed223` and
`adddad2394703de48d329da1382a1f756fd8965f2b28fe1409ddb57c17edfc07`,
respectively.
