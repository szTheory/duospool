# Phase 16: Evidence and Documentation - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 7 new/modified surfaces (3 new files/dirs, 4 edits)
**Analogs found:** 7 / 7

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `docs/integration/v1.5-integration-report.md` (new) | documentation (durable evidence record) | static prose consumed by a checker | `docs/integration/libfuturo/README.md` + `docs/ci-timings.md` | role-match |
| `README.md` (edit) | documentation (entry-point index) | static prose, gate-scanned | `README.md` sections at `:110-157`, `:159-166` | exact (same file) |
| `docs/ci-timings.md` (edit, append) | documentation (measurement of record) | static prose table | `docs/ci-timings.md:1633-1695` (Phase 6), `:1696-1711` (Phase 11) | exact |
| `scripts/docs-check` (edit) | checker (static rule) | batch scan of one file | `scripts/docs-check:127-145` (claim scan), `:233-352` (LFM block) | exact |
| `tests/docs/report-claim-word/` (new control root) | test fixture (negative mini-root) | request-response (checker invoked with `--root`) | `tests/docs/claim-word/` + `tests/docs/lfm-claim-word/` | exact |
| `tests/docs/ok-report/` (new control root) | test fixture (positive mini-root) | request-response | `tests/docs/ok-supported/` / `tests/docs/ok-docs/` | exact |
| `scripts/check` (edit: notice helpers, negatives, selftest) | gate stage (fail-closed shell) | request-response + batch | `scripts/check:2988-3028` (`libfuturo_readme_ok`), `:3045-3057`, `:3207-3219`, `:4665-4691` | exact |

All analog paths are git-tracked (verified with `git ls-files -- <path>`): `docs/ci-timings.md`, `scripts/docs-check`, `scripts/check`, `tests/docs/claim-word/README.md`, `hosts/libretro/libretro.h`, `hosts/libfuturo/libfuturo.h`.

## Pattern Assignments

### `docs/integration/v1.5-integration-report.md` (documentation, static prose)

**Analog:** `docs/integration/libfuturo/README.md` (durable integration doc) and `docs/ci-timings.md` (durable measurement record). Do **not** copy contract literals from `hosts/*/README.md`; link them.

**SPDX header pattern** (`docs/ci-timings.md:1-2`; `docs/integration/libfuturo/README.md:1-2` uses `0BSD` for that record — the report uses the project default):
```markdown
<!-- SPDX-License-Identifier: MIT OR Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
```

**E0 label pattern** (`docs/integration/libfuturo/README.md:24-26`):
```markdown
- The verdict (`fits-r1`, `candidate-mismatch`, `unknown`) is a reading of the arithmetic and the pins. Every row says that fit is not accuracy, compatibility or
  qualification. All figures here are evidence tier E0 (repeatability).
```

**Owner-recorded E0 definition to quote, not paraphrase** (`docs/decisions/0008-evidence-tier-policy.md:30-32`, verbatim):
```markdown
- E0 proves repeatability only and never counts toward `supported`.
- E4 never backs a correctness claim and never counts toward `supported`, alone or combined with E0.
- A `supported` entry needs at least one E1, E2 or E3 item.
```

**Ledger omission rationale** (`ledger/SCHEMA.md:43-46`):
```markdown
## `supported` rules (D-22, D-29)

- At least one E1, E2 or E3 evidence item. E0 and E4 never count, alone or combined (SUPPORTED_NO_QUALIFYING_EVIDENCE).
```

**Provenance-id prose rule** (`scripts/provenance-check:58-59`; marker regex is line-leading only, so write ids in backticks, never as a `* Provenance: PROV-…` bullet):
```text
^[[:space:]]*(//|#|;|\*|/\*)[[:space:]]*Provenance: PROV-[0-9]{4}
```

**Evidence table row shape required by CONTEXT** (every row carries `Tier = E0` and a "Does not prove" cell; no bare `PASS`):
```markdown
| Observation | Tier | Result | Does not prove |
|---|---|---|---|
| `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only` | E0 | the stage printed its ok marker | accuracy, compatibility or support |
```

