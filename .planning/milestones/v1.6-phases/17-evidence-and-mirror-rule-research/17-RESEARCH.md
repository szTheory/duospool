# Phase 17: Evidence and Mirror-Rule Research - Research

**Researched:** 2026-12-10
**Domain:** PC Engine / TurboGrafx-16 HuCard plain-mapper bank mirroring; evidence-ledger and independent-oracle process
**Confidence:** MEDIUM for the 128 KiB rule; MEDIUM-LOW for the 512 KiB rule (a candidate arithmetic is recorded with a live emulator disagreement); HIGH for the process mechanics (ledger, oracle, pins and gate)

## Summary

The console-side facts are well established. The HuC6280 has a 21-bit physical address bus, the HuCard window is physical `0x000000-0x0FFFFF` (banks `$00-$7F` of 8 KiB), and the mapper register supplies physical A13-A20 [VERIFIED: fixtures/lib/cites.txt:16,21] [CITED: https://pce.nesdev.org/w/index.php?title=CPU_memory_map&action=raw]. The HuCard connector carries every physical address pin PA0-PA20, with PA20 used as `/CE` [CITED: https://pce.nesdev.org/wiki/HuCard_pinout]. What no primary Hudson/NEC document found in this session states is the **card-side** decode: how many address lines the ROM on a given card actually uses, and therefore how an undersized card mirrors.

Two candidate rules survive the evidence:

- **128 KiB: `file bank = b mod 16`.** Unanimous across the sources consulted: the MAME, Beetle and Geargrafx generic paths all give a 16-bank period, and the detailed community card-type model says a 1 Mbit card is a single ROM #0 mirrored within its 512 KiB region and again into the upper region. No disagreement was recorded.
- **512 KiB: `file bank = b mod 64` (recommended).** This is the single-ROM mirror model: a 4 Mbit ROM fills the lower 512 KiB region and the upper region `0x080000-0x0FFFFF` is a mirror of ROM #0. It matches MAME, the na6ko card-type analysis, the pcetech "smaller than 1MB may be mirrored" note, and the ROM-reader mirror-point evidence. **Three emulators disagree**: Beetle, Geargrafx and Mesen2 map banks 64-127 to file banks 32-63 (`32 + (b and 0x1F)`), a partial mirror with no physical basis; the reverseengineering.wiki explicitly labels those tables "compatibility choice, not a hardware statement".

The honest outcome is that **neither rule earns `supported`**. No primary Hudson document states the card-side decode, no E2 independent verdict exists, and E4 (emulator differential) never counts. Both rules are recorded as `assumed` with **E0** evidence, exactly as the existing `LED-LOAD-0003` 256K/384K/1M rules are. The 512 KiB disagreement is recorded rather than voted away.

**Primary recommendation:** Add `LED-LOAD-0006` (128K, `b mod 16`) and `LED-LOAD-0007` (512K, `b mod 64`) as `assumed`, E0, `PENDING:19` entries; narrow the open `LED-LOAD-0004` to the still-unresolved 768K/192K sizes; extend `tests/conformance/mirror-oracle.awk` and `scripts/conformance-run` to the two new sizes in the same change; regenerate the claim inventory. Do not change `src/core/mapper.c` in this phase; Phase 18 appends the enum values and mirror rows, and Phase 19 adds the synthetic fixtures, banksig cases and red-capable controls.

## Project Constraints (from CLAUDE.md)

| Directive | How this research complies |
|-----------|---------------------------|
| **Rights:** no commercial ROMs, firmware, system cards, disc images, private saves or credentials in the repo or public CI; fixture admission needs recorded provenance and redistribution terms | No content is copied or generated; the synthetic recipe is an integer LCG with 0BSD provenance; no game bytes, firmware or disc image is used or linked |
| **Core boundary:** deterministic machine behaviour lives in the core; hosts own input, files, pacing, devices, UI and storage policy | The rule is core mapper arithmetic; no host concern is introduced |
| **Dependencies:** small, flat, well-justified tree; a copied helper with provenance can beat a dependency | No dependency is added; the oracle stays POSIX awk, the ledger stays the strict TOML subset |
| **Evidence:** support claims must name the profile and evidence tier; a matching hash proves repeatability only unless tied to an independent oracle | Both rules stay `assumed` at E0; the oracle is a second implementation of the recorded rule, not an independent hardware oracle; no support claim is added |
| **CI:** the fast PR path stays fast; fuzzing, matrices and noisy performance tests are staged by measured value | No CI job or stage is added; the oracle loop grows by two sizes (128 extra awk rows), a negligible cost |
| **Content as attack surface:** game images, firmware, disc images, saves and archive parsers are security boundaries | The loader's length/bank/offset checks are unchanged; the new sizes are accepted only through the size enum and the existing bounds |
| **Authority gates:** licensing, visibility, public release, content rights, hardware qualification and external publication need owner decisions | This is a research/ledger change only; no publication, release or qualification claim is made |
| **GSD workflow enforcement:** file-changing work starts through a GSD command | This document is the Phase 17 research artifact; the planner/executor will make the edits inside the GSD phase |

## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| EVID-01 | Ledger entries record the 128 KiB and 512 KiB mirror rules with their evidence tier, source, and pins | Exact proposed entries `LED-LOAD-0006`/`LED-LOAD-0007` below, with sources, disagreement, tier and `PENDING:19` pins; `LED-LOAD-0004` narrowed; `ledger/REQUIRED` rows and the oracle guard clauses given |
| EVID-02 | The claim inventory and profile records stay accurate; no unqualified compatibility claim is added | `scripts/profile-inventory --render` regenerates the inventory (counts 75→77 total, 55→57 assumed); the README supported list is unchanged (15 supported); `docs-check` claim-word and supported-list rules are untouched |

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|--------------|----------------|-----------|
| Record the mirror rule | Evidence ledger (`ledger/entries/*.toml`) | Claim inventory projection | The ledger is the source of truth; the inventory is a deterministic projection checked by `profile-inventory --check` |
| Guard the rule text | Independent oracle (`tests/conformance/mirror-oracle.awk`) | `scripts/conformance-run` | The oracle refuses to judge if the ledger clause drifts (`ORACLE_RULE_TEXT_DRIFT`) |
| Implement the rule | Core mapper (`src/core/mapper.c`, `ds_mapper.h`) | Loader classifier (`src/core/boot.c`) | The size enum is classified once at boot; the mapper reads through a size-indexed table |
| Prove the rule | Conformance cases (`tests/conformance/cases/`) | Synthetic generator (`tests/conformance/synth.c`) and fixture manifest | Phase 19: tagged images + banksig cases compare the core against the oracle |
| Keep claims honest | README Status section and `docs/claim-inventory/` | `scripts/docs-check` | No new `supported` entry, no claim word, no unqualified compatibility statement |

## Standard Stack

This phase adds **no libraries and no packages**. It edits the project's existing evidence machinery.

### Core
| Tool | Version present | Purpose | Why Standard |
|------|-----------------|---------|--------------|
| POSIX `sh` | GNU bash 3.2.57 on this host | Gate and harness scripts | The gate's portability target; macOS `/bin/sh` is bash 3.2 |
| POSIX `awk` | BSD awk 20200816 on this host | Independent mirror oracle and ledger/inventory rules | Portable across the gate's gawk/mawk runs; no interval expressions or `gensub` |
| C11 compiler | Apple clang 21.0.0 on this host | Core and conformance runner | The project's core language; the gate also runs gcc/clang on Linux |
| CMake / Ninja | 4.4.3 / 1.13.2 | Build the gate preset | Existing build path; no change |
| `git` | 2.41.0 | Provenance and commit | Existing workflow |

### Supporting
| Tool | Purpose | When to Use |
|------|---------|-------------|
| `scripts/ledger-check` | Validate the strict TOML subset, status rules and required entries | Every ledger edit |
| `scripts/profile-inventory --render/--check` | Regenerate/verify the claim inventory projection | After every ledger edit |
| `scripts/inventory-check` | Resolve `TEST:` pins in both directions | After every ledger/case pin edit |
| `tests/conformance/mirror-oracle.awk` | Independent bank-signature arithmetic and rule-text guard | Extended in this phase for 128/512 |
| `scripts/conformance-run` | Writes `oracle.tsv` before the runner starts | Extended in this phase for the 128/512 rows |

**Installation:** none. No `npm install`, `pip install` or new dependency.

## Package Legitimacy Audit

**Not applicable — this phase installs no external packages.** All work is edits to existing in-repo text, awk and shell, plus (in Phase 18/19) C source and cases. No registry lookup, postinstall check or package-legitimacy verdict is needed.

## Architecture Patterns

### System Architecture Diagram

```
  research sources (manuals, pinout, community notes, emulator leads)
        |
        v
  ledger entry statement  ---- literal clause ---->  mirror-oracle.awk guard
  (LED-LOAD-0006/0007)                                (refuses to judge on drift)
        |                                                    |
        |  same rule, recorded once                         |  independent arithmetic
        v                                                    v
  src/core/mapper.c  ---------------------------->  oracle.tsv (SIZE BANK FILEBANK FIRST LAST)
  (mirror_128k / mirror_512k, size_row)                    |
        |                                                    |
        v                                                    v
  ds_mapper_read(bank, offset)  <---- banksig case ----  conformance runner
        |                                (256 reads per size)
        v
  run record: size=, enum=, digest  -->  claim inventory projection  -->  README Status
```

Data flows one way: the ledger text is the only place the rule is *stated*; the core and the oracle each implement it independently; a banksig case compares them; the claim inventory is rendered from the ledger, never hand-edited.

### Pattern 1: Ledger clause ↔ oracle guard ↔ core arithmetic

**What:** The rule is written once as a literal clause in the ledger statement. The oracle reads the statement and refuses to print rows unless the clause is present verbatim and terminated (`;`, `.`, `:`, or `"`). The oracle then computes the expected file bank with its own arithmetic (modulo/comparison, no bit operations), so a shared code path cannot hide a bug.
**When to use:** Any new size-class rule in this project.
**Example:**
```awk
# tests/conformance/mirror-oracle.awk (current, lines 19-26, 54-61)
function mirror(sz, b) {
  if (sz == 256) return b % 32
  if (sz == 384) {
    if (b < 64) return b % 32
    return 32 + (b % 16)
  }
  return b # 1024
}
guard("LED-LOAD-0003", "256K file bank = b mod 32")
guard("LED-LOAD-0003", "384K file bank = b and 0x1F when b below 0x40, 0x20 + (b and 0x0F) when b is 0x40 or above")
guard("LED-LOAD-0003", "1M file bank = b")
guard("LED-LOAD-0005", "banks 0x80 and above are not ROM")
```
[VERIFIED: tests/conformance/mirror-oracle.awk:19-26,54-61]

### Pattern 2: Evidence tiers are structural, not rhetorical

**What:** `scripts/ledger-check` enforces decision 0008: a `supported` entry needs at least one E1/E2/E3 item; E1 needs a `FACT` source; E3 needs an owner-gate decision; E0 and E4 never count. The checker enforces structure, not truth.
**When to use:** Every ledger entry. A rule backed only by emulator code or a community note stays `assumed` or `open`.
**Example:**
```toml
# decision 0008 (owner-recorded 2026-12-01)
# E0 proves repeatability only and never counts toward supported.
# E4 never backs a correctness claim and never counts toward supported.
# A supported entry needs at least one E1, E2 or E3 item.
```
[CITED: docs/decisions/0008-evidence-tier-policy.md:28-36]

### Anti-Patterns to Avoid
- **Treating emulator agreement as an oracle.** Three emulators share the 512K partial-mirror table; the reverseengineering.wiki itself calls it a compatibility choice. E4 is triage only.
- **Assuming the rule by analogy.** "256K is `b mod 32`, so 512K is `b mod 64`" is the right candidate here, but it is still an assumption that must be recorded with its disagreement, not asserted as fact.
- **Editing the ledger without the oracle.** A new clause that the oracle does not guard means a later drift is silent; the phase success criterion requires the two to change together.
- **Hand-editing the claim inventory.** It is a projection; edit the ledger and run `profile-inventory --render`.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Bank-signature expectations | A second table inside the runner, or expectations copied from the core | `tests/conformance/mirror-oracle.awk` | The oracle shares no code or table with the core or the generator; a copied table would correlate errors |
| Rule-text drift detection | A comment saying "keep in sync" | `guard()` in the oracle | A literal-substring check with a terminator catches a reworded or truncated clause and exits 1 |
| Claim inventory | A hand-maintained Markdown table | `scripts/profile-inventory --render` | The projection is checked byte-for-byte by `--check`; hand edits drift |
| Pin resolution | A manual cross-check | `scripts/inventory-check` | It enforces both directions (`TEST:` ↔ `pins`), including required and backlink rules |
| Size classification | A raw-length comparison in the loader | `ds_size_classify` over `size_row` | One classifier and one table keep the size enum the only source of truth |

**Key insight:** In this project the rule is stated once (ledger), implemented twice (core and oracle) and projected once (inventory). Any shortcut that collapses two of those links removes the check that catches a shared mistake.

## The Proposed Mirror Rules

### 128 KiB (131072 bytes, 16 file banks)

**Rule:** `file bank = b mod 16` for every window bank `b` in 0..127.

- Banks 0-15 read file banks 0-15; bank 16 reads file bank 0; bank 127 reads file bank 15.
- The image is a 1 Mbit single-ROM card. Under the card-type model, ROM #0 is mirrored within the 512 KiB lower region (four repeats of the 128 KiB image) and the upper region is a mirror of ROM #0 (four more repeats), so the period is 16 banks across the whole 128-bank window.
- No source consulted disagrees.

### 512 KiB (524288 bytes, 64 file banks)

**Recommended rule:** `file bank = b mod 64` for every window bank `b` in 0..127.

- Banks 0-63 read file banks 0-63; bank 64 reads file bank 0; bank 127 reads file bank 63.
- The image is a 4 Mbit single-ROM card. Under the card-type model, ROM #0 fills the 512 KiB lower region exactly and the upper region `0x080000-0x0FFFFF` is a mirror of ROM #0, so the period is 64 banks.
- **Disagreement:** Beetle, Geargrafx and Mesen2 map banks 64-127 to file banks 32-63 (`32 + (b and 0x1F)`), i.e. only the upper 256 KiB is repeated. MAME uses `b mod 64`. The community card-type model, the pcetech note and the ROM-reader mirror-point evidence support `b mod 64`. No primary Hudson document settles it.

### Boundary behaviour (both sizes)

- The window is banks `$00-$7F`; banks `0x80` and above are not ROM and return `DS_MAP_UNMAPPED` without writing the output byte [VERIFIED: src/core/ds_mapper.h:18-20, src/core/mapper.c:74-76].
- An offset of 8192 or above in a mapped bank returns `DS_MAP_BAD_OFFSET` without writing the output byte [VERIFIED: src/core/mapper.c:77-79].
- The mirror function is applied only to banks 0-127; the bounds check `index >= size_row[cls].bytes` keeps the read inside the image [VERIFIED: src/core/mapper.c:80-85].
- For 128K the highest valid byte is index 131071 (file bank 15, offset 8191); for 512K it is index 524287 (file bank 63, offset 8191).
- The 1 MiB cap is unchanged: `DS_ROM_CAP` is 1048576 [VERIFIED: src/core/ds_core.h:16].

## Source Table

### Primary-source facts (console side only)

| Source | What it states | Confidence |
|--------|----------------|------------|
| HuC6280 Hardware Manual H8-1 (page image) | 2M physical, 64K logical address space [VERIFIED: fixtures/lib/cites.txt:16] | HIGH (primary manual, project image read) |
| HuC6280 Hardware Manual H8-7 (page image) | The MPR byte supplies physical A13 to A20 [VERIFIED: fixtures/lib/cites.txt:21] | HIGH (primary manual, project image read) |
| HuCard pinout, PCEdev wiki | All 21 physical address pins PA0-PA20 are on the connector; "PA20 is used as /CE"; D0-D7 order differs by region [CITED: https://pce.nesdev.org/wiki/HuCard_pinout] | MEDIUM-HIGH (community wiki, specific and consistent with the manual) |
| CPU memory map, PCEdev wiki | Banks `$00-$7F` are HuCard; "most HuCards lack any sort of memory mapper and simply use the highest address bit as a chip enable" [CITED: https://pce.nesdev.org/w/index.php?title=CPU_memory_map&action=raw] | MEDIUM-HIGH (community wiki) |
| HuC62 System Outline Note (PDF, 5 pages) | High-level block description only; no HuCard slot, card ROM or mirror content [CITED: https://blockos.org/releases/pcengine/documentation/HuC62%20-%20System%20Outline%20Note.pdf] | HIGH that it is silent (read this session) |
| HuC62 Tech Notes (PDF) | VDC/VCE programming examples; no card interface or mirror content [CITED: https://blockos.org/releases/pcengine/documentation/HuC62%20-%20Tech%20Notes.pdf] | HIGH that it is silent (read this session) |

**What no primary source states:** the card-side address-line decode, the mirror period of an undersized ROM, or a per-size bank formula. The manual and pinout establish the 21-bit bus and the 8 KiB window; they do not state how a 128 KiB or 512 KiB card's ROM is wired.

### Community leads (secondary; not E1)

| Source | What it states | Confidence |
|--------|----------------|------------|
| na6ko, "HuCard の memory mapping" (2016-09-03) | Two 512 KiB regions: `0x000000-0x07FFFF` = ROM #0, `0x080000-0x0FFFFF` = ROM #1. Type 1 (2 Mbit or less, and 4 Mbit) is ROM #0 only; an undersized ROM is mirrored, and `0x080000-0x0FFFFF` is "ROM #0 (mirror, readonly)". Type 2 (3/6/8 Mbit) is ROM #0 + ROM #1, each mirrored independently. [CITED: https://na6ko.hatenadiary.jp/entry/20160903/p1] | MEDIUM (detailed hardware analysis, but a personal blog, not Hudson) |
| pcetech.txt, Charles MacDonald (2001-2002) | Memory map: `$00-$7F` = HuCard ROM; note 1: "Depending on the configuration of the HuCard, ROMs smaller than 1MB may be mirrored within this range." [CITED: https://github.com/suisuisi/gamegirl/blob/master/CoreCPU/TurboGrafx16/docs/pcetech.txt] | MEDIUM (long-standing community hardware notes) |
| skaman / tamanegi_taro ROM reader, sanni CartReader | Size detection by comparing the first 64 bytes at 128/256/512 KB mirror points; 384K special case where `0x40000` mirrors `0x00000` and `0x80000` is real data. The 512K mirror point is `0x80000`. [CITED: https://forum.arduino.cc/t/rom-reader-for-super-nintendo-super-famicom-game-cartridges/155260] | MEDIUM (empirical community tooling, not a document) |
| reverseengineering.wiki, "Format:PC Engine HuCard ROM image" | Tabulates Mesen2's tables: 384K `0,1,0,1,2,2,2,2`; 512K `0,1,2,3,2,3,2,3`; 768K `0,1,2,3,4,5,4,5`; explicitly "that emulator's compatibility choice, not a hardware statement". [CITED: https://reverseengineering.wiki/w/Format:PC_Engine_HuCard_ROM_image] | MEDIUM for the table, HIGH for the caveat |

### Emulator leads (CODE; E4 triage only, never an oracle)

| Source | What it states | Confidence |
|--------|----------------|------------|
| MAME `pce_slot.cpp` `rom_map_setup` | 384K blocks `0,1,0,1,2,2,2,2`; 192K blocks `0,1,2,2,0,1,2,2`; otherwise fill and mirror. 128K → `b mod 16`; 256K → `b mod 32`; 512K → `b mod 64`; 1M → `b`. [CITED: https://raw.githubusercontent.com/mamedev/mame/master/src/devices/bus/pce/pce_slot.cpp] | MEDIUM (code read; agrees with the card-type model on 128K/512K) |
| Beetle PCE `huc.cpp` | 384K: lower `x & 0x1F`, upper `(x & 0xF) + 32`. 512K: lower `x & 0x3F`, upper `(x & 0x1F) + 32` (banks 64-127 → file banks 32-63). 256K/1M: generic `x % (m_len/8192)`. [CITED: https://raw.githubusercontent.com/libretro/beetle-pce-libretro/master/mednafen/pce/huc.cpp] | MEDIUM (code read; the 512K upper-half mapping is the disagreement) |
| Geargrafx `media.cpp` | 384K: lower `x & 0x1F`, upper `(x & 0x0F) + 0x20`. 512K: lower `x & 0x3F`, upper `(x & 0x1F) + 0x20` (same partial mirror). 768K: lower `x & 0x3F`, upper `(x & 0x1F) + 0x40`. 256K/1M: default `x % rom_bank_count`. [CITED: https://raw.githubusercontent.com/drhelius/Geargrafx/main/src/media.cpp] | MEDIUM (code read; 512K agrees with Beetle) |
| Mesen2 (via reverseengineering.wiki) | 512K group offsets `0,1,2,3,2,3,2,3` (128 KiB units), i.e. banks 64-127 → file banks 32-63. [CITED: https://reverseengineering.wiki/w/Format:PC_Engine_HuCard_ROM_image] | MEDIUM (second-hand table; agrees with Beetle/Geargrafx) |
| common_source_project-fm7 `pce.cpp` (lead) | `if (size <= 0x080000) memcpy(cart + 0x080000, cart, 0x080000); /* mirror 512KB rom data */` and a read path masked with `0x7ffff`; i.e. `b mod 64` for 512K. | LOW-MEDIUM (search-result lead, not re-read at the source) |

### What no source states

- No Hudson/NEC document found in this session states the card-side mirror period or a per-size bank formula.
- No source explains why Beetle/Geargrafx/Mesen2 use the 512K partial mirror; the reverseengineering.wiki calls it a compatibility choice.
- No source gives a 128K disagreement.

## Evidence-Tier Recommendation

Decision 0008 is explicit: E0 proves repeatability only; E4 never backs a correctness claim; `supported` needs E1, E2 or E3 [CITED: docs/decisions/0008-evidence-tier-policy.md:28-36]. Apply it:

| Rule | Recommended status | Recommended evidence | Why |
|------|--------------------|----------------------|-----|
| 128K `b mod 16` | `assumed` | **E0** (the Phase 19 banksig case; none yet) | The console-side bus/window is documented, but the card-side mirror is not. The emulator and community agreement is E4/REPORT, not E1. |
| 512K `b mod 64` | `assumed` | **E0** (the Phase 19 banksig case; none yet) | Same, plus a live E4 disagreement. The card-type model and ROM-reader evidence are REPORT/CODE, not FACT. |
| 512K partial mirror (alternative) | not chosen | — | It is the emulator compatibility choice; choosing it would be E4-as-oracle and would contradict the single-ROM model. |

**No promotion.** An E1 item needs a cited `FACT` source; the manual pages are FACT for the bus and window but do not state the card-side rule. An E2 item needs an independent verdict; the awk oracle is a second implementation of the same assumption. An E3 item needs a hardware measurement with an owner-gate decision record. None exists.

## Exact Proposed Ledger Entries

> **Line-length constraint:** the ledger schema caps every line at 400 characters and allows no string escapes. The `sources` arrays below are trimmed to fit; verify each line with `sh scripts/ledger-check --required ledger/REQUIRED --profiles profiles ledger/entries` and shorten further if a line trips `LINE_TOO_LONG`.

### New `ledger/entries/LED-LOAD-0006.toml` (128K)

```toml
# SPDX-License-Identifier: 0BSD
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
# The 128K plain mapper rule (v1.6 EVID-01). A modelling assumption: the console-side bus and window are documented; the card-side mirror is not stated in a primary Hudson source. The independent oracle tests/conformance/mirror-oracle.awk guards the clause literally.
id = "LED-LOAD-0006"
statement = "DuoSpool models the 128K plain mapper window of banks 0 to 127 as: 128K file bank = b mod 16."
profile = "pce-hucard-2btn"
status = "assumed"
sources = ["CODE|MAME|128K generic: b mod 16 (02-RESEARCH)", "CODE|Beetle PCE|128K generic: x % 16 (huc.cpp)", "CODE|Geargrafx|128K default: x % 16 (media.cpp)", "REPORT|na6ko|type 1 (2/4 Mbit): ROM #0 only, upper half mirrors ROM #0", "REPORT|pcetech.txt|ROMs under 1MB may be mirrored in 0x00-0x7F", "FACT|H8-7|MPR byte supplies physical A13 to A20"]
evidence = []
disagreement = "none recorded among the sources consulted: MAME, Beetle, Geargrafx, na6ko and pcetech all give a 128K image a 16-bank period (b mod 16); no primary Hudson document states the card-side decode"
pinning_test = "PENDING:19"
updated = "2026-12-10"
assumption = "The rule is a modelling assumption: the console-side 21-bit bus and 8 KiB window are documented (H8-1, H8-7), but the card-side mirror is not stated in a primary Hudson document. The candidate follows the single-ROM mirror model and the emulator generic paths; it is fixed behaviour of the mapper named plain (mapper_rule plain-v1), not a profile setting."
revisit_phase = 19
withheld = ["any claim that the rule matches hardware"]
origin = "v1.6 EVID-01"
```

### New `ledger/entries/LED-LOAD-0007.toml` (512K)

```toml
# SPDX-License-Identifier: 0BSD
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
# The 512K plain mapper rule (v1.6 EVID-01). A modelling assumption: the single-ROM mirror model is chosen and the emulator partial-mirror disagreement is recorded. The independent oracle tests/conformance/mirror-oracle.awk guards the clause literally.
id = "LED-LOAD-0007"
statement = "DuoSpool models the 512K plain mapper window of banks 0 to 127 as: 512K file bank = b mod 64."
profile = "pce-hucard-2btn"
status = "assumed"
sources = ["CODE|MAME|512K generic: b mod 64 (02-RESEARCH)", "REPORT|na6ko|type 1 4 Mbit: ROM #0 fills 0x000000-0x07FFFF, upper half mirrors ROM #0", "REPORT|skaman ROM reader|512K mirror point 0x80000", "CODE|Beetle PCE|512K upper: file banks 32-63 (huc.cpp)", "CODE|Geargrafx|512K upper: file banks 32-63 (media.cpp)", "CODE|Mesen2|512K blocks 0,1,2,3,2,3,2,3"]
evidence = []
disagreement = "512K: MAME, na6ko and pcetech give the full mirror b mod 64; Beetle, Geargrafx and Mesen2 give banks 64 and above file banks 32 to 63 (32 + (b and 0x1F)); no primary Hudson document settles it"
pinning_test = "PENDING:19"
updated = "2026-12-10"
assumption = "The rule is a modelling assumption: the console-side 21-bit bus and 8 KiB window are documented, but the card-side mirror is not stated in a primary Hudson document. The candidate follows the single-ROM mirror model and the MAME/na6ko reading; it is fixed behaviour of the mapper named plain (mapper_rule plain-v1), not a profile setting."
revisit_phase = 19
withheld = ["any claim that the rule matches hardware"]
origin = "v1.6 EVID-01"
```

### Amend `ledger/entries/LED-LOAD-0004.toml` (narrow to 768K/192K)

```toml
# SPDX-License-Identifier: 0BSD
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
# Open conflict (D-44, D-82): how a 768 KiB or 192 KiB HuCard maps into the bank window. The 512 KiB rule is now recorded in LED-LOAD-0007; the two remaining sizes are refused.
id = "LED-LOAD-0004"
statement = "DuoSpool models a 512 KiB plain HuCard by LED-LOAD-0007 and refuses a HuCard image of 768 KiB or 192 KiB as load.size_unsupported because the supported-size rule admits only 128 KiB, 256 KiB, 384 KiB, 512 KiB and 1 MiB; an image above the 1 MiB cap, a 2 MiB image included, is refused as load.too_large by the cap and not by the size rule."
profile = "pce-hucard-2btn"
status = "open"
sources = ["CODE|MAME|192K special map 0,1,2,2,0,1,2,2 (02-RESEARCH)", "CODE|Beetle PCE|192K modulo 24 banks (02-RESEARCH)", "CODE|Geargrafx|as Beetle for 192K; 768K special case of 0x60 banks (02-RESEARCH)", "UNKNOWN|pcetech.txt|primary source unreachable, not read"]
evidence = []
disagreement = "768K and 192K remain open: MAME and Beetle/Geargrafx disagree on 192K, and 768K is special-cased by Geargrafx only; the 512K rule is now recorded in LED-LOAD-0007 with the Beetle/Geargrafx/Mesen2 partial-mirror disagreement"
pinning_test = "TEST:ref_size_768k"
updated = "2026-12-10"
withheld = ["any claim about a 768 KiB or 192 KiB card", "any claim about how such a card maps into the bank window"]
origin = "02-CONTEXT D-44"
```

### No change to `LED-LOAD-0003` and `LED-LOAD-0005`

- `LED-LOAD-0003` keeps the 256K/384K/1M clauses and its `TEST:accept_384k_banksig` pin. The new rules get their own entries so each can carry its own pin (the inventory rule allows one `pinning_test` per entry, and a case may only pin the entry whose `pinning_test` names that case).
- `LED-LOAD-0005` already states the window and the `0x80+` boundary; it covers the new sizes without change.

### `ledger/REQUIRED` additions

```
LED-LOAD-0006 v1.6 EVID-01
LED-LOAD-0007 v1.6 EVID-01
```

### Oracle guard clauses (must change with the ledger)

Add to `tests/conformance/mirror-oracle.awk` `BEGIN`:

```awk
guard("LED-LOAD-0006", "128K file bank = b mod 16")
guard("LED-LOAD-0007", "512K file bank = b mod 64")
```

Extend `mirror()`:

```awk
function mirror(sz, b) {
  if (sz == 128) return b % 16
  if (sz == 256) return b % 32
  if (sz == 384) {
    if (b < 64) return b % 32
    return 32 + (b % 16)
  }
  if (sz == 512) return b % 64
  return b # 1024
}
```

Extend the size validation and usage comment:

```awk
if (size != 128 && size != 256 && size != 384 && size != 512 && size != 1024) {
  print "ORACLE_BAD_SIZE " size > "/dev/stderr"
  exit 2
}
# usage: ... KIB is 128, 256, 384, 512 or 1024
```

### Case/pin changes that keep the gate green

- `tests/conformance/cases/ref_size_768k.toml`: add `pins = ["LED-LOAD-0004"]` (it becomes the entry's pinning case).
- `tests/conformance/cases/ref_size_512k.toml`: change `pins = ["LED-LOAD-0004"]` to `pins = []` and update its `meaning` to say the 512 KiB rule is recorded in `LED-LOAD-0007` and the refusal is temporary until Phase 18 implements the size class.
- Do **not** add `accept_128k_banksig`/`accept_512k_banksig` in this phase: they need `plain-128k`/`plain-512k` fixtures (Phase 19). The new entries use `PENDING:19`, which `inventory-check` skips and `ledger-check` allows on a non-supported entry.

### Claim inventory regeneration

```bash
sh scripts/profile-inventory --render > docs/claim-inventory/pce-hucard-2btn-r1.md
sh scripts/profile-inventory --check
```

Expected counts: **77 total; supported 15; assumed 57; open 3; deferred 2; refuted 0; withdrawn 0** (was 75/15/55/3/2/0/0). The README supported list stays at the same 15 ids.

## Implementation Notes for Phase 18

These are notes for the next phase; **do not change `src/core/mapper.c` in Phase 17**.

### `enum ds_size` placement

Append after `DS_SIZE_1M` so the existing values 1/2/3 and the serial output stay unchanged:

```c
/* current: src/core/ds_mapper.h:23 */
enum ds_size { DS_SIZE_NONE = 0, DS_SIZE_256K = 1, DS_SIZE_384K = 2, DS_SIZE_1M = 3, DS_SIZE_COUNT };

/* proposed */
enum ds_size {
    DS_SIZE_NONE = 0,
    DS_SIZE_256K = 1,
    DS_SIZE_384K = 2,
    DS_SIZE_1M = 3,
    DS_SIZE_128K = 4,
    DS_SIZE_512K = 5,
    DS_SIZE_COUNT
};
```
[VERIFIED: src/core/ds_mapper.h:23]

Why append: `src/core/serial.c` writes `ds_size_bytes(inst->size_class)` and `inst->size_class` into the CONT region [VERIFIED: src/core/serial.c:250-251]. Keeping 256K/384K/1M at 1/2/3 means existing digests, snapshots and record `enum=` values are unchanged; the serial version does not need a bump for a new enum member. The snapshot decoder compares `size_class` and `ds_size_bytes` on restore, so a 128K/512K snapshot restores only into a matching instance [VERIFIED: src/core/snapshot.c:240-244].

### `size_row` rows

```c
/* current: src/core/mapper.c:36-43 */
static const struct {
    uint32_t bytes;
    mirror_fn mirror;
} size_row[DS_SIZE_COUNT] = {
    [DS_SIZE_256K] = {262144u, mirror_256k},
    [DS_SIZE_384K] = {393216u, mirror_384k},
    [DS_SIZE_1M] = {1048576u, mirror_1m},
};

/* proposed additions */
    [DS_SIZE_128K] = {131072u, mirror_128k},
    [DS_SIZE_512K] = {524288u, mirror_512k},
```
[VERIFIED: src/core/mapper.c:36-43]

`ds_size_classify` iterates `i = 1` to `DS_SIZE_COUNT - 1` and returns the first row whose `mirror != NULL` and `bytes == len` [VERIFIED: src/core/mapper.c:45-55]; it picks up the new rows with no change.

### Mirror functions

Keep each rule on **one line** so `scripts/control-mutate` can anchor a wrong-mirror control on exactly that expression (the 384K rule is already one line for this reason):

```c
/* 128K: file bank = b mod 16 */
static uint32_t mirror_128k(uint32_t b)
{
    return b % 16u;
}

/* 512K: file bank = b mod 64 */
static uint32_t mirror_512k(uint32_t b)
{
    return b % 64u;
}
```
[VERIFIED: src/core/mapper.c:23-33 for the existing one-line 384K anchor pattern]

### Loader / classifier

- `src/core/boot.c` `check_supported_size` already uses `ds_size_classify` and refuses `DS_SIZE_NONE` [VERIFIED: src/core/boot.c:259-266]; accepting the new sizes needs no loader change beyond the enum/table.
- `check_cap` uses `DS_ROM_CAP` (1048576) [VERIFIED: src/core/boot.c:234-241]; 128K/512K are below it.
- `check_short` uses `DS_MIN_SIZE` (8192) and `check_bank_multiple` uses `len % 8192` [VERIFIED: src/core/boot.c:243-257]; both new sizes pass.
- `ds_mapper_read` already bounds-checks the computed index against the image size and `DS_ROM_CAP` [VERIFIED: src/core/mapper.c:80-85]; the new mirror functions cannot read out of range.
- `src/core/ds_mapper.h` header comment says "Every rule is a modelling assumption (LED-LOAD-0003, LED-LOAD-0005)" [VERIFIED: src/core/ds_mapper.h:6-7]; extend the id list to `LED-LOAD-0003, LED-LOAD-0005, LED-LOAD-0006, LED-LOAD-0007` when the rules land.

### Serial, snapshot and record

- No `DS_SERIAL_VERSION` bump is required: the region layout is unchanged; only the values of `size_class`/`size bytes` for the new instances differ.
- The run record prints `size=` from `ds_size_bytes` and `enum=` from `size_class`; a 128K instance reports `size=131072 enum=4`, a 512K instance `size=524288 enum=5`. Existing 256K/384K/1M records are byte-identical.
- The record skeleton row count pinned in `runner.c` is per-instance, not per-size; no change.

### Oracle / conformance-run

- `tests/conformance/mirror-oracle.awk`: the mirror/guard/size changes above.
- `scripts/conformance-run`: change `for ks in 256 384 1024` to `for ks in 128 256 384 512 1024` and the row-count assertion from 384 to 640 [VERIFIED: scripts/conformance-run:247-258]. Update the header comment "384 rows" to "640 rows".
- `tests/conformance/mapkinds.c` `kind_unmapped` hardcodes the three recipes and `sizes=3` [VERIFIED: tests/conformance/mapkinds.c:116-151]; Phase 19 extends it to five recipes (or adds a sibling case).

### Synthetic fixtures (Phase 19, for context)

- `tests/conformance/synth.c` `plain_recipe[]` gains `{"plain-128k", 131072u}` and `{"plain-512k", 524288u}` [VERIFIED: tests/conformance/synth.c:26-34]. `tag_banks` already tags every 8 KiB bank of the natural size with `(k*37+11) mod 256` / `(k*91+5) mod 256` [VERIFIED: tests/conformance/synth.c:132-148]; the oracle's tag formula matches [VERIFIED: tests/conformance/mirror-oracle.awk:63-66].
- `fixtures/manifest/plain_128k.toml` and `plain_512k.toml` follow `plain_256k.toml`/`plain_384k.toml`: `kind = "synthetic"`, `source = "tests/conformance/synth.c"`, the recipe text, `size`, the measured `sha256`, `licence = "0BSD"`, `redistribution = "generated-not-committed"`, and `verdict_source = "spec-literal:LED-LOAD-0006"` / `LED-LOAD-0007`.

## Common Pitfalls

### Pitfall 1: Treating three emulators as a hardware oracle
**What goes wrong:** The 512K partial mirror (banks 64-127 → file banks 32-63) is implemented by Beetle, Geargrafx and Mesen2, so a majority vote picks it.
**Why it happens:** The three share a compatibility choice; the reverseengineering.wiki says so explicitly.
**How to avoid:** Record `b mod 64` as the candidate from the card-type model and MAME, and record the three-emulator disagreement in `LED-LOAD-0007`. E4 never backs a claim (decision 0008).
**Warning signs:** A ledger entry that says "three emulators agree" and marks `supported`.

### Pitfall 2: Changing the enum order and shifting existing values
**What goes wrong:** Inserting `DS_SIZE_128K` before `DS_SIZE_256K` renumbers 256K/384K/1M and changes every record `enum=`, digest and snapshot.
**Why it happens:** The enum is used as a serialised value, not just a table index.
**How to avoid:** Append the two new members after `DS_SIZE_1M`; keep 1/2/3 fixed. Phase 18 success criterion 3 requires existing classification, mapping, digests and conformance results to stay unchanged.
**Warning signs:** A digest or record test that was not touched goes red.

### Pitfall 3: Adding the ledger clause without the oracle guard
**What goes wrong:** The ledger says `b mod 64`, the oracle still only guards `LED-LOAD-0003`, and a later reword silently changes the rule.
**Why it happens:** The oracle's `guard()` only checks the entries it names.
**How to avoid:** Add the two `guard()` calls in the same change as the ledger entries, as the phase success criterion 4 requires.
**Warning signs:** `mirror-oracle.awk` runs clean after a statement edit it should have rejected.

### Pitfall 4: Forgetting the conformance-run row count
**What goes wrong:** The oracle loop gains two sizes but the assertion still expects 384 rows, so the harness errors (exit 2).
**Why it happens:** The loop and the assertion are separate lines.
**How to avoid:** Change both to five sizes / 640 rows in one edit.
**Warning signs:** `HARNESS_ERROR the oracle did not give exactly 384 rows`.

### Pitfall 5: A `TEST:` pin to a case that does not exist yet
**What goes wrong:** `LED-LOAD-0006` pins `TEST:accept_128k_banksig` before Phase 19 adds the case; `inventory-check` reports `INV_PIN_UNRESOLVED`.
**Why it happens:** The case needs a `plain-128k` fixture that does not exist in Phase 17.
**How to avoid:** Use `PENDING:19` in Phase 17; change it to `TEST:` in Phase 19 when the case lands.
**Warning signs:** `INV_PIN_UNRESOLVED`.

### Pitfall 6: Hand-editing the claim inventory
**What goes wrong:** The counts or rows drift from the ledger and `PROFILE_INVENTORY_DRIFT` fails.
**Why it happens:** The inventory is a projection, not a source.
**How to avoid:** Edit the ledger, then `profile-inventory --render > docs/claim-inventory/pce-hucard-2btn-r1.md`.
**Warning signs:** `PROFILE_INVENTORY_DRIFT`.

### Pitfall 7: Adding a compatibility or accuracy word
**What goes wrong:** `docs-check` flags `DOCS_CLAIM_WORD` or `DOCS_SUPPORTED_LIST`; a new `supported` entry changes the README list.
**Why it happens:** The 512K research is tempting to describe as "supported".
**How to avoid:** Keep both entries `assumed`, E0; the README supported list stays at the same 15 ids; use the project's withheld vocabulary.
**Warning signs:** `DOCS_CLAIM_WORD`, `DOCS_SUPPORTED_LIST`.

### Pitfall 8: A ledger line over 400 characters
**What goes wrong:** `ledger-check` reports `LINE_TOO_LONG`.
**Why it happens:** The `sources` array is one line and the disagreement text is long.
**How to avoid:** Trim source details (keep the label, ref and one short fact); move nuance to `disagreement`/`assumption`, which are separate lines.
**Warning signs:** `LINE_TOO_LONG`.

### Pitfall 9: The 384K clause form differs from the 384K oracle arithmetic
**What goes wrong:** The ledger says `b and 0x1F`/`0x20 + (b and 0x0F)` while the oracle computes `b % 32`/`32 + (b % 16)`; they are equal for 0-127, but a future edit to one without the other drifts.
**Why it happens:** The clause is prose and the oracle is arithmetic.
**How to avoid:** The guard checks the clause literally; the oracle arithmetic is its own. Keep the new clauses in the same "N file bank = b mod M" form and the oracle's `%` arithmetic matching. The banksig case is the cross-check.
**Warning signs:** A clause reword that the guard does not catch (because the guard's substring still matches) but the arithmetic changes.

### Pitfall 10: Keeping the stale `LED-LOAD-0004` 512K refusal sentence
**What goes wrong:** After Phase 18 accepts 512K, `LED-LOAD-0004` still says 512K is refused.
**Why it happens:** The entry was narrowed in Phase 17 but its statement is only fully updated when the implementation lands.
**How to avoid:** Phase 18 updates `LED-LOAD-0004` (or its successor) and re-pins `ref_size_512k`/`accept_512k_banksig` in the same change that flips the refusal to acceptance.
**Warning signs:** A ledger statement that contradicts the conformance outcome.

## Code Examples

### The clause form the oracle guards

```toml
statement = "DuoSpool models the 128K plain mapper window of banks 0 to 127 as: 128K file bank = b mod 16."
statement = "DuoSpool models the 512K plain mapper window of banks 0 to 127 as: 512K file bank = b mod 64."
```
The guarded substrings are `128K file bank = b mod 16` and `512K file bank = b mod 64`; each is followed by `.` in the statement, which satisfies the guard's terminator rule [VERIFIED: tests/conformance/mirror-oracle.awk:38-50].

### Current core enum and table (verbatim, for the Phase 18 diff)

```c
enum ds_size { DS_SIZE_NONE = 0, DS_SIZE_256K = 1, DS_SIZE_384K = 2, DS_SIZE_1M = 3, DS_SIZE_COUNT };
```
[VERIFIED: src/core/ds_mapper.h:23]

```c
    [DS_SIZE_256K] = {262144u, mirror_256k},
    [DS_SIZE_384K] = {393216u, mirror_384k},
    [DS_SIZE_1M] = {1048576u, mirror_1m},
```
[VERIFIED: src/core/mapper.c:40-42]

### Current oracle mirror and guard (verbatim, for the Phase 17 diff)

```awk
function mirror(sz, b) {
  if (sz == 256) return b % 32
  if (sz == 384) {
    if (b < 64) return b % 32
    return 32 + (b % 16)
  }
  return b # 1024
}
```
[VERIFIED: tests/conformance/mirror-oracle.awk:19-26]

```awk
  guard("LED-LOAD-0003", "256K file bank = b mod 32")
  guard("LED-LOAD-0003", "384K file bank = b and 0x1F when b below 0x40, 0x20 + (b and 0x0F) when b is 0x40 or above")
  guard("LED-LOAD-0003", "1M file bank = b")
  guard("LED-LOAD-0005", "banks 0x80 and above are not ROM")
```
[VERIFIED: tests/conformance/mirror-oracle.awk:54-57]

## State of the Art

| Old approach | Current approach | When changed | Impact |
|--------------|------------------|--------------|--------|
| A single emulator's table treated as the mapping truth | Card-type model + independent oracle + recorded disagreement | This research | The 512K partial mirror is labelled a compatibility choice, not hardware |
| `b mod 32` for 256K, special-case 384K, identity 1M | Add `b mod 16` and `b mod 64` as their own ledger entries with their own pins | v1.6 | Each rule has its own source, disagreement and pin |
| A comment "keep the rule in sync" | Literal clause guard + independent arithmetic | Phase 2 (D-59) and later | A drift refuses to judge instead of silently passing |
| E0 as an afterthought | E0 for repeatability; E1/E2/E3 for support; E4 triage only | Decision 0008 (2026-12-01) | Emulator agreement cannot promote a rule |

**Deprecated/outdated:**
- "Three emulators agree, so it is hardware." The 512K case is the counter-example.
- "512K is the same shape as 256K." It is the same *candidate* shape (`b mod N`), but it is a separate assumption with a live disagreement.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | 128K mirrors as `b mod 16` | Proposed rules | A 128K game that relies on a different period would read wrong banks; the banksig case (Phase 19) would catch a core/oracle mismatch only, not a wrong shared assumption |
| A2 | 512K mirrors as `b mod 64` | Proposed rules | If the real 512K cards use the Beetle/Geargrafx/Mesen2 partial mirror, banks 64-127 read wrong; most 512K games may only use banks 0-63, so the practical impact is unproven |
| A3 | The 512K disagreement is a compatibility choice, not a hardware variant | Source table | If a real 512K board uses the partial mirror, the chosen rule is wrong for that board; a hardware measurement (E3) or a primary document (E1) would settle it |
| A4 | `PENDING:19` is an acceptable Phase 17 pin | Exact ledger entries | The phase success criterion asks for "pins"; a reviewer may require the cases first, which would push the ledger change to Phase 19 |
| A5 | The na6ko card-type model applies to the named 512K games | Summary / Open Questions | The model is a community analysis; the games were not inspected |
| A6 | Appending enum values 4/5 does not change existing serial output | Implementation notes | A digest or record test that encodes `DS_SIZE_COUNT` or assumes a value could break; the serial layout is unchanged, but verify the full gate |

## Open Questions (RESOLVED)

1. **Does any primary Hudson/NEC document state the card-side decode?**
   - What we know: the HuC6280 Hardware Manual and the HuCard pinout establish the 21-bit bus, the 8 KiB window and PA20=/CE; the HuC62 System Outline Note and Tech Notes are silent.
   - What's unclear: whether a HuCard developer manual, a card schematic or a Hudson internal document exists outside the archive checked.
   - Recommendation: keep the rule `assumed`; if such a document is found, it becomes an E1 `FACT` source and can promote the entry.
   - RESOLVED: no primary Hudson/NEC document was found in this session; keep the rule `assumed` and record it with E0 evidence.

2. **Is the Beetle/Geargrafx/Mesen2 512K partial mirror a real board variant or a shared quirk?**
   - What we know: three emulators use `32 + (b and 0x1F)` for banks 64-127; the reverseengineering.wiki calls the tables compatibility choices; MAME, na6ko, pcetech and the ROM-reader evidence support `b mod 64`.
   - What's unclear: whether a specific 512K board uses the partial mirror, and whether the named 512K games depend on banks 64-127.
   - Recommendation: record the disagreement in `LED-LOAD-0007`; a hardware measurement (E3, owner gate) or a board teardown is the promotion path.
   - RESOLVED: record the disagreement in `LED-LOAD-0007` and keep the entry `assumed`/E0; the three-emulator agreement is not treated as an oracle.

3. **Do the named 512K games read banks 64-127?**
   - What we know: a 512K ROM fits in banks 0-63; a game can map those with MPR0-6 and use MPR7 for bank 0. Most games may never touch 64-127.
   - What's unclear: whether any named title relies on the mirror (e.g., for a reset-vector alias or a bank probe).
   - Recommendation: Phase 20's Deck smoke test is the practical check; if a title fails, the device log and first-fault diagnostics localize the read.
   - RESOLVED: defer the practical check to Phase 20's Deck smoke test; this phase makes no claim about whether any title reads banks 64-127.

4. **Should the two new rules be one entry or two?**
   - What we know: the inventory rule allows one `pinning_test` per entry; a case may only pin the entry whose `pinning_test` names that case.
   - What's unclear: whether the planner prefers a single amended `LED-LOAD-0003` (fewer entries, one pin) or two new entries (one pin each).
   - Recommendation: two new entries, as proposed; it gives each rule its own pin, source and disagreement.
   - RESOLVED: use two new entries, `LED-LOAD-0006` and `LED-LOAD-0007`, as planned; each gets its own pin, source and disagreement.

5. **What promotes an assumed rule later?**
   - E1: a primary Hudson/NEC document stating the card-side decode.
   - E3: a hardware measurement with a recorded setup and an owner-gate decision record (e.g., reading a 512K card's banks 64-127 on a real console).
   - E2: an authored diagnostic ROM with a verdict independent of DuoSpool's model (e.g., a test run on real hardware, which is E3-adjacent).
   - E4 alone never promotes (decision 0008).
   - RESOLVED: only E1, E2 or E3 promotes a rule; E4 alone never promotes (decision 0008), and this phase adds no promotion.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| POSIX `sh` | Gate and harness | ✓ | GNU bash 3.2.57 (macOS `/bin/sh`) | Any POSIX shell |
| POSIX `awk` | Oracle, ledger/inventory rules | ✓ | BSD awk 20200816 | gawk or mawk (CI runs both) |
| C11 compiler | Core and runner | ✓ | Apple clang 21.0.0 | gcc or clang |
| CMake | Gate build | ✓ | 4.4.3 | — |
| Ninja | Gate build | ✓ | 1.13.2 | — |
| `git` | Provenance and commit | ✓ | 2.41.0 | — |

**Missing dependencies with no fallback:** none.
**Missing dependencies with fallback:** none.

## Validation Architecture

> Nyquist validation is enabled (`workflow.nyquist_validation: true` in `.planning/config.json`). This section covers both the Phase 17 evidence checks and the Phase 19 rule tests that the later phases will run.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | Project-owned C conformance runner (`tests/conformance/runner.c`) + POSIX awk oracles + POSIX sh gate |
| Config file | `scripts/check` (stage registry); `CMakePresets.json` for the build |
| Quick run command | `sh scripts/check --stage ledger-entries` / `--stage profile-inventory` / `--stage inventory` / `--stage conformance` / `--stage fixtures` / `--stage docs-claims` |
| Full suite command | `sh scripts/check` |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| EVID-01 | The 128K/512K ledger entries exist, pass the schema and status rules, and are listed in `ledger/REQUIRED` | unit (ledger) | `sh scripts/check --stage ledger-entries` | ✅ (entries to add) |
| EVID-01 | The oracle guards the new clauses and refuses on drift | unit (awk) | `awk -v size=128 -f tests/conformance/mirror-oracle.awk >/dev/null` and the gate's `conformance` stage | ✅ (guard to add) |
| EVID-01 | The claim inventory is a clean projection of the ledger | unit (projection) | `sh scripts/check --stage profile-inventory` | ✅ |
| EVID-01 | New/amended ledger IDs resolve both ways | unit (pins) | `sh scripts/check --stage inventory` | ✅ |
| EVID-02 | No new `supported` entry and no claim word | unit (docs) | `sh scripts/check --stage docs-claims` | ✅ |
| 128K/512K rule (Phase 19) | Every window bank reads the file bank of the rule | integration (banksig) | `sh scripts/check --stage conformance` with `accept_128k_banksig`/`accept_512k_banksig` | ❌ Wave 0 (Phase 19) |
| 128K/512K rule (Phase 19) | Banks `0x80+` unmapped; offset 8192 bad; no value written | integration (unmapped) | `sh scripts/check --stage conformance` with the extended `accept_unmapped_banks` | ❌ Wave 0 (Phase 19) |
| 128K/512K rule (Phase 19) | A wrong mirror, an off-by-one bank and a wrong size turn the gate red | negative control | `sh scripts/check --stage conformance` (`CONTROL wrong-mirror RED_OK`) | ❌ Wave 0 (Phase 19) |

### Sampling Rate
- **Per task commit:** the focused stage(s) for the files touched: `sh scripts/check --stage ledger-entries`, `--stage profile-inventory`, `--stage inventory`, `--stage conformance`, `--stage fixtures`, `--stage docs-claims`.
- **Per wave merge:** `sh scripts/check` (full gate).
- **Phase gate:** full suite green before `/gsd-verify-work`; no new dependency and no recurring CI job.

### Observable signals
- `STATUS ledger ok` — the ledger schema/status/required rules pass.
- `STATUS profile inventory ok` — the claim inventory is the exact projection.
- `STATUS inventory ok` — every `TEST:` pin resolves both ways.
- `STATUS conformance ok n=...` — all required cases produced their RESULT lines.
- `STATUS fixtures ok` — every emitted recipe has a manifest entry with the right size/hash.
- `ORACLE_RULE_TEXT_DRIFT file=... clause=...` — the ledger clause drifted; the oracle refused to judge (exit 1).
- `ORACLE_BAD_SIZE` — a size argument outside 128/256/384/512/1024 (exit 2).
- `INV_PIN_UNRESOLVED` / `INV_PIN_BACKLINK` — a pin does not resolve both ways.
- `PROFILE_INVENTORY_DRIFT` — the claim inventory is stale.
- `DOCS_SUPPORTED_LIST` / `DOCS_CLAIM_WORD` — an unqualified claim or a changed supported list.
- `RESULT accept_128k_banksig pass assertions=256` (Phase 19) — 128 banks × first/last byte.
- `RESULT accept_512k_banksig pass assertions=256` (Phase 19).
- `CONTROL wrong-mirror RED_OK` — the toy mirror mutation turned the named case red; `NOT_RED` is a gate failure.

### Wave 0 Gaps
- [ ] `ledger/entries/LED-LOAD-0006.toml` and `LED-LOAD-0007.toml` — this phase.
- [ ] `ledger/REQUIRED` rows and the `ref_size_768k`/`ref_size_512k` pin edits — this phase.
- [ ] `mirror-oracle.awk` guard/mirror/size edits and the `conformance-run` loop/row count — this phase.
- [ ] `tests/conformance/synth.c` recipes `plain-128k`/`plain-512k` — Phase 19.
- [ ] `fixtures/manifest/plain_128k.toml` / `plain_512k.toml` — Phase 19.
- [ ] `accept_128k_banksig` / `accept_512k_banksig` cases and the extended `accept_unmapped_banks` — Phase 19.
- [ ] `wrong-mirror` control `EXPECT` additions (and an off-by-one/wrong-size control) — Phase 19.
- [ ] Framework install: none; the existing C/awk/sh stack covers everything.

## Security Domain

> `security_enforcement` is not set to `false` in `.planning/config.json`, so this section is included. The phase adds no runtime parser and no dependency; the content boundary is unchanged.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No authentication surface |
| V3 Session Management | no | No session surface |
| V4 Access Control | no | No access-control surface |
| V5 Input Validation | yes | The loader checks length against the size enum, `DS_ROM_CAP`, the 8 KiB multiple and the minimum; the mapper checks bank `< 0x80`, offset `< 8192` and the computed index against the image size [VERIFIED: src/core/boot.c:234-266, src/core/mapper.c:62-87] |
| V6 Cryptography | no | No new cryptography; the existing in-house SHA-256 is untouched |

### Known Threat Patterns for the C/awk/ledger stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Oversized or non-bank-multiple content | Tampering | `check_cap`, `check_bank_multiple`, `check_supported_size` refuse with typed `load.*` codes; negative controls cover each |
| Out-of-bounds mapper read from a wrong table entry | Tampering | `index >= size_row[cls].bytes || index >= DS_ROM_CAP` refuses without writing the output byte [VERIFIED: src/core/mapper.c:80-85] |
| A drifted rule text silently changing the oracle's verdict | Tampering | The oracle's literal `guard()` exits 1 on drift; the banksig case compares core and oracle |
| A hand-edited claim inventory hiding an unqualified claim | Repudiation | `profile-inventory --check` compares the projection byte-for-byte; `docs-check` enforces the supported list and the withheld words |
| Copying emulator code or content into the repo | Legal/rights | Emulator sources are read as leads only; no code is copied; no content is used |

## Sources

### Primary (HIGH confidence)
- HuC6280 Hardware Manual, page images H8-1 and H8-7 (project page-image reads; `fixtures/lib/cites.txt:16,21`).
- HuC62 System Outline Note and HuC62 Tech Notes (PDF, read this session; both silent on the card interface): https://blockos.org/releases/pcengine/documentation/HuC62%20-%20System%20Outline%20Note.pdf and https://blockos.org/releases/pcengine/documentation/HuC62%20-%20Tech%20Notes.pdf
- Project decisions: `docs/decisions/0008-evidence-tier-policy.md` (owner-recorded 2026-12-01); `docs/decisions/0002-first-profile.md` (owner-recorded 2026-11-09).
- Project code read this session: `src/core/mapper.c`, `src/core/ds_mapper.h`, `src/core/boot.c`, `src/core/ds_core.h`, `src/core/serial.c`, `src/core/snapshot.c`, `tests/conformance/mirror-oracle.awk`, `tests/conformance/mapkinds.c`, `tests/conformance/synth.c`, `scripts/conformance-run`, `scripts/inventory-check`, `scripts/profile-inventory`, `scripts/docs-check`, `scripts/check`, `ledger/SCHEMA.md`, `ledger/REQUIRED`, `ledger/entries/LED-LOAD-0003/0004/0005.toml`, `tests/conformance/cases/*`, `fixtures/manifest/plain_256k.toml`, `fixtures/manifest/plain_384k.toml`.

### Secondary (MEDIUM confidence; community hardware documentation)
- na6ko, "HuCard の memory mapping" (2016-09-03): https://na6ko.hatenadiary.jp/entry/20160903/p1
- Charles MacDonald, pcetech.txt: https://github.com/suisuisi/gamegirl/blob/master/CoreCPU/TurboGrafx16/docs/pcetech.txt
- PCEdev wiki, HuCard pinout: https://pce.nesdev.org/wiki/HuCard_pinout
- PCEdev wiki, CPU memory map: https://pce.nesdev.org/w/index.php?title=CPU_memory_map&action=raw
- reverseengineering.wiki, "Format:PC Engine HuCard ROM image": https://reverseengineering.wiki/w/Format:PC_Engine_HuCard_ROM_image
- skaman / tamanegi_taro ROM reader discussion: https://forum.arduino.cc/t/rom-reader-for-super-nintendo-super-famicom-game-cartridges/155260

### Tertiary (LOW confidence; emulator leads, E4 triage only)
- MAME `pce_slot.cpp`: https://raw.githubusercontent.com/mamedev/mame/master/src/devices/bus/pce/pce_slot.cpp
- Beetle PCE `huc.cpp`: https://raw.githubusercontent.com/libretro/beetle-pce-libretro/master/mednafen/pce/huc.cpp
- Geargrafx `media.cpp`: https://raw.githubusercontent.com/drhelius/Geargrafx/main/src/media.cpp
- Mesen2 512K table via reverseengineering.wiki (second-hand).
- common_source_project-fm7 `pce.cpp` (search-result lead; not re-read at the source).

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — the phase uses the existing C/awk/sh toolchain; no new dependency.
- Architecture: HIGH — the ledger/oracle/core/fixture chain is read from the source and the scripts.
- 128K rule: MEDIUM — unanimous sources and a coherent model, but no primary Hudson source.
- 512K rule: MEDIUM-LOW — a candidate with a live three-emulator disagreement and no primary Hudson source.
- Pitfalls: HIGH — derived from the actual gate rules and the existing case/pin mechanics.

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (30 days for the stable hardware-model sources); re-check the emulator tables and any newly published primary document before promotion.
