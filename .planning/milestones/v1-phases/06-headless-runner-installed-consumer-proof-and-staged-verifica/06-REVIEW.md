---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
reviewed: 2026-12-01T00:00:00Z
depth: standard
files_reviewed: 82
files_reviewed_list:
  - .claude/settings.json
  - .github/workflows/gate.yml
  - .github/workflows/staged.yml
  - CMakeLists.txt
  - CMakePresets.json
  - README.md
  - api/duospool.api
  - consumer/INSTALLED_FILES
  - consumer/build-cc.sh
  - consumer/main.c
  - consumer/run-cli.sh
  - docs/ci-timings-b0.tsv
  - docs/ci-timings-final.tsv
  - docs/ci-timings.md
  - docs/decisions/0009-host-package-format.md
  - docs/decisions/README.md
  - docs/integration/libfuturo/MISMATCHES.tsv
  - docs/integration/libfuturo/README.md
  - include/duospool/duospool.h
  - packaging/duospool.pc.in
  - scripts/audit-history.allow
  - scripts/bench
  - scripts/bench-lint
  - scripts/check
  - scripts/ci-projection
  - scripts/conformance-ingest
  - scripts/consumer-proof
  - scripts/core-boundary-check
  - scripts/core-boundary.allow
  - scripts/docs-check
  - scripts/fuzz
  - scripts/fuzz-check
  - scripts/lib/bench-rules.awk
  - scripts/lib/workflow-rules.awk
  - scripts/licence-check
  - scripts/linux-repro
  - scripts/outcome-sync
  - scripts/pkg-install
  - scripts/preflight
  - scripts/public-api-check
  - scripts/run-check
  - scripts/workflow-check
  - src/api/duospool.c
  - src/core/ds_core.h
  - src/core/ds_obs.h
  - src/core/ds_psg.h
  - src/core/ds_timer.h
  - src/core/ds_vdc.h
  - src/runner/artifact.c
  - src/runner/dsv1.c
  - src/runner/duospool_run.h
  - src/runner/main.c
  - src/runner/outcomes.def
  - src/runner/script.c
  - src/runner/script.h
  - src/runner/script_refusals.def
  - src/runner/verify.c
  - tests/api/CASES
  - tests/api/api_test.c
  - tests/bench/TOYS
  - tests/bench/bench.c
  - tests/bench/bench.h
  - tests/bench/bench_clock.c
  - tests/bench/bench_stats.c
  - tests/bench/workloads.toml
  - tests/conformance/REQUIRED
  - tests/conformance/audiokinds.c
  - tests/conformance/chunkkinds.c
  - tests/conformance/digkinds.c
  - tests/conformance/runner.c
  - tests/conformance/runner.h
  - tests/conformance/scriptkinds.c
  - tests/conformance/vdckinds.c
  - tests/conformance/cases/script_parse_rows.toml
  - tests/conformance/cases/script_refusal_coverage.toml
  - tests/conformance/cases/script_twin_drift_drop.toml
  - tests/conformance/cases/script_twin_drift_move.toml
  - tests/conformance/cases/script_twin_pad_2btn_correct.toml
  - tests/conformance/cases/script_twin_pad_2btn_glitch.toml
  - tests/conformance/cases/script_twin_pad_2btn_late.toml
  - tests/conformance/cases/script_twin_pad_2btn_none.toml
  - tests/conformance/cases/script_twin_pad_2btn_wrong.toml
findings:
  critical: 0
  warning: 5
  info: 6
  total: 11
status: issues_found
---

# Phase 6: Code Review Report

**Reviewed:** 2026-12-01
**Depth:** standard
**Files Reviewed:** 82 (the list above)
**Status:** issues_found

## Summary

I read in full the C that handles untrusted input and the public boundary: `src/runner/script.c`, `dsv1.c`, `artifact.c`, `main.c`, `verify.c`, `src/api/duospool.c`, `include/duospool/duospool.h`, `consumer/main.c`. I also read in full the shell and awk gate files that decide pass or fail: `pkg-install`, `consumer-proof`, `bench`, `bench-lint`, `bench-rules.awk`, `fuzz`, `preflight`, `outcome-sync`, `licence-check`, `ci-projection`, `conformance-ingest`, `workflow-check`, `workflow-rules.awk`, `build-cc.sh`, `run-cli.sh`, both workflows, `CMakeLists.txt` and `duospool.pc.in`. I read `tests/bench/bench.c` and `bench_stats.c` in part. I did not review `scripts/check` (4,969 lines), `run-check`, `docs-check`, `public-api-check` (header only), `core-boundary-check` (allow-list only), `fuzz-check`, `tests/api/api_test.c`, the conformance kind files, the docs or the TSV data line by line.

