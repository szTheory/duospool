# Phase 7: Source Review and Claim Reconciliation - Research

**Researched:** 2026-12-03  
**Domain:** HuC6280 PSG period claims, source identity, and claim-ledger reconciliation  
**Confidence:** MEDIUM

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Claim set
- Review `LED-AUD-0001` and `LED-AUD-0006`. The owner selected this PSG-period set by saying “follow ur recs” after the alternatives were presented; it feeds Phase 8's independent diagnostic decision.
- Review every clause of `LED-AUD-0006`, including channel, noise, and LFO period relations. A later diagnostic can support only clauses it independently judges.

#### Source identity and rights
- Use the HuC6280 Hardware Manual and HuC6280 PSG Manual bytes at MiSTer repository commit `827d45f45799b8ab3a536510847f2108a92e81bd`; the downloaded SHA-256 values match `fixtures/lib/TOOLS.md`.
- Preserve unknown publisher, edition, scan origin, and redistribution rights. Do not add scans or copied manual text to the repository or CI. The community host does not establish permission.
- The selected pages are H8-23 (PDF page 26), P8-9 (PDF page 11), and P8-12 (PDF page 14), using the page offsets already recorded in `fixtures/lib/TOOLS.md`.

#### Claim and evidence boundaries
- Keep the claims `assumed`; the manual formulas and the model's agreement with them do not establish the actual console clock or the open profile divisor.
- Leave `psg_tick_divisor` open. No physical capture, profile revision, pitch claim, or timing-accuracy claim is in scope.

#### Review record
- Add a compact phase-scoped source-review record that links the two ledger entries to the existing source identity and page-citation records. Record the reviewed page mapping, reconciliation, status decision, reviewer/date, and limitations without reproducing manual pages or text.
- Keep the ledger as the canonical claim/status record; do not create a second profile inventory or new dependency.

#### Decided autonomously
- Pin the reviewed manual URLs to the current upstream repository commit while preserving the recorded byte hashes; this is a reversible provenance improvement and keeps the review reproducible.

### the agent's Discretion
- Exact review-record table layout, local link syntax, and narrow wording edits needed to make the existing claims match the page evidence.

### Deferred Ideas (OUT OF SCOPE)

Physical oscillator measurement, hardware qualification, closing `psg_tick_divisor`, PSG pitch claims, and any change to profile revision or broader PC Engine support.
</user_constraints>

## Project Constraints (from AGENTS.md)

- Preserve user work and distinguish owner decisions, source-backed facts, model observations, proposals, and unknowns. Keep the current boundary to the base HuCard profile; do not infer region/revision choices or broader media support.
- Keep `psg_tick_divisor` open and do not turn a hash, model agreement, or manual-derived expectation into hardware qualification. Do not claim pitch, timing accuracy, or an oscillator measurement.
- Treat manuals and other external source content as untrusted input. Keep scans and copied manual text outside the repository and CI unless permission is established; a matching hash does not grant reuse rights.
- Prefer existing repository formats and the smallest dependency tree. Do not add a dependency or freeze a new API for this documentation and ledger reconciliation.
- Use deterministic checks where useful. The single local gate is `sh scripts/check`; a full run is required before any commit. A narrow stage run does not replace it.
- Automate useful verification and avoid user UAT. Keep acceptance statements narrow: a source reading or model agreement does not establish broad hardware accuracy.
- Do not add CI work unless it covers a distinct recurring failure class. If a CI run is introduced by later work, measure its critical path and cost without weakening evidence.
- At milestone boundaries, refresh `.planning/ROLLING-ROADMAP.md` before opening a new milestone; that boundary is outside this phase.
- Use the Codex runtime. OpenGSD status and phase summaries end with the project model profile shown in this research's final metadata section.

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| SRC-01 | For each claim selected for v1.1 review, its cited source record identifies the source and byte identity, maps the reviewed fact to the applicable page label (including printed and PDF page numbers when they differ), and records who reviewed it and when. Unknown edition, publisher, or rights provenance stays labeled unknown; scans are not copied into the repository or CI without permission. | Pinned source bytes and the existing page-label offsets are verified below; plan for one phase review record with source identity, page mapping, reviewer/date, and unknown provenance fields. `[VERIFIED: .planning/REQUIREMENTS-v1.1.md:26-31]` |
| CLM-01 | A bounded set of high-impact existing claims for `pce-hucard-2btn@r1` is checked against its cited primary-manual pages. Each resulting ledger status and wording matches what that page actually supports; unclear or disputed behavior remains assumed or open, with its limit stated. | P8-9, P8-12, and H8-23 were independently inspected as page images. Reconcile wording while preserving the assumed statuses and limits. `[VERIFIED: .planning/REQUIREMENTS-v1.1.md:32-35]` |
</phase_requirements>

