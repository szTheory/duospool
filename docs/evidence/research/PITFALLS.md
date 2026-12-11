# Domain Pitfalls

**Domain:** v1.1 base HuCard profile evidence and qualification
**Researched:** 2026-12-03
**Overall confidence:** MEDIUM. The risks around project policy and checker limits are directly visible in the repository. Manual page identities and transcriptions have useful in-project provenance, but the available scans are mirrored rather than publisher-hosted and their edition, provenance, and redistribution status are not fully established.

## Evidence labels used here

- **OWNER** — an explicit owner decision or standing instruction.
- **FACT** — a narrow source-backed statement from the cited document; its scope must stay within that document.
- **CODE** — a direct observation of the repository checker, manifest, or gate. It says what the code enforces, not whether hardware behavior is correct.
- **REPORT** — a historical report or another emulator's implementation; useful for triage, never a hardware oracle.
- **PROP** — a recommendation for this milestone.
- **UNK** — unresolved from the available record.

The PC Engine manuals listed below are primary technical documents, but the copies currently found are in a community-maintained archive. Treat the copy's identity and rights separately from the manual's authority for its narrowly stated chip behavior. The repository's `fixtures/lib/cites.txt` maps page labels to PDF page ordinals and records who visually read each page and when.

## Critical Pitfalls

### 1. A structurally valid ledger row is mistaken for hardware qualification

**Confidence:** HIGH for the recorded evidence policy and checker limits; these are explicit project records and code behavior.

**What goes wrong:** A claim moves to `supported`, or a public statement says “qualified” or “accurate,” and readers infer that the profile has been validated against physical hardware or broad game behavior.

**Why it happens:** The ledger checker can enforce policy shape, source labels, evidence-tier fields, and a test pin. It cannot decide whether the cited sentence is interpreted correctly or whether a test represents the claimed behavior. **CODE:** `ledger/SCHEMA.md` explicitly says the checker enforces structure, not truth. **OWNER:** [Decision 0008](../../../docs/decisions/0008-evidence-tier-policy.md), recorded 2026-12-01, allows E1 documentary, E2 authored diagnostics with independent verdicts, and owner-gated E3 measurements to back a supported entry; E0 repeatability and E4 emulator differences never qualify it. E1 support is documentary support for that statement, not general hardware accuracy.

**Prevention:** Keep statements narrow, observable, and profile-bound. Preserve the tier and citation beside each claim in the inventory and any public summary. Name the excluded inference (such as unmeasured interrupt latency or broad compatibility) where a reader could otherwise assume it. Never treat the number of `supported` rows as a qualification score.

**Detection:** “accurate,” “compatible,” “qualified,” or “hardware verified” appears without a named profile, evidence tier, scope, and corresponding independent evidence.

**Phase placement (proposal):** Select claim language in the scope/research phase; review it again in the evidence-inventory and documentation closeout phase.

### 2. Page labels, scans, OCR, and manual editions drift apart

**Confidence:** MEDIUM. The cite registry and its recorded transcription disagreements are direct evidence; the exact scan edition and publisher provenance remain unknown.

**What goes wrong:** A page number is cited without making clear whether it is a printed page or a PDF ordinal; OCR is treated as a page-image reading; an incomplete or changed mirror is silently substituted; or a transcription error becomes a test literal.

**Why it happens:** The current registry uses different offsets by document: H8/H7 labels map to PDF page `n+3`, S8/H6/P8 to `n+2`, while `CDBIOS-p28` is a printed page. It records `img` versus `ocr`, verifier, date, and a short fact, but not a document edition, immutable source URL/revision, or file hash. The checker validates registry shape and labels, not the live PDF or the truth of the transcription. It correctly refuses OCR-only pages as support for `supported` FACT claims, but an `img` tag still cannot prove the interpretation is right. **CODE:** [fixture cite registry](../../../fixtures/lib/cites.txt), [fixture-lint rules](../../../scripts/lib/fixture-lint-rules.awk), and [ledger rules](../../../scripts/lib/ledger-rules.awk).

