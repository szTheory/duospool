# Local LibFuturo Player package checks

The v1.14 local staging uses the same pinned LibFuturo revision as the
[v1.13 candidate](../v1.13/libfuturo-player.md). v1.13 checked SDK relocation,
linkage, notices and fixture behavior with a Player that included a console
probe. v1.14 stages a separate opt-in executable with those probe flags and
methods removed, checks the staging against the pinned upstream product
policy, and independently stages the default route with both DuoSpool options
disabled. [Pinned LibFuturo source](https://github.com/szTheory/libfuturo/tree/2ccbab43f35119ed3d374e9c799a386bf0401d56)

## Reproduce locally

Use macOS arm64, the Xcode macOS SDK, CMake, Python 3 and the DuoSpool fixture
toolchain. Use a checkout containing the pin and a writable scratch parent.
The commands build into separate invocation directories. Use
`--build-only` before the positional arguments to defer the Aqua startup
check. From a logged-in Aqua session, verify that same staging later with
`sh hosts/libfuturo/player-candidate/verify.sh --startup STAGED_WORK_DIRECTORY`.

```sh
sh hosts/libfuturo/player-candidate/verify.sh --production LIBFUTURO_CHECKOUT SCRATCH_PARENT
sh hosts/libfuturo/player-candidate/verify.sh --disabled LIBFUTURO_CHECKOUT SCRATCH_PARENT
```

The opt-in build applies the pinned [SDK registration patch](../../../hosts/libfuturo/player-candidate/sdk.patch)
and [Player routing patch](../../../hosts/libfuturo/player-candidate/player.patch).
The [local product patch](../../../hosts/libfuturo/player-candidate/production-boundary.patch)
removes the console proof parser, driver and result handling, while preserving
the Console menu, bounded file admission, mode selection, display and audio
paths, as well as the v1.13-qualified Reset behavior, early refusal and correct controller mapping. The built-in acceptance driver and audio witness stay in the separate qualification build.
The SDK installs the existing DuoSpool core and its adapter only when that
route is enabled. The receipt records the core checkout, adapter and header
bytes, patches, static archives and final executable.

The SDK and Player use the API 7 Muhtari and DMG GabbaBoy configurations from
upstream's ordinary build. The opt-in package additionally carries the
DuoSpool core archive and its two license files. Both local configurations
retain objects from Nesturbator even with the experimental NES route
disabled. Both local bundles carry its matching SDK notices. The
disabled route has no DuoSpool registration, linked archive, bundle notices or
Console selection. [Upstream build and staging recipes](https://github.com/szTheory/libfuturo/tree/2ccbab43f35119ed3d374e9c799a386bf0401d56/scripts)

## Package checks

The fresh downstream configure uses a separate Player source directory while the original SDK source and build paths are withheld. It resolves the moved SDK config from its explicit path and uses the SDK archives from that prefix. The package checker
applies upstream's product tests for the bundle and product-only compilation.
It also checks the narrow added notice inventory and rejects both DuoSpool
proof arguments. The build compares notice bytes against the corresponding
SDK and pinned Player sources, checks the native executable and dynamic
linkage, and records the retained static archives. The receipt binds the link map, notices and a sorted staged-file digest manifest to the executable. The package tests reject a
bundle with an extra fixture resource and a binary marker control carrying
the old proof argument.
[Pinned upstream product-boundary policy](https://github.com/szTheory/libfuturo/blob/2ccbab43f35119ed3d374e9c799a386bf0401d56/tests/installed-macos-host/check-product-boundary.py)

The staged executables use Apple system load paths and have no custom runtime
search path. Startup checks use a fresh home and start the exact binary after
the SDK, source and build directories have been moved. The check observes the
ordinary picker on its own process, confirms the app stays in the background,
and tears down that process. Guest fixture boot and extended lifecycle
qualification have separate evidence in the [local handoff](libfuturo-handoff.md).

The local validation uses the staged app directory. The build skips the
explicit bundle signing target and the checker's signature step. Upstream's
ZIP preflight, extracted ZIP checks and strict code-signature integrity check
remain part of its distribution path. This evidence covers local staging.
[Pinned upstream archive policy](https://github.com/szTheory/libfuturo/blob/2ccbab43f35119ed3d374e9c799a386bf0401d56/tests/installed-macos-host/check-product-archive.py)

## Observed staging

The macOS 26.6.2 arm64 run used Apple Clang 21.0.0 and DuoSpool source
`74b589db184294c3477a3187f2a6851c91ed14c3`. Both staging variants passed the
product and compile checks and reached the ordinary picker in a background
process after the original paths were withheld. The package checker rejected
the actual acceptance executable when presented as production. Adding a
resource to the staged production app also caused its startup identity check
to fail before launch.

| Variant | Executable SHA-256 | Staged-file manifest SHA-256 |
| --- | --- | --- |
| Opt-in | `a147e15e5627cc4b758e3801b4089e56fdbee7d19781be7472027b76187b2a17` | `5d78a6a2dd9b7cf1cab1084cc1c6698f7270a5b24ab251d623aa7218e62971c5` |
| Disabled | `fa7e3240bbcdcd88a06ad5c5d689135e833b57c0f412494f33aca36ff70a077c` | `0ec3c3c7ffd8dd8af38e4db07f739db36ab211ef7022c23291d1b49f857d71c2` |

Both link maps retained LibFuturo, Muhtari, GabbaBoy and Nesturbator.
The opt-in map additionally retained DuoSpool. The notices for those
archives matched the SDK and Player sources. LaunchServices rejected the
unsigned local bundle in this run. The bounded startup check therefore
invoked the staged executable directly in the logged-in Aqua session.
It observed the picker and confirmed process exit, with the window kept
in the background.