## Summary

This is a documentation and claim-ledger phase, not a runtime implementation phase. Keep the two ledger entries canonical, pin only the two reviewed manual URLs to the selected MiSTer commit, and add a small review matrix linking each entry to the existing tool/source identity record and page-citation registry. Put a back-link in each ledger file as a TOML comment; keep `evidence` empty and the statuses assumed unless later evidence independently qualifies a narrower claim. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

Independent page-image review confirms the manual copy's stated relations: the PSG manual expresses channel, LFO, and noise rates relative to its `fmaster`; the hardware manual identifies the PSG input `CLKP` as `OSC1/3`. Converting the documented rates to OSC1 clock units yields the existing 6F channel-word step, 192F wave cycle, 384NF noise period, and 6F2FLF LFO-coupled word step. The pages and 7.16 MHz table do not measure an actual console oscillator, settle the profile field, authenticate the manual's publisher/edition/scan origin, or establish redistribution rights. `[CITED: pinned PSG manual P8-9/P8-12; pinned hardware manual H8-23]`

**Primary recommendation:** Keep the formulas as documentary expectations, explicitly show the unit conversion from PSG `fmaster` to OSC1 master-clock ticks, retain the `assumed` status and open divisor, and add only the phase-scoped review record and source URL pins. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

### Existing values inspected verbatim

