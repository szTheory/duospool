---
phase: 13-adapter-ready-hygiene
plan: "03"
subsystem: docs
tags: [libfuturo, docs-check, contract-ref, local-pin, gate-fixtures]

# Dependency graph
requires:
  - phase: 13-adapter-ready-hygiene
    provides: gate scripts and docs-check grammar from earlier phases
provides:
  - "MISMATCHES.tsv rows LFM-01..LFM-11 verified with a non-durable local:f13f3a8 contract_ref"
  - "docs-check accepts the local:<pin> contract_ref first field while keeping FILE/SHA-256/DATE load-bearing; per-line cap raised 399->520"
  - "gate-tested positive fixture for the local: shape and two boundary negative controls"
  - "LibFuturo README records no durable public ref, both SHA-256 values, the read date, and the re-verify requirement"
affects: [15-libfuturo-fit-check]

actuals:
  tokens: 9132
  tasks: 2
  commits: 2
plan_head_before: 476792835f40702820a58fad8091920f0d1bb7bb
plan_head_after: 7ab34ab6a0764ab05e20ff59667fa8fed996d955

tech-stack:
  added: []
  patterns:
    - "Contract-ref first field is a parenthesized alternation inside the good conjunction, so np==4/FILE/SHA-256/DATE stay load-bearing for both ref forms"
    - "Boundary negative control pads a well-formed row to one char over the cap to prove the length rule is live"

key-files:
  created:
    - tests/docs/ok-lfm-local-verified/docs/integration/libfuturo/MISMATCHES.tsv
    - tests/docs/lfm-over-length/docs/integration/libfuturo/MISMATCHES.tsv
    - tests/docs/lfm-malformed-local/docs/integration/libfuturo/MISMATCHES.tsv
  modified:
    - docs/integration/libfuturo/MISMATCHES.tsv
    - docs/integration/libfuturo/README.md
    - scripts/docs-check

key-decisions:
  - "Literal local: token (Option B) chosen and gate-tested: docs-check accepts ^local:[0-9a-f]+$ as field 1 inside the conjunction"
  - "Header SHA goes in each row's contract_ref; the docs/contract.md SHA is recorded once in the README (four-field grammar holds one FILE + one SHA)"
  - "lf_side left unchanged on every row to stay within the 520-char cap (LFM-06 has 1 char headroom) and to honour do-not-change fields 1-7"

patterns-established:
  - "A verified local pin is explicit about its non-durability; the gate refuses a local: ref with a malformed SHA-256"

requirements-completed: [DOC-01]

coverage:
  - id: D1
    description: "All 11 LibFuturo MISMATCHES rows are verified against local pin f13f3a8 with a local: contract_ref; lf_source keeps the secondhand origin; docs-check accepts the local: form and still refuses a verified row with no/malformed ref"
    requirement: DOC-01
    verification:
      - kind: integration
        ref: "sh scripts/docs-check"
        status: pass
      - kind: integration
        ref: "sh scripts/check --stage docs-claims"
        status: pass
      - kind: integration
        ref: "sh scripts/docs-check --root tests/docs/lfm-malformed-local --expect LFM_VERIFIED_NO_REF"
        status: pass
    human_judgment: false
  - id: D2
    description: "LibFuturo README records no durable public ref, pin f13f3a8, header and docs/contract.md SHA-256, read date, and the re-verify-before-reliance requirement, using no withheld claim word; a positive fixture gate-tests the local: shape"
    requirement: DOC-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage docs-claims"
        status: pass
      - kind: integration
        ref: "sh scripts/check --stage docs-claims-negatives"
        status: pass
      - kind: integration
        ref: "sh scripts/docs-check --root tests/docs/lfm-over-length --expect LFM_SHAPE"
        status: pass
    human_judgment: false

duration: ~15 min (approx)
completed: 2026-12-09
status: complete
---

# Phase 13 Plan 03: LibFuturo Local Pin Summary

