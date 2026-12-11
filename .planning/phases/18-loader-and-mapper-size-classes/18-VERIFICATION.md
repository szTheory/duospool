---
phase: 18-loader-and-mapper-size-classes
verified: 2026-12-11T06:57:05Z
status: passed
score: 5/5 must-haves verified
covered_files: [".planning/phases/18-loader-and-mapper-size-classes/18-01-PLAN.md", ".planning/phases/18-loader-and-mapper-size-classes/18-01-SUMMARY.md", "hosts/libretro/libretro_harness.c", "scripts/libretro-check", "src/core/ds_mapper.h", "src/core/mapper.c", "tests/conformance/cases/ref_size_128k.toml", "tests/conformance/cases/ref_size_512k.toml", "tests/controls/size-cap/EXPECT", "tests/controls/size-cap/RULE", "tests/controls/size-lenient/EXPECT", "tests/controls/size-lenient/RULE", "tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml", "tests/gate/wrong-literal/tests/conformance/cases/wrong_literal.toml"]
covered_digest: "v4:sha256:0f38af1e13bc3feeacf16dceec26ed3051b89f7f4a039ca9a78447c68cc56542"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 18: Loader and Mapper Size Classes Verification Report

**Phase Goal:** A 128 KiB and a 512 KiB plain HuCard image are accepted, classified as their own size classes, and mapped through the researched mirror rules, while every unsupported size and boundary still returns its typed loader refusal.
**Verified:** 2026-12-11T06:57:05Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | --- | --- | --- |
| 1 | A fully declared 131072-byte plain image boots and records size class `DS_SIZE_128K` (4) with `ds_size_bytes` 131072; a 524288-byte image boots and records `DS_SIZE_512K` (5) with 524288. | ✓ VERIFIED | `ref_size_128k` / `ref_size_512k` are `kind = "accept"` with `expect = "accept;size=131072"` / `"accept;size=524288"`. `build/gate/evidence/ref_size_128k.txt` and `ref_size_512k.txt`: `got=accept`, `assertions=10` (the size assertion at `tests/conformance/runner.c:554` passes). An independent compiled spot-check (`/tmp/ds18-spotcheck/test.c` linking the live `src/core/mapper.c`) confirmed `ds_size_classify(131072) == DS_SIZE_128K` and `ds_size_classify(524288) == DS_SIZE_512K`, and `ds_size_bytes` returns 131072 / 524288. |
| 2 | `ds_size_classify` maps 131072 → `DS_SIZE_128K` and 524288 → `DS_SIZE_512K`, and `ds_mapper_read` maps window bank `b` to file bank `b % 16` (128K) and `b % 64` (512K) through the size-indexed table. | ✓ VERIFIED | `src/core/mapper.c`: `mirror_128k` returns `b % 16u`, `mirror_512k` returns `b % 64u`; rows `[DS_SIZE_128K] = {131072u, mirror_128k}` and `[DS_SIZE_512K] = {524288u, mirror_512k}`; `ds_mapper_read` selects `size_row[cls].mirror(bank)`. The independent compiled spot-check read all 128 window banks for both sizes and every mapped byte matched `rom[(b % 16) * 8192 + off]` / `rom[(b % 64) * 8192 + off]`; banks `0x80` returned `DS_MAP_UNMAPPED` and offset 8192 returned `DS_MAP_BAD_OFFSET` with `*out` untouched. The independent oracle (`tests/conformance/mirror-oracle.awk`) computes `b % 16` for `size=128` and `b % 64` for `size=512`; running it produced 128 rows each, all matching the modulo arithmetic (`ORACLE_MATCHES b%mod`). |
| 3 | `DS_SIZE_256K` stays 1, `DS_SIZE_384K` stays 2 and `DS_SIZE_1M` stays 3; existing classification, mapping, digests, records and snapshots are unchanged and no serial version is bumped. | ✓ VERIFIED | `src/core/ds_mapper.h` keeps 1/2/3 and appends 4/5 (`DS_SIZE_COUNT` = 6). `git diff 85d1a26..HEAD` shows `src/core/boot.c`, `src/core/serial.c`, `src/core/snapshot.c`, `src/text/` untouched. The spot-check re-verified 256K (`b % 32`) and 1M (identity) mapping. `accept_256k_banksig`, `accept_384k_banksig`, `accept_1m_banksig`, `accept_unmapped_banks`, `digest_stream_prefix` and `record_skeleton_256k` all `pass` in the fresh full-gate run; no serial version changed because `serial.c` was not modified. |
| 4 | Unsupported sizes/boundaries still return typed refusals: 8192, 196608 and 786432 as `load.size_unsupported`; 1056768, 2097152, 2621440 and `size_max` as `load.too_large`; the committed size-lenient control turns the 8192/192K/768K rows red and the committed size-cap control turns the 1M+8K/2M/2.5M/size_max rows red. | ✓ VERIFIED | `build/gate/results.txt`: `ref_size_8192`, `ref_size_192k`, `ref_size_768k`, `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain`, `ref_too_large_size_max` all `pass`. `build/gate/controls.txt`: `CONTROL size-lenient RED_OK`, `CONTROL size-cap RED_OK` (35 controls, 35 RED_OK, 0 NOT_RED). Toy evidence: `build/gate/controls/size-lenient/results.txt` shows the three ids `guest_failure`; `build/gate/controls/size-cap/results.txt` shows the four ids `guest_failure`. The mutated `size-lenient/mapper.c` has `len <=` and the mutated `size-cap/boot.c` line 240 is `return DS_OK;`, so neither refusal is vacuous. |
| 5 | `sh scripts/check` is green with no new dependency, no recurring CI job, and no change to the oracle, synthetic generator, fixture manifest, ledger or docs. | ✓ VERIFIED | Full gate re-run: last lines `CHECK RESULT PASS`, `EXIT=0`; 74 stages PASS, 0 FAIL, 0 ERROR, 0 SKIP, empty stderr. `git diff 85d1a26..HEAD` changes only the 12 intended implementation files plus `.planning/*`; no `ledger/`, `docs/`, `fixtures/manifest/`, `tests/conformance/synth.c`, `tests/conformance/mirror-oracle.awk`, `scripts/conformance-run`, `.github/`, `CMakeLists.txt` or lockfile change. |

