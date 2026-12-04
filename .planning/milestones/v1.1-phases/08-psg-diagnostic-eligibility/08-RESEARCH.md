# Phase 08: PSG Diagnostic Eligibility - Research

**Researched:** 2026-12-03
**Domain:** HuC6280 PSG period model and diagnostic evidence eligibility
**Confidence:** MEDIUM

<user_constraints>
## User Constraints (from CONTEXT.md)

### Phase Boundary

Evaluate the existing `audio_tone_sel0` PSG-period diagnostic for E2 eligibility under its named model and raw-audio conditions. Make the independent expected-period derivation, runner-side verdict source, negative control, and fixture provenance reproducible. If the acceptance conditions pass, record only a narrowly scoped E2 evidence item for select 0 at F=256 under the bound divisor 6; keep `LED-AUD-0006` assumed and `psg_tick_divisor` open. If any condition fails, retain the lower evidence tier and record the gap. Do not add a fixture, checker, dependency, or CI job. Do not claim physical pitch, hardware timing, broad PSG-period support, or hardware qualification.

### Locked Decisions

#### Independent expected period and verdict source

- **D-01:** Use the pinned HuC6280 manual formula and the existing project-defined DSPA cadence as the expected-period derivation. Do not derive or tune the expected value from emulator output or trace data.
- **D-02:** The scoped result is one select 0 waveform at F=256 with `psg_tick_divisor=6`, using the raw PCM rising-crossing distance across four cycles. A fresh positive run must match the hand-derived literal, and the divisor-3 control must reject the wrong period before the result is recorded as E2.
- **D-03:** DSPE events may anchor the PCM window only. The expected crossing delta is phase-invariant; trace output is not part of the oracle.
- **D-04:** The 192-master-clock DSPA cadence is a DuoSpool format and model observation, not a hardware sample-rate claim. Keep manual facts, code observations, and model-bound conditions labeled separately.

#### Claim and evidence scope

- **D-05:** If the fresh positive case and wrong-result control pass, add one E2 evidence item to the existing `LED-AUD-0006` entry, following its schema and linking to this phase's eligibility record. Limit the item to select 0, F=256, divisor 6, the named raw-output judge, and the tested four-cycle crossing interval.
- **D-06:** Keep `LED-AUD-0006` status `assumed`. This evidence covers one waveform condition, not the full waveform range, noise, LFO, or every clause. Do not create an overlapping ledger claim or promote any PSG time statement to `supported`.
- **D-07:** Preserve the Phase 5 boundaries: ER-14 holds ledger status and claim wording until the owner resolves C1; ER-22 still applies to any future `supported` status. ER-21's guest/output distinction remains: the guest does not read PSG output, and the PCM verdict is runner-side. The manifest's `guest-computed` source refers to the fixture's DSV1 checks, not this PCM judge.
- **D-08:** If a fresh run, independence check, or negative control fails, do not add an E2 evidence item. Keep the current lower tier and state the remaining gap in the eligibility record.

#### Existing fixture and controls

- **D-09:** Reuse the authored `psg_tone` fixture, `audio_tone_sel0` positive case, `audio_tone_sel0_d3` wrong-divisor control, and existing audio judge/fault controls. A passing positive case alone is insufficient; confirm the control fails exactly `period_L` and `period_R` while its unrelated groups pass.
- **D-10:** Add no ROM, formula checker, runtime test case, dependency, or CI job. `scripts/lib/aexp-rules.awk` checks literal arithmetic consistency only and remains E0 under ER-18. Hash equality remains E0 repeatability, not the period verdict.
- **D-11:** No new fixture is needed. The existing authored fixture is 0BSD and its manifest records the source, build recipe, toolchain, hash, notices, redistribution, meaning, and guest-verdict scope. Do not add manual scans or copied manual text.

### the agent's Discretion