**Concrete warning signs:** The project already records manual disagreements that make single-page transcription risky: H8-25 has a block-transfer footnote printed as `17+16z` while H8-6 and software-manual pages S8-89/S8-94/S8-98/S8-100 give `17+6x`; H8-25 also misprints opcode cells later checked against instruction pages. The registry records an MPR table misprint at H8-8 and conflicting timer wording across H8-14, H8-15, and H8-21. The HuC6260 copy registered in the project ends at H6-5 even though its contents list H6-6. These examples are recorded in [the cite registry](../../../fixtures/lib/cites.txt) and [LED-CPU-0001](../../../ledger/entries/LED-CPU-0001.toml); they are transcription-history evidence, not new hardware findings.

**Prevention:** For only the pages used by selected claims, record the manual title, source URL, immutable repository revision or file hash, printed page when present, PDF ordinal, figure/table, image/OCR status, verifier, and review date. Compare the page image against surrounding text and relevant errata or conflicting pages. Keep scans and OCR output out of the repository; the existing registry's short fact field is sufficient unless the bounded work proves one additional field is needed. If edition or page identity cannot be verified, label the source uncertain and keep the claim open or assumed.

**Detection:** The link no longer resolves to the recorded scan; printed and PDF numbering are conflated; a supported claim relies on OCR; an absent page is treated as read; or a literal is copied from OCR without image review.

**Phase placement (proposal):** Source reconciliation before fixture or ledger changes; check the exact citation subset again during claim review.

### 3. A chip-manual statement is promoted into an unsupported whole-machine claim

**Confidence:** MEDIUM. The profile and ledger explicitly mark these system-level items open or assumed; this research makes no new hardware inference.

**What goes wrong:** A register description or chip clock formula becomes a claim about console timing, power-on behavior, video frame length, audio pitch, or physical hardware without evidence that covers the whole path.

**Why it happens:** The HuC6280, HuC6270, HuC6260, and PSG manuals describe chip interfaces and specified behavior. Their statements do not automatically settle board integration, system timing, a particular console revision, or emulator-to-hardware agreement. **FACT:** The current cite record identifies H6-3 as a VCE register/clock-ratio page, while H6-6 (the listed sync-generator page) is absent from the retained copy. **CODE/UNK:** `LED-VID-0001` therefore keeps frame length and CR bit-2 polarity as assumptions and withholds frame-length/frame-rate claims. Likewise H8-18 is a CPU reset list, not a complete proof of all system power-on state.

**Prevention:** State exactly which component and behavior the source covers. Require a separate system-level argument before deriving a machine-time or profile-wide claim; document any arithmetic as a derivation with its assumptions, not as a manual quotation. Use E2 only when a diagnostic has a genuinely independent verdict for the behavior in question. Keep system behavior that the available page set does not establish as open or assumed.

**Detection:** A claim about `lines_per_frame`, IRQ phase, PSG divisor, physical console identity, or game output cites only an unrelated chip register page; a formula's supplied clock or integration assumption is not cited; or an absent page is treated as corroboration.

**Phase placement (proposal):** Source reconciliation and claim review; revisit profile status only in the explicit status-inventory phase.

### 4. The diagnostic and emulator share the same mistaken assumption

**Confidence:** HIGH for the tier rule and the ledger's disclosed shared-reading risk; whether any proposed future E2 test is independent must be reviewed case by case.

**What goes wrong:** A fixture passes because its assembly, expected literal, host judge, or golden was derived from the same emulator behavior it is supposed to check. A matching hash or agreement between emulators is then described as independent correctness evidence.

**Why it happens:** An authored ROM provides an independent execution path only when its verdict is independent of DuoSpool's output. Separate files or separate emulator implementations are not enough if they share a copied table, a common interpretation, or the same unverified expectation. **CODE:** LED-CPU-0001 itself warns that the compiled opcode table and TSV are two project readings of manual pages; their agreement can share a misread. **OWNER:** Decision 0008 keeps E4 (emulator differential) for triage only.

**Prevention:** For each proposed E2 fixture, write down what computes the expected result and why it does not depend on DuoSpool's output. Prefer a small guest-visible result plus a separately reviewed, literal expected value tied to a cited source. Keep no-input/wrong-input or other negative controls where they distinguish a meaningful behavior. Do not regenerate expected outputs from the implementation in the same change. If no independent verdict exists, retain E0/E4 as repeatability or triage evidence and leave the correctness claim open or at the narrower E1 documentary level.

