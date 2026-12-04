# Phase 8: PSG Diagnostic Eligibility - Discussion Log

> Audit trail only. Decisions are captured in `08-CONTEXT.md`.

**Date:** 2026-12-03
**Phase:** 8-PSG Diagnostic Eligibility
**Areas discussed:** Independent expected period and verdict source, bounded ledger evidence, existing fixture and controls

---

## Independent expected period and verdict source

| Option | Description | Selected |
|--------|-------------|----------|
| Manual-derived expectation | Use the pinned manual formula and project-defined 192-master-clock DSPA cadence; E2 still requires a fresh match and rejected wrong-divisor control. | Yes - recommended |
| Retain lower tier | Treat the manual derivation as insufficient and keep the lower tier. | |
| Add a formula checker | Recompute the literal with a checker; its output remains E0 under ER-18. | |

**Selection mode:** `$gsd-autonomous` selected the recommended option without requesting another user response.
**Notes:** P8-9 and H8-23 supply the manual relation. The 192-clock cadence is a DuoSpool code/format observation. Emulator output and trace data do not supply the expected value; DSPE only anchors the PCM window.

---

## Bounded ledger evidence

| Option | Description | Selected |
|--------|-------------|----------|
| Add one scoped evidence item | If the fresh positive and negative conditions pass, add E2 evidence to `LED-AUD-0006` for select 0, F=256, divisor 6; keep the status assumed. | Yes - recommended |
| Create another claim | Add an overlapping bounded ledger claim and corresponding inventory work. | |
| Retain lower tier | Keep the current evidence tier if any E2 eligibility condition fails. | |

**Selection mode:** `$gsd-autonomous` selected the recommended option without requesting another user response.
**Notes:** The evidence is conditional on test results. ER-14 still holds the broad claim status and wording; ER-22 remains applicable to any future `supported` status. The PSG output verdict is runner-side, not guest-computed DSV1.

---

## Existing fixture and controls

| Option | Description | Selected |
|--------|-------------|----------|
| Reuse existing fixture and controls | Use `audio_tone_sel0`, the divisor-3 wrong-result control, and existing judge/fault controls through the current gate. | Yes - recommended |
| Add a consistency checker | Add a new checker whose result remains E0. | |
| Add another fixture or case | Add another ROM or runtime case. | |

**Selection mode:** `$gsd-autonomous` selected the recommended option without requesting another user response.
**Notes:** The existing authored fixture is 0BSD and has complete provenance. No new fixture, dependency, checker, or CI job is needed. The prior user response "follow ur recs" selected the Phase 7 claim subset; it did not decide these Phase 8 implementation details.

---

## the agent's Discretion

- Eligibility-record layout, local links, and concise evidence wording.
- Preserve test and fixture behavior; clarify the distinction between manual-derived PCM period verdicts and E0 stream hashes in the phase record.
- Refresh Phase 7 verification if a covered ledger file changes.

## Deferred Ideas

- A formula checker or generated expectation.
- More PSG frequencies, noise, LFO, or additional fixture cases.
- Hardware capture, physical pitch/timing claims, or closing `psg_tick_divisor`.
- New dependencies, CI jobs, or broader system qualification.