**LibFuturo fit rows pinned and verified against local header `f13f3a8` with a non-durable `local:` contract_ref, gate-tested through docs-check**

## Performance

- **Duration:** ~15 min (approx; the two task commits span 2026-12-09T16:21–16:24 -05:00)
- **Tasks:** 2
- **Files modified:** 32 (3 hand-edited plus three copied fixture trees whose only Phase 13 edits are the nested record rows and `EXPECT` files)
- **Commits:** 2 task commits

## Accomplishments

- Flipped all 11 `MISMATCHES.tsv` rows from `assumed` to `verified`, each carrying
  `local:f13f3a8|include/libfuturo/libfuturo.h|f02dfea3…|2026-12-09`; `lf_source` stays `secondhand:…` as the historical origin and the header comment no longer claims every row is assumed.
- Extended `scripts/docs-check`: the verified-row first field now accepts `local:[0-9a-f]+` as a parenthesized alternation inside the `good` conjunction (so `np == 4`, non-empty FILE, 64-hex SHA-256 and DATE stay load-bearing), and the per-line cap rose 399 → 520 with a rationale comment and an updated `LFM_SHAPE` diagnostic.
- Added a positive fixture (`tests/docs/ok-lfm-local-verified`) and two boundary negative controls: `lfm-over-length` (521-char row → `LFM_SHAPE`) and `lfm-malformed-local` (non-64-hex SHA → `LFM_VERIFIED_NO_REF`).
- Rewrote the LibFuturo README: rows verified against local pin `f13f3a8` (read 2026-12-09), no durable public ref exists, both SHA-256 values recorded, and the pin must be re-verified before reliance.

## Task Commits

1. **Task 1: Pin the local f13f3a8 contract; accept the local: ref grammar** - `a0f2a9c` (feat)
2. **Task 2: Positive local: fixture + non-durable README section** - `7ab34ab` (feat)

## Files Created/Modified

- `docs/integration/libfuturo/MISMATCHES.tsv` — 11 rows verified, local contract_ref; header comment updated
- `scripts/docs-check` — `local:` alternation, 520-char cap, updated diagnostic
- `docs/integration/libfuturo/README.md` — non-durable pin section, contract-ref form, re-verify requirement
- `tests/docs/ok-lfm-local-verified/` — positive fixture (one verified local: row)
- `tests/docs/lfm-over-length/` — 521-char boundary control (`LFM_SHAPE`)
- `tests/docs/lfm-malformed-local/` — malformed-SHA control (`LFM_VERIFIED_NO_REF`)

## Decisions Made

- Literal `local:` token (CONTEXT lock) implemented as a field-1 alternation inside the conjunction, not a disjunct of the whole expression, so the SHA/FILE/DATE checks still apply to local refs.
- Header SHA per row; `docs/contract.md` SHA in the README (four-field grammar holds one FILE + one SHA).
- Row `lf_side` text left unchanged: honours "do not change fields 1-7" and keeps LFM-06 at 519 chars (1 under the cap).

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- DOC-01 complete: the record is refreshed against the local pin and gate-tested; Phase 15 can consume the verified rows.
- The pin (`f13f3a8`) is unpushed and subject to rewrite; re-verify both SHA-256 values before any reliance.

---
*Phase: 13-adapter-ready-hygiene*
*Completed: 2026-12-09*

## Self-Check: PASSED

- All three created fixture records and the three hand-edited files exist on disk.
- Task commits a0f2a9c and 7ab34ab and metadata commit 2d76af7 are ancestors of HEAD.
- `sh scripts/docs-check`, `sh scripts/check --stage docs-claims`, `sh scripts/check --stage docs-claims-negatives`, `--root tests/docs/lfm-over-length --expect LFM_SHAPE`, and `--root tests/docs/lfm-malformed-local --expect LFM_VERIFIED_NO_REF` all passed.
