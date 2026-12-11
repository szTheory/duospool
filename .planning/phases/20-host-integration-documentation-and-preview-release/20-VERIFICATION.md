---
phase: 20-host-integration-documentation-and-preview-release
verified: 2026-12-11T09:17:13Z
status: human_needed
score: 7/7 must-haves verified
covered_files: [".planning/phases/20-host-integration-documentation-and-preview-release/20-01-PLAN.md", ".planning/phases/20-host-integration-documentation-and-preview-release/20-01-SUMMARY.md", "README.md", "docs/integration/v1.6-integration-report.md", "docs/releases.md", "hosts/libfuturo/fitcheck.c", "hosts/libretro/libretro_harness.c", "scripts/check", "scripts/docs-check", "scripts/libfuturo-check", "scripts/libretro-check", "scripts/release-preview"]
covered_digest: "v4:sha256:e86494a7031de0422ca1d22e7cc02578ee77f88559c3aa8bdcbd4d5dfa90c170"
behavior_unverified: 0
overrides_applied: 0
human_verification:
  - test: "After the orchestrator publishes v1.6-preview.1, load Dead Moon (512 KiB), Blodia (128 KiB) and Boxyboy (128 KiB) on a Steam Deck through the released libretro module."
    expected: "Each image loads within the existing 1 MiB cap; the run reports load success and any diagnostic lines. This is a Deck smoke test of the shipped preview, not an accuracy, compatibility or support verdict."
    why_human: "The real frontend, real games and owner hardware are outside the gate; the gate proves only the adapter load path with synthetic images (20-VALIDATION.md manual-only verification)."
---

# Phase 20: Host Integration, Documentation, and Preview Release Verification Report

