---
status: owner-recorded
owner-statement: Owner said "Apache 2.0 for the code for sure. I don't know what the best license is for the logo. I honestly don't really care that much, but whatever would be most appropriate for like a, for that level of, for that type of asset. I don't know if that's Creative Commons or what." in the coordinator session, 2026-12-17
owner-date: 2026-12-17
supersedes: 0004 (code licence only)
research-ref: record 0004; record 0007
reopen-if: the owner proposes relicensing (needs every contributor's consent once outside contributions exist)
---

<!-- SPDX-License-Identifier: Apache-2.0 -->

# 0013: Apache-2.0 only for code, CC BY 4.0 for the logo

## Context and gate

Record 0004 licensed the code as `MIT OR Apache-2.0`. The logo files in `docs/brand/` carried no licence. Licensing is an owner decision. Every commit at the time of this record is by The DuoSpool Authors.

## Options considered

| Option | Reading | Evidence label |
|--------|---------|----------------|
| A. Apache-2.0 only for code | One licence, with its patent grant and contribution terms | Owner decision (see `owner-statement`) |
| B. Keep MIT OR Apache-2.0 | The record 0004 choice | Not selected |
| C. CC BY 4.0 for the logo | Reuse with attribution, no trademark rights (CC BY 4.0 section 2(b)(2)) | Agent choice under the owner's delegation, told to the owner |
| D. Leave the logo unlicensed, or CC0 | All rights reserved, or no attribution condition | Not selected |

## Decision

- Code is `Apache-2.0`. `LICENSE-MIT` is removed, and SPDX headers of project files name `Apache-2.0`.
- The logo files in `docs/brand/` are CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/). No trademark rights are granted.
- Authored fixture sources and the ROMs built from them stay `0BSD`.
- Third-party material keeps its own licence and notices: the libretro header (MIT, PROV-0001), the LibFuturo header (Apache-2.0, PROV-0002) and the SingleStepTests notice (MIT, record 0012). The allowlist of record 0007 is unchanged.
- `hosts/libfuturo/player-candidate/acceptance.patch` adds a file to LibFuturo and keeps the MIT identifier that LibFuturo uses for that directory.
- Contributions are inbound=outbound under Apache-2.0.

## Consequences and what is not decided here

- Releases and revisions already published under `MIT OR Apache-2.0` keep that dual licence.
- Earlier decision records, evidence and integration reports are not rewritten. Their `MIT OR Apache-2.0` headers and statements describe the time they were written; this record governs the current tree.
- Record 0004 still governs visibility, the copyright holder and the fixture licence.
- Not decided here: trademark clearance of the `DuoSpool` name, which is a working name and is not trademark-cleared.
