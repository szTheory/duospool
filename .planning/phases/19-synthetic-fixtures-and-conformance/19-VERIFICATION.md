---
phase: 19-synthetic-fixtures-and-conformance
verified: 2026-12-11T08:05:31Z
status: passed
score: 6/6 must-haves verified
covered_files:
  - .planning/phases/19-synthetic-fixtures-and-conformance/19-01-PLAN.md
  - .planning/phases/19-synthetic-fixtures-and-conformance/19-01-SUMMARY.md
  - docs/claim-inventory/pce-hucard-2btn-r1.md
  - fixtures/manifest/plain_128k.toml
  - fixtures/manifest/plain_512k.toml
  - ledger/entries/LED-LOAD-0006.toml
  - ledger/entries/LED-LOAD-0007.toml
  - tests/conformance/REQUIRED
  - tests/conformance/cases/accept_128k_banksig.toml
  - tests/conformance/cases/accept_512k_banksig.toml
  - tests/conformance/cases/accept_unmapped_banks.toml
  - tests/conformance/cases/ref_size_192k.toml
  - tests/conformance/cases/ref_size_768k.toml
  - tests/conformance/cases/ref_size_8192.toml
  - tests/conformance/mapkinds.c
  - tests/conformance/runner.c
  - tests/conformance/synth.c
  - tests/controls/bank-off-by-one-128k/EXPECT
  - tests/controls/bank-off-by-one-128k/RULE
  - tests/controls/size-class-off-by-one/EXPECT
  - tests/controls/size-class-off-by-one/RULE
  - tests/controls/wrong-mirror-128k/EXPECT
  - tests/controls/wrong-mirror-128k/RULE
  - tests/controls/wrong-mirror-512k/EXPECT
  - tests/controls/wrong-mirror-512k/RULE
covered_digest: "v4:sha256:61297ce89fc1a7729a58aeac51394492cb0df23c3ba9fb8359da27c3853d320c"
behavior_unverified: 0
overrides_applied: 0
re_verification: null
gaps: []
deferred: []
advisory: []
behavior_unverified_items: []
coincidental_reliance_items: []
human_verification: []
---

# Phase 19: Synthetic Fixtures and Conformance Verification Report

**Phase Goal:** The gate generates deterministic `plain-128k` and `plain-512k` fixtures with bank tags, manifest hashes, and provenance, and conformance cases prove both size classes, their mirror signatures, tracer reads, and boundary refusals, with negative controls that turn the gate red.
**Verified:** 2026-12-11T08:05:31Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1 | The gate emits `plain-128k` (131072 bytes, 16 file banks) and `plain-512k` (524288 bytes, 64 file banks) from the existing LCG stream and tag formula; the host SHA-256 equals the manifest entry (`306d08a5…` and `c3f7aed2…`) | ✓ VERIFIED | `synth.c` `plain_recipe[]` rows at lines 32/35; `ds_runner --emit` piped to `shasum -a 256` reproduced `306d08a59750cfabc69474a818d80b86bcd29f051a622f9fe7181478bc618104` and `c3f7aed291283443b79ffb6b531002a706dd3ffa9e7d9b7cb3f739af3856f24b`; `build/gate/fixtures.used` carries both exact lines; `CHECK fixtures PASS` |
| 2 | `accept_128k_banksig` and `accept_512k_banksig` pass with 256 assertions each against the independent oracle; `ref_size_128k`/`ref_size_512k` keep asserting 131072/524288 | ✓ VERIFIED | `RESULT accept_128k_banksig pass assertions=256`, `RESULT accept_512k_banksig pass assertions=256`; `kind_banksig` compares first/last byte of all 128 banks to `build/gate/oracle.tsv` (640 rows, five sizes) written by the independent `mirror-oracle.awk`; `ref_size_128k`/`ref_size_512k` pass assertions=10 with `accept;size=131072`/`accept;size=524288` |
| 3 | `accept_unmapped_banks` passes over five sizes (128, 256, 384, 512, 1024 KiB) with `sizes=5` | ✓ VERIFIED | `RESULT accept_unmapped_banks pass assertions=655`; evidence `got=sizes=5`; `kind_unmapped` boots the five recipes (131 checks each: banks 0x80–0xFF, bank 0xFFFFFFFF, offset 8192, largest offset) |
| 4 | Each new control is red-capable and reports `RED_OK`; the existing `wrong-mirror`, `size-lenient`, `size-cap` controls are unchanged and stay `RED_OK` | ✓ VERIFIED | `build/gate/controls.txt`: `CONTROL wrong-mirror-128k RED_OK`, `wrong-mirror-512k RED_OK`, `bank-off-by-one-128k RED_OK`, `size-class-off-by-one RED_OK`, plus `wrong-mirror RED_OK`, `size-lenient RED_OK`, `size-cap RED_OK`; each new toy result is `guest_failure assertions=256` |
| 5 | `LED-LOAD-0006` pins `TEST:accept_128k_banksig` and `LED-LOAD-0007` pins `TEST:accept_512k_banksig`; both-direction pin resolution and `ledger-check` pass; claim inventory regenerated clean with unchanged statuses/counts | ✓ VERIFIED | Ledger `pinning_test` exact values; `INVENTORY required=415 cases=415 pins=74` + `STATUS inventory ok`; `STATUS open=3 assumed=57 supported=15 refuted=0 deferred=2 withdrawn=0` (total 77 = 77/15/57/3/2/0/0); `STATUS profile inventory ok`; claim-inventory diff changes only the two Pinning lines |
| 6 | `sh scripts/check` exits 0 with `CHECK RESULT PASS`; no `src/core/`, Phase 18 control, dependency, CI job or release is changed | ✓ VERIFIED | Full gate: 75 `CHECK … PASS` lines, final `CHECK RESULT PASS`, exit 0, empty stderr; `git diff` from the plan base shows no `src/core/`, `tests/controls/{size-lenient,size-cap,wrong-mirror}`, `.github/`, `Cargo.*`, `CMake*`, or release-script change |