**Vendored-notice facts to cite** (do not copy a third hex copy; cite `PROVENANCE.md:17-31` and `:33-47`):
- `hosts/libretro/libretro.h:1` = `/* Provenance: PROV-0001 */`; `:13` = `* @copyright Copyright (C) 2010-2024 The RetroArch team`; `:15` = `* Permission is hereby granted, free of charge,`. Upstream body `469b0fbe…` (384327 bytes); measured local `4abe7890…`.
- `hosts/libfuturo/libfuturo.h:1-3` = marker, `/* SPDX-License-Identifier: Apache-2.0 */`, pin-pointer line. Upstream body `f02dfea3…` (16264 bytes); measured local `941f2120…`.
- Upstream LibFuturo has no copyright line; record "Apache-2.0 notice preserved" as the SPDX line plus root `LICENSE-APACHE`, and state that interpretation.

**Gate markers to quote** (`scripts/check:2854`, `:3088`, `:2978`, `:3221`):
```text
LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only
LIBFUTURO_STAGE ok frames=60 evidence=E0-repeatability-only
LIBRETRO_NEG_RESULT ok controls=8 evidence=E0-repeatability-only
LIBFUTURO_NEG_RESULT ok controls=10 evidence=E0-repeatability-only
```
Control counts will change if notice controls are added; let the final run supply the number or quote only the `LIBRETRO_NEG_RESULT ok` prefix.