- Choose a concise eligibility-record layout and local link syntax.
- Preserve the existing test and manifest formats. Explain their separate verdict layers in the Phase 8 record rather than changing fixture behavior or overstating `verdict_source`.
- If the ledger evidence changes, refresh Phase 7's verification fingerprint before advancing to Phase 9; GSD should detect the stale covered input.

### Deferred Ideas (OUT OF SCOPE)

- A new source-formula checker or generated expectation, because it would be E0 consistency under ER-18 and is not needed for this bounded existing case.
- Additional PSG ROMs or cases for other frequencies, noise, or LFO behavior.
- Hardware capture, physical pitch or timing claims, closure of `psg_tick_divisor`, profile revision, or broad PC Engine/TG-16 qualification.
- New dependencies, CI jobs, or changes to the fixture's behavior or distribution.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| DIAG-01 | The existing PSG-period diagnostic candidate is evaluated for E2 eligibility. It is promoted only if its expected result is derived independently of emulator output and trace data, its clock/cadence assumptions are explicit, and a negative control demonstrates that a wrong result is rejected. Otherwise its current lower evidence status is retained and the reason is recorded. This does not close psg_tick_divisor or claim physical pitch or hardware qualification. | Manual equation + project cadence provide the literal; existing positive case and exact divisor-3 control exercise the raw PCM judge. [.planning/REQUIREMENTS-v1.1.md:39-45] |
| FIX-01 | Any new diagnostic fixture used to support a claim has recorded source, recipe, toolchain, hash, license, notices, redistribution terms, meaning, and verdict source. Only original or explicitly rights-cleared fixtures are admitted. | No new fixture is needed. The existing authored fixture has a manifest covering the required fields; preserve the guest DSV1 / runner PCM distinction. [.planning/REQUIREMENTS-v1.1.md:46-49] |
</phase_requirements>

## Summary

Reuse the existing select 0, F=256 audio case and divisor-3 wrong-result control. Derive the expected distance from the pinned PSG formula, the hardware manual's PSG input clock, and DuoSpool's 192-master-clock DSPA sample spacing; the host runner measures crossings in raw PCM. DSPE may anchor the PCM window but must not supply the expected result. [VERIFIED: fixtures/lib/cites.txt:37,170; src/core/constants.def:80; fixtures/src/psg_tone.aexp:68-74; tests/conformance/audiokinds.c:1170-1249,1440-1457]

Treat the outcome as conditional. A fresh positive case, independence review, and exact negative-control result are all required before adding one narrowly scoped E2 item to LED-AUD-0006. Keep its status assumed because the ER-14/C1 boundary and open profile divisor remain. If any gate fails, record the gap and retain the lower tier. No package, fixture, checker, runtime case, or CI job is needed. [Owner-locked: 08-CONTEXT.md D-02, D-05-D-11]

**Primary recommendation:** Write a concise eligibility record with the hand derivation, separate labels for manual facts and model cadence, the fresh positive/control results, and the conditional evidence decision. Do not change ledger status or claim wording.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| PSG waveform generation | Emulator core | Raw output observer | Phase 8 evaluates the existing core output; it does not move host responsibilities into the core. [VERIFIED: src/core/psg.c:202-235] |
| Expected period and verdict | Host conformance runner | Authored fixture literal | The manual and project cadence supply the expected number; the runner measures PCM. DSPE contributes only a window anchor. [VERIFIED: fixtures/src/psg_tone.aexp:5-6,68-74; tests/conformance/audiokinds.c:1175-1249,1440-1457] |
| Eligibility and claim evidence | Phase record and canonical ledger | Phase verification | The record explains the bounded result; LED-AUD-0006 remains canonical for claim/status. [VERIFIED: ledger/entries/LED-AUD-0006.toml:10-21] |

## Standard Stack

### Core

