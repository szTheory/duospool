---
phase: 18-loader-and-mapper-size-classes
verified: 2026-12-11T13:14:39Z
status: passed
score: 5/5 must-haves verified
covered_files: [".planning/phases/18-loader-and-mapper-size-classes/18-01-PLAN.md", ".planning/phases/18-loader-and-mapper-size-classes/18-01-SUMMARY.md", "hosts/libretro/libretro_harness.c", "scripts/libretro-check", "src/core/ds_mapper.h", "src/core/mapper.c", "tests/conformance/cases/ref_size_128k.toml", "tests/conformance/cases/ref_size_512k.toml", "tests/controls/size-cap/EXPECT", "tests/controls/size-cap/RULE", "tests/controls/size-lenient/EXPECT", "tests/controls/size-lenient/RULE", "tests/gate/cancel-spin/tests/conformance/cases/first_ok.toml", "tests/gate/wrong-literal/tests/conformance/cases/wrong_literal.toml"]
covered_digest: "v4:sha256:9edd61123e0b0501aaf054b8714257790c75c7a8cad0650b72479e8bf9678c59"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 5/5
  gaps_closed: []
  gaps_remaining: []
  regressions: []
advisory:
  - finding: "WR-02: src/core/boot_order.def:9-11 still says the supported size set is \"exactly its three members\""
    category: other
    reason: "Comment-only drift after Phase 18 appended two size classes; boot_order.def was not modified by this phase and the loader behaviour is correct. Not a debt marker, not a must-have failure."
    evidence_status: "none provided"
  - finding: "WR-01: the libretro size-class two-load check compares frame/audio digests without asserting any frame or audio batch was hashed"
    category: other
    reason: "Test-reliability concern in the Phase 20 host harness (hosts/libretro/libretro_harness.c), not a Phase 18 core-loader/mapper truth. The core acceptance is independently proven by the conformance rows and the oracle-backed banksig cases."
    evidence_status: "none provided"
---

# Phase 18: Loader and Mapper Size Classes Verification Report