The input parser is careful. `ds_script_parse` has an overflow-checked number reader, bounded loops, no C-library string calls, and I found no way to read or write out of bounds. The manifest reader in `verify.c` is bounded and canonical. The runner checks every sink count against its capacity and treats lost records as a failure, never as truncation. I found no memory-safety defect that an untrusted `.dsin`, ROM or manifest can trigger. Both workflows pin the one action to a commit, use `contents: read`, set `persist-credentials: false`, and pass event data only through `env`.

The findings are all in the verification layer. `--verify` can be pointed at the wrong directory and can accept a manifest that lists no expected artifacts. One public-API function reads caller memory past the length the caller declared. A few gate scripts fail open or print a misleading "ok".

## Warnings

### WR-01: `--verify` silently truncates a long directory name and verifies a different directory

**File:** `src/runner/verify.c:313` and `src/runner/verify.c:373`
**Issue:** `measure()` and `dsr_verify_dir()` build paths with `snprintf(path, sizeof path, "%.900s/%.40s", dir, name)`. The `%.900s` precision cuts a longer `dir` to 900 bytes. The result is shorter than `sizeof path`, so the `n >= sizeof path` check passes. A DIR of 901 or more characters is therefore never refused. It silently becomes its own first 900 characters, usually an ancestor directory. The verifier then reads `<ancestor>/run.manifest` and its artifacts and can print `VERIFY outcome=pass` about a directory the caller did not name. `artifact.c` handles the same case correctly: `join_path` and `dsr_out_prepare` refuse `dl > 900`. The write side and the verify side therefore disagree about long names, and the verify side fails open.
**Fix:** Refuse the long name before building any path.
```c
if (dir[0] == '\0' || strlen(dir) > 900u) {
    return; /* out->outcome stays harness_failure, reason verify_bad_path */
}
n = snprintf(path, sizeof path, "%s/run.manifest", dir);
```
Use `%s` instead of `%.900s` in `measure()`, with the same length guard.

### WR-02: `--verify` trusts the manifest's own `expected` flags, so a stripped manifest passes with no artifacts checked

**File:** `src/runner/verify.c:275` and `src/runner/verify.c:416`
**Issue:** `parse_manifest` reads `expected = yes|no` for each artifact table and the request's `expect = "..."` list. It never compares them. `dsr_verify_dir` then skips every artifact with `expected = no` (`if (!a->expected) continue;`). It also does not require identity to be expected, although `main.c` always expects it (`id == ART_IDENTITY || ...`). A directory whose artifacts were deleted and whose manifest was edited to `expected = "no"` in every table, keeping `outcome = "pass"`, verifies as pass. The same holds for a manifest that was never written by this runner. The header comment says an expected artifact never reads as a pass without its bytes. That holds only for the artifacts the manifest says it expects. The sha256 digests are internal to the same file, so this is not a security boundary, but the `missing_artifact` guarantee is weaker than documented.
**Fix:** In `parse_manifest`, decode the `expect` string into the same bit set as `parse_expect` in `main.c`. Then require that `expected` of progress, time, video, psg, pcm and trace matches those bits, that `ART_IDENTITY` is always `expected = yes`, and that the two trace tables agree with each other. Return `manifest_shape_artifact` on any difference. Optionally add a verify negative control that flips `expected` to `no`.

### WR-03: `duospool_boot` reads the whole request struct before it trusts `struct_size`

