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