**Phase Goal:** Both host adapters load and boot the new sizes within their existing bounded cap, the project records state the new scope under E0, and `v1.6-preview.1` ships for a Deck smoke test.
**Verified:** 2026-12-11T09:17:13Z
**Status:** human_needed (all automated must-haves VERIFIED; one post-publish manual Deck smoke test)
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | libretro harness `--check-sizes ROM_A ROM_B` reads the gate-emitted `plain-128k`/`plain-512k` bytes, calls the real `retro_load_game`, runs 8 frames per load twice (fresh session via `retro_deinit` + callbacks + `retro_init`), and prints `LIBRETRO_SIZE`/`LIBRETRO_SIZE_RESULT` only on equal frame and audio digests; a mismatch prints a typed `LIBRETRO_RESULT FAIL reason=size_*` and exits nonzero. | ✓ VERIFIED | `hosts/libretro/libretro_harness.c:648-726`; callbacks hash under `h.size_check` and emit no main marker (`:198-204`, `:261-266`); `sh scripts/check --stage libretro` PASS with exact 131072/524288 lines and equal digests in `build/gate/libretro-sizes.out`. |
| 2 | `scripts/libretro-check --sizes FILE` requires exactly one 131072 line, one 524288 line and one `LIBRETRO_SIZE_RESULT ok sizes=2 frames=8 evidence=E0-repeatability-only`; `--sizes --sample` is canonical; the 60-frame inventory is unchanged. | ✓ VERIFIED | `scripts/libretro-check:96-134`; sample self-passes (`LIBRETRO_RESULTS ok`); `LIBRETRO_RESULT ok frames=60`, `LIBRETRO_CYCLE`, `LIBRETRO_AUDIO`, `LIBRETRO_FRAME_MIN` still pass in the libretro stage. |
| 3 | LibFuturo fit-check `--check-sizes` runs `lf_create`/`lf_load`/8x `lf_advance`/`lf_destroy` twice per image, prints `LF_SIZE`/`LF_SIZE_RESULT` only when the two independent runs agree; `scripts/libfuturo-check --sizes` requires both exact sizes and the summary; the 60-frame adapter-vs-direct comparison is unchanged. | ✓ VERIFIED | `hosts/libfuturo/fitcheck.c:610-703`; `sh scripts/check --stage libfuturo` PASS with exact lines and equal digests; `LF_COMPARE ok frames=60 frame_digest_match=1 audio_digest_match=1` and `LF_RESULT ok frames=60` unchanged. |
| 4 | Both negatives stages show the size check is load-bearing: removing the 512 KiB line and changing the summary to `sizes=1` each make the checker fail, and both stages report `controls=14` with PASS. | ✓ VERIFIED | `scripts/check:3039-3055`, `:3428-3444`; both stages PASS with `controls=14` and zero `CONTROL BROKEN`; independent manual mutations return exit 1 with `reason=size_count_1` and `reason=size_result`. |
| 5 | `docs/integration/v1.6-integration-report.md` states the five plain sizes, the two-adapter two-load verification, the E0 label and limits, in a visible `Tier`/`Does not prove` table with an `E0` row; `scripts/docs-check` applies its claim-word and E0-table rules to it. | ✓ VERIFIED | Report content (`docs/integration/v1.6-integration-report.md`); `scripts/docs-check:366-437` shared `report_rules`; `docs-claims` PASS; scratch v1.6 report without a table yields exactly `DOCS_REPORT_E0_LABEL`; `--selftest mutation-docs-claim-word` → `SELFTEST RESULT PASS` (report-claim-word, report-no-e0, report-e0-hidden, report-e0-split). |
| 6 | README, `.planning/ROLLING-ROADMAP.md`, `scripts/release-preview` (`PREVIEW.md`/`REVISION` scope) and `docs/releases.md` name all five plain sizes under E0 only, with no accuracy/compatibility/adoption claim; test-card colours unchanged. | ✓ VERIFIED | README `:173-183`; ROLLING-ROADMAP `:154` (`v1.6-preview.1 is prepared for publication from the verified commit`, post-publish note); release-preview `:82`, `:97-98`; releases.md `:22-23`, `:54-62`; colours lavender/red/blue/green at `scripts/release-preview:122-125`; docs-check PASS. |
| 7 | `sh scripts/check` exits 0 with `CHECK RESULT PASS`, including the adapter, docs and native stages; no `src/core/`, `fixtures/`, Phase 19 manifest/case, ledger, dependency, CI job or release mechanic is changed. | ✓ VERIFIED | Full gate: 74/74 stages PASS, `CHECK RESULT PASS`, no `FAIL`/`ERROR`; target stages `libretro`, `libretro-negatives`, `libfuturo`, `libfuturo-negatives`, `docs-claims`, `docs-claims-negatives`, `native-host`, `native-host-negatives`, `native-production-build` all PASS; diff from plan base `a5d7221` touches only the eleven declared files plus `.planning/`. |