**Detection:** The same build writes both actual and expected values; a golden-update flag is used with the behavior change; the oracle is a second emulator without lineage/assumption analysis; or a test asserts only nonzero output/hash agreement.

**Phase placement (proposal):** Diagnostic design before implementation; review the oracle and evidence tier in the phase that adds each selected diagnostic.

### 5. A test binding silently closes an r1 open field or expands the profile

**Confidence:** HIGH. Decision 0002 and the checked-in profile state the owner choice and open-field contract directly.

**What goes wrong:** A proposed binding becomes a profile default, an assumed behavior is rewritten as fact, or the work drifts into another console/revision, extension, or peripheral under the heading “qualification.”

**Why it happens:** **OWNER:** [Decision 0002](../../../docs/decisions/0002-first-profile.md), recorded 2026-11-09, says open fields have proposals but no value; tests bind them per run and the profile checker enforces structure, not truth. `pce-hucard-2btn@r1` lists open `$1000` bits, frame length, PSG divisor, byte order, copier-header policy, and power-up policy. Changing a profile value/status/allowed set requires a new profile revision and renewed owner decision; a test using a proposed binding is not that decision.

**Prevention:** Choose a small claim subset by user impact, current ambiguity, and a plausible independent evidence path. Preserve all unrelated fields as open/assumed with their existing labels. Do not change the r1 profile, close an open field, or widen supported content/peripherals without the required evidence and owner choice. Do not collect hardware measurements or captures without explicit owner authorization; if a claim needs E3, leave it open/assumed until that gate is granted. No SuperGrafx, CD-ROM², Arcade Card, multitap, frontend, firmware, commercial image, API/ABI freeze, or hardware capture belongs to this milestone's proposed evidence slice.

**Detection:** Requirements are added because a nearby behavior is easy to test; the profile file or bindings change without a new decision; or a milestone summary generalizes beyond the selected claim rows.

**Phase placement (proposal):** Bound scope at milestone/phase discussion; enforce field statuses during source reconciliation; perform a final profile/status diff at closeout.

### 6. Public test material is assumed licensed, reproducible, and safe to execute

**Confidence:** HIGH for the owner-recorded fixture policy and manifest/checker responsibilities; rights for a new third-party artifact remain per-artifact unknown until reviewed.

**What goes wrong:** A community test ROM, generated startup code, assembler runtime, copied table, or manual scan enters the repository or public CI because its source is public or its hash is known. An authored fixture also becomes impossible to reproduce because its build recipe or generated components were not recorded.

**Why it happens:** Public access does not answer redistribution rights, and a hash establishes identity only. **OWNER:** [Decision 0005](../../../docs/decisions/0005-fixture-rights.md), recorded 2026-11-09, selects authored 0BSD diagnostics by default; third-party material requires an exception listing the SPDX license, source URL and commit, generated parts, hash, redistribution terms, and owner sign-off. Existing fixture manifests bind source/build recipe/toolchain/hash and rights metadata; `fixture-lint` rejects opaque `.incbin` inputs. These checks catch omissions but do not create rights.

**Prevention:** Prefer a minimal original diagnostic. Record its source, assembler version and recipe, byte hash, notices, license, redistribution terms, and verdict source before adding it to the manifest. Do not import a community ROM, SDK runtime/startup, manual image, or third-party code without its recorded rights exception and required owner sign-off. Keep fetched reference scans in a disposable, non-repository workspace and cite them without copying their contents.

**Detection:** An unmanifested binary or embedded payload appears; tool versions/build sources are missing; a public mirror is offered as license evidence; or fixture output depends on an undocumented local assembler/library.

**Phase placement (proposal):** Fixture design and rights/provenance review before any diagnostic is admitted; rerun the manifest and tree checks in the phase gate.

### 7. Reference documents, OCR, or ROMs cross the untrusted-input boundary

**Confidence:** HIGH for project boundary and scanner limitations from direct code inspection; the specific risk depends on the tools and artifacts a phase actually introduces.

**What goes wrong:** A downloaded document or OCR sidecar is treated as an instruction source, a PDF parser/tool runs active or extracted content, a diagnostic gains filesystem/network behavior, or a commercial artifact leaks into CI output.

