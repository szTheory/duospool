---
phase: 17-evidence-and-mirror-rule-research
verified: 2026-12-11T12:41:10Z
status: passed
score: 5/5 must-haves verified
covered_files: [".planning/phases/17-evidence-and-mirror-rule-research/17-01-PLAN.md", ".planning/phases/17-evidence-and-mirror-rule-research/17-01-SUMMARY.md", "docs/claim-inventory/pce-hucard-2btn-r1.md", "ledger/REQUIRED", "ledger/entries/LED-LOAD-0004.toml", "ledger/entries/LED-LOAD-0006.toml", "ledger/entries/LED-LOAD-0007.toml", "scripts/conformance-run", "tests/conformance/cases/accept_128k_banksig.toml", "tests/conformance/cases/accept_512k_banksig.toml", "tests/conformance/cases/ref_size_128k.toml", "tests/conformance/cases/ref_size_512k.toml", "tests/conformance/cases/ref_size_768k.toml", "tests/conformance/mirror-oracle.awk"]
covered_digest: "v4:sha256:8510d403b54fd580cfcf2d3300031330f1fd7ef10d0ae252a4bec274a654ce1e"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 5/5
  gaps_closed: []
  gaps_remaining: []
  regressions: []
advisory:
  - finding: "WR-01: evidence-provenance inconsistencies in the 128K/512K ledger entries (na6ko scope '(2/4 Mbit)' excludes 1 Mbit; pcetech cited in the 512K disagreement but absent from sources; H8-1 cited in the assumption but absent from sources)"
    category: other
    reason: "Recorded in 17-REVIEW.md; the entries still cite sources and record the rule, so no must-have fails. No failing test demonstrates an unmet goal. Resolve by correcting the annotations and re-rendering the inventory."
    evidence_status: "none provided"
  - finding: "IN-01..IN-05: flatten_cases END-sentinel, oracle guard not covering its own arithmetic, hardcoded build/gate artifact paths, 192K clause without a pin backlink, open LED-LOAD-0004 without revisit_phase"
    category: architectural
    reason: "Info-level quality/robustness observations recorded in 17-REVIEW.md with open disposition; none is tied to a must-have or backed by a failing test."
    evidence_status: "none provided"
---

# Phase 17: Evidence and Mirror-Rule Research Verification Report

