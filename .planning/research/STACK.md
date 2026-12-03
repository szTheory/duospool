# Technology Stack

**Project:** DuoSpool — v1.1 Base HuCard Profile Evidence and Qualification
**Researched:** 2026-12-03
**Confidence:** HIGH for retaining the established implementation stack; MEDIUM for the proposed citation metadata shape.

## Recommendation

Keep the implementation and build stack unchanged. C11 with CMake/Ninja, authored HuC6280 diagnostics assembled by ca65/ld65, the shell/AWK verification gates, claim ledger, raw sinks, headless runner, and installed-consumer proof already cover this milestone. Do not add a runtime library, database, PDF parser, test framework, or second assembler to the required gate.

The useful change is evidence metadata: extend the existing citation registry or add a small plain-text source record that pins each used manual scan and distinguishes its printed page from its PDF page. Extend the current fixture/citation checker to reject missing or dangling source/page references. Record local page-image rendering details when a rendered image was used to read a claim, but keep manual PDFs and derived images out of the repository and CI unless their redistribution rights are explicitly established. A source hash identifies bytes; it does not grant rights.

This recommendation supersedes the old stack proposal where it suggested Rust as the default. The owner selected C11 + CMake + Ninja in decision 0001 on 2026-11-09; no evidence in this narrow milestone reopens that choice.

## Recommended Stack

| Area | Existing technology | v1.1 use | Recommendation |
|---|---|---|---|
| Core | C11 | Keep machine behavior and raw evidence sinks unchanged | No language, API/ABI, or core-boundary change |
| Build | CMake + Ninja | Build the existing core, diagnostics, runner, and consumer | Keep the current build; use the project’s selected generator and gate |
| Diagnostic generation | ca65 + ld65, pinned by the existing tool record and behavior checks | Add only small, original HuC6280 diagnostic sources for selected claims | Reuse the authored fixture path and existing build recipe |
| Verification | POSIX shell and AWK project scripts | Check citations, ledgers, fixture manifests, rights rules, and independent verdicts | Extend an existing checker; add only a small project-owned AWK rule if the existing parser cannot express the new relation |
| Claim evidence | TOML claim ledger, fixture `.checks` files, page citation registry | Link each selected claim to a page and a meaningful independent expected result | Preserve the ledger and evidence tiers; do not infer truth from structural validation |
| Execution evidence | Existing headless runner and raw video/audio sinks | Collect observations from deterministic runs | Reuse; raw output and matching hashes remain observations/repeatability evidence, not correctness oracles |
| Consumer proof | Existing installed package and independent C consumer | No change needed for this milestone | Keep as integration proof; do not freeze a broader API |
| Database / external service | None | Not needed | Add none |

