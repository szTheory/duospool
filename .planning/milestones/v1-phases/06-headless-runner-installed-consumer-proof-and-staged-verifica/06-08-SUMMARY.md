---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 08
subsystem: benchmark
tags: [perf, benchmark, ds_bench, bench-lint, bench-check, repeatability, e0, d-271, d-272, d-273, d-274, d-275, d-276, t-06-27, t-06-28, t-06-29, t-06-30]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-04 (DSV1 reading, src/runner/dsv1.c), plan 06-05 (the release preset), plan 06-07 (the fuzz-replay stage the new stage follows)
provides:
  - tests/bench: ds_bench (bench.c, bench_clock.c, bench_stats.c, bench.h), workloads.toml with three named workloads and their pins, TOYS, golden/fake-clock.toml
  - scripts/bench (wrapper: fixtures, release build, sanitised host and build facts, record, lint), scripts/bench-lint with scripts/lib/bench-rules.awk and 14 mini-roots
  - the stage bench-check and the selftest mutation-bench-lint-rates
affects: [06-09, 06-10]

requirements-advanced: []
requirements-completed: [PERF-01]

actuals:
  tokens: 75000
  tasks: 3
  commits: 3
plan_head_before: 7ce1a99237b9f96b0324df28c3059ad8c4876518
plan_head_after: 557258a

key-decisions:
  - "06-08: test-clock mode is selected by --test-clock alone (no --mode), takes --only, writes no build or host table, and applies no pin and no DSV1 check; the record says so (identity.pins = not applied)"
  - "06-08: scripts/bench --facts DIR PRESET writes the sanitised build and host facts so that the gate stage and the wrapper share one sanitiser; cpu_count 0 means unknown and is accepted"
  - "06-08: the badsum control builds its workload TOML in a scratch directory named workloads.toml (the flatten stem is the file name) and takes its pins from --print-pins, so only the guest verdict is wrong"
---

# Phase 6 Plan 08: The named-workload benchmark, its lint and the bench-check stage Summary

**ds_bench times one ds_run call per iteration of three named workloads on the release build while asserting, on every iteration including warm-up, the stop reason, machine_time, steps, the DSV1 verdict, sink loss and the SHA-256 of the sink bytes and of the final state against pins; a failure sets the verdict to fail, writes a record with no rate and exits 1. The fast gate runs it in check mode (no timing) and shows with 13 controls that the benchmark goes red when correctness goes red. Everything here is E0: a repeatability change detector, no hardware speed or accuracy claim.**

## What was built

| Task | Commit | What |
|------|--------|------|
| 1 | 8a89309 | ds_bench, statistics, canned clock, workloads and pins, the toy bench targets in CMakeLists.txt (done by the previous run) |
| 2 | 9aa06fe | scripts/bench, scripts/bench-lint and bench-rules.awk, 14 mini-roots, the golden canned-clock record, cpu_count 0 accepted by bench.c |
| 3 | 557258a | scripts/check: stage bench-check (registered after fuzz-replay), the control helpers, selftest mutation-bench-lint-rates |

Task 2 was resumed after an interrupted run: every file was complete and well-formed (checked by running it: 14 of 14 mini-roots give their EXPECT, the record of `sh scripts/bench --check` lints clean, the golden is byte-equal to a fresh canned-clock record). The only change to the partial work was none beyond committing it; the one-line bench.c edit (cpu_count 0 for a host whose count cannot be read) was already in the tree and is consistent with write_facts.

## Workloads and pins

| Workload | ROM | until_mclk | Sinks | machine_time | steps |
|----------|-----|-----------:|-------|-------------:|------:|
| video-spr-limit | spr-limit | 7,500,000 | video | 7500006 | 770725 |
| bare-spr-limit | spr-limit | 7,500,000 | none | 7500006 | 770725 |
| audio-psg-tone | psg-tone | 12,000,000 | psg, pcm | 12000036 | 313155 |

Final-state and sink digests are in tests/bench/workloads.toml. The pins are the bench's own, printed by `sh scripts/bench --print-pins NAME`; the comment above each set says "first values, no old value (plan 06-08, tree 7ce1a99 plus the bench)" and carries the repeatability label. A pin changes only by a human edit with old and new values in the comment.

## The controls (bench-check, printed as BENCH_CTL NAME exit=N code=CODE ok)