- The canonical entry values are `id = "LED-AUD-0001"`, `status = "assumed"` and `id = "LED-AUD-0006"`, `status = "assumed"`. The current statements are `DuoSpool clocks every PSG counter at master/d, d the bound psg_tick_divisor; d = 6 equals P8-9 with fmaster = OSC1/3 (H8-23), checked against the P8-12 table, and d = 3 doubles every PSG frequency relative to those pages; no hardware measurement exists. Modelling assumption.` and `DuoSpool models, with psg_tick_divisor bound to 6, a channel cycle of 192 x F master clocks for F >= 1, a noise clock of 384 x NFc for NFc >= 1 (NFc the complement of the 5 NOISE FRQ bits) and an LFO-coupled select-1 step of 6 x F2 x FLF for F2, FLF >= 1, equal to P8-9 with fmaster = OSC1/3 (H8-23); the cycle also matches the P8-12 table. Modelling assumption.` `[VERIFIED: ledger/entries/LED-AUD-0001.toml:5-8; ledger/entries/LED-AUD-0006.toml:6-9]`
- The existing hardware manual record reads `HuC6280 Hardware Manual (label H8-n is PDF page n+3): ...master... ; 1196754 bytes ; sha256 40a32e5dec7fefd8ea1893be91a53e6f6d4eae5f9c86154019ae792b40374fcb`; the PSG manual record reads `HuC6280 CMOS Programmable Sound Generator Manual (label P8-n is PDF page n+2): ...master... ; 934252 bytes ; sha256 2f463fd388cd64bc1bef79d259cf456c2c6d4bd8aaba25918b71f2443af6c04b`. These values were downloaded from the accepted commit and the byte counts and digests matched. `[VERIFIED: fixtures/lib/TOOLS.md:51,66; pinned source download and local SHA-256 output, 2026-12-03]`
- The citation registry's page facts include `H8-23 ... CLKP with f = OSC1 / 3`, `P8-9 ... fOUT = fmaster/(2 x 32 x F) ... fLFO = fmaster/(2 x 32 x F2 x FLF) ... fNCL = fmaster/(2 x 32 x 2 x NF) ...`, and `P8-12 ... C1 F 3,421 (R3 D, R2 5D) 32.70 Hz; ... A4 F 254 (R3 0, R2 FE) 440.45 Hz`. `[VERIFIED: fixtures/lib/cites.txt:37,170,172]`
- The current two source-record URLs contain `/master/docs/`; the phase decision selects commit `827d45f45799b8ab3a536510847f2108a92e81bd`. `[VERIFIED: fixtures/lib/TOOLS.md:51,66; 07-CONTEXT.md, Source identity and rights]`

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Preserve source identity and page mapping | Repository documentation | Local verification scripts | The task records byte identity, page labels, review date, and provenance limitations; no application runtime behavior changes. `[CITED: .planning/REQUIREMENTS-v1.1.md:26-31]` |
| Maintain claim text and status | Claim ledger | Review record | The ledger remains canonical; the review record links and explains the source reconciliation without duplicating profile inventory. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]` |
| Check artifact shape and links | Local verification | — | Existing scripts validate structure and citations but do not judge the source interpretation. `[VERIFIED: scripts/ledger-check:1-6; scripts/fixture-lint:1-5]` |

## Standard Stack

### Core

| Library / format | Version | Purpose | Why Standard |
|------------------|---------|---------|--------------|
| Markdown and the existing ledger TOML subset | Existing repository format | Review record and claim edits | The project already stores the claim ledger as one strict-subset TOML entry per claim, checked by repository scripts. No new package is needed. `[VERIFIED: ledger/SCHEMA.md:1-9]` |
| Existing shell/AWK checkers | Existing repository scripts | Structural checks for the ledger and source citations | Existing scripts are the established local validation path; they explicitly do not adjudicate page interpretation. `[VERIFIED: scripts/ledger-check:5-6; scripts/fixture-lint:5-6]` |

### Supporting

| Tool | Version observed | Purpose | When to Use |
|------|------------------|---------|-------------|
| `curl` + `shasum` | curl 8.7.1; shasum 6.02 | Fetch the pinned bytes and compare their recorded identity | Only when reproducing this source review. `[VERIFIED: local tool/version and SHA-256 output, 2026-12-03]` |
| `pdfinfo` + `pdftoppm` | 26.04.0 | Inspect PDF metadata and render the selected page images | Only for source-page review; generated files belong in scratch storage. `[VERIFIED: local tool/version output, 2026-12-03]` |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| A new source database or profile inventory | A phase-scoped Markdown review matrix linked from the ledger | The matrix is enough for two claims and avoids a second claim/status source of truth. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]` |
| A new PDF parsing dependency or CI download step | Existing local PDF utilities and the current repository gate | The review is a bounded human-readable source check; a recurring CI download adds rights and network dependencies without verifying interpretation. `[CITED: AGENTS.md:33-39; .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]` |

**Installation:** None. This phase installs no external package. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

## Architecture Patterns

### System Architecture Diagram

```text
Pinned manual bytes (outside repository)
        │ hash check + page-image inspection
        ▼
Existing source identity record ── page labels/facts registry
        │                                      │
        ├──────────────┬───────────────────────┘
        ▼              ▼
LED-AUD-0001      LED-AUD-0006
        └───────┬──────┘
                ▼
Phase-scoped review record
                │
                ▼
Existing local structural gate
```

The flow distinguishes a document's statement, the arithmetic conversion between clock units, the model observation, and any actual hardware measurement. Keep those evidence classes explicit. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md; ledger/SCHEMA.md:23-28]`

### Recommended Project Structure

```text
.planning/phases/07-source-review-and-claim-reconciliation/
├── 07-CONTEXT.md
├── 07-RESEARCH.md
└── 07-SOURCE-REVIEW.md  # recommended compact record; exact path is discretionary
```

The review-record path is a reversible recommendation, not a locked project value: `[ASSUMED]`.

### Pattern 1: Immutable source identity plus page mapping

**What:** Pin the reviewed URLs to the selected repository commit while preserving the existing byte counts and SHA-256 values. Record each document's printed label and PDF page number, then cite the corresponding short fact row in the existing page registry.

**When to use:** Any phase that reviews one or more pages from the already cited manuals.

**Example review matrix:** `claim ID | manual | source hash | printed label | PDF page | reconciliation | retained status | limits | reviewer/date`.

