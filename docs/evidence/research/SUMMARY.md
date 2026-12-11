# Project Research Summary

**Project:** DuoSpool (owner-selected working name; not trademark-cleared)
**Domain:** PC Engine / TurboGrafx-16 emulator; evidence and qualification for the existing base HuCard profile
**Researched:** 2026-12-03
**Confidence:** MEDIUM overall

Inputs: the private planning research notes (STACK.md, FEATURES.md, ARCHITECTURE.md, PROJECT.md, ROLLING-ROADMAP.md; see [PLANNING.md](../../../PLANNING.md)) and the published [PITFALLS.md](PITFALLS.md). This summary guides v1.1 requirement scoping; it does not make the final claim, fixture, or phase selection.

## Executive Summary

DuoSpool is a deterministic, headless-first PC Engine / TurboGrafx-16 emulator organized around named profiles and evidence-bounded support claims. The v1 vertical slice already provides the C11 core, `pce-hucard-2btn@r1`, authored HuCard diagnostics, raw observation sinks, a headless runner, and a fail-closed verification path. Research supports a narrow v1.1 evidence increment for this existing profile, not machine expansion or a general accuracy claim. The current 15 supported ledger entries are E1 documentary claims; they do not establish physical-hardware qualification or broad game compatibility.

Keep the owner-selected C11 + CMake/Ninja stack and use the existing canonical path: source/page citations and fixture manifests feed narrowly worded ledger claims; cases and authored diagnostics judge selected behavior; existing checks enforce links and required inventory; README support wording follows the ledger. Add no dependency or public API change. The largest risks are mirrored manual provenance and rights, transcription mistakes, and tests that share assumptions with the core. E0 is repeatability, E1 supports only the cited documented behavior, E2 requires an authored diagnostic with an independent verdict, E3 requires an owner-gated hardware capture, and E4 remains triage only. Keep unresolved r1 fields open unless evidence and an explicit owner decision justify a new profile revision.

## Key Findings

### Recommended Stack

Retain C11, CMake/Ninja, ca65/ld65, the project’s shell/AWK checks, claim ledger, fixture system, raw sinks, and headless runner. These owner-selected and delivered tools already cover the proposed evidence work. Use the documented `sh scripts/check` gate; extend an existing checker only when a selected requirement exposes a missing invariant, and add a negative control for that invariant. Do not add a runtime library, database, PDF parser, test framework, second required assembler, or public API/ABI contract.

Keep source identity, page mapping, fixture rights, and expected results in the existing record path: `fixtures/lib/TOOLS.md` for tool and manual source identity, `fixtures/lib/cites.txt` for page-level review, fixture manifests and checks for authored material and verdicts, and the ledger for claim status. The records already capture useful hashes and page labels, but edition/source details and reproducible page-image derivation are incomplete. Add only the missing provenance fields to one authoritative record; avoid a second competing catalog. Hashes identify bytes, not permission. Keep scans and derived images outside the repository and CI unless redistribution rights are established.

**Core technologies:**

- **C11 + CMake/Ninja:** existing owner-selected core and build system; no implementation-stack change is needed.
- **ca65/ld65:** existing HuC6280 diagnostic path; keep fixtures original and project-owned.
- **POSIX shell/AWK and `sh scripts/check`:** existing offline, fail-closed gate for ledger, citations, fixture provenance, cases, and docs.
- **Claim ledger, citation registry, fixture manifests, raw sinks, headless runner:** canonical evidence chain; observations and hashes remain inputs to judgment, not oracles.

### Expected Features and Scope Candidates

The milestone is an evidence and reporting increment. These are requirement-scoping candidates from research, not final feature selections.

**Must have (table stakes):**