**Rights/dependency facts already run this session** (re-run for the report's dated record):
```sh
git grep -n -E 'GPL|General Public License|AGPL|LGPL' -- src include hosts consumer api packaging   # exit 1, no output
nm -u build/gate/libduospool.a | awk '{print $NF}' | grep -v ':$' | sed 's/^_//' | sort -u | grep -v '^ds_'
otool -L build/gate/hosts/libretro/duospool_libretro.dylib   # /usr/lib/libSystem.B.dylib only
```
Automated proofs to cite: `core-boundary` (`SCANNED sources=… objects=… api=1` / `STATUS core-boundary ok`) and `public-api` (`API_UNDEF`).

---

### `README.md` (documentation, gate-scanned prose)

**Analog:** the same file. Insert `## Host adapters` after `## Native macOS local play (installed-only)` (`README.md:110`) and before `## Where things are` (`README.md:159`). Do not touch `## Status` (`:9-80`).

**Verified section text** (researched clean against `scripts/docs-check`; no claim word, no LED id in a `Supported entries` paragraph):
```markdown
## Host adapters

Two host adapters sit over the public C API, both under `hosts/`, both limited to
the project-owned 0BSD `consumer_io` fixture. Each is a host layer: it does no
file I/O, never blocks, and spawns no thread.

- `hosts/libretro/` is a loadable libretro core that presents one complete video
  frame per `retro_run` and declares its geometry, frame rate and audio rate to
  the frontend. Its fixed contract, harness and evidence limit are in
  [hosts/libretro/README.md](hosts/libretro/README.md).
- `hosts/libfuturo/` is a fit-check adapter for the local/unpushed LibFuturo pin
  `f13f3a8`, presenting one fixed frame per `lf_advance`. It is not adoption and
  it has no stable ABI. Its contract, limits and evidence limit are in
  [hosts/libfuturo/README.md](hosts/libfuturo/README.md).

Every adapter result is E0 repeatability and integration evidence only. A
matching digest, a complete frame or a gate PASS does not establish accuracy,
compatibility or a support claim. The ledger gains no entry and the claim
inventory gains no row, because an E0 result cannot qualify an entry for
`supported` and an adapter result is host integration, not a named hardware
behaviour. That omission is deliberate.
```

**"Where things are" bullet pattern** (`README.md:159-166`, current text):
```markdown
## Where things are

- `docs/decisions/` holds the decision records and their index.
...
- `docs/integration/` holds the mismatch record of the outside C interface; `docs/ci-timings.md` records the gate timings.
...
```
Add one `hosts/` bullet and extend the existing `docs/integration/` bullet (`:164`) to name the report.

**Constraints this edit must not break:**
- `DOC_NO_GATE_README` requires the whole line `sh scripts/check` (`scripts/docs-check:79`); leave the `## Local gate` block (`README.md:82-86`) alone.
- `DOCS_TOOL_MISSING` requires every `scripts/preflight:20` tool word (`scripts/docs-check:100-125`); leave the tool-prerequisite paragraph (`README.md:152-157`) alone.
- `DOCS_PROFILE_SUPPORT` reads only `## Status` to the next `## ` (`scripts/docs-check:205-210`) and requires ten fixed strings (`:218-229`); do not insert a `##` heading inside `## Status`.
- Do not start a line with `Supported entries` (`scripts/docs-check:157-169`).

---

### `docs/ci-timings.md` (documentation, measurement record)

**Analog:** the two existing "local, not CI" sections in the same file.

**Phase 6 shape** (`docs/ci-timings.md:1633-1637`):
```markdown
## Phase 6 close-out (plan 06-10; local runs, not CI runs)

CI for Phase 6: unverified. No push is authorised, so no Phase 6 commit has run on a GitHub runner and this section makes no CI claim. Every run is E0 repeatability and no time here is a pass or fail criterion ...
```

**Phase 11 shape** (`docs/ci-timings.md:1696-1711`):
```markdown
## Phase 11 plan 11-06 timing (local, not CI)

... Stage seconds are whole-second gate measurements; differences within one second are measurement resolution, not a demonstrated speed change.

| Reading | Tree | `consumer-proof` | `consumer-negatives` | Context |
|---------|------|-----------------|----------------------|---------|
...
Measurements ran on the shared Darwin arm64 development host: macOS 26.6.2, Apple clang 21.0.0, CMake 4.4.3, Ninja 1.13.2 and pkgconf 3.0.9. The build tree was warm. ...
```

Append after line 1711 (end of file). Record date, commit, machine, load, and whole-second resolution. Current adapter rows in `build/gate/results.tsv` are `libretro 3`, `libretro-negatives 3`, `libfuturo 3`, `libfuturo-negatives 4` (re-measure; do not copy). State `native-host` is macOS-only and is not a CI cost.

---

### `scripts/docs-check` (checker, batch scan)

**Analog:** the claim scan (`:127-145`) and the LFM block (`:233-352`). Add the new rule after the LFM block and before `sort -u "$viol0" > "$viol"` (`:354`).

**Header/code list pattern** (`scripts/docs-check:8-32`) — add one code line in the same `CODE  detail` form:
```text
DOCS_REPORT_CLAIM_WORD  ROOT/docs/integration/v1.5-integration-report.md contains a withheld claim word (same expression and boundaries as DOCS_CLAIM_WORD; no quoted allowance).
```

**Reuse `$claim_re`, do not copy it** (`scripts/docs-check:131`):
```sh
claim_re='(^|[^a-z0-9_])(accurate|cycle-accurate|interrupt-accurate|pad-accurate|hardware-verified|compatible|supports tg-16|supports pc engine|boots|passes the cpu tests|renders correctly|displays correctly|plays games|band-limited|sounds correct|plays music|authentic sound)([^a-z0-9_]|$)'
```

**Rule shape — one shell line, guarded, tagged** (must be a single line so the selftest can delete it without leaving an empty `if`/`for` body; see `scripts/docs-check:239` for the guarded-skip precedent):
```sh
# v1.5 integration report (plan 16): E0-only prose and no withheld claim word.
# Skipped when ROOT has no report, so every docs mini-root keeps passing.
rpt_rel=docs/integration/v1.5-integration-report.md
if [ -f "$root/$rpt_rel" ]; then awk -v re="$claim_re" -v rel="$rpt_rel" 'tolower($0) ~ re { printf "%s\tDOCS_REPORT_CLAIM_WORD\t%d\t%s\n", rel, NR, "a withheld claim word" }' "$root/$rpt_rel" >> "$viol0"; fi # rule-report-claim
```

**Violation row format** (`addv` at `:72`, printed at `:368`): `FILE<TAB>CODE<TAB>LINE<TAB>DETAIL`.

**`--expect` contract** (`:356-366`): a met expectation prints exactly `EXPECT_OK` and exits 0; a mismatch prints `EXPECT_MISMATCH wanted '…' got '…'` and exits 1. A silent exit 0 is refused by `checker` in `scripts/check:35-43`.

---

### `tests/docs/report-claim-word/` (negative mini-root)

**Analog:** `tests/docs/claim-word/` for the triple + `EXPECT`; `tests/docs/lfm-claim-word/` for a mini-root that carries a nested `docs/` tree.

**Required files** (`tests/docs/claim-word/`):
```text
tests/docs/report-claim-word/README.md
tests/docs/report-claim-word/AGENTS.md
tests/docs/report-claim-word/scripts/check
tests/docs/report-claim-word/EXPECT
tests/docs/report-claim-word/docs/integration/v1.5-integration-report.md
```

**Stub `scripts/check`** (`tests/docs/claim-word/scripts/check`, exact content):
```sh
#!/bin/sh
# usage: sh scripts/check [--selftest [NAME] | --stage NAME] [--timing]
exit 0
```

**`EXPECT`** (`tests/docs/claim-word/EXPECT`): one line, `DOCS_REPORT_CLAIM_WORD`.

**README.md shape** (`tests/docs/claim-word/README.md`): must hold the whole line `sh scripts/check`, the `## Status` heading and the `Flags: --selftest, --stage and --timing.` line. Put the withheld word only in the nested report, e.g. `The adapters are compatible with the frontend.`

**Registration:** none needed. `stage_docs_claims_negatives` already globs `tests/docs` (`scripts/check:2117`):
```sh
run_controls --ok-prefix --require-negative --need HARNESS_NO_FILE @DIR@scripts/check tests/docs tests/docs sh "$here/docs-check" --root @DIR@ @EXPECT@ || dc_rc=$?
```

---

### `tests/docs/ok-report/` (positive mini-root)

**Analog:** `tests/docs/ok-supported/` / `tests/docs/ok-docs/`.

**Required files:** the same triple plus `docs/integration/v1.5-integration-report.md`; no `EXPECT` (the `ok-` prefix means must-pass). The report's only claim sentence should be clean, e.g. `Every result is E0 repeatability and integration evidence only. It does not state accuracy, compatibility, or a support claim.` The README must retain `sh scripts/check`, `## Status`, and the `Flags:` line as in `tests/docs/ok-docs/README.md`.

---

### `scripts/check` (gate stages, fail-closed shell)

**Analog A: helper shared by stage and negatives** — `libfuturo_readme_ok` (`scripts/check:2988-3028`):
```sh
libfuturo_readme_ok() {
  lf_rm=$1
  if [ ! -f "$lf_rm" ]; then
    echo "HARNESS_ERROR $lf_rm is missing"
    return 2
  fi
  for lf_req in ...; do
    if ! grep -Fq "$lf_req" "$lf_rm"; then
      echo "HARNESS_ERROR $lf_rm lacks: $lf_req"
      return 2
    fi
  done
  ...
  return 0
}
```
Call site in `stage_libfuturo` (`:3087`): `libfuturo_readme_ok hosts/libfuturo/README.md || return 2`.

**Analog B: existing vendored-hash/marker check** — `stage_libfuturo` (`:3045-3057`):
```sh
if command -v sha256sum > /dev/null 2>&1; then
  lf_body=$(tail -n +4 hosts/libfuturo/libfuturo.h | sha256sum | awk '{ print $1 }')
else
  lf_body=$(tail -n +4 hosts/libfuturo/libfuturo.h | shasum -a 256 | awk '{ print $1 }')
fi
if [ "$lf_body" != "f02dfea378c724a1ba752ec262604d2c937cb6140f155889e5314dcc18d4bc9c" ]; then
  echo "HARNESS_ERROR the vendored libfuturo.h body hash does not match PROV-0002"
  return 2
fi
if [ "$(sed -n '1p' hosts/libfuturo/libfuturo.h)" != "/* Provenance: PROV-0002 */" ]; then
  echo "HARNESS_ERROR hosts/libfuturo/libfuturo.h does not start with the PROV-0002 marker"
  return 2
fi
```

**Analog C: stage `_negatives` baseline-then-mutate** — `stage_libfuturo_negatives:3207-3219`:
```sh
cp hosts/libfuturo/README.md "$lf_neg/README.md"
if ! libfuturo_readme_ok "$lf_neg/README.md" > "$lf_neg/readme-ok.out" 2>&1; then
  cat "$lf_neg/readme-ok.out"
  lf_bad=1
  echo "CONTROL BROKEN libfuturo-readme-baseline"
fi
{ cat "$lf_neg/README.md"; echo "This adapter is compatible with the profile."; } > "$lf_neg/README-claim.md"
if libfuturo_readme_ok "$lf_neg/README-claim.md" > "$lf_neg/readme-claim.out" 2>&1; then
  lf_bad=1
  echo "CONTROL BROKEN libfuturo-readme-claim"
fi
```

**Analog D: stage `libretro` .info required-line loop** (`:2847-2854`) — insert the new notice call just before the summary marker:
```sh
for lr_info_line in ...; do
  if ! grep -qxF "$lr_info_line" hosts/libretro/duospool_libretro.info; then
    echo "HARNESS_ERROR hosts/libretro/duospool_libretro.info lacks: $lr_info_line"
    return 2
  fi
done
echo "LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only"
```
Add `libretro_notice_ok hosts/libretro/libretro.h || return 2` before the `echo`.

**New helper (libretro), defined beside `libfuturo_readme_ok` at `:2988`** — exact header facts from `hosts/libretro/libretro.h:1,13,15`:
```sh
# libretro_notice_ok FILE: the vendored libretro.h keeps its PROV-0001 marker,
# the upstream body hash, and the MIT grant. A missing file or any drift is a
# harness error (2), never a pass.
libretro_notice_ok() {
  lr_n=$1
  [ -f "$lr_n" ] || { echo "HARNESS_ERROR $lr_n is missing"; return 2; }
  [ "$(sed -n '1p' "$lr_n")" = "/* Provenance: PROV-0001 */" ] || { echo "HARNESS_ERROR $lr_n does not start with the PROV-0001 marker"; return 2; }
  if command -v sha256sum > /dev/null 2>&1; then
    lr_b=$(tail -n +2 "$lr_n" | sha256sum | awk '{ print $1 }')
  else
    lr_b=$(tail -n +2 "$lr_n" | shasum -a 256 | awk '{ print $1 }')
  fi
  [ "$lr_b" = "469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da" ] || { echo "HARNESS_ERROR the vendored libretro.h body hash does not match PROV-0001"; return 2; }
  grep -Fq 'Permission is hereby granted, free of charge,' "$lr_n" || { echo "HARNESS_ERROR $lr_n lacks the MIT grant sentence"; return 2; }
  grep -Fq 'Copyright (C) 2010-2024 The RetroArch team' "$lr_n" || { echo "HARNESS_ERROR $lr_n lacks the upstream copyright line"; return 2; }
  return 0
}
```

**New helper (libfuturo)** — move the `:3045-3057` checks into `libfuturo_notice_ok FILE` and add the two missing notice lines (exact literals from `hosts/libfuturo/libfuturo.h:2-3`):
```sh
  [ "$(sed -n '2p' "$lf_n")" = "/* SPDX-License-Identifier: Apache-2.0 */" ] || { echo "HARNESS_ERROR $lf_n does not carry the Apache-2.0 SPDX line"; return 2; }
  grep -Fqx '/* libfuturo.h - pinned LibFuturo source API, local/unpushed pin f13f3a8 (include/libfuturo/libfuturo.h); Apache-2.0 licence and hashes: see PROVENANCE.md (PROV-0002). */' "$lf_n" || { echo "HARNESS_ERROR $lf_n does not carry the PROV-0002 pin pointer"; return 2; }
```

**Negative controls for the notices** — mirror the `libfuturo_readme_ok` baseline-then-mutate pattern above. In `stage_libretro_negatives` (after the eight existing controls, before the `for lr_ctl` reason loop at `:2922`) copy the real header to `$lr_neg/notice.h`, assert baseline passes, then:
```sh
tail -n +2 hosts/libretro/libretro.h > "$lr_neg/notice-no-marker.h"      # marker removed -> reject
awk 'NR==15 { sub(/free of charge/, "free of charGe") } { print }' hosts/libretro/libretro.h > "$lr_neg/notice-body.h"   # body byte -> hash reject
```
Mirror in `stage_libfuturo_negatives` with an SPDX-line mutation and a pin-pointer mutation. Each control sets `lr_bad`/`lf_bad` and prints `CONTROL BROKEN <name>` when the helper still returns 0. Update the summary counts (`:2978`, `:3221`) to match the number of added controls (currently 8 and 10).

**Analog E: selftest pair** — `mutation-docs-claim-word` loop (`scripts/check:4665-4691`). Extend the `cw_pair` list at `:4668`:
```sh
for cw_pair in claim-word:DOCS_CLAIM_WORD:rule-claim-word claim-word-quoted:DOCS_CLAIM_WORD:rule-claim-word report-claim-word:DOCS_REPORT_CLAIM_WORD:rule-report-claim supported-list:DOCS_SUPPORTED_LIST:rule-supported-list supported-meaning:DOCS_SUPPORTED_MEANING:rule-supported-meaning; do
```
The loop derives `cw_root="tests/docs/$cw_case"`, so the case name must equal the directory name; the tag must appear on the one-line rule (`# rule-report-claim`).

**Exit-class convention** (`scripts/check:35-43`, `:6160-6122`): 0 pass, 1 violation/control broken, 2 harness error; a missing artifact or tampered vendored file is 2, matching the existing body-hash mismatch.

---

## Shared Patterns

### Evidence tier labelling (E0)
**Source:** `docs/decisions/0008-evidence-tier-policy.md:30-32`; `ledger/SCHEMA.md:43-46`
**Apply to:** the report's every table row, the README adapter section, the ci-timings section, and every new stage summary marker.
Every result is E0 repeatability/integration only; no hash, frame, or gate PASS is a verdict. Never present an adapter result as accuracy, correctness, compatibility, or support.

### Claim-word enforcement (single expression)
**Source:** `scripts/docs-check:131` (`$claim_re`)
**Apply to:** the report rule and all authored prose. Reuse the expression; do not fork it. A hyphen is a boundary, a letter is not. Do not quote a withheld word outside the README policy lines.

### Fail-closed checker/stage contract
**Source:** `scripts/check:35-43` (`checker`), `:6089-6122` (`run_stage`)
**Apply to:** every new helper and control. A silent exit 0 is `CHECKER_DEAD`; a missing artifact is `HARNESS_ERROR`; a violation is exit 1. A passing stage surfaces its `*_STAGE ok` / `*_NEG_RESULT ok` summary line.

### Control harness (`run_controls`)
**Source:** `scripts/check:73-178`
**Apply to:** all `tests/docs/*` controls. `ok-*` cases must pass without `EXPECT`; every other case needs a non-empty `EXPECT`; `--require-negative` refuses an empty negative set. No new loop.

### Measurement of record
**Source:** `docs/ci-timings.md:1633-1711`; `scripts/check:6098-6111`
**Apply to:** the new ci-timings section. Measure one full `sh scripts/check --timing` on a warm tree; read adapter rows from that run's `build/gate/results.tsv`; record date, commit, machine, load; whole seconds only; no CI claim or projection.

### Vendored-header provenance
**Source:** `PROVENANCE.md:17-31` (PROV-0001), `:33-47` (PROV-0002)
**Apply to:** report rights section and the two notice helpers. The stage assertion is the hash authority; `provenance-check` enforces structure, not hash values.

## No Analog Found

None. Every surface has a close, git-tracked analog in the repository.

## Metadata

**Analog search scope:** `scripts/`, `tests/docs/`, `docs/`, `README.md`, `hosts/`, `ledger/`, `PROVENANCE.md`
**Files scanned:** `scripts/docs-check`, `scripts/check` (stages, controls, selftest, run_stage), `README.md`, `docs/ci-timings.md`, `docs/integration/libfuturo/README.md`, `hosts/libretro/README.md`, `hosts/libfuturo/README.md`, `hosts/*/lib*.h` heads, `PROVENANCE.md`, `docs/decisions/0008-evidence-tier-policy.md`, `ledger/SCHEMA.md`, `tests/docs/claim-word/`, `tests/docs/ok-supported/`, `tests/docs/ok-docs/`, `tests/docs/lfm-*`
**Pattern extraction date:** 2026-12-10