**Score:** 6/6 truths verified (0 present, behavior-unverified)

All six truths were verified by executing the gate itself (fixtures, conformance, controls, inventory, ledger, profile, full gate), not by reading SUMMARY claims. No truth is behavior-unverified.

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `tests/conformance/synth.c` | 128K/512K recipes on unchanged LCG/tags | ✓ VERIFIED | Rows `{"plain-128k",131072u}` and `{"plain-512k",524288u}`; LCG seed 12345, `x*1664525+1013904223`, `(x>>16)&255`, `tag_banks` `(k*37+11)`/`(k*91+5)` unchanged |
| `fixtures/manifest/plain_128k.toml` | size/sha256/0BSD/provenance | ✓ VERIFIED | `kind="synthetic"`, size 131072, sha256 `306d…`, `licence="0BSD"`, `redistribution="generated-not-committed"`, `verdict_source="spec-literal:LED-LOAD-0006"`; max line 276 chars |
| `fixtures/manifest/plain_512k.toml` | size/sha256/0BSD/provenance | ✓ VERIFIED | Same shape, size 524288, sha256 `c3f7…`, `verdict_source="spec-literal:LED-LOAD-0007"`; max line 276 chars |
| `tests/conformance/cases/accept_128k_banksig.toml` | banksig case pinning LED-LOAD-0006 | ✓ VERIFIED | kind=banksig, fixture=plain-128k, expect=banks=128, pins=["LED-LOAD-0006"] |
| `tests/conformance/cases/accept_512k_banksig.toml` | banksig case pinning LED-LOAD-0007 | ✓ VERIFIED | kind=banksig, fixture=plain-512k, expect=banks=128, pins=["LED-LOAD-0007"] |
| `tests/conformance/cases/accept_unmapped_banks.toml` | expect sizes=5 | ✓ VERIFIED | `expect="sizes=5"`, five-size prose |
| `tests/conformance/mapkinds.c` | five-recipe unmapped kind | ✓ VERIFIED | `recipe[5]`, loop `<5u`, `sizes=5` |
| `tests/conformance/REQUIRED` | both banksig ids once | ✓ VERIFIED | Each id appears exactly once |
| `tests/controls/{wrong-mirror-128k,wrong-mirror-512k,bank-off-by-one-128k,size-class-off-by-one}/{RULE,EXPECT}` | red-capable controls | ✓ VERIFIED | Unique anchors (1 each), one-id EXPECT, RED_OK |
| `ledger/entries/LED-LOAD-0006.toml`, `LED-LOAD-0007.toml` | TEST pins | ✓ VERIFIED | `TEST:accept_128k_banksig` / `TEST:accept_512k_banksig`; status assumed |
| `docs/claim-inventory/pce-hucard-2btn-r1.md` | regenerated projection | ✓ VERIFIED | Two Pinning lines updated; no `PENDING:19`; counts unchanged |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `synth.c plain_recipe[]` | manifest hash | `ds_runner --emit` → host sha → `fixtures.used` → `fixture-check` | ✓ WIRED | `CHECK fixtures PASS`; both used lines match manifest exactly |
| case `fixture` key | used list / manifest | `fixlist.c list_fixtures`; FIX_STALE/FIX_UNLISTED | ✓ WIRED | Fixtures stage passes with no stale/unlisted diagnostic |
| `mirror-oracle.awk` | `kind_banksig` | `conformance-run` writes `oracle.tsv`; `--oracle` read by `load_oracle` | ✓ WIRED | 640 rows (128 each for 128/256/384/512/1024); spot-checked rows match `b % 16`/`b % 64` and tag formula |
| control RULE | live core mutation | `control-mutate` → `ds_toy_NAME` → `controls_mode` requires guest_failure | ✓ WIRED | Four new toys each `guest_failure assertions=256`; anchors unique |
| ledger `TEST:` pin | required case `pins` | `inventory-check` both directions | ✓ WIRED | `STATUS inventory ok` |
| ledger `pinning_test` | claim inventory | `profile-inventory --render`/`--check` | ✓ WIRED | `STATUS profile inventory ok`; only two Pinning lines changed |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `ds_runner --emit plain-128k/plain-512k` | emitted bytes | `synth_fill` (integer LCG + `tag_banks`) | Yes — measured 131072/524288 bytes, digests match manifest | ✓ FLOWING |
| `accept_*_banksig` verdict | `first[]`/`last[]` | `oracle.tsv` from independent awk oracle | Yes — 256 real comparisons per case | ✓ FLOWING |
| `accept_unmapped_banks` | `sizes` | five booted instances via `boot_accepted` | Yes — 655 assertions over five recipes | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| 128K digest | `ds_runner --emit plain-128k \| shasum -a 256` | `306d08a5…8104`, 131072 bytes | ✓ PASS |
| 512K digest | `ds_runner --emit plain-512k \| shasum -a 256` | `c3f7aed2…f24b`, 524288 bytes | ✓ PASS |
| fixtures stage | `sh scripts/check --stage fixtures` | `CHECK fixtures PASS` | ✓ PASS |
| conformance stage | `sh scripts/check --stage conformance` | `CHECK conformance PASS` | ✓ PASS |
| banksig results | `grep` in `build/gate/results.txt` | 128K/512K `pass assertions=256` | ✓ PASS |
| unmapped result | `grep` in `build/gate/results.txt` | `pass assertions=655`, `got=sizes=5` | ✓ PASS |
| new controls | `grep` in `build/gate/controls.txt` | four new + three existing `RED_OK` | ✓ PASS |
| inventory/ledger/profile | `sh scripts/{inventory-check,ledger-check,profile-inventory --check}` | all clean STATUS lines | ✓ PASS |
| full gate | `sh scripts/check` | 75 stages PASS, `CHECK RESULT PASS`, exit 0 | ✓ PASS |