**File:** `src/api/duospool.c:143-154`
**Issue:** Line 143 correctly tests `request->struct_size != sizeof *request`. When it fails, the code only sets `creq.struct_size = 0u`. It then unconditionally copies `profile_id`, `profile_rev`, `mapper`, `byte_order`, `header`, `content`, `length`, `powerup_seed` and `has_seed` from `request` (lines 146-154). It also reads `request->binding_count` and `request->bindings` in `map_bindings` and the `reserved` words. A host that built against an older or smaller `duospool_boot_request` is exactly the case `struct_size` exists for. For that host, the offsets past its struct are out-of-bounds reads of its stack or heap. The header promises that a refused call writes nothing, but it does not license reading memory the caller never declared. `duospool_run` does this correctly and returns before touching the other fields.
**Fix:** If `struct_size` differs, skip every copy and pass a request with `struct_size = 0` and nothing else.
```c
if (request->struct_size != (uint32_t)sizeof *request) {
    creq.struct_size = 0u;          /* refused by the core as load.request_invalid */
} else {
    /* reserved checks, map_bindings, and the field copies */
}
```
Keep the memory-block check first, as the existing comment requires. Add a case to `tests/api/api_test.c` that passes a request whose `struct_size` is smaller than `sizeof`, backed by a short buffer, and runs under ASan.

### WR-04: `licence-check` hard-requires `shasum` while `preflight` accepts `sha256sum` alone

**File:** `scripts/licence-check:77`
**Issue:** `preflight` lists `sha256sum|shasum` as acceptable, and `scripts/fuzz` falls back from `sha256sum` to `shasum -a 256`. `licence-check` calls only `shasum -a 256 ... | awk '{ print $1 }'`. On a host that has `sha256sum` but no `shasum` (a minimal Alpine or busybox image), the pipeline status is awk's, so `got` is empty. The result is a false `LICENSE_HASH_MISMATCH` with an empty detail, which reads like a tampered licence file instead of a missing tool. The script fails closed, but the diagnosis is wrong and the preflight does not prevent it. GitHub's ubuntu image happens to ship `shasum` through perl.
**Fix:** Pick the tool once, as `fuzz` does. If neither exists, exit 2 with `HARNESS_MISSING sha256 tool`.
```sh
if command -v sha256sum >/dev/null 2>&1; then sha_tool=sha256sum; elif command -v shasum >/dev/null 2>&1; then sha_tool="shasum -a 256"; else echo "HARNESS_NO_SHA256" >&2; exit 2; fi
got=$($sha_tool "$root/LICENSE-APACHE" | awk '{ print $1 }')
```

### WR-05: the `bench` step in `staged.yml` can pass when its record is missing

**File:** `.github/workflows/staged.yml:124-131`
**Issue:** The step runs `sh scripts/bench` and then `{ echo '```'; cat build/bench/bench.toml; echo '```'; } | tee -a "$GITHUB_STEP_SUMMARY"`. The shell is `sh -eu {0}` with no `pipefail`. If `cat` fails because the file is absent, the exit status of the pipeline is `tee`'s, which is 0. The step ends green with an empty fenced block in the summary. `scripts/bench` already exits 2 when no record exists, so the gap is narrow. It still contradicts the file's own rule that nothing may silently swallow a failure (`workflow-check` forbids `|| true` for the same reason). The `workflow-check` allow-rules cannot see this form.
**Fix:** Write the summary without a pipe, and test the file first.
```yaml
run: |
  sh scripts/bench
  test -s build/bench/bench.toml
  {
    echo '```'
    cat build/bench/bench.toml
    echo '```'
  } >> "$GITHUB_STEP_SUMMARY"
  cat build/bench/bench.toml