**Score:** 5/5 truths verified (0 present, behavior-unverified)

### Deferred Items

Items not yet met but explicitly addressed in later milestone phases. These are not Phase 18 gaps.

| # | Item | Addressed In | Evidence |
|---|------|-------------|----------|
| 1 | `accept_128k_banksig` / `accept_512k_banksig` bank-by-bank core-vs-oracle comparison (ROADMAP SC2's automated form; LOAD-03's "match an independent oracle" at the case level) | Phase 19 | `18-01-PLAN.md` `## Deferred`: "LOAD-03's core-vs-oracle bank-signature match (`accept_128k_banksig`/`accept_512k_banksig`) and the `banks 0x80+` `kind_unmapped` extension are Phase 19." Phase 19 success criterion 2 names both sizes' bank signatures over banks 0–127 against the independent oracle. The rule-level agreement is verified in truth 2; only the committed banksig cases are deferred. |
| 2 | `plain_128k` / `plain_512k` synthetic recipes, manifest entries, and the five-size `kind_unmapped` extension | Phase 19 | `18-01-PLAN.md` `## Deferred`; `17-VALIDATION.md` Wave 0 lists these as Phase 19. |

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `src/core/ds_mapper.h` | Append `DS_SIZE_128K = 4`, `DS_SIZE_512K = 5`; keep 1/2/3; name LED-LOAD-0003/0005/0006/0007 | ✓ VERIFIED | Enum 0/1/2/3/4/5/`DS_SIZE_COUNT` present; header comment names all four ids. |
| `src/core/mapper.c` | `mirror_128k` `b % 16u`, `mirror_512k` `b % 64u`, two rows, header names LED-LOAD-0003/0006/0007 | ✓ VERIFIED | One-line expressions; rows `{131072u, mirror_128k}` / `{524288u, mirror_512k}`; existing three rows byte-identical. |
| `tests/conformance/cases/ref_size_128k.toml` | `kind = "accept"`, `expect = "accept;size=131072"`, id retained | ✓ VERIFIED | All fields present; `pins = []`, `expect_outcome = "pass"`. |
| `tests/conformance/cases/ref_size_512k.toml` | `kind = "accept"`, `expect = "accept;size=524288"`, id retained | ✓ VERIFIED | All fields present; meaning names the Beetle/Geargrafx/Mesen2 partial-mirror disagreement. |
| `tests/controls/size-lenient/RULE` | `tag=rule-size-lenient`, `file=src/core/mapper.c`, exact-match→`<=` anchor | ✓ VERIFIED | One live anchor occurrence; mutated copy shows `len <=`. |
| `tests/controls/size-lenient/EXPECT` | exactly `ref_size_8192`, `ref_size_192k`, `ref_size_768k` | ✓ VERIFIED | Three ids, no others; all three `guest_failure` on the toy. |
| `tests/controls/size-cap/RULE` | `tag=rule-size-cap`, `file=src/core/boot.c`, cap return→`return DS_OK;` | ✓ VERIFIED | One live anchor occurrence; mutated copy line 240 is `return DS_OK;`. |
| `tests/controls/size-cap/EXPECT` | exactly `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain`, `ref_too_large_size_max` | ✓ VERIFIED | Four ids, no others; all four `guest_failure` on the toy. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `src/core/boot.c` `check_supported_size` | `ds_size_classify` / `size_row` | refuses `DS_SIZE_NONE` | ✓ WIRED | `boot.c:265` calls `ds_size_classify`; boot.c unchanged, so the appended rows are accepted with no loader change. |
| `ds_mapper_read` | `size_row[cls].mirror` | `mirror(bank) * DS_BANK_BYTES + offset`, bounds-checked | ✓ WIRED | `mapper.c:95-99` refuses `index >= size_row[cls].bytes` or `>= DS_ROM_CAP`; new rows stay below the cap. |
| `src/core/serial.c` `R_CONT` | `ds_size_bytes` / `size_class` | CONT region write | ✓ WIRED | `serial.c:248-252` writes `ds_size_bytes(inst->size_class)` and `inst->size_class`; unchanged. |
| `src/text/text.c` `emit_content` | `ds_size_bytes(inst->size_class)` | `content.size` print | ✓ WIRED | `text.c:250-254` prints `size` from the same call, so the record reports 131072/524288. |
| `tests/conformance/runner.c` `kind_boot` | `ds_size_bytes(inst->size_class)` | `expect size=` assertion | ✓ WIRED | `runner.c:554` asserts the instance size equals `e->size`; the two accept rows use it. |
| `scripts/conformance-run` `controls_mode` | live `src/core/mapper.c` | `tests/controls/size-lenient/RULE` mutation | ✓ WIRED | Toy built from the live file; `CONTROL size-lenient RED_OK`. |
| `scripts/conformance-run` `controls_mode` | live `src/core/boot.c` | `tests/controls/size-cap/RULE` mutation | ✓ WIRED | Toy built from the live file; `CONTROL size-cap RED_OK`. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `ref_size_128k` / `ref_size_512k` record `content.size` | `inst->size_class` → `ds_size_bytes` | `ds_boot` classifies the supplied 131072/524288 bytes via `ds_size_classify` | Yes — the value flows from the real request length, not a literal | ✓ FLOWING |
| `ds_mapper_read` mapped byte | `inst->rom[index]` | ROM copy written by `ds_boot` (`memcpy(inst->rom, request->content, request->len)`) | Yes — index from `size_row[cls].mirror(bank)`, byte from the copied content | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Conformance accept rows boot and assert size | `sh scripts/check --stage conformance` | `CHECK conformance PASS`; both rows `pass` (assertions=10) | ✓ PASS |
| Boundary refusals still typed | full gate / conformance | all seven boundary rows `pass` | ✓ PASS |
| Controls turn the named rows red | `sh scripts/check --stage conformance` | `CONTROL size-lenient RED_OK`, `CONTROL size-cap RED_OK`; toy results all `guest_failure` | ✓ PASS |
| Core mapper classifies and maps 128K/512K (independent compiled harness) | `cc -I src/core test.c src/core/mapper.c -o spotcheck && ./spotcheck` | `SPOTCHECK PASS` (all 128 banks each size, bounds, 256K/1M regression) | ✓ PASS |
| Independent oracle computes the two rules | `awk -v size=128|512 -f tests/conformance/mirror-oracle.awk` | 128 rows each; `ORACLE_MATCHES b%mod` | ✓ PASS |
| Full gate | `sh scripts/check` | `CHECK RESULT PASS`, `EXIT=0`, 74 PASS, 0 FAIL/ERROR/SKIP | ✓ PASS |

