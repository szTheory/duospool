---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
fixed_at: 2026-12-01T00:00:00Z
review_path: /Users/jon/projects/duospool/.planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-REVIEW.md
iteration: 1
findings_in_scope: 5
fixed: 5
skipped: 0
status: all_fixed
---

# Phase 6: Code Review Fix Report

**Fixed at:** 2026-12-01
**Source review:** 06-REVIEW.md
**Iteration:** 1

**Summary:**
- Findings in scope: 5 (WR-01 to WR-05; Info items IN-01 to IN-06 are out of scope)
- Fixed: 5
- Skipped: 0

Edits and commits were made in the main checkout (`workflow.use_worktrees` is false). Verification ran in the main checkout: the full `sh scripts/check` ended `CHECK RESULT PASS` before the last small commit. The full `--selftest` gave 226 PASS and one FAIL (`mutation-run-controls`), which was caused by the WR-04 control. That was fixed in the last commit, and both `mutation-run-controls` and `mutation-licence-sha-tool` then passed. `--stage licence-negatives` also passes. The full gate was not re-run after that last commit, which touched only the `licence-negatives` control. The full selftest was not re-run either.

No machine behaviour changed (D-277): conformance, consumer-proof, and the headless matrix pass unchanged.

## Fixed Issues

### WR-01: `--verify` silently truncates a long directory name

**Files modified:** `src/runner/verify.c`, `scripts/run-check`
**Commit:** a02522f
**Applied fix:** `measure()` and `dsr_verify_dir()` refuse a DIR over 900 bytes (and an empty one) before building any path, and use `%s` in place of `%.900s`. New live control `neg_verify_long_dir` (HEADLESS_NEG): a dot-segment spelling of the good directory over 900 bytes must exit harness_failure with `verify_bad_path`. Checked by hand: the old binary printed `VERIFY outcome=pass` for it, and the fixed one refuses.

### WR-02: `--verify` trusts the manifest's own `expected` flags

**Files modified:** `src/runner/verify.c`, `scripts/run-check`, `scripts/check`, `tests/gate/run-check/expect-mismatch/` (new mini-root: EXPECT, progress.tsv, run.manifest, time.txt)
**Commit:** e14973f
**Applied fix:** The C verifier decodes the request's `expect` list (canonical order only) and requires `expected` of progress, time, video, psg, pcm and both trace tables to match it. The awk verifier (`run-check`) does the same, so the two still agree. A mismatch gives `manifest_shape_request` or `manifest_shape_artifact` in C, and `RUN_MANIFEST_SHAPE` in awk, both harness_failure. Controls: live tamper `strip_expected` (pcm file removed and its table rewritten to not expected, both verifiers must print harness_failure), the static mini-root `expect-mismatch`, and the selftest mutation `mutation-run-check-expect` (the line tagged `rule-expect`).
**Not done (decision):** The identity table is not required to be `expected = "yes"`. The committed mini-roots carry `expected = "no"` for identity, and requiring it would mean committing `identity.record` files into every one. It would also not close the stripped-manifest case for the six request artifacts. A follow-up may tighten it. Status: fixed. It is a logic change in a verifier, so it is flagged as requires human verification.

### WR-03: `duospool_boot` reads the whole request struct before it trusts `struct_size`

**Files modified:** `src/api/duospool.c`, `tests/api/api_test.c`, `tests/api/CASES`
**Commit:** 7a97075
**Applied fix:** When `struct_size` differs, no other field of the request is read. The core is handed `struct_size = 0` and refuses it as `load.request_invalid`, after the memory block was judged. The field copies and `map_bindings` now run only for a matching size. New API case `boot_short_struct` passes a 4-byte heap request. In the sanitize preset it reports a heap-buffer-overflow on the old code and passes on the new. Status: fixed. One consequence: a wrong-size request that also overlaps the instance memory is now refused as `request_invalid` rather than `memory_invalid`, since its content pointer can no longer be read. No test or gate output changed.

### WR-04: `licence-check` hard-requires `shasum`

**Files modified:** `scripts/licence-check`, `scripts/check`
**Commits:** 49b8bed, 142ed16
**Applied fix:** The checker picks `sha256sum` or else `shasum -a 256` once, and exits 2 with `HARNESS_NO_SHA256` when neither exists. Control `licence-no-sha-tool` in the stage `licence-negatives` runs the checker with a PATH that lacks both tools and wants exit 2, that token, and no hash mismatch. The selftest mutation `mutation-licence-sha-tool` proves the control is alive. The second commit gave the control its own scratch root, so it also works inside the `mutation-run-controls` mini-repo.

### WR-05: the bench step in `staged.yml` can pass when its record is missing

**Files modified:** `.github/workflows/staged.yml`, `tests/workflow/ok-staged/.github/workflows/staged.yml`, `tests/workflow/staged-inputs/.github/workflows/staged.yml`, `tests/workflow/staged-matrix/.github/workflows/staged.yml`, `tests/workflow/staged-pull-request/.github/workflows/staged.yml`, `tests/workflow/staged-push/.github/workflows/staged.yml`
**Commit:** 56a0b0f
**Applied fix:** The step now runs `test -s build/bench/bench.toml`, appends the fenced record to `$GITHUB_STEP_SUMMARY` with a redirect (no pipe), and prints the record to the log. The workflow-check mini-roots are byte copies of the real file plus their one mutation, so they were regenerated and the drift control passes.

---

_Fixed: 2026-12-01_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