The project records C11 + CMake + Ninja as an owner choice in [decision 0001](../../docs/decisions/0001-language-build.md). The fixture tool record pins cc65 V2.19 by source tag and encoding behavior; its built `ca65` reports V2.18, so the printed version string is not the identity check. See [the fixture toolchain record](../../fixtures/lib/TOOLS.md). The official ca65 documentation supports HuC6280 mode and the official CPU guide lists HuC6280 instructions; this confirms fit for authored diagnostics, not hardware behavior or correctness ([ca65 guide](https://cc65.github.io/doc/ca65.html), [CPU guide](https://cc65.github.io/doc/cpus.html), checked 2026-12-03).

### Citation and page-image provenance

**Code observation:** `fixtures/lib/cites.txt` already maps page labels to PDF page offsets, records whether the page image or OCR text was read, and records a verifier, date, and short fact. Its comments say manual scans and images are not committed. It does not pin the exact PDF bytes or a reproducible page-image rendering recipe.

**Proposal:** Keep the page registry and add source identity fields, preferably in a separate `fixtures/lib/sources.tsv` so one document record can serve many page citations. Each source record should include:

- Stable source ID, title, publisher/author as printed, edition or revision when shown, source host/mirror, canonical URL, and retrieval date.
- SHA-256 of the exact retrieved PDF bytes. This detects a changed scan; it is not a rights record or permission to redistribute.
- For each cited page, the printed page label and the PDF viewer page index, both explicit. Preserve a stable project label such as `H8-8` and map it to one source ID and one PDF page.
- When a rasterized page image was used to verify a claim, record renderer/tool version, exact command/options, page index, output format/resolution, any crop rectangle, and the derived image SHA-256. This makes the derivation checkable without making the image a repository artifact.
- Claim or fixture references, verifier, verification date, and the existing short factual note.

The W3C PROV model treats provenance as records about entities, activities, agents, attribution, derivation, and reproducibility. That is a useful checklist for these fields; DuoSpool does not need to adopt a PROV serialization or provenance service for a small, fixed registry ([W3C PROV overview](https://www.w3.org/TR/prov-overview/), 2013-04-30, checked 2026-12-03). Extend `scripts/fixture-lint` or its existing AWK rules to check record shape, page mapping, claim references, and required image-read metadata. Keep this check offline: it should not fetch or parse remote PDFs during the fast gate.

**Rights boundary:** the PC Engine manuals cited by the roadmap are hosted as scans in a community mirror, not by the original manufacturer. Record the hosting source and exact scan identity; do not infer source authenticity or redistribution permission from the URL being public. Keep both source PDFs and derived page images outside the repository and CI unless rights have been separately established. The same rule applies to hashes: identity is not permission.

### Diagnostics and independent verdicts

**Owner decision:** decision 0005 selects authored fixtures as the default and requires a recorded exception for third-party fixture material. The existing fixture sources carry project SPDX metadata; the original diagnostics should remain project-authored, use the existing 0BSD fixture treatment, and contain project-owned startup code. The SPDX list supplies standardized license identifiers and canonical license records, but an SPDX tag by itself does not establish rights for third-party material ([SPDX License List](https://spdx.org/licenses/), version 3.29.0 dated 2026-09-16, checked 2026-12-03).

Use the current `.checks`/fixture recipe and conformance path to express each selected expected result. A verdict must be computed from a cited literal or an independent guest-side check, not copied from the emulator’s own output. Link it to the claim ledger and source page so a passing run says exactly what was judged. Use the existing generated-image manifest and hash check for build identity; a matching diagnostic image hash does not establish its expected behavior.

The current optional WLA-DX comparison is an assembler cross-check only. The repository records it as external, GPL-2.0-or-later, optional, and known to differ on BRK; it is neither needed in the fast path nor an independent hardware oracle ([`scripts/xasm-check`](../../scripts/xasm-check)). Do not make it a new required dependency for this milestone.

## Validation Cost and Security

- Extend a checker already exercised by `sh scripts/check`; add a bounded negative control for a missing or mismatched source/page mapping. Avoid a new CI job if the existing fast gate can cover the distinct failure class cheaply.
- Keep source downloading, PDF rendering, and page interpretation in the research workflow, not on every build. CI should validate plain-text records and run authored diagnostics without requiring a manual scan or a network connection.
- Do not add a PDF/image parser to the core or fast gate. That would add dependency, update, and untrusted-document parsing surface for evidence that can be referenced with metadata instead. This is a project-specific risk assessment, not a claim that PDF tooling is inherently unsafe.
- Keep commercial ROMs, firmware, system cards, disc images, and private saves outside the repo and CI as already required. The existing `rights-check` is default-deny for binary-like artifacts; do not weaken it to admit source scans or page images.
- Keep deterministic machine time, raw video/audio, and host presentation as separate evidence. A boot, screenshot, hash, or agreement with another emulator does not promote a claim to supported.
- If a selected behavior has no source-backed expected value or lawful independent diagnostic, leave it open/assumed. If hardware measurement is needed, document the setup and uncertainty and wait for the existing owner gate before capture.

## Alternatives Considered

| Option | Decision | Reason |
|---|---|---|
| Keep the existing C11/CMake/Ninja and test stack | **Recommended** | Owner-selected stack and delivered evidence pipeline already fit this milestone |
| Add a small source/page TSV and extend the existing AWK citation checker | **Recommended** | Closes scan/page provenance gaps using the project’s existing plain-text, fail-closed tooling without a dependency |
| Add a general PROV/RDF package, database, or schema framework | Defer | W3C PROV is a useful model, but interoperability is not a project need for a few local manual sources |
| Add PDF rendering/parsing to CI | Reject for this milestone | No repeated CI need; it would increase supply-chain and untrusted-file parsing surface and make rights-sensitive documents part of the gate |
| Add a new test framework or second required assembler | Reject | Existing shell/AWK/conformance controls and ca65 path already cover the work; another tool adds maintenance without a new correctness oracle |
| Use emulator agreement, output hashes, boot, or title screens as the expected result | Reject | These can establish repeatability or triage differences, not the correctness of the behavior |

## Installation

No new packages are recommended. Continue to use the existing local prerequisite check and the project’s documented `sh scripts/check` gate. The existing tool versions and platform limitations are recorded in [`fixtures/lib/TOOLS.md`](../../fixtures/lib/TOOLS.md) and decision 0001; this report does not re-version them.

## Confidence and Gaps

| Area | Confidence | Notes |
|---|---|---|
| Existing stack | HIGH | Owner decision and current scripts/tool records agree; no need to reopen the language/build choice |
| Diagnostic tools | HIGH | Current authored fixture pipeline exists; official ca65 docs confirm HuC6280 mode support |
| Citation metadata | MEDIUM | Current registry has page labels and human verification fields; exact scan and image-derivation fields are a proposal to improve repeatability |
| Rights | HIGH on project policy, unresolved per source | Owner policy rejects unclear third-party fixtures; the exact manual scan rights and source edition still need per-document review |
| Independent verdict availability | MEDIUM | Existing fixture/checker machinery supports independent literals, but which selected claims can be judged that way is a phase-scoping decision |

Unknowns for phase planning: which existing profile claims are selected; the exact scan editions and their current hashes; rights terms for each mirrored manual scan and any derived image retention; and whether each selected behavior has a genuinely independent expected result. These unknowns do not justify changing the implementation stack. Keep the `pce-hucard-2btn@r1` fields marked `open` open unless new evidence and an explicit owner choice support a new profile revision.

## Sources

- Owner stack decision: [decision 0001](../../docs/decisions/0001-language-build.md), owner-recorded 2026-11-09.
- Owner fixture-rights decision: [decision 0005](../../docs/decisions/0005-fixture-rights.md), owner-recorded 2026-11-09.
- Dependency principle: [decision 0007](../../docs/decisions/0007-copied-code-provenance.md), owner principle recorded 2026-11-09.
- Evidence-tier policy: [decision 0008](../../docs/decisions/0008-evidence-tier-policy.md), owner-recorded 2026-12-01.
- Current code observations: [`fixtures/lib/cites.txt`](../../fixtures/lib/cites.txt), [`ledger/SCHEMA.md`](../../ledger/SCHEMA.md), [`scripts/fixture-check`](../../scripts/fixture-check), [`scripts/fixture-lint`](../../scripts/fixture-lint), [`scripts/rights-check`](../../scripts/rights-check), [`scripts/preflight`](../../scripts/preflight), and [`fixtures/lib/TOOLS.md`](../../fixtures/lib/TOOLS.md); read 2026-12-03. These are code/project observations, not independent evidence that hardware claims are true.
- [W3C PROV overview](https://www.w3.org/TR/prov-overview/), published 2013-04-30; accessed 2026-12-03. Used only as a provenance concept checklist, not as a dependency recommendation.
- [SPDX License List](https://spdx.org/licenses/), version 3.29.0 dated 2026-09-16; accessed 2026-12-03. Used for identifier semantics, not as a rights opinion.
- [ca65 Users Guide](https://cc65.github.io/doc/ca65.html) and [ca65/da65 CPU guide](https://cc65.github.io/doc/cpus.html), official cc65 documentation; accessed 2026-12-03. Confirms assembler mode availability only.

---
*Stack research for: DuoSpool v1.1 Base HuCard Profile Evidence and Qualification*
