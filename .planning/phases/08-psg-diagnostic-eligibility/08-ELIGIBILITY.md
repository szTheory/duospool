# Phase 8 PSG diagnostic eligibility

**Reviewed:** 2026-12-03 by Codex (`gsd-executor`)
**Scope:** `pce-hucard-2btn@r1`, select 0 waveform at F=256 under the request-bound divisor 6.

## Independent expected-period derivation

The page facts below and DuoSpool's sample cadence establish the literal before any fresh runner output is inspected. P8-9 gives 64 PSG input-clock periods per waveform cycle. H8-23 identifies CLKP as OSC1/3, so one cycle is `64 × F × 3 = 192F` OSC1/master-clock units. At F=256, this is 49,152 master-clock units. The project-defined DSPA cadence is one raw frame per 192 master-clock units, so one cycle is exactly 256 raw sample indices and four cycles are 1,024 indices.

The first crossing may land between grid points: for crossing offset `w'`, `c_k = ceil((w' + 49,152k) / 192) = ceil(w'/192) + 256k`. The fixed first-crossing rounding term cancels when comparing the first and fifth rising crossings. In the existing window, c2 is the first crossing inside and c6 is the fifth, so the measured delta remains `c6 - c2 = 4 × 256 = 1,024`. Under the wrong divisor-3 model the period is half as long, or 128 samples/cycle and 512 across four cycles, against the same fixed AEXP literal.

This is an independent model-bound expectation from the cited manual equation and the project cadence. It is not derived from emulator output, DSPE traces, hashes, or the arithmetic lint. The expected model result remains distinct from the later fresh runner observation.

## Source facts and scope

Manual identity and source limits are inherited from the [Phase 7 source review](../07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md): the Hardware Manual and PSG Manual scans were byte/hash checked against the pinned mirror and the cited page labels were reviewed. The publisher, edition, scan origin, and redistribution rights remain unknown. This record adds no manual scan, page image, or copied manual text.