### Probe Execution

Not applicable — Phase 18 declares no probe scripts (`scripts/*/tests/probe-*.sh` absent) and is not a migration/tooling probe phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| LOAD-01 | 18-01 | A 128 KiB plain HuCard image is accepted and classified as its own size class. | ✓ SATISFIED | `DS_SIZE_128K = 4`; `ref_size_128k` accept row passes with `size=131072`; spot-check `classify(131072) == 4`. |
| LOAD-02 | 18-01 | A 512 KiB plain HuCard image is accepted and classified as its own size class. | ✓ SATISFIED | `DS_SIZE_512K = 5`; `ref_size_512k` accept row passes with `size=524288`; spot-check `classify(524288) == 5`. |
| LOAD-03 | 18-01 | The 128 KiB and 512 KiB bank-mirror rules are implemented and match an independent oracle. | ✓ SATISFIED | `mirror_128k` `b % 16`, `mirror_512k` `b % 64`; the independent oracle computes the same arithmetic (`ORACLE_MATCHES b%mod`); the runtime mapping matched for all 128 banks. The committed bank-by-bank `accept_*banksig` cases are Phase 19 (deferred, not a gap). |
| LOAD-04 | 18-01 | Unsupported sizes and boundaries still return the typed loader refusals, with negative controls. | ✓ SATISFIED | Seven boundary rows `pass` with their typed refusal; `size-lenient` and `size-cap` controls `RED_OK` with actual `guest_failure` toy results. |

