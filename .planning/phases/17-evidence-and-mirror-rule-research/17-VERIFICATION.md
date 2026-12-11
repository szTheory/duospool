---
phase: 17-evidence-and-mirror-rule-research
verified: 2026-12-11T05:28:40Z
status: passed
score: 5/5 must-haves verified
covered_files: [".planning/phases/17-evidence-and-mirror-rule-research/17-01-PLAN.md", ".planning/phases/17-evidence-and-mirror-rule-research/17-01-SUMMARY.md", "docs/claim-inventory/pce-hucard-2btn-r1.md", "ledger/REQUIRED", "ledger/entries/LED-LOAD-0004.toml", "ledger/entries/LED-LOAD-0006.toml", "ledger/entries/LED-LOAD-0007.toml", "scripts/conformance-run", "tests/conformance/cases/ref_size_128k.toml", "tests/conformance/cases/ref_size_512k.toml", "tests/conformance/cases/ref_size_768k.toml", "tests/conformance/mirror-oracle.awk"]
covered_digest: "v4:sha256:2343fbb59a28c0324b742c617b818ae0266ca0fd52908bb72d66dac28f03aa3a"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 17: Evidence and Mirror-Rule Research Verification Report

**Phase Goal:** Primary-source research establishes the 128 KiB and 512 KiB plain-mapper mirror rules and records them as ledger entries, so implementation follows recorded evidence instead of assumed arithmetic.
**Verified:** 2026-12-11T05:28:40Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | --- | --- | --- |
| 1 | The 128 KiB rule is recorded as `LED-LOAD-0006` and the 512 KiB rule as `LED-LOAD-0007`, each `assumed` with empty `evidence` (E0), cited sources, a recorded disagreement (none for 128K; three-emulator partial mirror for 512K), and `pinning_test = "PENDING:19"`. | ✓ VERIFIED | Both files read: `status = "assumed"`, `evidence = []`, `pinning_test = "PENDING:19"`, `revisit_phase = 19`, `origin = "v1.6 EVID-01"`. `LED-LOAD-0006` sources include `FACT|H8-7`, `REPORT|na6ko`, `REPORT|pcetech.txt`, `CODE|MAME/Beetle/Geargrafx`; disagreement records "none recorded". `LED-LOAD-0007` sources include `CODE|MAME`, `REPORT|na6ko`, `REPORT|skaman ROM reader`, `CODE|Beetle PCE/Geargrafx/Mesen2`; disagreement records the full-mirror vs partial-mirror split. `sh scripts/check --stage ledger-entries` → PASS. |
| 2 | The open `LED-LOAD-0004` no longer refuses 512 KiB, is narrowed to 768 KiB/192 KiB, `pinning_test = "TEST:ref_size_768k"`, and the case pins it back. | ✓ VERIFIED | `LED-LOAD-0004.toml` stays `status = "open"`, `origin = "02-CONTEXT D-44"`, `pinning_test = "TEST:ref_size_768k"`; statement names both `LED-LOAD-0006` and `LED-LOAD-0007` and refuses only 768/192 as `load.size_unsupported`; the old 512K refusal sentence is absent (grep count 0). `ref_size_768k.toml` has `pins = ["LED-LOAD-0004"]`; `ref_size_512k.toml` has `pins = []`. `sh scripts/check --stage inventory` → PASS (both pin directions resolve). |
| 3 | The independent oracle refuses to judge when either new clause is reworded or removed, and computes the rules with its own modulo arithmetic: 128 KiB `b mod 16`, 512 KiB `b mod 64`. | ✓ VERIFIED | `mirror()` returns `b % 16` for `sz == 128` and `b % 64` for `sz == 512`; `BEGIN` guards `LED-LOAD-0006`/`LED-LOAD-0007` literally. Live drift control (copy of `LED-LOAD-0006.toml` with clause changed to `b mod 8`) exited 1 with `ORACLE_RULE_TEXT_DRIFT file=... clause=128K file bank = b mod 16`. Oracle printed 128 rows for `size=128` (including `128 16 0 11 5`, `128 127 15 54 90`) and 128 rows for `size=512` (including `512 64 0 11 5`, `512 127 63 38 106`). |
| 4 | The conformance harness runs the oracle for five sizes and requires exactly 640 rows (128 banks × 5 sizes). | ✓ VERIFIED | `scripts/conformance-run` has `for ks in 128 256 384 512 1024` and asserts `!= 640` → `HARNESS_ERROR ... exactly 640 rows (128 banks for each of 5 sizes)`. `sh scripts/check --stage conformance` → `CHECK conformance PASS`, which only prints on the 640-row assertion and all required cases passing. |
| 5 | The claim inventory is the exact projection of the ledger (77 total; supported 15; assumed 57; open 3; deferred 2; refuted 0; withdrawn 0), the README supported list is unchanged at the same 15 ids, and `sh scripts/check` is green. | ✓ VERIFIED | Inventory header line exact (grep `-x` match). `sh scripts/profile-inventory --check` → `STATUS profile inventory ok`. `sh scripts/ledger-check ...` → `STATUS open=3 assumed=57 supported=15 refuted=0 deferred=2 withdrawn=0`. README supported list unchanged (README not in the phase diff) and lists 15 ids. Full gate `sh scripts/check` → `CHECK RESULT PASS`, exit 0, 0 FAIL/ERROR, 0 SKIP. |