| Component | Version | Purpose | Why Standard |
|-----------|---------|---------|--------------|
| Existing C PSG core and host conformance runner | In-repository | Produce and judge DSPE/DSPA streams | They already implement the bounded behavior and verdict path; no new runtime component is needed. [VERIFIED: tests/conformance/cases/audio_tone_sel0.toml:4-18; tests/conformance/audiokinds.c:1170-1249] |
| Existing AEXP literal and authored-fixture manifest | In-repository | Store the expected crossing distance and fixture provenance | The literal is hand-derived and the authored fixture already has the required manifest. [VERIFIED: fixtures/src/psg_tone.aexp:4-6,68-74; fixtures/manifest/psg_tone.toml:8-19] |

### Supporting

| Component | Version | Purpose | When to Use |
|-----------|---------|---------|-------------|
| CMake, C compiler, Ninja, ca65, ld65, and POSIX shell tools | Local environment | Existing fixture build and conformance stage | Rebuild the authored fixture and runner before judging cases. [VERIFIED: scripts/check:799-805; scripts/preflight:8-9] |

### Alternatives Considered

None are open: the locked scope requires existing cases/literal/runner and prohibits a new checker, generated expectation, dependency, fixture, or CI job. [Owner-locked: 08-CONTEXT.md D-01, D-09-D-11]

**Installation:** None. Do not add packages or dependencies. [Owner-locked: 08-CONTEXT.md D-10]

**Package legitimacy audit:** Not applicable; this phase installs no external package. [Owner-locked: 08-CONTEXT.md D-10]

## Architecture Patterns

### System Architecture Diagram

~~~mermaid
flowchart LR
  M[HuC6280 manual pages] --> X[Hand-derived expected period]
  C[Project DSPA cadence] --> X
  F[Authored psg_tone fixture] --> P[PSG core run]
  P --> E[DSPE write events]
  P --> A[DSPA raw PCM]
  E --> W[Select PCM window only]
  A --> J[Runner finds PCM rising crossings]
  W --> J
  X --> J
  J -->|fresh positive passes and divisor-3 control rejects only period groups| N[Record narrow E2 eligibility]
  J -->|freshness, independence, or control fails| G[Keep lower tier and record gap]
  N --> L[LED-AUD-0006 remains assumed]
  G --> L
~~~

### Recommended Project Structure

Keep work in the existing evidence layer: phase-scoped eligibility record → existing AEXP derivation → existing positive/control cases → existing conformance stage → conditional LED-AUD-0006 evidence. Do not add files under fixtures, tests, scripts, or CI. [Owner-locked: 08-CONTEXT.md D-05, D-09-D-11]

### Pattern 1: Separate expected value from observed output

**What:** Derive expected period from the cited manual formula and project cadence, then compare raw PCM to that literal. DSPE may locate the PCM window, but must not calculate the expected period. [VERIFIED: fixtures/src/psg_tone.aexp:5-6,68-74; tests/conformance/audiokinds.c:1175-1249,1440-1457]

**When to use:** Only for select 0, F=256, divisor 6. Do not generalize to other frequencies, noise, LFO, physical pitch, or hardware timing. [Owner-locked: 08-CONTEXT.md D-02, D-03, D-05, D-06]

**Example:** The positive case uses the fixed literal; the divisor-3 control reuses it and requires exactly the two period groups to fail. [VERIFIED: tests/conformance/cases/audio_tone_sel0.toml:9-18; tests/conformance/cases/audio_tone_sel0_d3.toml:7-17]

### Anti-Patterns to Avoid

