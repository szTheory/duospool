# Deferred items — Phase 14 (plan 14-04)

## Pre-existing full-gate failure: rights-tree flags planning docs

`sh scripts/check` (full run, 2026-12-10) ends `CHECK RESULT FAIL` because the
`rights-tree` stage (`scripts/rights-check`) flags two tracked planning files:

- `.planning/STATE.md` — `ROMLIKE_BINARY 0 UTF8` (invalid UTF-8)
- `.planning/phases/14-libretro-core/14-01-PLAN.md` — `ROMLIKE_BINARY 145 LINELEN 4557`

Both conditions exist at the plan base commit `24feff6` (before plan 14-04):
the base `STATE.md` fails `iconv -f UTF-8 -t UTF-8`, and the base
`14-01-PLAN.md` line 145 is 4557 bytes. Plan 14-04 touches neither file, so this
is out of scope (deviation scope boundary: pre-existing failures in unrelated
files are not fixed here).

The two new stages are green in the same full run: `CHECK libretro PASS`,
`CHECK libretro-negatives PASS`, and no `CHECK_STAGE_NOT_RUN` line is printed.
  status: acknowledged