### Probe Execution

N/A — no `scripts/*/tests/probe-*.sh` probes exist in this repository; the phase declares none.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| FIX-01 | 19-01 | `plain_128k`/`plain_512k` synthetic fixtures carry bank tags, manifest hashes, provenance | ✓ SATISFIED | Recipes with `tag_banks`, manifests with size/sha256/0BSD/`generated-not-committed`/`verdict_source`, hashes reproduced |
| FIX-02 | 19-01 | Conformance cases cover both sizes, mirror signatures, tracer reads, boundary refusals | ✓ SATISFIED | banksig 256 assertions each (mirror signatures), `ref_size_128k`/`ref_size_512k` kind=accept boot/read rows (recorded size + tracer reads), five-size unmapped, size refusals pass |
| FIX-03 | 19-01 | Negative controls (wrong mirror, off-by-one, wrong size) turn the gate red | ✓ SATISFIED | `wrong-mirror-128k`, `wrong-mirror-512k`, `bank-off-by-one-128k`, `size-class-off-by-one` all `RED_OK` (guest_failure) |

No orphaned requirements: `REQUIREMENTS.md` traceability maps exactly FIX-01/FIX-02/FIX-03 to Phase 19, and all three appear in the plan's `requirements` field.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `accept_128k_banksig.toml` / `kind_banksig` | FIX-02 | yes | none | no (expected rows from independent awk oracle) | Value (256 byte comparisons) | PASS |
| `accept_512k_banksig.toml` / `kind_banksig` | FIX-02 | yes | none | no | Value (256 byte comparisons) | PASS |
| `accept_unmapped_banks.toml` / `kind_unmapped` | FIX-02 | yes | none | no | Value/behavioral (655) | PASS |
| four new control RULE/EXPECT pairs | FIX-03 | yes | none | no (mutation of live core) | Behavioral (guest_failure) | PASS |

**Disabled tests on requirements:** 0 → no BLOCKER
**Circular patterns detected:** 0 → no BLOCKER. Manifest hashes are measured from the generator by design; this is labelled E0 repeatability, and the bank-signature expectations come from a code-independent oracle.
**Insufficient assertions:** 0

### Decision Coverage

N/A — the phase has no `CONTEXT.md` with a `<decisions>` block; the gate skips cleanly.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None (no TBD/FIXME/XXX, no TODO/HACK/PLACEHOLDER, no placeholder prose) | — | — |

### Human Verification Required

N/A — infrastructure/foundation (test/fixture/gate) phase with no user-facing elements. All acceptance criteria are verifiable programmatically, and all were executed above.

### Gaps Summary

No gaps. Every must-have truth was verified against the codebase and by running the gate. The 128K/512K tagged fixtures reproduce their manifest hashes, both banksig cases pass 256 assertions against the independent awk oracle, the unmapped case covers five sizes (655 assertions), all four new controls turn the gate red (`RED_OK`), both ledger pins resolve in both directions, the claim inventory is the unchanged projection except for the two Pinning lines, and the full `sh scripts/check` ends `CHECK RESULT PASS` with no `src/core/`, Phase 18 control, dependency, CI, or release change. All results remain E0 repeatability/integration evidence; no accuracy or compatibility claim is added.

---

_Verified: 2026-12-11T08:05:31Z_
_Verifier: Claude (gsd-verifier)_