| Control | Exit | Code |
|---------|-----:|------|
| check-twice (assert tables byte-identical across two runs) | 0 | BENCH_RUN |
| pin-sink-digest (wrong sink digest) | 1 | BENCH_OUTPUT_MISMATCH |
| pin-steps | 1 | BENCH_PIN_MISMATCH |
| pin-machine-time | 1 | BENCH_PIN_MISMATCH |
| wrong-rom-sha (manifest row) | 1 | BENCH_INPUT_MISMATCH |
| badsum-rom (ds_proto_badsum, pins are its observed values) | 1 | BENCH_VERDICT |
| toy-psg-atten-max (toy mutant of the core, fast but wrong) | 1 | BENCH_OUTPUT_MISMATCH |
| debug-measure (Debug build, measure mode) | 2 | BENCH_UNOPTIMIZED |
| clock-noisy (canned clock, wide spread) | 0 | quality noisy |
| clock-too-short (canned clock, samples under 5 ms) | 0 | quality too_short |
| clock-backwards | 2 | BENCH_CLOCK |
| clock-zero (zero-length sample) | 2 | BENCH_CLOCK |
| golden (canned-clock record equals tests/bench/golden/fake-clock.toml, comments dropped) | 0 | BENCH_SUMMARY |

Each failing control also requires a record with no rate or sample line that bench-lint accepts. Then bench-lint over tests/gate/bench-lint through run_controls (--ok-prefix --require-negative), `ds_bench --selftest-stats`, and fewer than twelve BENCH_CTL lines is a harness error. The stage prints no rate and never fails on speed. The selftest mutation-bench-lint-rates deletes the lines tagged rule-rates-on-fail and shows the rates-on-fail control flips.

## Gate results

- `sh scripts/check --timing` (full gate): every stage PASS except `licences`, which FAILS on `fixtures/.DS_Store` (SPDX_HEADER_MISSING). That file is a macOS artifact dated Nov 26, git-ignored (`.gitignore:6`), untracked and not made by this plan; licence-check scans the filesystem rather than git. It is out of scope and logged in deferred items below; the owner can delete the file.
- bench-check: 5 s in the full gate (4 s alone, warm build directory, the toy build included once cached); the plan budget was about 8 s and the cut at 10 s was not needed. fuzz-replay 7 s, conformance 92 s, sanitizers 191 s, determinism 71 s.
- `sh scripts/check --selftest`: RESULT PASS (223 PASS lines, including mutation-bench-lint-rates).
- Neutrality (D-277): `git diff --name-only 7ce1a99..HEAD -- src ledger tests/conformance/golden` is empty.
- Not run: `sh scripts/audit-history` and `LINUX_REPRO_PARTS="release-gcc mawk" sh scripts/linux-repro` (the plan-end steps; the Linux reproduction needs a container and was left to the orchestrator or 06-10). This is reported, not skipped silently.

## One local measurement (shape only; the numbers are not claimed)

`sh scripts/bench` on the release preset (gcc -O2 -fwrapv, an arm64 macOS host): exit 0, three workloads, each `verdict=pass`, `quality=ok`, 15 samples, `STATUS bench-lint ok`; the record is build/bench/bench.toml with identity, build, host, protocol and an input, assert and result table per workload; no path of this checkout appears in it (`grep -c '/Users\|/home/'` gives 0). The numbers were taken at gate-adjacent load on one machine and are one host's repeatability measurement, not a performance claim, and nothing is pasted into a document.

## Deviations from Plan

None to the plan's behaviour. Notes:

1. **[Resume] Task 2 finished from a partial tree.** The crashed run had written all of Task 2's files and measured the pins; they were reviewed and committed unchanged.
2. **[Detail] Test-clock mode has no --mode.** The plan text says `--mode test-clock`; the tool takes `--test-clock SPEC --only ID` (Task 1 design). The golden header and the stage use that spelling.
3. **[Detail] The badsum workload is built by the stage.** Its DSV1 id (1) and check count (8) come from fixtures/src/ds_proto.checks; its pins are read from `--print-pins` at run time.

## Deferred Items

- `fixtures/.DS_Store` makes the `licences` stage fail on this machine (pre-existing, ignored by git, not caused by this plan). Delete the file or make licence-check read git's file list.
- audit-history and linux-repro plan-end runs (see above).

## Known Stubs

None.

## Threat Flags

None. The host strings pass a sanitiser (a-z A-Z 0-9 space . _ , : + ( ) / -, 80 characters) and the lint rejects non-ASCII, lines of 400 characters or more and host paths (T-06-28, T-06-29); the ROM is size-capped and its sha256 is checked against the manifest (T-06-30); the controls are T-06-27.

## Requirements

PERF-01 ticked in REQUIREMENTS.md (the checkbox and its traceability row); no other line of that file changed.

## Self-Check: PASSED

Files present: tests/bench/{bench.c,bench.h,bench_clock.c,bench_stats.c,workloads.toml,TOYS,golden/fake-clock.toml}, scripts/{bench,bench-lint,lib/bench-rules.awk}, tests/gate/bench-lint (14 cases). Commits 8a89309, 9aa06fe and 557258a are on the branch.
