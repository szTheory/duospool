# Copied-code provenance register

This file records every piece of code copied from another project into DuoSpool. The project prefers a small, flat
dependency tree, and a small copied helper with recorded provenance can beat a new dependency (CONTEXT.md D-08).
A copy carries licence and maintenance obligations that a dependency hides, so each copy is marked in the file and
registered here. The principle and the mechanism are in docs/decisions/0007-copied-code-provenance.md.

PR checklist: No code copied from another project without a Provenance marker and a PROVENANCE.md entry.

That line moves into the pull-request template when the Phase 2 CI workflow arrives (CI-01, record 0006); until then this file and record 0007 carry it.

Each entry is one block of `key: value` lines, separated from the next by a blank line. `scripts/provenance-check`
reads only the text after the `## Entries` line. Emulator code from other projects is read-only reference and is never copied.

## Entries

id: PROV-0001
source-url: https://github.com/libretro/libretro-common/blob/ae22debd425c33fe355ac2e51d9a140d7e8b3fa6/include/libretro.h
upstream-ref: ae22debd425c33fe355ac2e51d9a140d7e8b3fa6
upstream-path: include/libretro.h
license-spdx: MIT
license-url: https://github.com/libretro/libretro-common/blob/ae22debd425c33fe355ac2e51d9a140d7e8b3fa6/LICENSE
upstream-notice: Copyright (C) 2010-2024 The RetroArch team
local-paths: hosts/libretro/libretro.h
modifications: one marker line prepended; remainder byte-identical to upstream, upstream SHA-256 469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da (384327 bytes), measured local SHA-256 4abe78904fdbdafffbeb1c6738d4b435c2b2c02ffc9e0bbdea1228c4436ddb3e
copied-on: 2026-12-09
copied-by: The DuoSpool Authors
maintenance-owner: owner
why-copy-not-dependency: the libretro ABI is one MIT header file, so a hash-verified copy keeps the fast gate free of a network fetch and adds no package dependency
sync-policy: frozen
licence-decision: MIT is on the project licence allowlist

id: PROV-0002
source-url: https://github.com/szTheory/libfuturo
upstream-ref: c4bf4345b3b0099f2d3da23cff1f46b856c0ac28
upstream-path: include/libfuturo/libfuturo.h
license-spdx: Apache-2.0
license-url: https://www.apache.org/licenses/LICENSE-2.0 (the upstream repository ships that licence text as LICENSE)
upstream-notice: the upstream header carries no copyright line of its own; the upstream repository LICENSE is Apache-2.0
local-paths: hosts/libfuturo/libfuturo.h
modifications: three-line notice prepended (provenance marker, Apache-2.0 SPDX line, pin pointer line); remainder byte-identical to upstream, upstream SHA-256 a022b5e3b1ae6a17548f900f408688a32c1279e7825a484180e5b6e5e127c76c (17075 bytes), measured local SHA-256 44c0017b16b5127e044223911f5d2c110a675f9a65533450cb0d8c84c974ea80 (17309 bytes)
copied-on: 2026-12-29
copied-by: The DuoSpool Authors
maintenance-owner: owner
why-copy-not-dependency: the LibFuturo source API is one Apache-2.0 header file, so a hash-verified copy keeps the fast gate free of a network fetch and adds no package dependency
sync-policy: frozen
licence-decision: Apache-2.0 is on the project licence allowlist