**Score:** 5/5 truths verified (0 present, behavior-unverified)

### Deferred Items

None. All Phase 17 success criteria are satisfied by this phase. Items for Phase 18 (size-class implementation) and Phase 19 (fixtures, banksig cases, `PENDING:19` → `TEST:` pin flip) are explicitly out of scope by design and are not gaps.

### Advisory (New Scope, Unevidenced)

None — not a re-verification pass.

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `ledger/entries/LED-LOAD-0006.toml` | 128K rule, assumed/E0, PENDING:19 | ✓ VERIFIED | Exists, 16 lines, ASCII, all lines ≤ 400 chars, clause `128K file bank = b mod 16.` present. |
| `ledger/entries/LED-LOAD-0007.toml` | 512K rule, assumed/E0, PENDING:19, disagreement | ✓ VERIFIED | Exists, ASCII, clause `512K file bank = b mod 64.`, disagreement names MAME/na6ko/pcetech vs Beetle/Geargrafx/Mesen2. |
| `ledger/entries/LED-LOAD-0004.toml` | Narrowed open conflict, pin to ref_size_768k | ✓ VERIFIED | `status = "open"`, narrowed to 768/192, names 0006 and 0007, old 512K refusal removed. |
| `ledger/REQUIRED` | Both new rows after LED-LOAD-0005 | ✓ VERIFIED | `LED-LOAD-0006 v1.6 EVID-01` and `LED-LOAD-0007 v1.6 EVID-01` present in sorted position; ledger-check PASS. |
| `tests/conformance/mirror-oracle.awk` | Guards both clauses, b%16/b%64, five sizes | ✓ VERIFIED | Two guards in BEGIN; mirror arithmetic independent; size check 128/256/384/512/1024; header comment updated. |
| `scripts/conformance-run` | Five-size loop and 640-row assertion | ✓ VERIFIED | Loop `128 256 384 512 1024`; 640 assertion; header comment "640 rows". |
| `tests/conformance/cases/ref_size_512k.toml` | pins = [], meaning points at LED-LOAD-0007 | ✓ VERIFIED | Exact meaning text; `pins = []`. |
| `tests/conformance/cases/ref_size_768k.toml` | pins = ["LED-LOAD-0004"], exact meaning | ✓ VERIFIED | `pins = ["LED-LOAD-0004"]`; exact meaning text. |
| `tests/conformance/cases/ref_size_128k.toml` | pins = [], meaning points at LED-LOAD-0006 | ✓ VERIFIED | `pins = []`; exact meaning text. |
| `docs/claim-inventory/pce-hucard-2btn-r1.md` | Regenerated projection 77/15/57/3/2/0/0 | ✓ VERIFIED | Exact `Counts:` line; `profile-inventory --check` clean (byte-for-byte projection). |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `LED-LOAD-0006.toml` statement | `mirror-oracle.awk` guard | Literal `128K file bank = b mod 16` + `.` terminator | ✓ WIRED | Drift control exits 1 with `ORACLE_RULE_TEXT_DRIFT` naming the clause. |
| `LED-LOAD-0007.toml` statement | `mirror-oracle.awk` guard | Literal `512K file bank = b mod 64` + `.` terminator | ✓ WIRED | Guard present; oracle arithmetic `b % 64` is independent of the clause. |
| `mirror-oracle.awk` size set | `scripts/conformance-run` | Five sizes → 640 rows | ✓ WIRED | Both updated together; conformance stage PASS proves the assertion. |
| `LED-LOAD-0004.toml` pin | `ref_size_768k.toml` pins | `TEST:ref_size_768k` ↔ `pins = ["LED-LOAD-0004"]` | ✓ WIRED | `sh scripts/check --stage inventory` PASS (both directions, `INV_PIN_BACKLINK`/`INV_PIN_UNRESOLVED` absent). |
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
| Full gate | `sh scripts/check` | `CHECK RESULT PASS`, exit 0, 0 FAIL/ERROR, 0 SKIP | ✓ PASS |