**Source evidence:** The current tool record gives the page offset verbatim: `H8-n is PDF page n+3` and `P8-n is PDF page n+2`. `[VERIFIED: fixtures/lib/TOOLS.md:51,66]` The citation registry says `H8-23 ... CLKP with f = OSC1 / 3` and records `P8-9` and `P8-12` as image reads. `[VERIFIED: fixtures/lib/cites.txt:37,170-172]`

### Pattern 2: Keep documentation, model, and hardware claims separate

**What:** Write that the model uses a documented relation in a named unit system; say when a value is a mathematical conversion; keep the physical-console quantity withheld unless independently measured.

**When to use:** When a manual gives a clock ratio and a model uses another machine-time base.

**Example:** `manual rate in CLKP cycles → convert with CLKP = OSC1/3 → report derived OSC1-period expectation → leave physical clock/qualification unknown`.

The sample is an explanatory conversion, not a new profile field or hardware claim. `[CITED: pinned PSG manual P8-9; pinned hardware manual H8-23]`

### Anti-Patterns to Avoid

- **Calling the source `fmaster` an OSC1 master tick:** The PSG manual's frequency base is its PSG driving clock. H8-23 supplies the `OSC1/3` relationship; preserve the conversion explicitly. `[CITED: pinned PSG manual P8-9; pinned hardware manual H8-23]`
- **Promoting from a matching implementation:** The ledger schema says `This check enforces structure, not truth.` A source-derived formula or matching trace is not a physical clock measurement. `[VERIFIED: ledger/SCHEMA.md:5-7]`
- **Repeating mutable source URLs:** A `master` URL can change while leaving an old digest in place; pin the reviewed manual URLs to the accepted commit. `[VERIFIED: fixtures/lib/TOOLS.md:51,66; .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`
- **Adding page scans or copied prose to the review:** Keep only identity, mapping, short fact descriptions, and the reviewer’s reconciliation. `[CITED: fixtures/lib/TOOLS.md:48,63-69; .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Claim identity and limits | A parallel status/profile inventory | The two existing ledger records, with a review-record backlink | The ledger is the canonical status source. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]` |
| Manual page citation registry | A duplicate page table | `fixtures/lib/TOOLS.md` for file identity and `fixtures/lib/cites.txt` for page facts | Existing records hold hashes, offsets, verifier/date, and page notes. `[VERIFIED: fixtures/lib/TOOLS.md:46-69; fixtures/lib/cites.txt:4-12]` |
| Manual interpretation | An automated formula-to-hardware proof | A focused page-image review plus explicit unit conversion | Structural validators can confirm links and allowed values, not whether the page was interpreted correctly. `[CITED: 07-CONTEXT.md; VERIFIED: scripts/ledger-check:5-6]` |

**Key insight:** The useful deliverable is traceability and bounded wording. A new dependency or checker cannot fill the remaining provenance and physical-measurement gaps. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

## Common Pitfalls

### Pitfall 1: Mixing PSG clock cycles with OSC1 machine ticks

**What goes wrong:** The number in the PSG equation is treated as if it already counts the emulator's OSC1-based machine ticks.

**Why it happens:** P8-9 describes channel/noise/LFO relations using PSG `fmaster`, while H8-23 describes `CLKP` relative to `OSC1`.

**How to avoid:** Show the conversion in the review record. For the manual's definitions, a full 32-word channel cycle is 64F `fmaster` periods, or 192F OSC1 periods; one word step is 6F OSC1 periods. The noise interval converts to 384NF OSC1 periods. The LFO-coupled channel-1 word step converts to 6F2FLF OSC1 periods, given the manual's 32-word channel-2 cycle. These are derived documentary relations, not physical measurements. `[CITED: pinned PSG manual P8-9; pinned hardware manual H8-23]`

**Warning signs:** A claim omits which clock a “master clock” refers to, or uses the 7.16 MHz table as if it measured the console oscillator.

### Pitfall 2: Treating a table cross-check as independent hardware evidence

**What goes wrong:** The scale-table values are described as measured hardware pitch or as an oracle independent from the same manual formula.

**How to avoid:** Describe P8-12 only as an internal documentary cross-check at 7.16 MHz: A4 has F=254 and 440.45 Hz; C1 has F=3,421 and 32.70 Hz. Keep pitch and hardware claims withheld. `[CITED: pinned PSG manual P8-12; VERIFIED: fixtures/lib/cites.txt:172]`