```

## Info

### IN-01: `pkg-install` can print `PKG_CHECK ... ok` next to violations

**File:** `scripts/pkg-install:138`, `scripts/pkg-install:192`, `scripts/pkg-install:235`
**Issue:** Each check reports ok when `$viol` equals the value it had when the check started. In the default flow `check_files`, `check_reloc` and `check_leak` run in one process and share `viol`. Once the first check sets `viol=1`, every later check sees `cr_v0=1`. A later check that finds violations leaves `viol` at 1, so it still prints `PKG_CHECK reloc ok`. The exit code is correct (the final `[ "$viol" -ne 0 ]` fails the run), but the log shows contradictory lines. Nothing in `scripts/check` parses these lines (I grepped).
**Fix:** Keep a per-check counter, for example `bad()` increments `viol` and each check compares the count, or reset `viol=0` at the start of each check and accumulate into a separate `total` variable.

### IN-02: `dsr_dsv1_done` is weaker than the judge it stops on

**File:** `src/runner/dsv1.c:74-78`
**Issue:** With `--stop-on-verdict`, the runner stops as soon as work RAM bytes `0x1F04` and `0x1F05` are `A5 5A`. It does not check the `DSV1` magic. `dsr_dsv1_judge` does, and it reports `dsv1_no_block` as timeout. A guest that happens to leave that byte pair elsewhere in a block it does not use (or a run with `--verdict none --stop-on-verdict`, which `parse_args` accepts) stops early at an arbitrary point. This is deterministic and recorded as `stop=callback`, so it is a correctness nuisance only.
**Fix:** Test the four magic bytes in `dsr_dsv1_done` as well, by calling the same `has_magic` helper. Refuse `--stop-on-verdict` together with `--verdict none` in `parse_args`.

### IN-03: the copyable consumer fixes the PSG sink at 4,096 records and calls any loss a harness failure

**File:** `consumer/main.c:47` and `consumer/main.c:497`
**Issue:** `--pcm` attaches a PSG sink of `PSG_CAPACITY` 4096 records and turns any `lost` count into `sink_lost` (harness failure). The PCM capacity grows with `--until`. The PSG one does not. The program is described as "a copyable example of a host", and the proof only passes for fixtures that write fewer than 4,096 PSG registers. A longer or busier ROM fails for a reason that has nothing to do with the check being made.
**Fix:** Size the PSG sink from `--until` as the PCM one is (at most one record per 6 master clocks), or ignore PSG loss in `--pcm` mode, since the printed check is only about PCM structure.

### IN-04: a project-local agent settings file is committed in the product tree

**File:** `.claude/settings.json:2-3`
**Issue:** The file pins `"model": "claude-sonnet-5-5"` and `"effortLevel": "medium"`. It is tooling configuration, not DuoSpool product or gate code, and it is not mentioned in the phase plans. Pinning a model in a checked-in file forces that choice on every contributor and has to be maintained as model names change.
**Fix:** Keep it out of the repository (`.claude/settings.local.json` or a user-level setting), or record why it is committed.

### IN-05: small robustness gaps in two helper scripts

**File:** `scripts/ci-projection:98`, `scripts/ci-projection:165`, `scripts/consumer-proof:256`
**Issue:** `ci-projection` uses unquoted `$b0 $fin $cut` in `for f in ...` and unquoted `$files` in the awk call. A `--dir` or `--root` path with a space or a glob character is split or expanded, and the script reports a misleading harness error. `consumer-proof` resolves `--gate-bin` with `cd "${gate_bin%/*}"`. A bare name with no slash makes `cd` run on the name itself and fail inside the command substitution, so the script ends with exit 1 (documented as "a step failed") and no message instead of a harness error 2.
**Fix:** Pass the three files to awk as quoted arguments (`set -- "$b0" "$fin"; [ -z "$cut" ] || set -- "$@" "$cut"`). In `consumer-proof`, normalise a bare name with `case $gate_bin in */*) ;; *) gate_bin=./$gate_bin ;; esac` before the `cd`.

### IN-06: the Linux reproduction image is a mutable tag, and the wrapper uses compiler builtins in a strict-C11 file

**File:** `scripts/linux-repro:47`, `src/api/duospool.c:141`
**Issue:** `linux-repro` defaults to `ubuntu:24.04`, a tag that moves, and installs unpinned apt packages inside it, so a rerun months later is not the same environment. The header comment of `src/api/duospool.c` says the file includes only the public and private headers, but it calls `__builtin_memset` and `__builtin_memcpy`. Those are GCC and Clang extensions. The file builds with `CMAKE_C_EXTENSIONS OFF`, and `-std=c11` accepts the identifiers, but a non-GNU compiler would not link them. The library header guards its own `__attribute__` use for the same reason.
**Fix:** Record the image digest (`ubuntu:24.04@sha256:...`) once the owner chooses to pin it. For the wrapper, either add a short `ds_memset` and `ds_memcpy` pair in the core's string helpers (the core already avoids `string.h`), or note in the header comment that the build is GNU-compatible only.

---

_Reviewed: 2026-12-01_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
