# Phase 8: PSG Diagnostic Eligibility - Context

**Gathered:** 2026-12-03
**Status:** Ready for planning

<domain>
## Phase Boundary

Evaluate the existing `audio_tone_sel0` PSG-period diagnostic for E2 eligibility under its named model and raw-audio conditions. Make the independent expected-period derivation, runner-side verdict source, negative control, and fixture provenance reproducible. If the acceptance conditions pass, record only a narrowly scoped E2 evidence item for select 0 at F=256 under the bound divisor 6; keep `LED-AUD-0006` assumed and `psg_tick_divisor` open. If any condition fails, retain the lower evidence tier and record the gap. Do not add a fixture, checker, dependency, or CI job. Do not claim physical pitch, hardware timing, broad PSG-period support, or hardware qualification.

</domain>

<decisions>
## Implementation Decisions

### Independent expected period and verdict source
- **D-01:** Use the pinned HuC6280 manual formula and the existing project-defined DSPA cadence as the expected-period derivation. Do not derive or tune the expected value from emulator output or trace data.
- **D-02:** The scoped result is one select 0 waveform at F=256 with `psg_tick_divisor=6`, using the raw PCM rising-crossing distance across four cycles. A fresh positive run must match the hand-derived literal, and the divisor-3 control must reject the wrong period before the result is recorded as E2.
- **D-03:** DSPE events may anchor the PCM window only. The expected crossing delta is phase-invariant; trace output is not part of the oracle.
- **D-04:** The 192-master-clock DSPA cadence is a DuoSpool format and model observation, not a hardware sample-rate claim. Keep manual facts, code observations, and model-bound conditions labeled separately.

### Claim and evidence scope
- **D-05:** If the fresh positive case and wrong-result control pass, add one E2 evidence item to the existing `LED-AUD-0006` entry, following its schema and linking to this phase's eligibility record. Limit the item to select 0, F=256, divisor 6, the named raw-output judge, and the tested four-cycle crossing interval.
- **D-06:** Keep `LED-AUD-0006` status `assumed`. This evidence covers one waveform condition, not the full waveform range, noise, LFO, or every clause. Do not create an overlapping ledger claim or promote any PSG time statement to `supported`.
- **D-07:** Preserve the Phase 5 boundaries: ER-14 holds ledger status and claim wording until the owner resolves C1; ER-22 still applies to any future `supported` status. ER-21's guest/output distinction remains: the guest does not read PSG output, and the PCM verdict is runner-side. The manifest's `guest-computed` source refers to the fixture's DSV1 checks, not this PCM judge.
- **D-08:** If a fresh run, independence check, or negative control fails, do not add an E2 evidence item. Keep the current lower tier and state the remaining gap in the eligibility record.

### Existing fixture and controls
- **D-09:** Reuse the authored `psg_tone` fixture, `audio_tone_sel0` positive case, `audio_tone_sel0_d3` wrong-divisor control, and existing audio judge/fault controls. A passing positive case alone is insufficient; confirm the control fails exactly `period_L` and `period_R` while its unrelated groups pass.
- **D-10:** Add no ROM, formula checker, runtime test case, dependency, or CI job. `scripts/lib/aexp-rules.awk` checks literal arithmetic consistency only and remains E0 under ER-18. Hash equality remains E0 repeatability, not the period verdict.
- **D-11:** No new fixture is needed. The existing authored fixture is 0BSD and its manifest records the source, build recipe, toolchain, hash, notices, redistribution, meaning, and guest-verdict scope. Do not add manual scans or copied manual text.

### the agent's Discretion
- Choose a concise eligibility-record layout and local link syntax.
- Preserve the existing test and manifest formats. Explain their separate verdict layers in the Phase 8 record rather than changing fixture behavior or overstating `verdict_source`.
- If the ledger evidence changes, refresh Phase 7's verification fingerprint before advancing to Phase 9; GSD should detect the stale covered input.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Phase scope and requirements
- `.planning/ROADMAP-v1.1.md` - Phase 8 goal, requirements, exclusions, and success criteria.
- `.planning/REQUIREMENTS-v1.1.md` - DIAG-01 and FIX-01 acceptance requirements.
- `.planning/STATE.md` - Current milestone position and owner/project status.
- `.planning/phases/07-source-review-and-claim-reconciliation/07-CONTEXT.md` - Selected claim set and inherited source, rights, and evidence boundaries.
- `.planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md` - Pinned manual identities, page mapping, and source reconciliation.
- `.planning/phases/07-source-review-and-claim-reconciliation/07-VERIFICATION.md` - Phase 7 verification scope and exact source checks.

### Evidence and fixture policy
- `docs/decisions/0008-evidence-tier-policy.md` - E0/E1/E2/E3/E4 definitions and qualifying support rules.
- `docs/decisions/0005-fixture-rights.md` - Authored-fixture default and third-party fixture gate.
- `.planning/milestones/v1-phases/05-psg-raw-audio/05-CONTEXT.md` - ER-14 status hold, ER-18 arithmetic-lint ceiling, ER-21 runner-side PSG output verdict, and ER-22 support coverage rule.
- `fixtures/manifest/psg_tone.toml` - Existing fixture provenance and the distinction between guest DSV1 checks and runner-judged audio.