**Why it happens:** External documents and guest content are input data, not trusted control. The rights scanner is detection, not prevention, and documents in the source mirror are not proof of permission to redistribute. **CODE:** `scripts/rights-check` scans tracked and untracked non-ignored files with a default-deny set of binary heuristics, but its own comments record residual evasion cases; historical-blob auditing is a separate check. The core boundary intentionally excludes filesystem/device dependencies.

**Prevention:** Review external text as data and ignore embedded directives. Use bounded, known local viewing/OCR tools on disposable copies; do not execute attachments, downloaded scripts, or guest code on the host. Keep fixtures deterministic, bounded, and host-isolated. Do not log ROM contents, titles, frames, audio, or other private/commercial data. Never put firmware, commercial ROMs, private saves, scans, or credentials in source control or public artifacts.

**Detection:** A diagnostic can access host files/network; a new parser runs over unbounded downloaded inputs; CI artifacts contain image/audio/content bytes; or a rights check is treated as proof that an absent artifact/license is safe.

**Phase placement (proposal):** Security and rights review at diagnostic admission; validate CI artifact/log boundaries in the verification and closeout phases.

### 8. Evidence collection makes the fast feedback loop too expensive

**Confidence:** MEDIUM. The gate and v1 timing baseline are recorded; the incremental cost of any v1.1 check is not yet measured.

**What goes wrong:** Every selected claim adds a broad fixture matrix, multiple emulator/compiler/platform jobs, PDF/OCR processing, or fuzzing to every pull request, delaying ordinary changes without adding a distinct failure signal.

**Why it happens:** “More checks” can look like “more evidence.” **CODE/REPORT:** The v1 gate already has 65 stages; the recorded hosted run in the rolling roadmap is a historical v1 result, not a v1.1 budget or evidence-quality claim. The local gate remains `sh scripts/check`, and existing policy stages fuzzing and benchmarking outside the fast PR path. GitHub Actions documents job timeouts and parallel-job behavior, but neither makes redundant jobs useful.

**Prevention:** Add only a small deterministic check that detects a distinct, recurring failure class and measure its elapsed cost against the current gate. Keep manual source review outside CI; do not make CI fetch manuals or run OCR. Keep expensive fuzzing, broad matrices, and noisy performance evidence staged unless they expose a recurring defect that justifies the cost. After any hosted run, compare actual critical path and setup cost and remove redundant work without weakening evidence.

**Detection:** Duplicate jobs run the same full gate for no distinct failure class; evidence generation costs more than the defect it can catch; or the phase treats a timeout/green run as evidence of emulator accuracy.

**Phase placement (proposal):** Plan the minimal verification seam with each diagnostic phase; assess timing after local/hosted gate evidence and at milestone close.

## Phase-Specific Warnings

| Phase topic (proposal; phase numbers not yet assigned) | Likely pitfall | Mitigation |
|---|---|---|
| Scope and claim selection | Ledger count or “qualification” language outruns evidence; scope expands | Select a bounded high-impact subset; freeze claim wording and exclusions before tests |
| Source reconciliation | Page/edition ambiguity, OCR, or transcription error | Pin each used scan and page map; image-read and cross-check only the selected pages; keep unresolved text open |
| Diagnostics and fixtures | Circular oracle or unclear fixture/tool rights | Independent expected-value path; authored fixture; complete manifest and rights record |
| Verification | Structural pass misread as truth or hardware qualification | State what the checker establishes and what the diagnostic independently judges; E4 remains triage; E3 requires owner gate |
| Documentation and closeout | Proposed/open fields become defaults or broad product claims | Compare final ledger/profile/docs to decision 0002 and 0008; leave unsupported fields open |
| CI review | OCR, broad matrices, or staged work inflates the fast gate | Measure incremental time and distinct signal; keep expensive work staged |

## Confidence Assessment

