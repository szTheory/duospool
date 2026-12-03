# Architecture Research: v1.1 Base HuCard Profile Evidence and Qualification

**Domain:** Evidence and qualification architecture for the existing PC Engine HuCard profile
**Researched:** 2026-12-03
**Overall confidence:** MEDIUM-HIGH for repository seams and workflow; MEDIUM for the independence obtainable from authored diagnostics; hardware interpretation remains claim- and page-specific.

## Evidence labels

| Label | Meaning in this document |
|---|---|
| **[OD]** | Owner decision or scope, recorded in the project |
| **[SB]** | A source-backed hardware statement, limited to the cited primary-manual page |
| **[CO]** | What current repository code or records do; not a hardware fact |
| **[HR]** | A report or emulator implementation observation; useful to find disagreements, not hardware truth |
| **[P]** | Architecture recommendation |
| **[U]** | Open question or evidence not established |

## Recommended architecture

**[P] Treat v1.1 as a small evidence-and-reporting layer over the shipped machine, fixture, observation, and gate paths.** Keep the claim ledger as the claim source of truth; keep the existing manual-page registry and fixture manifests as provenance; add only the selected narrow claims, their independent expectations, and the status inventory needed for this milestone. Change core behavior only when claim review identifies a concrete implementation defect. Do not add a new framework, public API, diagnostic file format, or hardware model.

This follows the project boundary already in place:

    manufacturer manual page
      -> cited page record (source URL/hash + page label, verifier, date, short fact)
      -> ledger claim (profile, status, evidence tier, limits, required test pin)
      -> literal conformance case OR authored diagnostic + independent verdict
      -> fixture build and core/runner observations
      -> case verdict, negative controls, and fail-closed required inventory
      -> README support wording checked against the ledger

Each arrow is a provenance or test link, not proof that the source interpretation is correct. The source page and expectation must be reviewed as evidence, and a green gate only establishes that the encoded checks ran and passed.

### Project decisions and current boundaries

- **[OD]** pce-hucard-2btn@r1 remains the owner-selected base scope. Decision [0002](../../docs/decisions/0002-first-profile.md) and [r1.toml](../../profiles/pce-hucard-2btn/r1.toml) say the profile checker enforces structure, not truth. Open fields are bound per run when a test needs a controlled value; binding is not a profile decision. If the owner selects a new profile value, record the decision and create a new profile revision.
- **[OD]** Decision [0008](../../docs/decisions/0008-evidence-tier-policy.md) is settled: E0 is repeatability only; E1 is literal documented behavior from a cited source; E2 is an authored diagnostic with an independent verdict; E3 is a recorded hardware measurement and owner gate; E4 is differential triage only. E0 or E4 cannot support a claim.
- **[OD]** This milestone excludes SuperGrafx, CD-ROM², Arcade Card, multitap, a frontend, API/ABI freeze, firmware or commercial images, and physical-hardware qualification. Preserve those exclusions from the [rolling roadmap](../ROLLING-ROADMAP.md).
- **[CO]** The private core has caller-owned, output-only observation sinks; machine state does not contain trace buffers. The public header is provisional 0.x. The installed-consumer proof exists, but v1.1 evidence can use the in-tree conformance path without changing the public boundary.

### Component boundaries