### Manual, claim, and test evidence
- `fixtures/lib/TOOLS.md` - Pinned manual URLs, byte identities, and printed-label/PDF-page offsets.
- `fixtures/lib/cites.txt` - Existing page-citation records for P8-9 and H8-23.
- `ledger/entries/LED-AUD-0001.toml` - Canonical PSG clock claim and open divisor boundary.
- `ledger/entries/LED-AUD-0006.toml` - Canonical PSG period claim and evidence schema.
- `profiles/pce-hucard-2btn/r1.toml` - Model profile; `psg_tick_divisor` remains open.
- `fixtures/src/psg_tone.aexp` - Hand-derived raw-audio period literal and existing period judge rows.
- `tests/conformance/cases/audio_tone_sel0.toml` - Existing select 0, F=256 positive case.
- `tests/conformance/cases/audio_tone_sel0_d3.toml` - Wrong-divisor control; expects exactly the period groups to fail.
- `tests/conformance/cases/audio_fault_sweep_tone_sel0.toml` - Existing period-judge fault sensitivity control.
- `tests/conformance/cases/audio_judge_forms.toml` - Existing audio judge form controls.
- `tests/conformance/cases/audio_hash_not_verdict.toml` - Existing check that a hash is not treated as the verdict.
- `tests/conformance/audiokinds.c` - Runner-side DSPE/DSPA parsing and raw PCM judging.
- `src/core/psg.c` - Current project implementation and DSPA cadence; code behavior only, not a hardware source.
- `scripts/lib/aexp-rules.awk` - Literal consistency lint; E0 only under ER-18.
- `scripts/check` - Existing full fail-closed local gate.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `tests/conformance/cases/audio_tone_sel0.toml` and `fixtures/src/psg_tone.aexp` already carry the select 0, F=256 scenario and hand-derived `d=1024` crossing literal.
- `tests/conformance/cases/audio_tone_sel0_d3.toml` binds divisor 3 and requires the exact wrong-period result.
- `audio_fault_sweep_tone_sel0`, `audio_judge_forms`, and `audio_hash_not_verdict` already exercise judge liveness, result parsing, and hash limits.
- `fixtures/manifest/psg_tone.toml` already records the authored 0BSD fixture's provenance and build metadata.
- `ledger/entries/LED-AUD-0006.toml` is the canonical place for a scoped evidence item; the phase record should explain its boundary.

### Established Patterns
- E0 repeatability and arithmetic consistency do not qualify a supported claim; E2 requires an authored diagnostic and an independent verdict.
- The PSG-output judge runs in the host runner over DSPE and DSPA. Guest DSV1 results cover guest-owned data and writes only.
- DSPA samples are project-defined at 192 master-clock units per frame. The cadence is not a physical audio sample-rate measurement.
- The expected period is handwritten from the manual and cadence assumptions. Do not add a generator that computes the expected value from emulator output.
- The profile divisor remains open; the test binds a model condition and says nothing about the physical console's divisor or pitch.

### Integration Points
- A conditional E2 evidence item links the existing period claim to the new Phase 8 eligibility record. `LED-AUD-0006` remains assumed.
- The record connects P8-9 and H8-23 from the Phase 7 review to the existing AEXP literal and runner judge.
- Updating a Phase 7 covered ledger file makes its verification fingerprint stale; refresh that verification before Phase 9.
- Phase 9 consumes the final ledger and evidence boundary for the profile inventory and support wording.

</code_context>

<specifics>
## Specific Ideas

P8-9 gives `fOUT = fmaster / (2 x 32 x F)`, so one waveform cycle is `64F` PSG input-clock periods. H8-23 identifies the PSG input as `OSC1/3`, yielding `192F` OSC1/master-clock units per cycle. At F=256 this is 49,152 units. The project emits one DSPA frame every 192 master-clock units, yielding 256 samples per cycle and a hand-derived four-cycle rising-crossing distance of 1,024 samples. The divisor-3 control expects 512 and must reject the d=6 literal.

The expected number comes from the manual and the stated project cadence, not a trace. DSPE only selects the output window. A matching run establishes this bounded model result; it does not establish hardware timing or physical pitch.

</specifics>

<deferred>
## Deferred Ideas

- A new source-formula checker or generated expectation, because it would be E0 consistency under ER-18 and is not needed for this bounded existing case.
- Additional PSG ROMs or cases for other frequencies, noise, or LFO behavior.
- Hardware capture, physical pitch or timing claims, closure of `psg_tick_divisor`, profile revision, or broad PC Engine/TG-16 qualification.
- New dependencies, CI jobs, or changes to the fixture's behavior or distribution.

</deferred>

---

*Phase: 8-PSG Diagnostic Eligibility*
*Context gathered: 2026-12-03*