- Do not derive or tune the expected value from emulator output, trace output, or a hash. [Owner-locked: 08-CONTEXT.md D-01, D-03, D-10]
- Do not mistake AEXP arithmetic lint or matching stream hashes for an independent verdict. [VERIFIED: scripts/lib/aexp-rules.awk:365-369; fixtures/src/psg_tone.aexp:68-74]
- Do not promote LED-AUD-0006 or broaden its evidence scope after a single positive case. [Owner-locked: 08-CONTEXT.md D-05-D-08]
- Do not describe the manifest's guest-computed field as the PCM verdict source. [Owner-locked: 08-CONTEXT.md D-07]

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| PSG reference period | Second synthesizer, trace-derived answer, generated expectation | Manual equation + project cadence + existing handwritten AEXP literal | Same-author calculation is consistency-only, not an independent oracle. [VERIFIED: fixtures/src/psg_tone.aexp:5-6,68-74; Phase 5 CONTEXT ER-18] |
| PCM crossing verdict | New checker or test case | Existing host period judge and divisor-3 case | They already measure raw PCM and check the exact failure set. [VERIFIED: tests/conformance/audiokinds.c:1170-1249,1440-1457,2471-2497] |
| Fixture provenance | New diagnostic ROM | Existing authored fixture and manifest | Required provenance is already present. [VERIFIED: fixtures/manifest/psg_tone.toml:8-19] |

**Key insight:** Independence comes from a manual-and-cadence literal plus a host-side judge of raw PCM, not regenerating the answer from the same emulator. [Owner-locked: 08-CONTEXT.md D-01-D-03, D-09-D-11]

## Common Pitfalls

### Pitfall 1: Confusing PSG input clocks with OSC1/master-clock units

**What goes wrong:** Treating the PSG driving clock as OSC1 directly introduces a factor-of-three period error.

**Why it happens:** The PSG manual's fmaster is its driving clock; H8-23 identifies CLKP as OSC1/3. [VERIFIED: fixtures/lib/cites.txt:37,170]

**How to avoid:** Convert to OSC1/master-clock units before dividing by the project sample spacing.

**Warning signs:** The derivation skips H8-23 or calls 192 master clocks a physical sample rate. [VERIFIED: fixtures/lib/cites.txt:37; src/core/constants.def:80]

### Pitfall 2: Treating the positive case as enough

**What goes wrong:** A pass is reported as independent evidence without proving a wrong period is rejected.

**How to avoid:** Run the divisor-3 control; only period_L and period_R may fail. The runner rejects any other failure set. [VERIFIED: tests/conformance/cases/audio_tone_sel0_d3.toml:4-12; tests/conformance/audiokinds.c:2471-2497]

### Pitfall 3: Letting DSPE or hashes become the oracle

**What goes wrong:** A write timestamp or digest is treated as the expected period.

**How to avoid:** DSPE chooses the window only; count raw PCM crossings against the literal. Hashes remain E0 repeatability. [VERIFIED: fixtures/src/psg_tone.aexp:5-6,68-74; tests/conformance/audiokinds.c:1175-1249,1440-1457]

### Pitfall 4: Overstating one model-bound observation

**What goes wrong:** Describing the result as physical pitch/hardware timing or as evidence for every LED-AUD-0006 clause.

**How to avoid:** Limit evidence to the tested condition and keep status assumed; retain the open divisor. [VERIFIED: ledger/entries/LED-AUD-0006.toml:10-21; profiles/pce-hucard-2btn/r1.toml:72-77]

### Pitfall 5: Confusing fixture and PCM verdict layers

**What goes wrong:** The manifest's guest-computed label is attributed to the PCM judge.

**How to avoid:** Keep DSV1 guest checks separate from the host runner's PCM period verdict. [VERIFIED: fixtures/manifest/psg_tone.toml:18-19; tests/conformance/cases/audio_tone_sel0.toml:4-8]

## Code Examples

### Independent expected-period derivation

The project citation record gives the page facts verbatim:

> [VERIFIED: fixtures/lib/cites.txt:37,170,172] H8-23: “PSG interface signals from the CPU: D0-D7, RD, WR, CEP (PSG chip enable), A0-A3 (4 address bits), CLKP with f = OSC1 / 3, RESET, SX”
>
> P8-9: “F = R3 bits 3-0 : R2, 12 bits; fOUT = fmaster/(2 x 32 x F), fmaster 7.16 MHz from the CPU, F = 0 forbidden; fLFO = fmaster/(2 x 32 x F2 x FLF), effective at LF CTL 1-3, 20-bit combined counter, the time for the 32 ch2 words; fNCL = fmaster/(2 x 32 x 2 x NF), NF = complement of the 5 bits, NF = 0 undefined; R7 for ch5 and ch6 only”
>
> P8-12: “scale table at fmaster 7.16 MHz: C1 F 3,421 (R3 D, R2 5D) 32.70 Hz; A2 F 1,017 110.00 Hz; A4 F 254 (R3 0, R2 FE) 440.45 Hz; C8 F 27 4,143.5 Hz; each equals 7.16 MHz/(64 F)”

The page records refer to pinned scan copies. Phase 7 reports byte matching and image review, but leaves publisher, edition, scan origin, and redistribution rights unknown. [VERIFIED: .planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md:5-9,18-22; .planning/phases/07-source-review-and-claim-reconciliation/07-VERIFICATION.md:40-43]