| Area | Confidence | Notes |
|---|---|---|
| Ledger, cite, and fixture-checker limits | HIGH | Directly inspected `ledger/SCHEMA.md`, `scripts/lib/ledger-rules.awk`, `fixtures/lib/cites.txt`, and `scripts/lib/fixture-lint-rules.awk` on 2026-12-03. These observations describe enforcement, not truth. |
| Owner scope, evidence tiers, and fixture rights | HIGH | Explicit records in decisions 0002, 0005, and 0008, read on 2026-12-03. |
| Manual page/edition provenance | MEDIUM | The repository page lists the named scans; exact publisher provenance, edition date, and redistribution rights were not verified. Current page mapping and transcription caveats are locally recorded; exact artifact fingerprinting remains a recommendation. |
| Hardware behavior beyond narrow manual statements | LOW/UNKNOWN | This research makes no new hardware-behavior claim. No physical-hardware evidence was gathered or authorized. |
| CI cost guidance | MEDIUM | Based on the current project gate records and current GitHub Actions workflow documentation; cost must be remeasured after v1.1 checks are selected. |

## Sources

### In-repository records and code (observed 2026-12-03)

- [Owner project constraints](../../../AGENTS.md), [r1 profile](../../../profiles/pce-hucard-2btn/r1.toml), [first-profile decision 0002](../../../docs/decisions/0002-first-profile.md), [fixture-rights decision 0005](../../../docs/decisions/0005-fixture-rights.md), and [evidence-tier decision 0008](../../../docs/decisions/0008-evidence-tier-policy.md).
- [Ledger schema](../../../ledger/SCHEMA.md), [required claim inventory](../../../ledger/REQUIRED), [sample opcode claim LED-CPU-0001](../../../ledger/entries/LED-CPU-0001.toml), [manual-page cite registry](../../../fixtures/lib/cites.txt), [fixture manifest example](../../../fixtures/manifest/cpu_alu.toml), [fixture-lint rules](../../../scripts/lib/fixture-lint-rules.awk), [fixture manifest rules](../../../scripts/lib/fixture-rules.awk), and [rights scanner](../../../scripts/rights-check).
- [v1 milestone audit](../../../.planning/milestones/v1-MILESTONE-AUDIT.md) and [rolling roadmap updated 2026-12-03](../ROLLING-ROADMAP.md). The rolling roadmap records decision 0008 as settled; the older v1 audit has stale bookkeeping about that decision and should not be used to reopen it.

### Primary technical documents (mirrored; accessed 2026-12-03)

- [PC Engine Development Archive's `documents/official` index](https://github.com/langel/pce-dev-kit/tree/main/documents/official) lists HuC6280 hardware/software and PSG manuals and the HuC6270/HuC6260 manuals. The repository describes itself as an archive of material found around the web; it is a location for document copies, not a manufacturer host or rights grant.
- [HuC6280 Hardware Manual, H8-8 (PDF p.11)](https://github.com/langel/pce-dev-kit/blob/main/documents/official/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf#page=11) and [H8-25 (PDF p.28)](https://github.com/langel/pce-dev-kit/blob/main/documents/official/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf#page=28). The local cite registry records an MPR table misprint at H8-8 and opcode-map/block-transfer misprints at H8-25; see [H8-6 (PDF p.9)](https://github.com/langel/pce-dev-kit/blob/main/documents/official/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf#page=9) and the software-manual pages it identifies for the specific conflicting transcription.
- [HuC6260 Manual, H6-3 (PDF p.5)](https://github.com/langel/pce-dev-kit/blob/main/documents/official/HuC6260%20-%20CMOS%20Video%20Color%20Encoder%20Manual.pdf#page=5). The local cite registry says the available copy lacks H6-6; use this only for the narrow register/clock statement recorded for H6-3.
- [HuC6280 PSG Manual, P8-9 (PDF p.11)](https://github.com/langel/pce-dev-kit/blob/main/documents/official/HuC6280%20-%20CMOS%20Programmable%20Sound%20Generator%20Manual.pdf#page=11). The local registry records that page's stated PSG frequency formulas; it does not by itself establish the emulator's end-to-end PCM, pitch, or hardware output.

### CI documentation

- [GitHub Actions workflow syntax](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax), accessed 2026-12-03. It documents job timeouts and parallel job behavior; it does not determine which DuoSpool checks have sufficient recurring value for the fast gate.

---
*Pitfalls research for: DuoSpool v1.1 Base HuCard Profile Evidence and Qualification*
*Researched: 2026-12-03*
