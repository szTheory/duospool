---
status: owner-recorded
owner-statement: In the v1.8 milestone-start session, 2026-12-14, the question "Which console should DuoSpool emulate by default?" was answered "TurboGrafx-16 (Recommended)"
owner-date: 2026-12-14
research-ref: ledger entries LED-IO-0007 and LED-IO-0001
reopen-if: a hardware measurement or a vendor document settles bit 6, or the owner wants a different default
---

# 0011: Default console

## Context and gate

The profile `pce-hucard-2btn` allows either value of bit 6 of an input-port read ($1000) per run. Hosts that bind the value without being told which console was meant need a default, and the owner has chosen it. The value itself is a modelling assumption recorded in LED-IO-0007 (TurboGrafx-16, 0) and LED-IO-0001 (PC Engine, 1, and bit 7); both stay `assumed` with E0 evidence.

## Options considered

| Option | Reading | Evidence label |
|--------|---------|----------------|
| A. TurboGrafx-16 default | Bit 6 reads 0 unless a host or user chooses PC Engine | Owner decision, recorded in the owner statement |
| B. PC Engine default | Bit 6 reads 1 unless a host or user chooses TurboGrafx-16 | Not selected |
| C. No default, or detection from the image | Host must choose, or the core guesses | Not selected |

## Decision

The owner selected option A (see `owner-statement`).

- The default console is TurboGrafx-16.
- The libretro core offers a Console option with TurboGrafx-16 (the default) and PC Engine; the choice applies after a restart.
- The libretro core, the LibFuturo adapter and the macOS host default to TurboGrafx-16.
- The runner, the conformance harness and the canonical gate bindings stay explicit per run and do not follow the default.
- The macOS default is a source constant checked by a source guard; that guard is not a macOS runtime proof.

## Consequences and what is not decided here

- This record does not claim accuracy, compatibility, that hardware reads 0 for bit 6, anything about bit 7, any byte-order conversion or detection of bit-reversed dumps, any region, SuperGrafx or CD-ROM behaviour, a macOS runtime proof, or any r2 profile.
- The evidence for the value is a re-read on 2026-12-15 of a hardware-test report (REPORT class, with an accuracy disclaimer). No NEC or Hudson document exists or was found, so the requirement for a primary source is met only in that sense and the owner can review it. LED-IO-0007 stays `assumed` at E0.
- The macOS product-lane readiness pad value (BF) is derived from the ledger statement and was not observed on macOS. The proof lane keeps FF and its stated expectation, so the proof stays valid. The value is an open owner observation for the Phase 30 retest.
- A change of default needs a new owner decision.
