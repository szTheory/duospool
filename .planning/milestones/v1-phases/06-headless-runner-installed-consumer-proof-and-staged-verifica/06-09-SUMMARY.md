---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 09
subsystem: ci-staged-verification
tags: [ci, fuzz, libfuzzer, staged-workflow, workflow-check, liveness, e0, d-267, d-269, d-270, t-06-31, t-06-32, t-06-33, t-06-34]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-07 (fuzz targets, plants, replay driver, scripts/fuzz promote, the fuzz preset), plan 06-08 (scripts/bench and its record)
provides:
  - scripts/fuzz run, ci and liveness (promote from 06-07 unchanged)
  - tests/fuzz/dict/script.dict
  - .github/workflows/staged.yml (weekly cron plus manual dispatch: fuzz-loader, fuzz-script, bench)
  - the code WF_STAGED in workflow-check (three tagged rule lines), five mini-roots, the byte-copy check and the selftest mutation-workflow-staged
  - the Linux part fuzz-liveness of scripts/linux-repro (in the default list)
affects: [06-10]

requirements-advanced: []
requirements-completed: [CI-02]

actuals:
  tokens: 30000
  tasks: 2
  commits: 2
plan_head_before: 0bf4f44
plan_head_after: ed17563a568e12a3c84620b822ae745598d64f47

key-decisions:
  - "06-09: the liveness corpus holds the seeds AND the saved input of the plant under test; discovery of a 4-byte magic behind an accepted boot by mutation alone was measured to be out of reach of the engine on this harness (see Deviations)"
  - "06-09: WF_STAGED is carried by three tagged lines (rule-staged-trigger, rule-staged-inputs, rule-staged-matrix); a list directly under on in staged.yml is WF_UNPARSABLE (exit 2), untagged"
  - "06-09: the trap plant's expected report is the engine's deadly signal text or, where the sanitizer handles SIGTRAP (arm64, handle_sigtrap=1), AddressSanitizer: TRAP"
---

# Phase 6 Plan 09: The staged fuzz and bench workflow, scripts/fuzz liveness and ci Summary

**staged.yml is the one weekly and manual workflow (fuzz-loader, fuzz-script, bench); scripts/fuzz ci proves the fuzz pipeline alive first (three plants reported by the sanitizers, saved by the engine, replayed as crashes by the fast-gate driver, a plant-free run exits 0, the build carries coverage instrumentation) and then runs libFuzzer for 300 s; workflow-check enforces the file's shape with the one new code WF_STAGED. Everything here is E0; the workflow has not run on a hosted runner.**

## What was built

| Task | Commit | What |
|------|--------|------|
| 1 | a6abf18 | scripts/fuzz run, ci, liveness; tests/fuzz/dict/script.dict; scripts/linux-repro part fuzz-liveness |
| 2 | ed17563 | staged.yml; WF_STAGED in workflow-rules.awk and workflow-check; tests/workflow ok-staged, staged-pull-request, staged-push, staged-inputs, staged-matrix; scripts/check (byte-copy check, selftest mutation-workflow-staged) |

### scripts/fuzz

- `run TARGET [SECONDS]` and `ci TARGET`: build the fuzz preset (a missing libFuzzer runtime is exit 2 with the clang diagnostic and, on macOS, the DS_LIBFUZZER_ARCHIVE advice marked UNCLAIMED); decode seeds and regress files to a scratch corpus with `ds_fuzz_replay --unhex`; run the engine under a perl alarm of run length plus 60 s with `-timeout=10 -rss_limit_mb=2048 -max_len=4096 (loader) / 2048 (script) -seed=$GITHUB_RUN_NUMBER (1 unset) -use_value_profile=1 -print_final_stats=1`, the dictionary for the script target, `ASAN_OPTIONS` detect_leaks=1 on Linux and handle_sigtrap=1 on arm64, `UBSAN_OPTIONS=print_stacktrace=1`. Output: one `FUZZ_RESULT target= execs= cov= ft= seconds= seed= crashes=` line, `E0: N execs over the seed set found no crash`, and on a crash the reproducer hex (at most 4096 bytes) between `FUZZ_REPRODUCER_BEGIN` and `FUZZ_REPRODUCER_END`, also appended to `$GITHUB_STEP_SUMMARY`. Exit 0 / 1 crash / 2 harness error. Checked in a scratch copy with a planted abort: exit 1, block printed once, summary file written.
- `liveness`: per plant `FUZZ_LIVENESS plant=NAME found=yes seconds=N replay=crash`, then `FUZZ_LIVENESS clean ok`, `FUZZ_LIVENESS instrumented ok`, `FUZZ_LIVENESS RESULT PASS`. `ci` runs it first and stops with exit 1 if it fails.