| Component | Current responsibility | v1.1 use |
|---|---|---|
| Claim ledger | One ledger/entries/LED-*.toml per behavior: profile, status, FACT/CODE/REPORT/UNKNOWN sources, evidence tiers, disagreement, assumption, limits, and pinning_test. ledger/SCHEMA.md says the checker validates structure, not truth. | Update selected claims in place only when their meaning/status is unchanged. Add an ID for a genuinely new claim. Keep assumptions and withheld claims explicit. |
| Source and page records | fixtures/lib/TOOLS.md records manual URLs, byte counts, SHA-256 values, page-label conventions, read dates, and the fact that documents stay outside the repository. fixtures/lib/cites.txt records page label, image/OCR flag, verifier, date, and a short numeric fact. | Reuse these records. Add a page row only for a page actually reviewed. Do not create a second manual catalog or commit scans, transcriptions of page prose, or PDFs. |
| Fixture provenance | fixtures/manifest/*.toml records source, recipe, toolchain, byte count/hash, licence, notices, redistribution, meaning, and verdict source. scripts/fixture-build assembles project-owned sources at gate time. | Add one manifest only when a new authored ROM is warranted. Use original, rights-cleared sources and keep generated ROMs under build/. |
| Fixture and case judges | fixtures/src/*.checks, .vexp, and .aexp carry explicit MAN/GUEST/ASSUMED classes or literal video/audio records. tests/conformance/cases/*.toml declares the kind, expectation, required status, and claim pins. | Put direct vectors in the lightest existing checker; use an authored diagnostic only for behavior that needs an executed guest path. Make the expectation independent of core output. |
| Core observations | ds_obs.h/obs.c provide instruction and device-access records; vid.c emits DSVR scanline records; bus.c emits DSPE PSG-write records; psg.c emits DSPA samples. They are machine-time observations, not verdicts. | Reuse existing sinks and formats. No new core-facing observation format is needed for a bounded evidence milestone. |
| Runner and artifact verifier | duospool-run emits progress, machine time, raw video/audio, optional traces, and a manifest; --verify rechecks fixed artifact names, lengths, and hashes. Every runner verdict is labelled E0. | Use the runner for fixture execution and evidence capture. Do not promote a manifest hash, boot, or artifact equality into an oracle. |
| Gate and documentation | scripts/check runs provenance, rights, inventory, fixture/page lint, video/audio checks, docs claims, fixture build, and conformance, with negative controls. scripts/docs-check checks the README supported-ID list against the ledger. | Add cases through the existing required inventory and pin them to ledger IDs. Extend a checker only for a demonstrated missing invariant, and test that invariant with a negative control. Keep the README inventory in sync. |

### Data flow and evidence path

1. **[CO] Source identity:** the checked-in tool record points at community mirrors of manufacturer manuals and records PDF hashes and page-number conventions. The primary source is the manufacturer manual itself; the hosting repository is not the manufacturer and does not settle redistribution rights. The page registry stores concise facts, not page images or full text.
2. **[CO] Claim:** a ledger entry distinguishes FACT (manual page), CODE (an implementation's behavior), REPORT (a secondary report), and UNKNOWN. Supported entries require E1/E2/E3 plus a test pin. ledger-check rules alone do not check the meaning of a citation.
3. **[CO] Cross-link checks:** fixture-lint resolves MAN/RAW page labels against cites.txt, checks that supported FACT pages are registered and image-read, and resolves ASSUMED tags against the ledger. inventory-check checks the ledger-to-required-case pin in both directions. video-check and audio-check constrain expected-value classes, literal rows, fault kills, and hash-only golden use. These checks catch missing or malformed links; they cannot detect a careful-looking but mistaken interpretation.
4. **[CO] Fixture build:** authored assembly and included project-owned helpers produce ROMs under the build directory. Manifest hashes establish the pinned source/toolchain output for this repository. They establish neither hardware behavior nor redistribution rights for external material.
5. **[CO] Observation and verdict:** the core records raw values and machine-time stamps. The test case or fixture judge compares those results with page literals, an independently computed diagnostic expectation, or an explicitly assumed model. It must not derive the expected value from the same output stream.
6. **[CO] Publication:** README currently states supported entry IDs and their narrow documentary meaning. The docs checker compares those supported IDs to the ledger; it does not yet provide a complete generated supported/assumed/open table. The ledger should remain the canonical status source.

### Literal vector or independent diagnostic?

| Evidence need | Recommended path | What the result can establish |
|---|---|---|
| A manual directly states a discrete value, table row, register bit, address, or formula, and the implementation exposes the corresponding value without relying on disputed timing | Use an E1-capable literal comparator. Keep expected numbers in a separately reviewed transcription or test file, attach the manual page label, and link the case to the claim. Existing examples include opcode_table_manual and timer_pure_function. | The named implementation behavior equals the cited page statement under the test's exact conditions. It does not establish whole-CPU/device hardware accuracy or any unstated timing implication. |
| The claim concerns an interaction or guest-visible sequence that a static table cannot express, such as a register protocol or a device event reaching guest RAM | Use a small original diagnostic with an E2 independent verdict. Give it a separate hand-authored expected result or a simple second algorithm, state the source of that expectation, and retain negative controls that make a wrong implementation fail. | The authored scenario exercised the named path and its distinct expected result was reached. It is still emulator evidence: the CPU that runs the diagnostic is DuoSpool's CPU, so shared CPU/model errors remain possible. It is not E3 hardware measurement. |
| The page does not settle the behavior, evidence sources conflict, or the observed result depends on an open r1 binding | Keep the ledger claim assumed/open and label the run's binding/model. A test may guard repeatability or model invariants, but its pass does not settle the source disagreement. | E0 repeatability or a named model constraint only. Do not move the claim to supported just because the implementation is internally consistent. |
| A claim needs evidence about actual hardware behavior, a real timing edge, or a disputed page interpretation | Identify the required setup, uncertainty, and owner gate. Do not start physical capture under this milestone's scope. | E3 only after the owner-approved capture and its evidence are available. |

**Prevent common-mode errors [P]:**

- Transcribe expected literals from the cited page image, record verifier/date and page label, then compare the implementation to those independent values. Do not generate the oracle table from src/core/constants.def, a runtime artifact, or the same helper that implements the behavior.
- If a diagnostic computes its own expected result, use a deliberately simpler or different algorithm and include known page literals in the assertion set. A guest-derived check alone can share an emulator CPU bug.
- A fault sweep or toy control shows that a judge is sensitive to selected mistakes; it does not show that the expected value is hardware truth. Keep controls alongside the judgment.
- Treat two emulator implementations as disagreement-finders only. They may share a mistaken reading, and decision 0008 excludes E4 from supported evidence.
- Record page-level disagreements and the exact scope of each supported statement. A manual page may settle a register field while leaving timing, power-on, model/revision, or real-device behavior open.

## Patterns to follow

### Pattern 1: One claim, one narrow pin

**What:** Keep each ledger statement testable and tie its pinning_test to a required case whose pins points back to that ledger ID.
**When:** Every claim whose status is supported.
**Why:** The existing inventory checker enforces both directions, so an orphaned claim or untracked required case fails closed. Split claims when one page supports only a subset; do not let a broad sentence inherit evidence from a narrow vector.

### Pattern 2: Preserve source provenance without copying manuals

**What:** Keep source URL/hash/page-label mapping in TOOLS.md, and per-page verifier/date/fact in cites.txt; cite those labels in the ledger and fixture classes.
**When:** Any E1 claim or manual-literal fixture.
**Why:** A citation can be reopened and rechecked without storing copyrighted scans or text. A page label is not enough if the PDF version or page numbering is ambiguous.

### Pattern 3: Use observation artifacts as data

**What:** Use instruction/device logs, DSVR, DSPE, DSPA, progress, and machine-time records to locate and reproduce behavior. Keep expected values separate from captured artifacts.
**When:** Debugging, fixture verdicts, and evidence reports.
**Why:** Runner artifact hashes are explicitly E0. Independent output writers or byte-identical reruns cross-check format and determinism, not correctness.

### Pattern 4: Keep the claim ledger canonical; render status from it

**What:** Use ledger/entries for supported/assumed/open state. If the milestone needs a full support inventory, render or validate that inventory from the ledger with a small project-owned checker rather than maintaining a second set of statuses by hand.
**When:** README/report updates for v1.1.
**Why:** Existing docs checking covers the supported-ID list but not a full three-status inventory. A small AWK/shell helper is enough if a specific gap remains; no third-party dependency is justified.

### Pattern 5: Keep the fast gate additive and measurable

**What:** Add compact conformance cases to existing fixture-build/conformance stages. Put only recurring, bounded checks in scripts/check; keep hardware capture, broad compatibility matrices, fuzzing expansions, and noisy benchmarks outside it unless evidence warrants them.
**When:** Planning each v1.1 test.
**Why:** The gate already runs many specialized checkers and controls. Reuse them; add a new stage only for a distinct failure class that cannot be tested in an existing stage, then measure its cost.

## Anti-patterns to avoid

### Reusing implementation constants as the oracle

**What:** A fixture or case imports the exact constant, formula, or output generated by the core and compares the core with itself.
**Why bad:** A shared mistaken assumption passes both sides.
**Instead:** Freeze source-derived expected values separately, cite pages, and test that mutation of the implementation turns the case red.

### Treating a raw observation digest as a verdict

**What:** A matching video/audio/trace digest is described as correctness.
**Why bad:** It proves that the same bytes were emitted and re-read, not that the bytes match hardware.
**Instead:** Compare selected fields to E1 literals or an independent E2 verdict; retain hashes only for repeatability and change detection.

### Turning an E2 fixture into hardware qualification

**What:** A diagnostic is called hardware-accurate because it is original, passes, or computes a result in guest code.
**Why bad:** It still runs on the emulator and can share errors with the core.
**Instead:** Describe its narrow scenario, oracle construction, known common-mode risks, and evidence tier. Hardware claims require E3 and an owner gate.

### Solving an evidence gap by expanding the machine

**What:** Add default values for open profile fields, an unrequested subsystem, a generic test framework, or an API/ABI extension.
**Why bad:** It widens the behavior surface and can silently turn a test binding or modeling choice into a profile claim.
**Instead:** Use the existing profile/run-request and conformance seams; make an explicit new revision only after the required owner decision.

### Admitting unverified external fixture content

**What:** Use a commercial image, firmware, private save, copyrighted test ROM, or mirror's bytes because it is convenient or hashed.
**Why bad:** Hashes do not establish fixture rights; content parsers and files are also security boundaries.
**Instead:** Prefer project-authored 0BSD diagnostics. Record provenance and redistribution terms before admitting external test material.

## Performance and scope considerations

| Concern | v1.1 approach |
|---|---|
| Gate time | Reuse fixture-build, static fixture/page checks, and conformance. Prefer small fixtures and direct literal cases over long multi-frame runs. Measure new work with documented timing mode after implementation; do not assume an old timing sample predicts the current checkout. |
| Runtime overhead | Observation sinks are optional caller memory and drop whole records on capacity limits; the runner already refuses lost required artifacts. Enable only streams needed for the selected claim. |
| Dependencies | None needed for source tables, authored fixtures, case inventories, or reporting. A tiny repository-owned AWK/shell validator is preferable to a new parsing/reporting package unless a concrete limitation is demonstrated. |
| Core behavior | Core stays deterministic and host-independent. Files, manual PDFs, scripts, and report generation remain in fixture/tooling/host layers. |
| Scope | One existing profile revision and a bounded list of claims. No CD/SuperGrafx, controller expansion, UI, API freeze, firmware, or physical-hardware capture. |

## Phase ordering and research flags

1. **Choose claims and lock source scope:** reconcile each candidate claim with its page, page record, disagreement, and current ledger status. Drop any claim whose result cannot be independently judged within the milestone.
2. **Add the smallest judge:** use a direct literal case for a page-stated vector; use an authored diagnostic only when integration behavior needs a guest sequence. Record fixture provenance and verdict source.
3. **Wire and qualify evidence:** add ledger/test backlinks and fail-closed required inventory, then update README's support inventory from the ledger. Keep all other fields open/assumed.
4. **Review scope of claims:** ensure source pages, test conditions, and language agree; ensure nothing describes repeatability or E2 behavior as hardware qualification.

**Likely deeper research:** any candidate claim about disputed VBlank/RCR position, exact register timing not stated by the manual, PSG clock/revision behavior, power-on policy, or an E3 capture setup.
**Standard pattern:** adding a narrow literal case to an existing checker, linking it through the current ledger/inventory, and verifying the README status list.

## Confidence and limits

| Area | Confidence | Reason |
|---|---|---|
| Existing data flow and test seams | HIGH | Read current source, manifests, schemas, runner, check scripts, and representative cases directly. These are code observations, not hardware conclusions. |
| Owner policy and scope | HIGH | Decision 0002, decision 0008, profile r1, project and rolling-roadmap records agree. |
| Literal-vs-diagnostic recommendation | MEDIUM-HIGH | Follows the settled evidence tiers and current test architecture; independence is limited by the shared emulator CPU and source-page interpretation. |
| Hardware facts | MEDIUM for already recorded page reads; otherwise open | The local page registry and tool record document prior image reads. This research did not re-read every primary PDF page, so it makes no new timing or hardware assertion. |
| Gate cost | MEDIUM | Existing timing records are historical; no gate was run for this read-only research. Measure any new case after implementation. |

## Sources

- **[OD]** [Decision 0002: First profile scope](../../docs/decisions/0002-first-profile.md), [profile r1](../../profiles/pce-hucard-2btn/r1.toml), [Decision 0008: Evidence-tier policy](../../docs/decisions/0008-evidence-tier-policy.md), [project](../PROJECT.md), and [rolling roadmap](../ROLLING-ROADMAP.md), read 2026-12-03.
- **[CO]** [Ledger schema](../../ledger/SCHEMA.md), [fixture toolchain/source record](../../fixtures/lib/TOOLS.md), [page registry](../../fixtures/lib/cites.txt), [fixture manifest example](../../fixtures/manifest/vdc_irq.toml), [fixture build](../../scripts/fixture-build), [fixture lint](../../scripts/fixture-lint), [inventory checker](../../scripts/inventory-check), [video checker](../../scripts/video-check), [audio checker](../../scripts/audio-check), [gate](../../scripts/check), [core observation header](../../src/core/ds_obs.h), [video emitter](../../src/core/vid.c), [PSG emitter](../../src/core/bus.c), [runner](../../src/runner/main.c), [artifact writer](../../src/runner/artifact.c), [artifact verifier](../../src/runner/verify.c), [docs checker](../../scripts/docs-check), and [README](../../README.md), read 2026-12-03.
- **[SB] Primary documents, mirrored by community repositories:** [HuC6280, HuC6270, HuC6260, and PSG manual PDFs in the MiSTer documentation directory](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/tree/master/docs) and [HuC manuals listed by pce-dev-kit](https://github.com/langel/pce-dev-kit/tree/main/documents/official). These directories establish that the repositories host the manual files; the manuals themselves are the primary sources. The mirror is not the manufacturer and grants no redistribution rights. Exact file hashes and page mappings used by this project are in fixtures/lib/TOOLS.md.
- **[HR]** MAME, Mednafen, Ares, Geargrafx, MiSTer implementation notes, and historical reports are listed in the prior v1 architecture research and ledger disagreements. Use them to locate alternatives; do not elevate code agreement to hardware evidence.

---
*Architecture research for: v1.1 Base HuCard Profile Evidence and Qualification*