### Probe Execution

N/A — no probes declared in the plan, and this is not a migration/tooling phase requiring `scripts/*/tests/probe-*.sh`.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
| --------- | ---------- | ------ | ------- | -------- | --------------- | ------- |
| `tests/conformance/mirror-oracle.awk` | EVID-01 | Yes | 0 | No (own `%` arithmetic, no shared table/code) | Value | PASS |
| `scripts/ledger-check` / `profile-inventory` / `inventory-check` / `docs-check` | EVID-01, EVID-02 | Yes | 0 | No | Value/Behavioral | PASS |

**Disabled tests on requirements:** 0. **Circular patterns:** 0. **Insufficient assertions:** 0. The drift control is a live negative control (proved red), not a skipped or circular test.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| EVID-01 | 17-01-PLAN.md | Ledger entries record the 128 KiB and 512 KiB mirror rules with their evidence tier, source, and pins. | ✓ SATISFIED | `LED-LOAD-0006`/`LED-LOAD-0007` assumed/E0 with sources, disagreement, `PENDING:19` pins; `REQUIRED` rows; oracle guards; `ledger-entries` and `conformance` PASS. |
| EVID-02 | 17-01-PLAN.md | The claim inventory and profile records stay accurate; no unqualified compatibility claim is added. | ✓ SATISFIED | Inventory 77/15/57/3/2/0/0 exact projection; README supported list unchanged at 15; no new `supported` entry; `docs-claims`, `inventory`, `profile-inventory` PASS. |

No orphaned requirements: REQUIREMENTS.md maps only EVID-01 and EVID-02 to Phase 17, and both are declared in the plan's `requirements` field.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None | — | No `TBD`/`FIXME`/`XXX`, no `TODO`/`HACK`/placeholder, no empty-implementation or hardcoded-empty stub in any changed file. |

### Decision Coverage

Not evaluated — the phase directory has no `*-CONTEXT.md`, so the decision-coverage gate skips cleanly.

### Human Verification Required

N/A — Infrastructure/evidence phase with no user-facing elements. Every phase behavior (ledger schema, oracle guard and arithmetic, five-size conformance rows, inventory projection, docs claims, full gate) was exercised by a real command during this verification; no truth remains ⚠️ PRESENT_BEHAVIOR_UNVERIFIED.

### Gaps Summary

None. All five plan must-haves and all four ROADMAP Phase 17 success criteria are achieved in the codebase. The two mirror rules are recorded as `assumed`/E0 entries with sources, disagreements, and `PENDING:19` pins; the open conflict is narrowed to 768K/192K; the independent oracle guards both clauses and computes `b % 16`/`b % 64` (drift control proved red); the harness runs five sizes and asserts 640 rows; the claim inventory is the exact ledger projection at 77/15/57/3/2/0/0; the README supported list is unchanged at 15; and the full gate ends `CHECK RESULT PASS` with no core, fixture, host, workflow, synth, or banksig change. Every result remains E0 repeatability/integration evidence; no accuracy or compatibility claim was added.

---

_Verified: 2026-12-11T05:28:40Z_
_Verifier: Claude (gsd-verifier)_