- A profile-bound supported / assumed / open inventory that names each claim, its narrow wording and tier, its cited page or unresolved reason, and its fixture/check link. E0- or E4-only evidence must not be represented as support.
- Page-to-claim review for a small, high-impact subset. CPU-to-VDC writes, VDC register/scroll behavior, VCE palette access, and PSG DDA/attenuation are existing candidates with linked fixture coverage; GSD should select the bounded subset after checking page quality and user value.
- Rights and provenance review for every fixture and source used, with project-authored diagnostics preferred and generated binaries kept out of the repository unless terms allow them.

**Should have (conditional evidence candidates):**

- A narrow E2 result only where the expected value is demonstrably independent of core output and trace data, with a negative control that makes a meaningful wrong result fail.
- The existing PSG period scene is a candidate for E2 only if a separate checker derives its expected period from the manual relationship and separately stated clock/audio-cadence assumptions. The current period rows are recorded as E0 self-consistency; do not promote them by relabeling. If the oracle depends on core constants, trace output, or another shared assumption, retain the lower evidence level. Even an independent model-period verdict would not establish analog output or close `psg_tick_divisor` in r1.
- A compact CPU-to-video E1 documentation bundle may be useful if it improves the support boundary; it would remain documentary evidence, not hardware qualification.

**Defer:**

- Closing r1 open fields, resolving disputed VBlank/IRQ or VCE timing, selecting frame length or PSG divisor, and claims about physical hardware, analog sound, region, or chip revision without adequate evidence and an explicit owner decision.
- E3 capture, SuperGrafx, CD-ROM²/Super CD-ROM², Arcade Card, multitap, frontend, expanded media formats, API/ABI freeze, and richer per-run reporting. These lack a selected v1.1 user outcome or require separate evidence, rights, and authority decisions.
- Commercial images, firmware, system cards, private saves, manual scans, or third-party diagnostics without recorded rights and provenance. A public mirror or hash is not a redistribution grant.

### Architecture Approach

Treat v1.1 as a small evidence layer over the shipped core and fixture path. The claim ledger remains the single status authority; citations identify reviewed manual pages; fixture manifests record source, recipe, toolchain, rights, and verdict source; conformance cases run literal checks or authored diagnostics; raw sinks and runner artifacts provide observations; existing gate and docs checks enforce required links and support wording. A ledger or structural checker can catch missing links but cannot establish that a source was interpreted correctly. Keep expected values independent from captured outputs and implementation constants. Render or validate the complete status inventory from the ledger rather than maintaining a second hand-edited status list.

**Major components:**

1. **Ledger and profile:** claim wording, evidence tier, status, limits, and test pin; preserve `pce-hucard-2btn@r1` and its open fields.
2. **Source and fixture records:** `TOOLS.md`, `cites.txt`, authored fixture manifests, and `.checks`/conformance expectations; retain rights and page provenance.
3. **Existing observations and runner:** CPU/device records, raw video/audio, machine time, and artifact verification; use them to reproduce and inspect behavior, not as self-validating answers.
4. **Gate and support inventory:** existing lint, inventory, conformance, and docs checks; extend in place with bounded negative controls and keep the README aligned with the ledger.

### Critical Pitfalls

1. **Documentary support becomes hardware qualification.** Keep each claim profile-bound and narrow; show its tier and limits. E1, a boot, screenshots, hashes, and emulator agreement do not establish broad accuracy or compatibility; E3 needs recorded setup, uncertainty, and owner authorization.
2. **Page identity or transcription drifts.** Distinguish printed page labels from PDF ordinals, review the actual page image for used claims, record verifier/date and source identity, and leave claims open when an edition/page cannot be established. A page tag validates a record shape, not the reading.
3. **The diagnostic shares the emulator’s assumption.** Document the source of every expected value and why it is independent of core and trace output. Keep negative controls, and do not upgrade a test based on hashes, golden outputs, or another emulator alone.
4. **A test binding silently changes the profile.** Bind values only for a named test condition. Keep unresolved r1 fields open/assumed; profile changes require new evidence and an explicit owner decision.
5. **Rights and untrusted content are treated as solved by availability.** Prefer original, rights-cleared fixtures; record tool/source provenance and terms; keep external scans and commercial content out of source control and public CI. Keep diagnostic execution bounded and host-isolated.