**Score:** 7/7 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `hosts/libretro/libretro_harness.c` | `--check-sizes` two-load digest mode | ✓ VERIFIED | Substantive; wired into `main` (`:929-975`); exercised by the `libretro` stage. |
| `scripts/libretro-check` | `--sizes`/`--sizes --sample` checker | ✓ VERIFIED | Exact-line regexes; exercised by stage and mutations. |
| `hosts/libfuturo/fitcheck.c` | `--check-sizes` two-run digest mode | ✓ VERIFIED | Substantive; wired into `main` (`:780-795`); exercised by the `libfuturo` stage. |
| `scripts/libfuturo-check` | `--sizes`/`--sizes --sample` checker | ✓ VERIFIED | Exact-line regexes; exercised by stage and mutations. |
| `scripts/check` | stage wiring + two mutations per negatives stage | ✓ VERIFIED | `stage_libretro`/`stage_libfuturo` emit and judge; negatives report `controls=14`. |
| `docs/integration/v1.6-integration-report.md` | five-size E0 report with visible table | ✓ VERIFIED | Created; docs-check enforced. |
| `scripts/docs-check` | v1.6 report claim-word + E0-table rules | ✓ VERIFIED | `report_rules` applied to v1.5 and v1.6; tagged rules single-line; selftest passes. |
| `README.md` | five-size E0 scope, v1.6 report link | ✓ VERIFIED | Host adapters + Where-things-are sections. |
| `.planning/ROLLING-ROADMAP.md` | v1.6 complete locally, prepared phrase | ✓ VERIFIED | `Updated: 2026-12-11`; five sizes; prepared/post-publish text. |
| `scripts/release-preview` | PREVIEW.md/REVISION five-size scope | ✓ VERIFIED | `:82`, `:97-98`; packaging unchanged (only `consumer-io.pce`). |
| `docs/releases.md` | five-size scope + `v1.6-preview.1` | ✓ VERIFIED | `:22-23`, `:54-62`. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `stage_libretro`/`stage_libfuturo` | `ds_runner --emit plain-128k`/`plain-512k` | stage scratch emit | ✓ WIRED | `scripts/check:2921-2930`, `:3336-3345`; emitted bytes measured as 131072/524288. |
| emitted bytes | harness/fit-check `--check-sizes` | real `retro_load_game` / `lf_load` | ✓ WIRED | Size log digests are equal across two independent loads/runs. |
| harness/fit-check markers | `scripts/*-check --sizes` | exact-line checker | ✓ WIRED | Both stages judge the log; mutations fail closed. |
| `scripts/docs-check` | v1.6 report | `report_rules` claim + E0-table awk | ✓ WIRED | `:366-437`; `docs-claims` PASS; scratch E0 test passes. |
| `scripts/release-preview` heredocs | PREVIEW.md/REVISION scope | fixed heredoc text | ✓ WIRED | Five sizes named; colours and input mapping unchanged. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| libretro harness size log | `frame_digest`/`audio_digest` | real `retro_load_game` + `retro_run` over emitted bytes | Yes (two independent SHA-256 digests compared) | ✓ FLOWING |
| LibFuturo fit-check size log | `frame_digest`/`audio_digest` | real `lf_load` + `lf_advance` over emitted bytes | Yes (two independent SHA-256 digests compared) | ✓ FLOWING |
| v1.6 report | five sizes / E0 table | prose authored from the verified gate results | Yes | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| libretro size mode loads both sizes twice with equal digests | `sh scripts/check --stage libretro` | `CHECK libretro PASS`; two exact `LIBRETRO_SIZE` lines + summary | ✓ PASS |
| libretro negatives load-bearing | `sh scripts/check --stage libretro-negatives` | `CHECK libretro-negatives PASS`, `controls=14`, 0 broken | ✓ PASS |
| libfuturo size mode loads both sizes twice with equal digests | `sh scripts/check --stage libfuturo` | `CHECK libfuturo PASS`; two exact `LF_SIZE` lines + summary | ✓ PASS |
| libfuturo negatives load-bearing | `sh scripts/check --stage libfuturo-negatives` | `CHECK libfuturo-negatives PASS`, `controls=14`, 0 broken | ✓ PASS |
| checkers fail closed on mutations | remove 512K line / `sizes=1` | exit 1 with `reason=size_count_1` / `reason=size_result` | ✓ PASS |
| sample logs canonical | `scripts/*-check --sizes --sample` then `--sizes` | `LIBRETRO_RESULTS ok` / `LIBFUTURO_RESULTS ok` | ✓ PASS |
| docs rules enforced | `docs-claims`, scratch E0, `--selftest mutation-docs-claim-word` | PASS / `EXPECT_OK` / `SELFTEST RESULT PASS` | ✓ PASS |
| full gate green | `sh scripts/check` | 74/74 PASS, `CHECK RESULT PASS`, no FAIL/ERROR | ✓ PASS |

### Probe Execution