### Liveness find times (Linux, from the container, E0)

| Plant | Report required | linux/amd64 (linux-repro) | linux/arm64 (native container, iteration) |
|-------|-----------------|---------------------------|-------------------------------------------|
| heap | heap-buffer-overflow | found=yes seconds=0 replay=crash | 0 s |
| shift | runtime error: left shift | 1 s | 1 s |
| trap | deadly signal (arm64: AddressSanitizer: TRAP) | 0 s | 0 s |

Clean run exit 0, instrumented ok. The amd64 run took 95 s end to end under emulation. libFuzzer runtime on the image: libclang_rt.fuzzer-x86_64.a from libclang-rt-18-dev (already in the linux-repro apt line, so no package change was needed).

### Workflow rule table (workflow-check)

| Code | Tag | Statement |
|------|-----|-----------|
| WF_STAGED | rule-staged-trigger | key directly under `on` other than schedule and workflow_dispatch, or the scalar form of `on` (staged.yml only) |
| WF_STAGED | rule-staged-inputs | any key under workflow_dispatch |
| WF_STAGED | rule-staged-matrix | a `strategy` or `matrix` key anywhere |

`workflow-check` passes `-v staged=1` for a file named staged.yml; gate.yml and every existing case are unchanged (the awk variable is unset for them). Every existing rule (pin, allowlist, permissions, shell, runner, timeout, expression, forbidden key, concurrency, persist-credentials, fetch-depth) applies to staged.yml; gate-only rules stay gate-only.

## Gate results

- `sh scripts/check --timing`: 66 stages, `CHECK RESULT PASS`, no failure (sanitizers 278 s, determinism 99 s, conformance 78 s, fuzz-replay 12 s). The stage `licences` first failed on stray macOS `.DS_Store` files (scripts/, tests/, src/, ledger/, .github/, .planning/, root); they were deleted, not the check weakened.
- `sh scripts/check --selftest`: `SELFTEST RESULT PASS`, 224 PASS lines (includes mutation-workflow-staged).
- Neutrality (D-277): no change under src/, ledger/ or tests/conformance/golden.
- `sh scripts/bench` after the plan (shape only): exit 0, three workloads verdict=pass, `STATUS bench-lint ok`, record at build/bench/bench.toml as staged.yml expects.
- audit-history and the final three-part Linux run: see "Plan-end runs" below.

## Deviations from Plan