Also measure the incremental gate cost after adding checks. Keep PDF fetch/render/OCR and broad matrices out of the fast path; use the existing gate unless a distinct recurring failure class justifies more.

## Implications for Roadmap

Suggested phase structure for GSD to refine after milestone acceptance. The phases sequence decisions and evidence dependencies; they do not preselect the final claim subset.

### Phase 1: Scope Claims and Reconcile Sources

**Rationale:** Claim wording and source quality determine whether an E1 literal or an E2 diagnostic is appropriate; fixture work before this decision risks encoding a bad transcription or an unsupported claim.
**Delivers:** A bounded candidate set with reviewed source pages, page/source provenance, current ledger status, and explicit exclusions.
**Addresses:** Inventory and page-to-claim table stakes; source provenance.
**Avoids:** Misreading mirrored scans, treating chip documentation as a whole-machine result, and scope creep into open profile fields.

### Phase 2: Add the Smallest Independent Evidence Path

**Rationale:** Once claims and sources are selected, use the least complex existing checker that can judge them: a source-derived literal for discrete manual behavior, or an original diagnostic only when a guest sequence adds meaningful evidence.
**Delivers:** Selected E1 literal cases and, only where justified, an E2 case whose independent expected result and negative control are explicit; provenance and ledger/test links; measured gate impact.
**Uses:** Existing ca65/ld65 fixture build, fixture manifests, `.checks`/conformance cases, raw sinks, and shell/AWK gate.
**Avoids:** Circular oracles, unauthorized third-party content, E0-to-E2 relabeling, and new dependencies.

The PSG period is a conditional candidate inside this phase, not an assumed selection. Its independent checker must calculate the manual-based expectation separately from the core and trace; the clock source and raw-audio cadence assumptions must be stated. If that independence cannot be established, leave the existing period evidence at its current lower tier.

### Phase 3: Publish and Verify the Status Boundary

**Rationale:** The inventory and support language should reflect the completed source and verdict review, not drive it. The ledger already owns claim status, while current docs checks cover the supported-ID list.
**Delivers:** A complete supported/assumed/open view and narrow README wording validated against the ledger, plus a final profile/status review.
**Addresses:** Status transparency and evidence-bounded claims.
**Avoids:** Duplicated status sources, stale descriptions, and implying hardware qualification from E1/E2 evidence.

### Phase Ordering Rationale

- Source and claim selection precede test implementation because the evidence tier depends on what the source actually says and whether an independent oracle exists.
- Use the existing ledger → citation/fixture → case/runner → gate → documentation path. Keep each selected claim linked to one narrow required case and each expected value separate from actual observations.
- Close with the full status inventory and a profile diff. Reuse the current stack, minimize new checker logic, and measure any gate-cost change.

### Research Flags

**Phases likely needing deeper research during planning:**

- **Phase 1:** Confirm exact manual pages, current scan identity/edition, page numbering, and claim scope for whichever subset GSD selects. Resolve whether any proposed claim depends on disputed timing or an absent page; do not infer source authenticity or rights from a community mirror.
- **Phase 2, if E2 is selected:** Adversarially review the oracle for common-mode assumptions. For PSG period, assess the manual formula against the project’s assumed master clock and defined raw-audio cadence; the result can at most support that bounded model period, not physical pitch or the open profile divisor.

**Phases with standard patterns:**

- **Phase 2 for direct E1 literals:** existing cases and fixture checks already support cited, narrow expectations; no new framework is indicated.
- **Phase 3:** ledger-linked inventory and docs-check alignment are established project patterns; deeper research is unlikely unless the selected status representation needs a new checker.

## Confidence Assessment