**Phase Goal:** A 128 KiB and a 512 KiB plain HuCard image are accepted, classified as their own size classes, and mapped through the researched mirror rules, while every unsupported size and boundary still returns its typed loader refusal.
**Verified:** 2026-12-11T13:14:39Z
**Status:** passed
**Re-verification:** Yes — refreshed against the current tree at HEAD (prior report's covered-file digest was stale after Phase 20 edited `hosts/libretro/libretro_harness.c` and `scripts/libretro-check`, and `18-01-SUMMARY.md` changed). No gaps were carried forward; the previous report had none.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | --- | --- | --- |
| 1 | A fully declared 131072-byte plain image boots and records size class `DS_SIZE_128K` (4) with `ds_size_bytes` 131072; a 524288-byte image boots and records `DS_SIZE_512K` (5) with 524288. | ✓ VERIFIED | `tests/conformance/cases/ref_size_128k.toml` / `ref_size_512k.toml` are `kind = "accept"` with `expect = "accept;size=131072"` / `"accept;size=524288"`. `build/gate/results.txt`: `RESULT ref_size_128k pass assertions=10` and `RESULT ref_size_512k pass assertions=10`; `tests/conformance/runner.c:554` asserts `ds_size_bytes(inst->size_class) == e->size`. Enum values 4/5 confirmed in `src/core/ds_mapper.h`. |
| 2 | `ds_size_classify` maps 131072 → `DS_SIZE_128K` and 524288 → `DS_SIZE_512K`, and `ds_mapper_read` maps window bank `b` to file bank `b % 16` (128K) and `b % 64` (512K) through the size-indexed table. | ✓ VERIFIED | `src/core/mapper.c`: `mirror_128k` returns `b % 16u`, `mirror_512k` returns `b % 64u`; rows `[DS_SIZE_128K] = {131072u, mirror_128k}` and `[DS_SIZE_512K] = {524288u, mirror_512k}`; `ds_mapper_read` selects `size_row[cls].mirror(bank)`. At HEAD the committed oracle-backed cases now exist (added by Phase 19): `accept_128k_banksig` and `accept_512k_banksig` each `pass assertions=256`, comparing first/last byte of every bank 0–127 against rows written by the independent `tests/conformance/mirror-oracle.awk` (`tests/conformance/mapkinds.c` `kind_banksig`). |
| 3 | `DS_SIZE_256K` stays 1, `DS_SIZE_384K` stays 2 and `DS_SIZE_1M` stays 3; existing classification, mapping, digests, records and snapshots are unchanged and no serial version is bumped. | ✓ VERIFIED | `git diff 85d1a26..HEAD -- src/core/ds_mapper.h src/core/mapper.c` shows only appended members (0/1/2/3/4/5/`DS_SIZE_COUNT`) and two new rows; the existing three rows are byte-identical. `src/core/boot.c`, `src/core/serial.c`, `src/core/snapshot.c` and `src/text/` are absent from the phase diff. `accept_256k_banksig`, `accept_384k_banksig`, `accept_1m_banksig`, `accept_unmapped_banks`, `digest_stream_prefix` and `record_skeleton_256k` all `pass` in the fresh full-gate run. |
| 4 | Unsupported sizes/boundaries still return typed refusals: 8192, 196608 and 786432 as `load.size_unsupported`; 1056768, 2097152, 2621440 and `size_max` as `load.too_large`; the committed size-lenient control turns the 8192/192K/768K rows red and the committed size-cap control turns the 1M+8K/2M/2.5M/size_max rows red. | ✓ VERIFIED | `build/gate/evidence/*.txt`: `ref_size_8192`, `ref_size_192k`, `ref_size_768k` each `got=load.size_unsupported`; `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain`, `ref_too_large_size_max` each `got=load.too_large`; all seven `pass`. `build/gate/controls.txt`: `CONTROL size-lenient RED_OK` and `CONTROL size-cap RED_OK` (39 controls, 39 RED_OK, 0 NOT_RED). Toy evidence: the size-lenient toy shows the three ids `guest_failure`; the size-cap toy shows the four ids `guest_failure`. The mutated copies confirm real mutation: `build/gate/controls/size-lenient/mapper.c:65` has `len <=`, and `build/gate/controls/size-cap/boot.c:240` is `return DS_OK;`. |
| 5 | `sh scripts/check` is green with no new dependency, no recurring CI job, and no change to the oracle, synthetic generator, fixture manifest, ledger or docs. | ✓ VERIFIED | Fresh full-gate run at HEAD: last lines `CHECK RESULT PASS`, `EXIT=0`; 74 stages `PASS`, 0 `FAIL`, 0 `ERROR`, 0 `SKIP`, empty stderr. `build/gate/results.txt` has `ref_size_128k`, `ref_size_512k` and `ref_too_large_2_5m_plain` as `pass`. The phase's own change set (diff from the plan base restricted to its files) is the two core sources, two case files, four control files and the four authorized 512K→768K refusal-probe files; no dependency, lockfile, CI job or workflow change. |

**Score:** 5/5 truths verified (0 present, behavior-unverified)

### Deferred Items

None remaining at HEAD. The prior report deferred the committed `accept_128k_banksig` / `accept_512k_banksig` bank-signature cases and the `plain_128k`/`plain_512k` fixtures to Phase 19. Phase 19 has since delivered them, and both cases now pass at HEAD with 256 assertions each against the independent oracle, so LOAD-03's oracle agreement is verified at the case level rather than deferred.

### Advisory (New Scope, Unevidenced)

| # | Finding | Category | Why Advisory |
|---|---------|----------|--------------|
| 1 | `src/core/boot_order.def:9-11` still says the supported size set is "exactly its three members" (code review WR-02) | documentation drift | Comment-only; the file was not modified by this phase and the loader behaviour is correct (five-size set enforced by `ds_size_classify`). Not a debt marker. |
| 2 | The libretro size-class two-load check can pass vacuously — no frame/audio count assertion (code review WR-01) | test reliability (Phase 20 host harness) | `hosts/libretro/libretro_harness.c` was edited by Phase 20, but this is a host-level check, not a Phase 18 core-loader/mapper truth; the core acceptance is proven independently by the conformance rows and oracle-backed banksig cases. |

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `src/core/ds_mapper.h` | Append `DS_SIZE_128K = 4`, `DS_SIZE_512K = 5`; keep 1/2/3; name LED-LOAD-0003/0005/0006/0007 | ✓ VERIFIED | Enum 0/1/2/3/4/5/`DS_SIZE_COUNT` present; header comment names all four ids. |
| `src/core/mapper.c` | `mirror_128k` `b % 16u`, `mirror_512k` `b % 64u`, two rows, header names LED-LOAD-0003/0006/0007 | ✓ VERIFIED | One-line expressions; rows `{131072u, mirror_128k}` / `{524288u, mirror_512k}`; existing three rows unchanged. |
| `tests/conformance/cases/ref_size_128k.toml` | `kind = "accept"`, `expect = "accept;size=131072"`, id retained | ✓ VERIFIED | All fields present; `pins = []`, `expect_outcome = "pass"`; meaning names LED-LOAD-0006. |
| `tests/conformance/cases/ref_size_512k.toml` | `kind = "accept"`, `expect = "accept;size=524288"`, id retained | ✓ VERIFIED | All fields present; meaning names LED-LOAD-0007 and the partial-mirror disagreement. |
| `tests/controls/size-lenient/RULE` | `tag=rule-size-lenient`, `file=src/core/mapper.c`, exact-match→`<=` anchor | ✓ VERIFIED | One live anchor occurrence; toy copy shows `len <=`. |
| `tests/controls/size-lenient/EXPECT` | exactly `ref_size_8192`, `ref_size_192k`, `ref_size_768k` | ✓ VERIFIED | Three ids, no others; all three `guest_failure` on the toy. |
| `tests/controls/size-cap/RULE` | `tag=rule-size-cap`, `file=src/core/boot.c`, cap return→`return DS_OK;` | ✓ VERIFIED | One live anchor occurrence; toy copy line 240 is `return DS_OK;`. |
| `tests/controls/size-cap/EXPECT` | exactly `ref_too_large_1m_plus_8k`, `ref_size_2m_too_large`, `ref_too_large_2_5m_plain`, `ref_too_large_size_max` | ✓ VERIFIED | Four ids, no others; all four `guest_failure` on the toy. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `src/core/boot.c` `check_supported_size` | `ds_size_classify` / `size_row` | refuses `DS_SIZE_NONE` | ✓ WIRED | `boot.c:265` calls `ds_size_classify`; boot.c unchanged by the phase, so the appended rows are accepted with no loader change. |
| `ds_mapper_read` | `size_row[cls].mirror` | `mirror(bank) * DS_BANK_BYTES + offset`, bounds-checked | ✓ WIRED | `mapper.c:95-99` refuses `index >= size_row[cls].bytes` or `>= DS_ROM_CAP`; new rows stay below the cap. |
| `src/core/serial.c` `R_CONT` | `ds_size_bytes` / `size_class` | CONT region write | ✓ WIRED | `serial.c:248-252` writes `ds_size_bytes(inst->size_class)` and `inst->size_class`; unchanged by the phase. |
| `src/text/text.c` `emit_content` | `ds_size_bytes(inst->size_class)` | `content.size` print | ✓ WIRED | `text.c:250-254` prints `size` from the same call, so the record reports 131072/524288. |
| `tests/conformance/runner.c` `kind_boot` | `ds_size_bytes(inst->size_class)` | `expect size=` assertion | ✓ WIRED | `runner.c:554` asserts the instance size equals `e->size`; both accept rows use it. |
| `scripts/conformance-run` `controls_mode` | live `src/core/mapper.c` | `tests/controls/size-lenient/RULE` mutation | ✓ WIRED | Toy built from the live file; `CONTROL size-lenient RED_OK`. |
| `scripts/conformance-run` `controls_mode` | live `src/core/boot.c` | `tests/controls/size-cap/RULE` mutation | ✓ WIRED | Toy built from the live file; `CONTROL size-cap RED_OK`. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `ref_size_128k` / `ref_size_512k` record `content.size` | `inst->size_class` → `ds_size_bytes` | `ds_boot` classifies the supplied 131072/524288 bytes via `ds_size_classify` | Yes — the value flows from the real request length, not a literal | ✓ FLOWING |
| `ds_mapper_read` mapped byte (banksig) | `inst->rom[index]` | ROM copy written by `ds_boot` (`memcpy(inst->rom, request->content, request->len)`) | Yes — index from `size_row[cls].mirror(bank)`, byte from the copied content; compared to the independent oracle | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Conformance accept rows boot and assert size | `sh scripts/check --stage conformance` | `CHECK conformance PASS`; `ref_size_128k` / `ref_size_512k` `pass` (assertions=10) | ✓ PASS |
| Boundary refusals still typed | full gate / conformance | all seven boundary rows `pass` with the exact expected `load.*` code | ✓ PASS |
| Controls turn the named rows red | `sh scripts/check --stage conformance` | `CONTROL size-lenient RED_OK`, `CONTROL size-cap RED_OK`; toy results all `guest_failure` | ✓ PASS |
| Core table agrees with the independent oracle bank by bank | `sh scripts/check --stage conformance` | `accept_128k_banksig` / `accept_512k_banksig` `pass assertions=256` | ✓ PASS |
| Full gate | `sh scripts/check` | `CHECK RESULT PASS`, `EXIT=0`, 74 PASS, 0 FAIL/ERROR/SKIP, empty stderr | ✓ PASS |

### Probe Execution

Not applicable — Phase 18 declares no probe scripts (`scripts/*/tests/probe-*.sh` absent) and is not a migration/tooling probe phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| LOAD-01 | 18-01 | A 128 KiB plain HuCard image is accepted and classified as its own size class. | ✓ SATISFIED | `DS_SIZE_128K = 4`; `ref_size_128k` accept row passes with `size=131072`. |
| LOAD-02 | 18-01 | A 512 KiB plain HuCard image is accepted and classified as its own size class. | ✓ SATISFIED | `DS_SIZE_512K = 5`; `ref_size_512k` accept row passes with `size=524288`. |
| LOAD-03 | 18-01 | The 128 KiB and 512 KiB bank-mirror rules are implemented and match an independent oracle. | ✓ SATISFIED | `mirror_128k` `b % 16`, `mirror_512k` `b % 64`; `accept_128k_banksig` / `accept_512k_banksig` pass with 256 assertions each against `mirror-oracle.awk` rows (Phase 19 delivered the committed cases). |
| LOAD-04 | 18-01 | Unsupported sizes and boundaries still return the typed loader refusals, with negative controls. | ✓ SATISFIED | Seven boundary rows `pass` with their typed refusal; `size-lenient` and `size-cap` controls `RED_OK` with actual `guest_failure` toy results. |

No orphaned requirements: `REQUIREMENTS.md` maps exactly LOAD-01..04 to Phase 18, and all four appear in the plan's `requirements` frontmatter. `18-01-SUMMARY.md` omits the `requirements-completed` frontmatter field, so coverage was confirmed from the plan frontmatter, REQUIREMENTS.md and the codebase evidence above.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| `src/core/boot_order.def` | 9-11 | Stale comment: "the supported set is exactly its three members" (the enum now has five) | ℹ️ Info | Comment-only documentation drift; no behaviour or gate effect. File untouched by this phase. |
| `hosts/libretro/libretro_harness.c` | 648-708 | Size-class two-load check compares digests without asserting any frame/audio batch was hashed | ℹ️ Info | Phase 20 host test-reliability concern, not a Phase 18 core truth. Recorded as advisory. |
| `src/core/ds_mapper.h` | 20 | `DS_BANK_COUNT` defined but unused | ℹ️ Info | Pre-existing dead macro; no behaviour effect. |
| `hosts/libretro/libretro_harness.c` | 917-926 | `--frames`/`--cycles` parsed with unchecked `strtoul` | ℹ️ Info | Pre-existing argument-parsing weakness in the host harness; not a Phase 18 core path. |

No `TBD`/`FIXME`/`XXX` debt markers in any file modified by this phase; no stub or placeholder implementations; no empty-return stubs.

### Human Verification Required

None. All phase behaviours are automated (conformance cases, oracle-backed banksig cases, committed negative controls, and the full gate). `18-VALIDATION.md` records "Manual-Only Verifications: None."

### Gaps Summary

No gaps. The phase goal is achieved in the codebase at HEAD: the two size classes are appended to the enum without renumbering, the two mirror rules and `size_row` rows are implemented, both former refusal rows are acceptance rows that assert the recorded content size, the core table now matches the independent oracle bank by bank through the committed `accept_128k_banksig`/`accept_512k_banksig` cases, all seven boundary refusals remain typed, the two committed negative controls are red-capable and red, and the full gate is green (74 stages, `CHECK RESULT PASS`, exit 0). The two open code-review warnings are advisory and do not bear on a Phase 18 must-have.

---

_Verified: 2026-12-11T13:14:39Z_
_Verifier: Claude (gsd-verifier)_