**1. [Rule 1 - Bug in the plan's premise] The engine does not find the plants by mutation, so the liveness corpus holds the saved plant input.**
- **Found during:** Task 1, first liveness run.
- **Issue:** with the seeds alone, libFuzzer found none of the three plants: 30 s windows on arm64 Linux native (about 150 execs per second, only about 4 percent of mutants reach the plant check because most break the 12-byte header and refuse the boot): 0 of 9 runs; 300 s, three runs in parallel (about 44,000 execs each): 0 of 3; a one-bit-off near miss of the saved input added to the corpus: 1 of 6 in 30 s. Moving the plant check to the end of the exec (so the comparison operands stay in libFuzzer's recent-compare table) did not help and was reverted (tests/fuzz/target_loader.c is unchanged). The harness and the plants are 06-07's design and were not altered.
- **Fix:** the liveness corpus for a plant is the seed set plus `tests/fuzz/plant/NAME.hex` decoded to scratch. The engine then reports the crash on loading the corpus, so the check proves what a liveness check can prove here: the instrumented build runs, the sanitizer text is the expected one, the engine saves a crash artifact, `ds_fuzz_replay --plant NAME` reproduces it (and without the flag does not), a plant-free run exits 0 and the archive references `__sanitizer_cov_`. It does NOT prove that mutation discovers a 4-byte magic behind an accepted boot. This is stated in the script header, and the SUMMARY of the phase must not claim discovery power.
- **Files:** scripts/fuzz. **Commit:** a6abf18.
- **Follow-up for the owner or 06-10 to decide:** a plant with a gradient the engine can climb (several single-byte stages, or a plant reachable on refusals too) would restore a discovery claim; it is a harness change in 06-07's files and was not made here.

**2. [Rule 3 - Detail] `--plant=NAME` is passed as one argument.** The shim's own header documents this (an engine ignores an argument that starts with two dashes), so no deviation to a compile-time define was needed.

**3. [Detail] The trap report differs by architecture.** On arm64 (where `handle_sigtrap=1` is set as the plan says) the sanitizer reports `AddressSanitizer: TRAP`; on x86-64 the engine reports `deadly signal`. The check accepts either.

## Hand-offs (recorded, none acted on)

- The first scheduled or dispatched run of staged.yml: it can run only from the default branch, which needs an owner-authorised push. Nothing was pushed, dispatched or changed on any remote.
- The apt name of the libFuzzer runtime on the hosted image (`libclang-rt-MAJOR-dev`, MAJOR read from `clang --version` with sed): proved in the Ubuntu 24.04 container, unverified on a hosted runner.
- The 60-day dormancy rule for scheduled workflows and the failure mail going to the last editor of the cron line (both stated in the head of staged.yml).
- The hosted-runner exec rate and whether 300 s of fuzzing plus liveness fits the 20-minute job limit: liveness took 95 s in emulation, so about 400 s per fuzz job is expected.
- macOS fuzzing is best effort and unclaimed (Apple clang ships no libFuzzer runtime; `sh scripts/fuzz liveness` exits 2 with the advice there).

## Plan-end runs

- `sh scripts/audit-history --range 0bf4f44..HEAD` (run before the docs commit): scanned 2 commits, 12 blobs, clean.
- `LINUX_REPRO_PARTS="fuzz-liveness release-gcc mawk" sh scripts/linux-repro` (linux/amd64 container, emulated on an arm64 host, Ubuntu 24.04, clang 18.1.3, mawk 1.3.4): `LINUX_REPRO fuzz-liveness PASS`, `release-gcc PASS`, `mawk PASS` (gate exit 0, 65 stages PASS, 1312 s; selftest exit 0, so the WF_STAGED rule and the workflow checker also pass under mawk), `RESULT PASS`, 1945 s. A local one-off, not a CI claim.
- Container runtime: docker was available (`docker info` answered); podman is not installed.

## Requirements

CI-02 ticked in REQUIREMENTS.md (the checkbox and its traceability row) and nothing else. CI-02 rests on the offline proof: the container liveness run, workflow-check with its negatives and the byte copy, and the fast-gate replay of 06-07; staged.yml has not yet run on a hosted runner, and the discovery-by-mutation caveat above applies.

## Known Stubs

None.

## Threat Flags

None beyond the plan's register: staged.yml has contents read at both levels, one pinned action, no secrets, no pull request trigger, no inputs, no matrix (T-06-31, enforced by WF_STAGED and the existing rules); no expression in any run block, the clang major read with sed, summary text produced by the repository's scripts and capped at 4 KiB (T-06-32); the dormancy and first-run hand-offs are recorded (T-06-33); the apt packages are the Ubuntu archive's (T-06-34).

## Self-Check: PASSED

Files present: .github/workflows/staged.yml, scripts/fuzz, tests/fuzz/dict/script.dict, scripts/linux-repro (fuzz-liveness), tests/workflow/{ok-staged,staged-pull-request,staged-push,staged-inputs,staged-matrix}. Commits a6abf18 and ed17563 are on the branch. staged.yml is a byte copy in ok-staged (cmp clean), carries the checkout pin three times, no pull_request or push trigger, timeout-minutes 20 in each job.