### Pitfall 3: Missing a clause in the LFO or noise relation

**What goes wrong:** A review checks only channel frequency and leaves the noise complement, undefined zero case, or full-cycle-versus-word-step distinction unexamined.

**How to avoid:** Review each clause of `LED-AUD-0006`: channel F range, noise NF complement and undefined zero, LFO F2/FLF ranges, and the distinction between the 32-word LFO period and an individual word step. The existing page record captures the manual's applicability and conversion details. `[CITED: pinned PSG manual P8-9; VERIFIED: fixtures/lib/cites.txt:170]`

### Pitfall 4: Assuming hosting metadata proves rights or edition

**What goes wrong:** The MiSTer repository location or a matching hash is treated as permission to redistribute the PDF or as proof of original publisher and edition.

**How to avoid:** Keep publisher, edition, scan origin, and redistribution rights labeled unknown. The local PDF metadata reviewed here had blank title/author fields; this absence supplies no positive provenance evidence. Do not place scans or copied manual text in repository or CI. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md; VERIFIED: local pdfinfo output, 2026-12-03]`

## Code Examples

There is no new runtime code in this phase. Use the existing ledger fields and add the review link as a TOML comment, avoiding a new schema key. The schema accepts comments and rejects unknown keys; keep each ledger edit within that format. `[VERIFIED: ledger/SCHEMA.md:11-32]`

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Manual URLs point at the moving `master` branch while retaining a digest. | Use the accepted immutable commit URL for the reviewed Hardware and PSG manuals; retain the current hashes and lengths. | Phase 7 CONTEXT, 2026-12-03. | Reproduces the exact source bytes used for the review without changing page facts. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md; VERIFIED: fixtures/lib/TOOLS.md:51,66]` |

**Deprecated/outdated:** The two `master` URLs for the reviewed manuals should be replaced by their commit-pinned equivalents. Leave unrelated manual URLs untouched. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | `[ASSUMED]` Store the compact review matrix at `07-SOURCE-REVIEW.md` inside the Phase 7 directory and link it from ledger comments. | Architecture Patterns | Low; the phase-context decision permits a phase-scoped record and the exact path/link syntax is discretionary. |

**No hardware or profile assumptions are recommended for promotion.** The unknown provenance and rights listed below are explicit unknowns, not assumptions to resolve by inference.

## Open Questions

1. **Who originally published and scanned these manual copies, and which edition do they represent?**
   - What we know: The exact hosted PDF bytes and page images were re-fetched from the accepted commit and matched the existing byte counts and SHA-256 values. `[VERIFIED: pinned MiSTer source downloads; fixtures/lib/TOOLS.md:51,66]`
   - What's unclear: Original publisher, edition, scan origin, and redistribution permission. PDF title/author metadata is blank and does not answer these questions. `[ASSUMED: provenance remains unknown by owner decision; local PDF metadata observation]`
   - **Phase 7 disposition — record as unknown.** Publisher, edition, scan origin, and redistribution rights remain unresolved. Keep scans and copied text outside the repository and CI. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