No orphaned requirements: `REQUIREMENTS.md` maps exactly LOAD-01..04 to Phase 18, and all four appear in the plan's `requirements` frontmatter.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| `src/core/boot_order.def` | 11 | Stale comment: "the supported set is exactly its three members" (the enum now has five) | ℹ️ Info | Comment-only documentation drift; no behavior or gate effect. The loader was deliberately left unchanged this phase. Suggest updating the comment in Phase 19/20. |

No `TBD`/`FIXME`/`XXX` debt markers in any file modified by this phase; no stub or placeholder implementations; no empty-return stubs.

### Human Verification Required

None. All phase behaviors are automated (conformance cases, committed negative controls, the full gate, plus an independent compiled mapper spot-check). `18-VALIDATION.md` records "Manual-Only Verifications: None."

### Gaps Summary

No gaps. The phase goal is achieved in the codebase: the two size classes are appended to the enum without renumbering, the two mirror rules and `size_row` rows are implemented, both former refusal rows are acceptance rows that assert the recorded content size, all seven boundary refusals remain typed, the two committed negative controls are red-capable and red, and the full gate is green. The only deferred work (committed bank-signature conformance cases, `plain_128k`/`plain_512k` fixtures, five-size `kind_unmapped`) is explicitly Phase 19 per the plan's `## Deferred` note and is not a Phase 18 gap.

---

_Verified: 2026-12-11T06:57:05Z_
_Verifier: Claude (gsd-verifier)_
