# Phase 8: PSG Diagnostic Eligibility - Pattern Map

**Mapped:** 2026-12-03  
**Files analyzed:** 3  
**Analogs found:** 3 / 3

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `.planning/phases/08-psg-diagnostic-eligibility/08-ELIGIBILITY.md` (new) | utility (evidence record) | transform | `.planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md` | role-match |
| `ledger/entries/LED-AUD-0006.toml` (conditional edit) | model (canonical claim record) | CRUD | `ledger/entries/LED-CPU-0008.toml`; current entry schema | role-match |
| `.planning/phases/07-source-review-and-claim-reconciliation/07-VERIFICATION.md` (conditional fingerprint refresh) | utility (verification report) | transform | same tracked verification artifact | exact |

The Phase 7 fingerprint refresh applies only if the conditional evidence row changes the covered ledger input. No fixture, test case, checker, runner, core source, dependency, CI, or script file is in the change list.

## Pattern Assignments

### `.planning/phases/08-psg-diagnostic-eligibility/08-ELIGIBILITY.md` (utility evidence record, transform)

**Analog:** `.planning/phases/07-source-review-and-claim-reconciliation/07-SOURCE-REVIEW.md`

**Scope and provenance pattern** (lines 3-14):

```markdown
**Reviewer** Codex (`gsd-executor`), 2026-12-03

Scope is `pce-hucard-2btn@r1`. Both scans came from the MiSTer mirror at
`827d45f45799b8ab3a536510847f2108a92e81bd` and matched the lengths and SHA-256
digests in [the manual records](../../../fixtures/lib/TOOLS.md#manuals-cited-never-committed)
before page rendering. Publisher, edition, scan origin, and redistribution
rights are unknown for both copies.
```

For the new record, use the same concise scope statement and link to source/case artifacts. Label manual facts, DuoSpool cadence/model observations, measured runner results, and unresolved hardware questions separately. Keep existing manual provenance unknown; do not add scans or copied manual text.

**Evidence table and boundary pattern** (lines 24-29):

```markdown
## Claim reconciliation

| Ledger claim | Review disposition | Status and remaining limits |
|---|---|---|
| [LED-AUD-0006](../../../ledger/entries/LED-AUD-0006.toml) | ... | **Assumed.** The formulas match the scoped periods with model divisor 6. The noise interval gives counter cadence only. ... The positive-input result gives no zero-input behavior or physical timing. |
```

Use a compact result section that records the hand derivation (`192F` master-clock units/cycle; 256 samples/cycle; 1,024 samples over four cycles at F=256), positive run result, and the divisor-3 exact failure set. Separate model-scoped outcome from manual facts; record the lower-tier gap instead if freshness, independence, or control evidence fails. Do not promote the claim wording or ledger status.

**Imports, auth, validation, and error handling:** Not applicable to this Markdown evidence record.

### `ledger/entries/LED-AUD-0006.toml` (model claim record, CRUD)

**Analog:** `ledger/entries/LED-AUD-0006.toml` for its existing schema; `ledger/entries/LED-CPU-0008.toml` for a concrete E2 evidence string. Both analogs are git-tracked.

**Existing status and evidence fields** (`LED-AUD-0006.toml`, lines 11-19):

```toml
statement = "At psg_tick_divisor = 6, DuoSpool models these periods in OSC1 ticks: 6F per ordinary wave word and 192F per 32-word cycle (F 1-4095), 384NFc per noise counter clock on selects 4 and 5 (NFc 1-31), and 6 x F2 x FLF per select-1 word when its LFO waveform is advancing (F2 1-4095, FLF 1-255, LF CTL 1-3). Modelling assumption."
status = "assumed"
evidence = []
pinning_test = "TEST:audio_tone_sel0"
updated = "2026-12-03"
assumption = "ER-14 holds the status and the r1 divisor remains open. In the active LFO model, select 1 (manual channel 2) modulates select 0. The period covers the running waveform with TRG = 0. The model holds select 1 while TRG = 1 (LED-AUD-0011), outside this period calculation."
```

**E2 row format** (`LED-CPU-0008.toml`, line 14):

```toml
"E2|tests/conformance/cases/cpu_blk.toml: checks 51 to 54, split 14 and 3, read at 4, write at 6"
```

Only after the fresh positive run and wrong-divisor control pass, append one bounded E2 row that links `08-ELIGIBILITY.md` and names select 0, F=256, divisor 6, the raw-output judge, and the four-cycle interval. Preserve `status = "assumed"`, statement wording, open divisor, existing `pinning_test`, and withheld limits. If any gate fails, leave evidence unchanged and put the reason in the eligibility record.

**Imports, auth, validation, and error handling:** Not applicable to a TOML ledger record. Preserve the established key names, string encoding, and one-line evidence-list style.

### `.planning/phases/07-source-review-and-claim-reconciliation/07-VERIFICATION.md` (verification report, transform)

**Analog:** The same tracked Phase 7 verification report, which already lists `ledger/entries/LED-AUD-0006.toml` among its covered inputs.

**Fingerprint metadata pattern** (lines 25-26, 34-35):

```yaml
covered_digest: "v4:sha256:960f1b7362903a739ade8366213b863c6162790cb71bafc27943c4074e9fe60e"
behavior_unverified: 0
```

```markdown
**Verified:** 2026-12-03T22:52:31Z
**Status:** passed
```

If the ledger row changes, refresh Phase 7's verification through the GSD verification workflow so the covered-input fingerprint and report state reflect the changed input. Do not hand-edit the digest or imply that this phase's runtime check re-ran Phase 7's source-page review.

**Imports, auth, validation, and error handling:** Not applicable to this verification artifact.

## Shared Patterns

### Keep evidence layers distinct

The pinned manual supplies the equation and CLKP=OSC1/3 fact; `src/core/constants.def` supplies DuoSpool's 192-master-clock DSPA cadence; the runner compares raw PCM crossings to the handwritten fixture literal. DSPE may select a PCM window only. Do not use emulator output, trace values, hashes, or `scripts/lib/aexp-rules.awk` as the expected-period oracle.

### Preserve the guest/runner verdict boundary

`fixtures/manifest/psg_tone.toml`'s `guest-computed` source describes the fixture's DSV1 checks. The raw PCM period verdict is runner-side. Keep both descriptions unchanged and explain their separate layers in `08-ELIGIBILITY.md`.

### Bound the evidence and preserve status holds

The evidence row covers only the named model condition: select 0, F=256, divisor 6, raw-output judge, four-cycle rising-crossing interval. A passing control must fail exactly `period_L` and `period_R`, with unrelated groups passing. Leave `LED-AUD-0006` assumed and `psg_tick_divisor` open; no result here establishes physical pitch, hardware timing, broad PSG-period support, or qualification.

## No Analog Found

None. The new artifact is documentation-only, and the ledger and verification targets have tracked in-repository schema examples.

## Metadata

**Analog search scope:** `.planning/phases/07-source-review-and-claim-reconciliation/`, `ledger/entries/`  
**Files scanned:** 4 primary analogs (source review, Phase 7 verification, LED-AUD-0006, LED-CPU-0008)  
**Pattern extraction date:** 2026-12-03

The reusable fixture, AEXP literal, positive/control cases, conformance judge, PSG core, cadence constant, and arithmetic lint were reviewed as unchanged references. They are not target files for this phase under the locked scope.