2. **What is the physical console oscillator frequency for the selected profile?**
   - What we know: The inspected hardware page supplies the CLKP-to-OSC1 ratio; the PSG table uses a 7.16 MHz example. `[CITED: pinned hardware manual H8-23; pinned PSG manual P8-12]`
   - What's unclear: No physical measurement is in scope, and the table is not one. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`
   - **Phase 7 disposition — keep the divisor open.** The physical oscillator frequency remains unresolved. Limit the review to documentary clock and period relations and leave `psg_tick_divisor` open. `[CITED: .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| `curl` | Fetch pinned source bytes | Yes | 8.7.1 | None needed on this machine |
| `shasum` | Compare source byte identity | Yes | 6.02 | None needed on this machine |
| `pdfinfo` | Inspect local PDF metadata | Yes | 26.04.0 | None needed on this machine |
| `pdftoppm` | Render selected pages for visual review | Yes | 26.04.0 | None needed on this machine |

All four tools were available during this research; the downloads and rendered images were held in `/private/tmp`, outside the repository. No emulator, physical console, commercial ROM, or system-card image is needed for this documentation review. `[VERIFIED: local command/version and source-download output, 2026-12-03]`

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | Existing repository shell/AWK gate; no new test framework |
| Config file | None for this documentation-only work |
| Quick run command | `sh scripts/check` |
| Full suite command | `sh scripts/check` |

`ledger-check` validates structure and supported-status policy, not truth. The local gate is required before a commit; no test or gate was run as part of this research task. `[VERIFIED: ledger/SCHEMA.md:5-7; AGENTS.md:68-71]`

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| SRC-01 | Source bytes, hashes, page mapping, reviewer/date, and unknown provenance are recorded. | Structural check plus page-image review | `sh scripts/check` | Existing tool and citation records; phase review record is new |
| CLM-01 | The two bounded ledger statements and limits match the inspected manual pages and retain an honest status. | Source review plus structural check | `sh scripts/check` | Existing ledger entries and cases; only narrow edits if review finds a wording mismatch |

The automated gate establishes record shape and link/enum consistency. Page meaning is established by the recorded page-image review; do not describe the gate as proving hardware behavior. `[CITED: scripts/ledger-check; scripts/fixture-lint; .planning/REQUIREMENTS-v1.1.md:26-35]`

### Wave 0 Gaps

- None for a documentation-only reconciliation. Use the existing record checkers and a compact review table; a new general-purpose review framework would add more maintenance than evidence.

## Security Domain

This phase changes claim and source records only; it adds no network-facing application behavior, authentication, session, access-control, or cryptographic protocol. Treat source PDFs as untrusted external input, pin their source URL, verify their digest, and keep scans and copied text outside repository and CI inputs. A SHA-256 digest identifies bytes; it does not authenticate the author or grant redistribution rights. `[CITED: AGENTS.md:53-56; .planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md]`

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | No | No authentication surface in this phase |
| V3 Session Management | No | No sessions or cookies |
| V4 Access Control | No | No user or service authorization path |
| V5 Input Validation | Limited | Preserve the strict existing ledger subset and run existing structural checkers; do not parse arbitrary PDFs in CI. `[VERIFIED: ledger/SCHEMA.md:11-32]` |
| V6 Cryptography | No | SHA-256 is used for source identity only; no application cryptography is added |

### Known Threat Patterns for source-review tooling

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| External PDF content attempts to influence instructions or handling | Tampering | Treat document content as data; inspect only the cited pages; pin and hash bytes |
| Copyrighted scan or copied manual text enters version control or CI | Information disclosure / rights exposure | Keep downloads and renders in scratch storage; record identity and short page facts only; preserve rights as unknown |

## Sources

### Primary (source pages directly reviewed; source authenticity remains unverified)

- [HuC6280 Hardware Manual at the pinned MiSTer commit, H8-23 / PDF p.26](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf#page=26) — SHA-256 and page mapping cross-checked against `fixtures/lib/TOOLS.md`; H8-23 image inspected locally.
- [HuC6280 PSG Manual at the pinned MiSTer commit, P8-9 / PDF p.11 and P8-12 / PDF p.14](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%20Programmable%20Sound%20Generator%20Manual.pdf) — SHA-256 and page mapping cross-checked against `fixtures/lib/TOOLS.md`; both page images inspected locally.

### In-repository records

- `fixtures/lib/TOOLS.md:48-69` — manual byte records, page offsets, and rights boundary.
- `fixtures/lib/cites.txt:37,161-172` — H8-23 and PSG page image reads, dates, and short facts.
- `ledger/entries/LED-AUD-0001.toml:5-17` and `ledger/entries/LED-AUD-0006.toml:6-18` — canonical claims, status, and limits.
- `.planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md` — accepted phase boundary and locked choices.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing record formats and scripts are read directly in the repository; no new package is recommended.
- Architecture: MEDIUM — the phase boundary and source/ledger relationships are explicit; source authenticity remains unknown.
- Pitfalls: MEDIUM — selected page content was visually inspected and byte identity checked, while manual edition and rights provenance remain unresolved.

**Research date:** 2026-12-03  
**Valid until:** Stable for this pinned source commit; revisit if the source bytes, claim set, or profile scope changes.

### OpenGSD Model Profile

| GSD tier | Model | Effort |
|---|---|---|
| light | gpt-6-luna | xhigh |
| standard | gpt-6-luna | xhigh |
| heavy | gpt-6.2-sol | high |