**Phase Goal:** Primary-source research establishes the 128 KiB and 512 KiB plain-mapper mirror rules and records them as ledger entries, so implementation follows recorded evidence instead of assumed arithmetic.
**Verified:** 2026-12-11T12:41:10Z
**Status:** passed
**Re-verification:** Yes — re-verified against HEAD after Phase 19 flipped the `PENDING:19` pins to `TEST:accept_*_banksig` and regenerated the claim inventory (the prior report's covered-file digest was stale).

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | --- | --- | --- |
| 1 | The 128 KiB rule is recorded as `LED-LOAD-0006` and the 512 KiB rule as `LED-LOAD-0007`, each `assumed` with empty `evidence` (E0), cited sources, a recorded disagreement (none for 128K; three-emulator partial mirror for 512K), and a recorded pin. | ✓ VERIFIED | Both files read: `status = "assumed"`, `evidence = []`, `revisit_phase = 19`, `origin = "v1.6 EVID-01"`. `LED-LOAD-0006` sources include `FACT|H8-7`, `REPORT|na6ko`, `REPORT|pcetech.txt`, `CODE|MAME/Beetle/Geargrafx`; disagreement "none recorded". `LED-LOAD-0007` sources include `CODE|MAME`, `REPORT|na6ko`, `REPORT|skaman ROM reader`, `CODE|Beetle PCE/Geargrafx/Mesen2`; disagreement records the full-mirror vs partial-mirror split. Pins now read `TEST:accept_128k_banksig` / `TEST:accept_512k_banksig` (Phase 19 flipped the planned `PENDING:19`), and both cases pin the entries back — a stronger resolution than the plan's `PENDING:19`. `sh scripts/check --stage ledger-entries` → PASS. |
| 2 | The open `LED-LOAD-0004` no longer refuses 512 KiB, is narrowed to 768 KiB/192 KiB, `pinning_test = "TEST:ref_size_768k"`, and that case pins it back. | ✓ VERIFIED | `LED-LOAD-0004.toml` stays `status = "open"`, `origin = "02-CONTEXT D-44"`, `pinning_test = "TEST:ref_size_768k"`; statement names both `LED-LOAD-0006` and `LED-LOAD-0007` and refuses only 768/192 as `load.size_unsupported`; the old 512K refusal sentence is absent (grep count 0). `ref_size_768k.toml` has `pins = ["LED-LOAD-0004"]`. `sh scripts/check --stage inventory` → PASS (both pin directions resolve). |
| 3 | The independent oracle refuses to judge when either new clause is reworded or removed, and computes the rules with its own modulo arithmetic: 128 KiB `b mod 16`, 512 KiB `b mod 64`. | ✓ VERIFIED | `mirror()` returns `b % 16` for `sz == 128` and `b % 64` for `sz == 512`; `BEGIN` guards `LED-LOAD-0006`/`LED-LOAD-0007` literally. Live drift control (copy of `LED-LOAD-0006.toml` with clause changed to `b mod 8`) exited 1 with `ORACLE_RULE_TEXT_DRIFT file=... clause=128K file bank = b mod 16`. Oracle printed 128 rows for `size=128` (including `128 16 0 11 5`, `128 127 15 54 90`) and 128 rows for `size=512` (including `512 64 0 11 5`, `512 127 63 38 106`); `size=200` → `ORACLE_BAD_SIZE 200`, exit 2. |
| 4 | The conformance harness runs the oracle for five sizes and requires exactly 640 rows (128 banks × 5 sizes), so the two new sizes cannot be added to the ledger without the harness rows. | ✓ VERIFIED | `scripts/conformance-run` has `for ks in 128 256 384 512 1024` and asserts `!= 640` → `HARNESS_ERROR the oracle did not give exactly 640 rows (128 banks for each of 5 sizes)`. `sh scripts/check --stage conformance` → `CHECK conformance PASS`, which only prints on the 640-row assertion and all required cases passing. |
| 5 | The claim inventory is the exact projection of the ledger (77 total; supported 15; assumed 57; open 3; deferred 2; refuted 0; withdrawn 0), the README supported list is unchanged at the same 15 ids, and `sh scripts/check` is green. | ✓ VERIFIED | Inventory header line exact (grep `-x` match). `sh scripts/profile-inventory --check` → `STATUS profile inventory ok`. `sh scripts/ledger-check --required ledger/REQUIRED ledger/entries` → `STATUS open=3 assumed=57 supported=15 refuted=0 deferred=2 withdrawn=0`. README supported list lists exactly 15 unique ids. Full gate `sh scripts/check` → exit 0, `CHECK RESULT PASS`, 75/75 stages PASS, 0 FAIL/ERROR/SKIP. |

**Score:** 5/5 truths verified (0 present, behavior-unverified)

### Deferred Items

None. All Phase 17 success criteria are satisfied. The size-class implementation (Phase 18) and the fixtures/banksig cases/`PENDING:19`→`TEST:` flip (Phase 19) are downstream work that has since landed; they are not Phase 17 gaps.

### Advisory (New Scope, Unevidenced)

The Phase 17 code review (`17-REVIEW.md`, dispositions `open` in `17-REVIEW-DISPOSITION.md`) records one warning and five info findings. None is a verification blocker: no must-have fails, and no failing test or reproducible command demonstrates an unmet goal. They are reported here, not blocking.

| # | Finding | Category | Why Advisory |
| --- | --- | --- | --- |
| 1 | WR-01: evidence-provenance inconsistencies in the 128K/512K entries (na6ko scope "(2/4 Mbit)" excludes 1 Mbit; pcetech cited in the 512K disagreement but not in `sources`; H8-1 cited in the assumption but not in `sources`) | other | Entries still cite sources and record the rule; no must-have fails; no deterministic failing evidence. |
| 2 | IN-01: `flatten_cases` does not check the END sentinel its comment promises | other | Defensive observation; the runner already fails closed on a missing END. |
| 3 | IN-02: the oracle's rule-text guard does not cover its own arithmetic or size list | architectural | The truth requires text-drift refusal (met); arithmetic drift is caught downstream by the banksig case. |
| 4 | IN-03: artifact checks hardcode `build/gate` while the runner is per-`--preset` | architectural | Currently consistent; future-robustness observation. |
| 5 | IN-04: `LED-LOAD-0004`'s 192K clause has no pin backlink (`pinning_test` is singular) | other | Schema limitation; the plan's required 768K pin resolves both ways. |
| 6 | IN-05: open `LED-LOAD-0004` has no `revisit_phase` | other | Schema-valid for `open`; not required by any Phase 17 must-have. |

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `ledger/entries/LED-LOAD-0006.toml` | 128K rule, assumed/E0, recorded pin | ✓ VERIFIED | 16 lines, ASCII, all lines ≤ 400 chars, clause `128K file bank = b mod 16.` present, `pinning_test = "TEST:accept_128k_banksig"`. |
| `ledger/entries/LED-LOAD-0007.toml` | 512K rule, assumed/E0, disagreement, recorded pin | ✓ VERIFIED | 16 lines, ASCII, clause `512K file bank = b mod 64.`, disagreement names MAME/na6ko/pcetech vs Beetle/Geargrafx/Mesen2, `pinning_test = "TEST:accept_512k_banksig"`. |
| `ledger/entries/LED-LOAD-0004.toml` | Narrowed open conflict, pin to ref_size_768k | ✓ VERIFIED | 14 lines, `status = "open"`, narrowed to 768/192, names 0006 and 0007, old 512K refusal removed. |
| `ledger/REQUIRED` | Both new rows after LED-LOAD-0005 | ✓ VERIFIED | `LED-LOAD-0006 v1.6 EVID-01` and `LED-LOAD-0007 v1.6 EVID-01` at lines 53-54, sorted; ledger-check PASS. |
| `tests/conformance/mirror-oracle.awk` | Guards both clauses, b%16/b%64, five sizes | ✓ VERIFIED | 71 lines; two guards in BEGIN; independent modulo arithmetic; size check 128/256/384/512/1024; header comment updated. |
| `scripts/conformance-run` | Five-size loop and 640-row assertion | ✓ VERIFIED | 1120 lines; loop `128 256 384 512 1024`; 640 assertion; header comment "640 rows". |
| `tests/conformance/cases/ref_size_512k.toml` | pins = [], references LED-LOAD-0007 | ✓ VERIFIED | `pins = []`; now an `accept` row (Phase 18) referencing LED-LOAD-0007. |
| `tests/conformance/cases/ref_size_768k.toml` | pins = ["LED-LOAD-0004"] | ✓ VERIFIED | `pins = ["LED-LOAD-0004"]`; refusal row. |
| `tests/conformance/cases/ref_size_128k.toml` | pins = [], references LED-LOAD-0006 | ✓ VERIFIED | `pins = []`; now an `accept` row (Phase 18) referencing LED-LOAD-0006. |
| `docs/claim-inventory/pce-hucard-2btn-r1.md` | Regenerated projection 77/15/57/3/2/0/0 | ✓ VERIFIED | Exact `Counts:` line; `profile-inventory --check` clean (byte-for-byte projection); pins render `TEST:accept_128k_banksig` / `TEST:accept_512k_banksig`. |
| `tests/conformance/cases/accept_128k_banksig.toml` | Pin backlink to LED-LOAD-0006 (added Phase 19) | ✓ VERIFIED | `pins = ["LED-LOAD-0006"]`; inventory stage resolves both directions. |
| `tests/conformance/cases/accept_512k_banksig.toml` | Pin backlink to LED-LOAD-0007 (added Phase 19) | ✓ VERIFIED | `pins = ["LED-LOAD-0007"]`; inventory stage resolves both directions. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `LED-LOAD-0006.toml` statement | `mirror-oracle.awk` guard | Literal `128K file bank = b mod 16` + `.` terminator | ✓ WIRED | Drift control exits 1 with `ORACLE_RULE_TEXT_DRIFT` naming the clause. |
| `LED-LOAD-0007.toml` statement | `mirror-oracle.awk` guard | Literal `512K file bank = b mod 64` + `.` terminator | ✓ WIRED | Guard present; oracle arithmetic `b % 64` is independent of the clause. |
| `mirror-oracle.awk` size set | `scripts/conformance-run` | Five sizes → 640 rows | ✓ WIRED | Both updated together; conformance stage PASS proves the assertion. |
| `LED-LOAD-0004.toml` pin | `ref_size_768k.toml` pins | `TEST:ref_size_768k` ↔ `pins = ["LED-LOAD-0004"]` | ✓ WIRED | `sh scripts/check --stage inventory` PASS (both directions, `INV_PIN_BACKLINK`/`INV_PIN_UNRESOLVED` absent). |
| `LED-LOAD-0006.toml` pin | `accept_128k_banksig.toml` pins | `TEST:accept_128k_banksig` ↔ `pins = ["LED-LOAD-0006"]` | ✓ WIRED | Inventory stage PASS; pin resolves both ways. |
| `LED-LOAD-0007.toml` pin | `accept_512k_banksig.toml` pins | `TEST:accept_512k_banksig` ↔ `pins = ["LED-LOAD-0007"]` | ✓ WIRED | Inventory stage PASS; pin resolves both ways. |
| Ledger entries | `docs/claim-inventory/pce-hucard-2btn-r1.md` | `profile-inventory --render` / `--check` | ✓ WIRED | `STATUS profile inventory ok`; projection is byte-for-byte the ledger. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `mirror-oracle.awk` → `build/gate/oracle.tsv` | per-bank file bank + tag bytes | Ledger clauses + oracle's own `%` arithmetic | Yes — 640 rows (128 banks × 5 sizes) | ✓ FLOWING |
| `docs/claim-inventory/pce-hucard-2btn-r1.md` | claim counts and rows | `ledger/entries/*.toml` via `profile-inventory` | Yes — 77/15/57/3/2/0/0 matches `ledger-check` | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| 128K oracle rows and named banks | `awk -v size=128 -f tests/conformance/mirror-oracle.awk` | 128 rows; `128 16 0 11 5`, `128 127 15 54 90` | ✓ PASS |
| 512K oracle rows and named banks | `awk -v size=512 -f tests/conformance/mirror-oracle.awk` | 128 rows; `512 64 0 11 5`, `512 127 63 38 106` | ✓ PASS |
| Bad-size refusal | `awk -v size=200 -f tests/conformance/mirror-oracle.awk` | `ORACLE_BAD_SIZE 200`, exit 2 | ✓ PASS |
| Drift refusal (negative control) | mutated `LED-LOAD-0006` copy with `b mod 8` | exit 1, `ORACLE_RULE_TEXT_DRIFT ... clause=128K file bank = b mod 16` | ✓ PASS |
| Conformance stage (640 rows) | `sh scripts/check --stage conformance` | `CHECK conformance PASS` | ✓ PASS |
| Ledger / inventory / profile / docs stages | `sh scripts/check --stage {ledger-entries,inventory,profile-inventory,docs-claims}` | each `CHECK ... PASS` | ✓ PASS |
| Full gate | `sh scripts/check` | `CHECK RESULT PASS`, exit 0, 75/75 stages PASS, 0 FAIL/ERROR/SKIP | ✓ PASS |

### Probe Execution

N/A — no probes declared in the plan, and this is not a migration/tooling phase requiring `scripts/*/tests/probe-*.sh`.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
| --------- | ---------- | ------ | ------- | -------- | --------------- | ------- |
| `tests/conformance/mirror-oracle.awk` | EVID-01 | Yes | 0 | No (own `%` arithmetic, no shared table/code) | Value | PASS |
| `scripts/ledger-check` / `profile-inventory` / `inventory-check` / `docs-check` | EVID-01, EVID-02 | Yes | 0 | No | Value/Behavioral | PASS |
| `tests/conformance/cases/accept_{128k,512k}_banksig.toml` | EVID-01 | Yes | 0 | No (compares core vs independent oracle) | Behavioral | PASS |

**Disabled tests on requirements:** 0. **Circular patterns:** 0. **Insufficient assertions:** 0. The drift control is a live negative control (proved red), not a skipped or circular test.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| EVID-01 | 17-01-PLAN.md | Ledger entries record the 128 KiB and 512 KiB mirror rules with their evidence tier, source, and pins. | ✓ SATISFIED | `LED-LOAD-0006`/`LED-LOAD-0007` assumed/E0 with sources, disagreement, and `TEST:accept_*_banksig` pins; `REQUIRED` rows; oracle guards; `ledger-entries` and `conformance` PASS. |
| EVID-02 | 17-01-PLAN.md | The claim inventory and profile records stay accurate; no unqualified compatibility claim is added. | ✓ SATISFIED | Inventory 77/15/57/3/2/0/0 exact projection; README supported list 15 ids; no new `supported` entry; `docs-claims`, `inventory`, `profile-inventory` PASS. |

No orphaned requirements: REQUIREMENTS.md maps only EVID-01 and EVID-02 to Phase 17, and both are declared in the plan's `requirements` field.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None | — | No `TBD`/`FIXME`/`XXX`, no `TODO`/`HACK`/placeholder, no empty-implementation or hardcoded-empty stub in any changed file. |

### Decision Coverage

Not evaluated — the phase directory has no `*-CONTEXT.md`, so the decision-coverage gate skips cleanly.

### Human Verification Required

N/A — infrastructure/evidence phase with no user-facing elements. Every phase behavior (ledger schema, oracle guard and arithmetic, five-size conformance rows, inventory projection, docs claims, full gate) was exercised by a real command during this verification; no truth remains ⚠️ PRESENT_BEHAVIOR_UNVERIFIED.

### Gaps Summary

None. All five plan must-haves and all four ROADMAP Phase 17 success criteria are achieved in the current tree at HEAD. The two mirror rules are recorded as `assumed`/E0 entries with sources, disagreements, and pins; the open conflict is narrowed to 768K/192K; the independent oracle guards both clauses and computes `b % 16`/`b % 64` (drift control proved red); the harness runs five sizes and asserts 640 rows; the claim inventory is the exact ledger projection at 77/15/57/3/2/0/0; the README supported list is 15; and the full gate ends `CHECK RESULT PASS` with 75/75 stages green. The Phase 19 pin flip from `PENDING:19` to `TEST:accept_*_banksig` makes the roadmap's "pins" criterion hold more strongly than the original plan wording: both pins now resolve in both directions. Every result remains E0 repeatability/integration evidence; no accuracy or compatibility claim was added. The code review's warning and info findings are recorded as advisory (see above); none blocks the phase goal.

---

_Verified: 2026-12-11T12:41:10Z_
_Verifier: Claude (gsd-verifier)_