> [VERIFIED: src/core/constants.def:80] DS_CONST(psg_mclk_per_sample, 192, \"LED-AUD-0014\")
>
> [VERIFIED: fixtures/src/psg_tone.aexp:68-70] “a cycle is 32 x 1536 = 49,152 = 256 x 192 master clocks” and “At d = 3 ... a cycle is 128 samples, the distance 512”

Derivation: 2 × 32 × F PSG input clocks/cycle × 3 OSC1/master-clock units per input clock = 192F project master-clock units/cycle. Divide by 192 master-clock units/sample to get F samples/cycle. At F=256, one cycle is 256 samples and the four-cycle crossing distance is 1,024 samples. Under divisor 3, the existing control expects the wrong model period of 512 against the same literal. This is a model-period result, not a physical pitch or hardware timing measurement. [VERIFIED: fixtures/lib/cites.txt:37,170; src/core/constants.def:80; fixtures/src/psg_tone.aexp:68-74]

### Runner verdict separation

The runner reads left/right values from captured PCM frames, maps an event-anchored master-clock window to sample indices, finds rising crossings, and compares the crossing distance to the literal. [VERIFIED: tests/conformance/audiokinds.c:1170-1249,1440-1457]

> [VERIFIED: fixtures/src/psg_tone.aexp:6] “A window holds the samples s with from <= 192s < to (D-187).”
>
> [VERIFIED: tests/conformance/audiokinds.c:1223-1248] “the rising crossings of the window on one side (threshold (min + max) / 2 written as 2x against min + max)”

The AEXP arithmetic check only verifies d=k×F, and ER-18 classifies this as E0 consistency; it does not issue the PCM verdict. [VERIFIED: scripts/lib/aexp-rules.awk:365-369]

## Fixture Provenance and Ledger Integration

The existing authored fixture manifest already records the FIX-01 fields:

~~~text
id = \"psg_tone\"
kind = \"authored\"
source = \"fixtures/src/psg_tone.s\"
recipe = \"psg-tone: ca65 --cpu huc6280 -D ROMBANKS=32 -I fixtures/lib -o build/gate/fx/psg-tone.o fixtures/src/psg_tone.s; ld65 -C fixtures/lib/hucard.cfg -D ROMBANKS=32 -o build/gate/fixtures/psg-tone.pce build/gate/fx/psg-tone.o\"
toolchain = \"cc65 V2.19 (ca65 prints V2.18; identity by encoding-matrix bytes, plan 03-08), Homebrew bottle 2.19 locally, hashed by sha256sum or shasum -a 256\"
size = 262144
sha256 = \"744fbf6ed89f1771129267a1f33afcb603963d3d52b1f46af6cdb6846009fe8b\"
licence = \"0BSD\"
notices = \"none: assembled at gate time from the project-owned sources fixtures/src/psg_tone.s and fixtures/lib/*.inc and hucard.cfg (0BSD); no HuC, PCEAS or cc65 library or startup code, no emulator code, no game content\"
redistribution = \"generated-not-committed\"
meaning = \"Authored diagnostic HuCard of 256 KiB: power-on silence, every channel chON 0, the select-0 tracer scene (a 32-word table by TIN, F = 256, a counted tone) and from 05-06 and 05-12 the pan-pair, attenuation, probe, edge and twin scripts, judged by the runner's audio kind against psg_tone.aexp; 10 DSV1 checks of the guest's own table data (GUEST). A pass is not a support claim.\"
verdict_source = \"guest-computed\"
~~~

[VERIFIED: fixtures/manifest/psg_tone.toml:8-19]

The manifest's guest-computed value applies to DSV1 checks. The audio case separately says the runner judges the PCM scene; preserve this split and do not change fixture behavior or manifest formats. [VERIFIED: fixtures/manifest/psg_tone.toml:18-19; tests/conformance/cases/audio_tone_sel0.toml:4-8]

LED-AUD-0006 currently has empty evidence and remains assumed:

> [VERIFIED: ledger/entries/LED-AUD-0006.toml:10-21] id = \"LED-AUD-0006\"; status = \"assumed\"; evidence = []; pinning_test = \"TEST:audio_tone_sel0\"; withheld = [\"pitch-accurate\", \"any PSG timing claim\", \"any pitch in Hz\", \"cycle-accurate\"]

Existing evidence rows use E-tier-prefixed strings with a path and bounded description. Example: [VERIFIED: ledger/entries/LED-CPU-0008.toml:14] “E2|tests/conformance/cases/cpu_blk.toml: checks 51 to 54, split 14 and 3, read at 4, write at 6”. If the fresh checks pass, add only the D-05 scoped E2 item linking the eligibility record. Do not change status, statement, open divisor, or withheld claims. [Owner-locked: 08-CONTEXT.md D-05-D-08]

## Common Pitfalls

| Pitfall | Prevention |
|---------|------------|
| Positive case passes but no wrong-result proof exists | Run the divisor-3 control and confirm only period_L and period_R fail. [VERIFIED: tests/conformance/cases/audio_tone_sel0_d3.toml:4-12; tests/conformance/audiokinds.c:2471-2497] |
| DSPE timestamps, hashes, or AEXP arithmetic lint are treated as the oracle | DSPE anchors only; the raw PCM crossing verdict uses the hand literal. Hashes and arithmetic lint remain E0. [VERIFIED: fixtures/src/psg_tone.aexp:5-6,68-74; scripts/lib/aexp-rules.awk:365-369] |
| The model cadence is described as a hardware sample rate | Call it project-defined samples per 192 master-clock units. [VERIFIED: src/core/constants.def:80; Owner-locked: 08-CONTEXT.md D-04] |
| The result is generalized to physical pitch, hardware timing, or all ledger clauses | Keep the narrow condition and ledger status assumed. [VERIFIED: ledger/entries/LED-AUD-0006.toml:10-21; profiles/pce-hucard-2btn/r1.toml:72-77] |
| The fixture manifest's guest verdict is confused with raw PCM judge | Keep DSV1 and runner PCM verdicts distinct. [VERIFIED: fixtures/manifest/psg_tone.toml:18-19; tests/conformance/cases/audio_tone_sel0.toml:4-8] |

## State of the Art

| Existing approach | Phase 08 approach | Impact |
|-------------------|-------------------|--------|
| Hand literal + host PCM judge + wrong-divisor control | Reuse them with fresh execution and a concise record | No architecture, dependency, fixture, checker, or CI change. [Owner-locked: 08-CONTEXT.md D-09-D-11] |

No new or deprecated technology is introduced. Do not revive trace/hash-derived expectations or a generated formula checker. [Owner-locked: 08-CONTEXT.md D-01, D-03, D-10]

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|

No claims rely on unverified training knowledge. The scan provenance and fresh run outcome are unresolved items, not established assumptions or verified results.

## Open Questions (RESOLVED)

1. **What does a fresh Phase 08 run report?**
   - What we know: The positive case uses the fixed literal; the divisor-3 case requires the exact period-group fail set; the conformance stage rebuilds the fixture and runner before judging cases. [VERIFIED: tests/conformance/cases/audio_tone_sel0.toml:9-18; tests/conformance/cases/audio_tone_sel0_d3.toml:7-17; scripts/check:799-805]
   - What's unclear: This research task did not collect fresh runtime results.
   - **RESOLVED:** No further pre-planning research is needed. Task 1 will collect fresh conformance evidence and determine which evidence branch applies. The runtime result is pending execution.

2. **Can scan publisher, edition, origin, and redistribution rights be resolved?**
   - What we know: Phase 7 says these remain unknown while confirming page map and byte identity. [VERIFIED: .planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md:5-14]
   - What's unclear: The pinned record does not establish these details.
   - **RESOLVED:** Per D-11, the publisher, edition, scan origin, and redistribution rights stay unknown. The phase uses existing citations and adds no scan or copied manual text. [Owner-locked: 08-CONTEXT.md D-11]

## Environment Availability

A read-only availability probe found the listed build/preflight tools present; no tests were run. [VERIFIED: environment availability probe on 2026-12-03]

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| POSIX shell, CMake, Ninja, C compiler, ca65, ld65 | Fixture build and conformance | Yes | CMake 4.4.3; Apple clang 21.0.0; remaining versions not probed | None needed |
| nm, perl, iconv, awk, git, sha256sum/shasum, pkgconf/pkg-config | Existing project preflight | Yes | Not probed | None needed |

The preflight script lists these tools. Fixture documentation cautions that ca65's printed V2.18 string does not identify the V2.19 package; the gate uses an encoding-matrix behavior check. [VERIFIED: scripts/preflight:8-9; fixtures/lib/TOOLS.md:8-19]

**Missing dependencies with no fallback:** None observed.

**Missing dependencies with fallback:** None observed.

## Validation Architecture

Nyquist validation is enabled. [VERIFIED: .planning/config.json, workflow.nyquist_validation]

### Test Framework

| Property | Value |
|----------|-------|
| Framework | Existing CMake-built conformance runner and project-owned audio judge |
| Config file | Existing CMake presets and gate scripts; no new test configuration |
| Quick run command | sh scripts/check --stage conformance |
| Full suite command | sh scripts/check |

The conformance stage rebuilds fixture and runner before judging, so it does not use a stale binary. The full sh scripts/check gate is required before a commit; a narrowed stage does not replace it. [VERIFIED: scripts/check:799-805,5080-5084; AGENTS.md:66-71]

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| DIAG-01 | Fresh select 0 positive raw PCM agrees with independent four-cycle literal; divisor-3 control rejects only period groups | Integration | sh scripts/check --stage conformance | Yes: audio_tone_sel0, audio_tone_sel0_d3, audio_fault_sweep_tone_sel0, audio_judge_forms |
| FIX-01 | Existing authored fixture manifest has required provenance fields | Static fixture/manifest validation | sh scripts/check --stage fixture-lint; full gate before commit | Yes: fixtures/manifest/psg_tone.toml |

### Sampling Rate

- **Per task:** sh scripts/check --stage conformance for the fresh positive/control result; relevant stage while iterating on documentation.
- **Before commit:** sh scripts/check, as required by AGENTS.md.
- **Phase gate:** Record the conditional evidence outcome and limits before phase verification; no human UAT is needed for machine-observable checks.

### Wave 0 Gaps

None. Existing fixture, manifest, runner judge, positive/control cases, fault sweep, and conformance stage cover this scope. Do not add a test case or checker. [VERIFIED: tests/conformance/REQUIRED:353-358; 08-CONTEXT.md D-09-D-11]

## Security Domain

Security enforcement is enabled. This phase adds no parser or file-input behavior; it exercises existing structured fixture and evidence paths. OWASP ASVS 5.0.0 is the current stable release, published 2025-05-30. V2 Validation and Business Logic requirement 2.2.1 covers positive validation against allow-listed values or expected structure and logical limits. [CITED: https://asvs.owasp.org/; https://cornucopia.owasp.org/taxonomy/asvs-5.0/02-validation-and-business-logic/02-input-validation]

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Validation and Business Logic, ASVS 5.0.0 | Yes, by analogy to structured-file parsers | Preserve existing positive schema/range validation and fail-closed gates; no parser change is planned. |
| Authentication, sessions, access control, network security, cryptography | No new behavior in scope | No identity, network endpoint, access boundary, secret, or crypto operation is introduced by this evidence/documentation phase. |

### Known Threat Patterns

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Altered fixture literal changes what the runner judges | Tampering | Keep existing AEXP validation and fail-closed gate; add no parser or checker. |
| Commercial image or manual scan enters as a fixture | Information disclosure / rights | Reuse authored 0BSD fixture; add no ROM, scan, or copied manual passage. |
| Hash is presented as expected-period proof | Repudiation | Keep hash as E0; require raw PCM crossing verdict and wrong-result control. |

## Project Constraints (from AGENTS.md)

- Keep owner decisions, source-backed facts, code observations, proposals, and unknowns distinct; use current PC Engine/TG-16 sources where material. [VERIFIED: AGENTS.md:19-29,61-64]
- Keep core machine behavior independent of filesystem, host clock, device discovery, UI, windowing, and output. Do not freeze a public API/ABI or assume libfuturo without a consumer proof. [VERIFIED: AGENTS.md:30-32]
- Favor a flat dependency tree; record provenance if code is copied. [VERIFIED: AGENTS.md:33-35]
- Automate repeatable verification; add CI only for distinct recurring failures at reasonable cost. [VERIFIED: AGENTS.md:36-39]
- Use deterministic inputs and fresh state. Observe raw audio separately; a hash proves repeatability only unless tied to an independent oracle. [VERIFIED: AGENTS.md:49-52]
- Keep ROMs, firmware/system cards, private saves, and credentials out of the repository; a hash does not grant redistribution rights. [VERIFIED: AGENTS.md:53-56]
- Do not infer broad compatibility or hardware accuracy from a test card or emulator agreement. [VERIFIED: AGENTS.md:57-59]
- Run full sh scripts/check before commit; --stage narrows a run but does not replace the full gate. [VERIFIED: AGENTS.md:66-71]

## Sources

### Primary project and hardware sources

- fixtures/lib/cites.txt — page-image fact records for H8-23, P8-9, P8-12.
- Phase 7 source review and verification — pinned scan identity and page map; reports hash match and image review; publisher/edition/origin/rights remain unknown.
- HuC6280 PSG Manual P8-9 / PDF page 11, pinned MiSTer commit: https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%20Programmable%20Sound%20Generator%20Manual.pdf#page=11 [CITED]
- HuC6280 Hardware Manual H8-23 / PDF page 26, pinned MiSTer commit: https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf#page=26 [CITED]

### Official security source

- OWASP ASVS 5.0.0: https://asvs.owasp.org/
- ASVS 5.0.0 V2 input-validation taxonomy: https://cornucopia.owasp.org/taxonomy/asvs-5.0/02-validation-and-business-logic/02-input-validation

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing in-repository core, runner, AEXP literal, and manifest.
- Architecture: HIGH — DSPE/DSPA path and judge read directly in source.
- Hardware-source provenance: MEDIUM — pinned pages were reviewed and hashed in Phase 7, but publication and rights details remain unknown.
- Pitfalls: HIGH — exact negative-control fail set is explicit in the case and runner.

**Research date:** 2026-12-03
**Valid until:** 2027-01-02 for stable project architecture; refresh if manuals, source code, or gate contract change.