| Area | Confidence | Notes |
|---|---|---|
| Stack | HIGH | C11 + CMake/Ninja and the current fixture/gate path are owner-selected and present. Citation metadata additions are proposals, not settled schema. |
| Features | MEDIUM | Owner scope and existing claims are clear; final subset and independent verdict availability are unresolved. Manual copies are community-hosted and no physical measurement was made. |
| Architecture | MEDIUM-HIGH | Current repository seams and evidence flow were inspected directly. Whether a particular diagnostic is independent remains claim-specific. |
| Pitfalls | MEDIUM | Checker limits and owner policies are well evidenced; exact manual edition/provenance, redistribution rights, and hardware behavior remain unresolved. |

**Overall confidence:** MEDIUM. Confidence is high in the process and scope boundaries, lower in scan provenance, per-claim interpretation, and any new independent hardware inference.

### Gaps to Address

- **Final claim subset:** choose it during GSD requirements and phase discussion based on user value, page quality, and a credible verdict path; do not preselect all candidates in this research summary.
- **Manual identity and rights:** verify each selected page mapping against the PDF hash already recorded in `TOOLS.md`; publisher/edition provenance and redistribution terms remain unknown. Determine whether any retained or distributed scan/image is permitted. Until then, cite externally and keep scan files out of the repository and CI.
- **E2 feasibility:** independently derive expected values and document common-mode risks for each proposed diagnostic. For PSG period, explicitly test whether the oracle stands apart from core/trace output and disclose clock/cadence assumptions; otherwise retain the lower tier.
- **Hardware-only questions:** no physical-hardware evidence was gathered. Any E3 setup and capture remain outside this milestone unless separately authorized.
- **Gate cost:** the existing timing record is historical. Measure the actual incremental cost of v1.1 checks after they are selected.

## Sources

### Owner decisions and project context

- [Decision 0001: language and build](../../../docs/decisions/0001-language-build.md), [decision 0002: first profile](../../../docs/decisions/0002-first-profile.md), [decision 0005: fixture rights](../../../docs/decisions/0005-fixture-rights.md), [decision 0007: copied-code provenance](../../../docs/decisions/0007-copied-code-provenance.md), and [decision 0008: evidence tiers](../../../docs/decisions/0008-evidence-tier-policy.md).
- [Profile `pce-hucard-2btn@r1`](../../../profiles/pce-hucard-2btn/r1.toml), [ledger schema](../../../ledger/SCHEMA.md), [fixture source/tool records](../../../fixtures/lib/TOOLS.md), and [page citation registry](../../../fixtures/lib/cites.txt). These establish owner choices and repository behavior, not hardware truth.

### Primary technical sources and tooling

- Manufacturer HuC6280 hardware/software and PSG, HuC6270 VDC, and HuC6260 VCE manuals, available as community-hosted scans in the [MiSTer documentation directory](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/tree/master/docs) and [PC Engine development archive](https://github.com/langel/pce-dev-kit/tree/main/documents/official). The manuals are primary technical documents; the hosting repositories do not establish publisher provenance or redistribution rights. The relevant pages and hashes are recorded locally.
- Official [ca65 guide](https://cc65.github.io/doc/ca65.html) and [cc65 CPU guide](https://cc65.github.io/doc/cpus.html), checked for HuC6280 assembler support only.
- [SPDX License List](https://spdx.org/licenses/) for license identifier references, not a rights opinion; [W3C PROV overview](https://www.w3.org/TR/prov-overview/) as a provenance checklist, not a dependency recommendation.

### Secondary implementation evidence

- [MAME PC Engine driver](https://github.com/mamedev/mame/blob/master/src/mame/nec/pce.cpp) and [MiSTer SuperGrafx notes](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/sgxtech.txt) can locate implementation differences or research leads. Emulator code and reverse-engineering notes are not hardware oracles.

---
*Research completed: 2026-12-03*
*Ready for GSD requirement scoping: yes; claim and fixture selection remain open.*