SKIPPED — no `scripts/*/tests/probe-*.sh` and no PLAN/SUMMARY probe declarations; this phase's runnable checks are the gate stages above, which were executed.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| INT-01 | 20-01-PLAN | libretro adapter loads and boots 128 KiB and 512 KiB within its existing cap; harness observes deterministic frames and audio | ✓ SATISFIED | `libretro` stage PASS; `LIBRETRO_SIZE` markers with equal digests for 131072/524288. |
| INT-02 | 20-01-PLAN | LibFuturo adapter/fit-check accepts the new sizes through the public API; evidence labelled E0 integration | ✓ SATISFIED | `libfuturo` stage PASS; `LF_SIZE` markers with equal digests; `LF_COMPARE` 60-frame unchanged; E0 labels. |
| DOC-01 | 20-01-PLAN | README, rolling roadmap, integration report and release notes state the new scope under E0, no accuracy/compatibility/adoption claim | ✓ SATISFIED | v1.6 report + docs-check E0 table/claim rules; README/ROLLING-ROADMAP/releases.md/release-preview five-size E0 text; no withheld claim word. |
| DOC-02 | 20-01-PLAN | `v1.6-preview.1` ships the new size classes for a Deck smoke test | ✓ SATISFIED (prepared) | Release text and `docs/releases.md` command `sh scripts/release-preview v1.6-preview.1` ready; packaging attaches module/.info/consumer-io.pce/SHA256SUMS/REVISION/PREVIEW.md with E0-only text. The actual publish is the orchestrator's post-verification action (not a gap), and the Deck smoke test is recorded under Human Verification. |

No orphaned requirements: `REQUIREMENTS.md` maps exactly INT-01, INT-02, DOC-01, DOC-02 to Phase 20, and the plan claims all four.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | None | — | No `TBD`/`FIXME`/`XXX`, no stub, no hollow data path in the phase's files. The negative-control `sed`/`grep` mutations in `scripts/check` are intentional fail-closed controls, not stubs. |

### Test Quality Audit

| Test | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
| ---- | ---------- | ------ | ------- | -------- | --------------- | ------- |
| libretro/fit-check size stages + negatives | INT-01, INT-02 | Yes | None | No — checker judges harness output; the two-load digest equality is the declared E0 repeatability property, not a correctness oracle | Behavioral | ✓ PROVEN |
| docs-claims + scratch E0 + selftest | DOC-01 | Yes | None | No | Behavioral | ✓ PROVEN |

**Disabled tests on requirements:** 0. **Circular patterns:** 0 (the digest check intentionally measures repeatability, which is the E0 contract). **Insufficient assertions:** 0.

### Decision Coverage

Skipped — the phase has no `*-CONTEXT.md` with a `<decisions>` block.

### Human Verification Required

#### 1. Deck smoke test of the new sizes (post-publish)

**Test:** After the orchestrator publishes `v1.6-preview.1`, load Dead Moon (512 KiB), Blodia (128 KiB) and Boxyboy (128 KiB) on a Steam Deck through the released libretro module.
**Expected:** Each image loads within the existing 1 MiB cap; the run reports load success and any diagnostic lines. This is a Deck smoke test of the shipped preview, not an accuracy, compatibility or support verdict.
**Why human:** The real frontend, real games and owner hardware are outside the gate; the gate proves only the adapter load path with synthetic images (`20-VALIDATION.md` manual-only verification).

**Post-verification hand-off (not a gap):** The orchestrator runs `sh scripts/release-preview v1.6-preview.1` from the verified commit and then updates `.planning/ROLLING-ROADMAP.md` to `v1.6-preview.1 published`. The release text is ready and `docs/releases.md` names the command; the publish is intentionally outside this verification.

### Gaps Summary

None. All seven must-have truths are VERIFIED against the codebase and exercised by the real gate: both adapters load the emitted 128 KiB and 512 KiB images twice with equal independent frame and audio digests, the checkers require the exact sizes and fail closed on the removed-512K and wrong-summary mutations (`controls=14`), the v1.6 report and docs-check enforce the five-size E0 scope, and the full gate is `CHECK RESULT PASS` (74/74) with only the eleven declared files plus `.planning/` changed. The only outstanding item is the manual Deck smoke test, which is downstream of the orchestrator's publish action.

---

_Verified: 2026-12-11T09:17:13Z_
_Verifier: Claude (gsd-verifier)_