The existing [`tone_sel0` AEXP rows](../../../fixtures/src/psg_tone.aexp#L68) carry the fixed `f=256;k=4;d=1024` literal for both sides. The existing positive case binds divisor 6 through the runner's `default_binding`; the divisor-3 case explicitly binds 3. Both use the same authored `psg-tone` fixture and select-0 rows. The [raw PCM period judge](../../../tests/conformance/audiokinds.c#L1440-L1457) uses the first select-0 key-on as a window anchor, then checks first-to-fifth rising crossings independently in left and right raw DSPA PCM. DSPE supplies only that window anchor. The [positive case](../../../tests/conformance/cases/audio_tone_sel0.toml) binds the request default divisor 6; the [divisor-3 control](../../../tests/conformance/cases/audio_tone_sel0_d3.toml) binds 3 and names exactly `period_L` and `period_R` as expected failures. The runner's [expected-red set check](../../../tests/conformance/audiokinds.c#L2460-L2482) rejects any other failing-group set.

The fixture's guest DSV1 checks concern guest-owned table data and writes. The guest cannot read PSG output; the host runner alone makes the raw PCM period verdict. Stream hashes and the arithmetic lint are E0 consistency/repeatability evidence.

## Required record fields

Manual facts: [P8-9](../../../fixtures/lib/cites.txt#L170) (PSG Manual PDF 11) gives fOUT = fmaster / (2 x 32 x F), or 64F PSG input clocks per cycle. [H8-23](../../../fixtures/lib/cites.txt#L37) (Hardware Manual PDF 26) gives CLKP = OSC1/3. See the [Phase 7 source review](../07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md).
Project cadence: DuoSpool DSPA emits one raw frame per 192 master-clock units as defined by psg_mclk_per_sample in [constants.def](../../../src/core/constants.def). This is a project format and model observation.
Independent derivation: At select 0, F=256 and psg_tick_divisor=6, 64 x 256 x 3 = 49,152 master-clock units/cycle. 49,152 / 192 = 256 raw samples/cycle. 4 x 256 = 1,024 raw samples from the first to the fifth rising crossing (AEXP k=4, d=1024). The manual facts and project cadence determine this literal independently of emulator output and trace data.
Window and judge: DSPE serves only as the period-window anchor. The host runner judges the first-to-fifth rising-crossing distance separately in left and right raw DSPA PCM.
Fixture provenance: The [authored 0BSD manifest](../../../fixtures/manifest/psg_tone.toml) names fixtures/src/psg_tone.s, the ca65/ld65 build recipe and cc65 V2.19 toolchain, and pins the byte size and SHA-256 for comparison with the fresh fixture row. Its notices field records none for the project-owned assembled sources and its redistribution field is generated-not-committed. Its meaning field describes the authored HuCard diagnostic and the ten guest checks.
Verdict layers: The manifest verdict_source guest-computed applies to the DSV1 checks of guest-owned table data. The guest cannot read PSG output. The host runner makes the raw PCM verdict.
Claim limits: [LED-AUD-0006](../../../ledger/entries/LED-AUD-0006.toml) remains assumed under ER-14 until C1 is resolved. ER-22 governs future supported status. The profile psg_tick_divisor remains open. The decision makes no physical pitch, hardware timing, broad PSG-period support, or hardware qualification claim.

## Fresh observations

The conformance stage ran from a disposable checkout at revision `5b7c5cfd296e704dde556769dc4960a1b338acc6`, using the tracked diagnostic inputs unchanged. Its `build/gate` outputs were copied to the task-owned capture before any full gate ran. `sh scripts/check --stage conformance --timing` exited 0; the stage printed 76 seconds and the measured elapsed time was 76.792 seconds. The separate `sh scripts/check --stage fixture-lint` exited 0 in 0.138 seconds.

The captured results show a passing positive case and passing wrong-result control. The positive emitted no failed groups across 13 groups. The divisor-3 control emitted exactly `period_L` and `period_R` as failed across 13 groups; the remaining 11 groups passed. The existing fault-sweep, judge-form, and hash-not-verdict controls also passed. These are host runner observations for this fresh model run, not physical hardware measurements.

### Required case results

```text
RESULT audio_fault_sweep_tone_sel0 pass assertions=36 evidence=build/gate/evidence/audio_fault_sweep_tone_sel0.txt machine_time=9747960 stop=callback
RESULT audio_hash_not_verdict pass assertions=18 evidence=build/gate/evidence/audio_hash_not_verdict.txt machine_time=9747960 stop=callback
RESULT audio_judge_forms pass assertions=139 evidence=build/gate/evidence/audio_judge_forms.txt machine_time=9747960 stop=callback
RESULT audio_tone_sel0 pass assertions=25 evidence=build/gate/evidence/audio_tone_sel0.txt machine_time=9747960 stop=callback
RESULT audio_tone_sel0_d3 pass assertions=25 evidence=build/gate/evidence/audio_tone_sel0_d3.txt machine_time=9747960 stop=callback
```

### `audio_tone_sel0` raw PCM period groups

```text
audio_group period_L MAN:P8-9+H8-23 pass: row 1: crossings 946 and 1970 (the first and the 4-th after it) are 1024 samples apart, the literal is 1024
audio_group period_R MAN:P8-9+H8-23 pass: row 1: crossings 946 and 1970 (the first and the 4-th after it) are 1024 samples apart, the literal is 1024
```

Failed-group set: empty.

### `audio_tone_sel0_d3` raw PCM period groups

```text
audio_group period_L MAN:P8-9+H8-23 fail (expect_red): row 1: crossings 818 and 1330 (the first and the 4-th after it) are 512 samples apart, the literal is 1024
audio_group period_R MAN:P8-9+H8-23 fail (expect_red): row 1: crossings 818 and 1330 (the first and the 4-th after it) are 512 samples apart, the literal is 1024
```

Failed-group set: `period_L`, `period_R` only. The control case passes because the runner observes exactly those expected failures and all other groups pass.

### Fixture provenance check

The fresh authored fixture row is `psg-tone 262144 744fbf6ed89f1771129267a1f33afcb603963d3d52b1f46af6cdb6846009fe8b`, matching the manifest's size and SHA-256. Fixture lint passed. The manifest records the project-owned `fixtures/src/psg_tone.s` source, ca65/ld65 build recipe, cc65 V2.19 toolchain, 0BSD licence, no third-party notices for the assembled project-owned sources, generated-not-committed redistribution, and the diagnostic's meaning. Its ten guest DSV1 checks have guest-computed verdicts; the raw PCM period verdict above is host-runner judged.

## Eligibility decision

Disposition: eligible

The independent 1,024-sample derivation matches both unchanged AEXP literals. Fresh positive and divisor-3 runs satisfy the exact left/right period expectations, and the three existing audio controls pass. Fixture provenance and its fresh size/hash pin match. This supports only the bounded E2 item described in D-05; ER-14 keeps `LED-AUD-0006` assumed until C1 is resolved, and ER-22 still applies to any future supported status.
