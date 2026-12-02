---
phase: "06"
slug: "headless-runner-installed-consumer-proof-and-staged-verifica"
status: final
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-14"
signed: "2026-12-01"
---

# Phase 6 - Validation Strategy

> Per-phase validation contract for the headless runner, the installed-consumer proof and the staged verification (06-CONTEXT D-236..D-282). Created unsigned at planning time; plan 06-10 Task 3 fills the status column from gate output and signs it. The plans `06-01-PLAN.md` to `06-10-PLAN.md` are authoritative for stage names, case ids and verify commands.

> **Evidence discipline.** Every green here is E0 repeatability. A hash match is not correctness. The in-tree runner, the bench and the wrapper tests are not independent judges; the independent consumer is the only PKG-01 proof and it shares nothing with the conformance runner. No accuracy,
compatibility or hardware claim is made; LibFuturo fit is not accuracy, compatibility or qualification; every LibFuturo-side statement is assumed (D-237). No withheld claim word is used. Nothing is frozen (record 0003).

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | None added. The sh and awk gate (`scripts/check`) is the only judge. New stages: `public-api-negatives`, `public-api`, `headless`, `consumer-proof`, `consumer-negatives`, `fuzz-replay`, `bench-check` (58 stages become 65; D-275 estimated about 63) |
| **Config files** | `include/duospool/duospool.h`, `api/duospool.api`, `CMakePresets.json` (release, fuzz), `consumer/`, `packaging/duospool.pc.in`, `tests/fuzz/`, `tests/bench/`, `tests/api/`, `docs/integration/libfuturo/MISMATCHES.tsv`, `.github/workflows/staged.yml`, `docs/decisions/0009-host-package-format.md` |
| **Quick run** | `sh scripts/check --stage NAME` for any stage above; `sh scripts/pkg-install --out build/pkg`; `sh scripts/bench --check`; `LINUX_REPRO_PARTS=fuzz-liveness sh scripts/linux-repro` |
| **Full suite** | `sh scripts/check`, then `sh scripts/check --selftest`, then `sh scripts/audit-history --range <phase-base>..HEAD` (the phase base is the parent of the first 06-01 commit, recorded in 06-01-SUMMARY.md) |
| **Linux** | per plan, `LINUX_REPRO_PARTS`: 06-01 `gate-gcc gate-clang core-boundary-gcc`; 06-02 `gate-gcc`; 06-03 `gate-gcc gate-clang`; 06-04 `gate-gcc gate-clang mawk`; 06-05 `gate-gcc release-gcc`; 06-06 `gawk mawk`; 06-07 `gate-gcc gate-clang release-gcc mawk`; 06-08 `release-gcc mawk`; 06-09 `fuzz-liveness release-gcc mawk`; 06-10 all default parts and dash (background) |
| **Runtime baseline** | `docs/ci-timings.md` "Phase 6 close-out": baseline B0 from 06-01, the new stage seconds, the projection (540 s stop rule); no time is a pass or fail criterion except the stop rule of plan 06-10 |

---

## Sampling Rate

- **After every task commit:** the task's own verify from its plan, plus `sh scripts/check --stage build`
- **Before the commit of a task that edits CMake, presets, `scripts/check`, `core-boundary-check`, `docs-check` or `workflow-check`:** the full `sh scripts/check`
- **After every plan:** `sh scripts/check`, `--selftest`, audit-history over the plan's range, and the Linux part named in the plan
- **06-10 Task 3:** the phase-gate set (`--timing`, dash, `--selftest`, all default Linux parts, audit-history over the phase range)
- **Never:** two gates concurrently in one checkout; a HARNESS_WALL watchdog on a loaded host is re-run unchanged
- **Max feedback latency:** a narrow verify stays under about 2 minutes except the container runs

---

## Requirement and Success-Criterion Map

| Row | Behaviour proved | Automated check | Control that turns it red | Plan | Status (gate output) |
|-----|------------------|-----------------|---------------------------|------|--------|
| RUN-01 / SC1 | Separate artifacts incl. trace; absent artifact is missing_artifact | stage `headless`: 11 agreement rows, chunk-size repeat, 5 cross-checks (`ds_runner` audio, video, trace), 4 time and progress comparisons, ... | 20 `HEADLESS_NEG` controls incl. delete-trace and budget; `mutation-run-check-digest`, `-missing` | 06-03, 06-04 | green: CHECK headless PASS (26 HEADLESS_NEG ok,  |
| D-256, D-279 | One `.dsin` parser, closed errors (CR reachable), twins equal the awk flattener, drift controls | cases `script_parse_rows`, `script_refusal_coverage`, `script_twin_pad_2btn_*`, `script_twin_drift_*`; the D-279 prediction as corrected by ... | each of the 13 codes observed; the drift controls | 06-02, 06-07 | green: CHECK conformance and sanitizers PASS (parse rows, twins, dr |
| D-239..D-249 | Public header: nine functions, pin, guard, provisional and thread comments, no callback, PCM first index | stages `public-api-negatives`, `public-api` (`ds_api_test` under gate and sanitize, tiny-archive controls, section-based writable rule on Linux) | 15 header and 10 archive negatives, `mutation-public-api-pin`, `-nm`, `api-malloc` | 06-01 | green: CHECK public-api-negativ |
| PKG-01 / SC2 | Independent consumer against the installed prefix, source and build trees deleted | stage `consumer-proof` (pass line twice, evidence equal to the runner, relocation, psg_tone structure, run-cli, release vs gate) | `consumer-negatives` (12 controls incl. `abi-mismatch ok exit=3 reason=abi_mismatch`), `mutation-pkg-*` x4 | 06-05, 06-06 | green: CHECK consumer-proof and consume |
| D-236 | Decision 12 owner-recorded: static archive, one header, pc file, runner, Linux and macOS | `decision-records`, `decision-negatives`, `preflight`, `docs-claims`, `workflow-negatives` (install step) | the preflight and docs-check tool rules | 06-05 | green: CHECK preflight, decision-records, docs-claims, workflow-negatives PASS |
| CI-02 / SC3 | Loader and script fuzzing staged outside the PR path; a crash input replays in the fast gate | stage `fuzz-replay` (ASan and UBSan replay of seeds and regress files), `LINUX_REPRO fuzz-liveness`, `workflow-negatives` | 3 plants (heap, shift, trap), 12 `fuzz-check` negatives, 4 `WF_STAGED` negatives, `mutation-fuzz-check-*`, `mutation-workflow-staged` | 06-07, 06-09 | green: CH |
| PERF-01 / SC4 | Named workloads record identity, build, input, warm-up, measurements, uncertainty; correctness asserted in the same run | stage `bench-check` (check mode, assert-table determinism, golden record, test-clock mode at millisecond cost) | 12 `BENCH_CTL` controls incl. the toy core mutant and `BENCH_UNOPTIMIZED`; `bench-lint` negatives; `mutation-bench-lint-rates` | 06-08 | green |
| INTG-01 / SC5 | LibFuturo fit as reproducible cases, no dependency, LibFuturo side assumed | `docs-claims` (the LFM layer), the INTG line (`five_with_reproducer=5`) | 13 `lfm-*` negatives, `mutation-docs-lfm-pin` | 06-10 | green: `INTG rows=11 five_with_reproducer=5`, ok-lfm and 13 negatives met, `mutation-docs-lfm-pin` PASS; the tick is left to the verifier (D-264) |
| D-275, D-278 | Stage count and timing documented once; every stage in both CI jobs; one `$here/pkg-install` call site; mechanical 540 s check ... | the Phase 6 close-out, the 06-10 Task 3 verify, `consumer-proof`, `bench-check` | no skip helper in `scripts/check`; the verify fails above 540 s | 06-10 | green: 65 stages, one pkg-install call site, no skip helper, `PROJECTION_CI_S=540` (at th |
| D-281 | The D-279 prediction uses strictly increasing times: an equal-time port-1 script parses and is refused as `input.order` | `fuzz-replay` (`FUZZ_PREDICT equal-time ok push=input.order`) | a non-decreasing predicate would fail the equal-time seed | 06-07 | green: CHECK fuzz-replay PASS |
| D-282 | The public archive's undefined-symbol check allows the stack-protector pair; `malloc` still fails | `public-api` (`ok-stack-protector`, the malloc negative per format) | `API_UNDEF` | 06-01 | green: CHECK public-api PASS |
| D-277 | No machine behaviour, epoch, serial, ds_text or golden change | `git diff --name-only <phase-base>..HEAD -- src/core src/text ledger tests/conformance/golden` lists only header comment edits | the conformance, determinism and golden stages stay unchanged | all | green: the diff of src/core lists the five header comment files of 06-01 only; no ledger, golden, text or epoch change |

---

## Per-Task Verification Map

| Task | Plan | Wave | Requirement | Threat ref | Automated command | Status |
|------|------|------|-------------|------------|-------------------|--------|
| 06-01 T1 | 06-01 | 1 | PKG-01, CI-02 | T-06-02, T-06-03 | `sh scripts/check --stage public-api-negatives` and `--selftest mutation-public-api-pin` | green (the task verify and the final gate) |
| 06-01 T2 | 06-01 | 1 | PKG-01 | T-06-01, T-06-03 | `--stage public-api`, `--stage core-boundary`, `--stage core-boundary-negatives` | green (the task verify and the final gate) |
| 06-01 T3 | 06-01 | 1 | PKG-01 | T-06-01, T-06-04 | `--stage public-api` (APITEST lines pinned to `tests/api/CASES`), `--selftest mutation-public-api-nm`, the Linux core-boundary-gcc part | green (the task verify and the final gate) |
| 06-02 T1 | 06-02 | 2 | RUN-01, CI-02 | T-06-05, T-06-07 | `--stage conformance` (`script_parse_rows`, `script_refusal_coverage`) | green (the task verify and the final gate) |
| 06-02 T2 | 06-02 | 2 | RUN-01, CI-02 | T-06-06 | `--stage conformance`, `--stage sanitizers` (five twin cases, two drift controls) | green (the task verify and the final gate) |
| 06-03 T1 | 06-03 | 3 | RUN-01 | T-06-08, T-06-09, T-06-13 | `--stage outcome-sync`, `--stage outcome-controls`, a first `duospool-run` pass line with trace and identity artifacts | green (the task verify and the final gate) |
| 06-03 T2 | 06-03 | 3 | RUN-01 | T-06-12, T-06-14 | flag-effect runs, the budget refusal, the cancelled run (see its verify) | green (the task verify and the final gate) |
| 06-04 T1 | 06-04 | 4 | RUN-01 | T-06-10, T-06-11 | `duospool-run --verify` on a good, a deleted-trace, an absent and a cancelled directory | green (the task verify and the final gate) |
| 06-04 T2 | 06-04 | 4 | RUN-01 | T-06-10 | `--stage headless` (static negatives, verifier cross-check), `--selftest mutation-run-check-digest`, `mutation-run-check-missing` | green (the task verify and the final gate) |
| 06-04 T3 | 06-04 | 4 | RUN-01 | T-06-11 | `--stage headless` (11 agreement, 5 cross-check, 4 time and progress, 6 flag and 20 negative rows) | green (the task verify and the final gate) |
| 06-05 T1 | 06-05 | 5 | PKG-01 | T-06-15, T-06-16, T-06-18 | `sh scripts/pkg-install --out build/pkg` and its three check steps | green (the task verify and the final gate) |
| 06-05 T2 | 06-05 | 5 | PKG-01 | T-06-17 | `--stage preflight`, `docs-claims`, `workflow-negatives`, `licence-negatives`, `decision-records`, the release-gcc Linux part | green (the task verify and the final gate) |
| 06-06 T1 | 06-06 | 6 | PKG-01 | T-06-19, T-06-20, T-06-21 | `--stage consumer-proof`, `--stage headless` (`HEADLESS_XOPT`) | green (the task verify and the final gate) |
| 06-06 T2 | 06-06 | 6 | PKG-01 | T-06-20, T-06-22 | `--stage consumer-negatives`, four `mutation-pkg-*` selftests | green (the task verify and the final gate) |
| 06-07 T1 | 06-07 | 7 | CI-02 | T-06-25 | `--stage build` (`ds_fuzz_replay`), the fuzz preset configure and library build | green (the task verify and the final gate) |
| 06-07 T2 | 06-07 | 7 | CI-02 | T-06-23, T-06-24 | `sh scripts/fuzz-check`, `--stage licences`, `--stage rights-tree` | green (the task verify and the final gate) |
| 06-07 T3 | 06-07 | 7 | CI-02 | T-06-25, T-06-26 | `--stage fuzz-replay` (incl. `FUZZ_PREDICT`), `mutation-fuzz-check-vacuous`, `mutation-fuzz-check-manifest` | green (the task verify and the final gate) |
| 06-08 T1 | 06-08 | 8 | PERF-01 | T-06-27, T-06-30 | `ds_bench --selftest-stats`, a Debug `--mode measure` refusal | green (the task verify and the final gate) |
| 06-08 T2 | 06-08 | 8 | PERF-01 | T-06-28, T-06-29 | `sh scripts/bench --check`, `sh scripts/bench-lint` | green (the task verify and the final gate) |
| 06-08 T3 | 06-08 | 8 | PERF-01 | T-06-27 | `--stage bench-check`, `--selftest mutation-bench-lint-rates` | green (the task verify and the final gate) |
| 06-09 T1 | 06-09 | 9 | CI-02 | T-06-34 | `LINUX_REPRO_PARTS=fuzz-liveness sh scripts/linux-repro` | green (the task verify and the final gate) |
| 06-09 T2 | 06-09 | 9 | CI-02 | T-06-31, T-06-32, T-06-33 | `--stage workflow`, `workflow-negatives`, `--selftest mutation-workflow-staged` | green (the task verify and the final gate) |
| 06-10 T1 | 06-10 | 10 | INTG-01 | T-06-35, T-06-36 | `--stage docs-claims`, `docs-claims-negatives`, `--selftest mutation-docs-lfm-pin` | green (the task verify and the final gate) |
| 06-10 T2 | 06-10 | 10 | INTG-01 | T-06-38 | `--stage docs-claims`, `consumer-proof`, `bench-check`, `ci-timings-controls` (15 projection mini-roots), `--selftest mutation-ci-projection-cap`; one `$here/pkg-install` call site; no stage skip (D-278) | green (the task verify and the final gate) |
| 06-10 T3 | 06-10 | 10 | INTG-01 | T-06-35, T-06-37 | the phase-gate set; the `PROJECTION_CI_S` check; `--stage ci-timings-controls` | green (the task verify and the final gate) |

---

## Wave 0 Requirements

None. No test framework is added: the gate, its checkers and its mini-root conventions already exist (`run_controls`, `tests/gate`, `tests/docs`, `tests/workflow`, `tests/licence`, the toy machinery). The one new tool prerequisite is pkgconf or pkg-config (preflight, D-236); the first container
proof of it is the gawk part of 06-06 (the release preset is first built under gcc -O2 in the release-gcc part of 06-05).

---

## Negative controls seen red (gate output)

Seen in the final gate output of plan 06-10 (a stage whose controls run red-as-expected prints its CHECK PASS line only when every control met its expectation) and in the plan SUMMARY of the plan that built it. Evidence lines below come from build/gate of the last full run.

| Control | Expected evidence | Plan | Seen |
|---------|-------------------|------|------|
| `header-edit-no-repin`, `abi-macro-mismatch`, token, include, compile, guard, callback, provisional and thread cases | `API_HEADER_CHANGED`, `API_ABI_MISMATCH`, `API_TOKEN`, `API_INCLUDE`, `API_COMPILE_C`, `API_NO_EXTERN_C`, `API_CALLBACK`, `API_NO_PROVISIONAL`, `API_NO_THREAD_STATEMENT` | 06-01 | green (the task verify and the final gate) |
| `archive-extra`, `-missing`, `-namespace`, `-writable`, `-undef` (darwin and linux variants), two real tiny archives; `api-malloc` | `API_ARCHIVE_EXTRA`, `API_ARCHIVE_MISSING`, `API_NAMESPACE`, `API_WRITABLE`, `API_UNDEF`, `CB_UNDEF_SYMBOL` | 06-01 | green (the task verify and the final gate) |
| the 13 script refusal codes (CR reachable) and the 160, 161, 1024, 1025, 65536, 65537 boundaries; the twin drift controls | each code observed by a `script_parse_rows` row; coverage kind green; `script_twin_drift_*` pass only when the comparator reports a difference | 06-02 | green (the task verify and the final gate) |
| delete pcm, truncate, flip, delete manifest, delete trace.insn, garbled manifest; non-empty OUT; bound too small; bad profile, script, ... | exits 6 x5, 3, 3, 2, 3, 3, 3, 3, 5, 3, 3, 3, 3, 3, 3, 3 with the named outcome | 06-04 | green (the task verify and the final gate) |
| extra file, planted source path, baked pc, header removed, wrong exact version, sed-edited ABI macro, four broken ROMs, suppressed artifact, leaky debug archive | `PKG_ALLOWLIST`, `PKG_LEAK`, `PKG_RELOC`, build failure, nonzero, `reason=abi_mismatch` exit 3, outcomes 1, 2, 1, 3, exit 6, leak count above 0 | 06-05, 06-06 | green (the task verify and the final gate) |
| the three plants and the clean replay (own option set for the trap); hex negatives; 12 corpus negatives; three `FUZZ_PREDICT` seeds (valid, port 2, equal time) | sanitizer text for heap and shift, signal death for trap, exit 0 without the flag; exit 2; `FUZZ_*` codes | 06-07 | green (the task verify and the final gate) |
| three engine-found plants replayed through the driver | `LINUX_REPRO fuzz-liveness PASS`, three `FUZZ_LIVENESS plant=` lines | 06-09 | green (the task verify and the final gate) |
| pull request trigger, push trigger, dispatch inputs, matrix in `staged.yml` | `WF_STAGED` each | 06-09 | green (the task verify and the final gate) |
| wrong sink pin, wrong steps pin, wrong machine_time pin, bad ROM, wrong ROM sha, toy mutant, Debug measure, backwards clock, zero-length sample | `BENCH_OUTPUT_MISMATCH`, `BENCH_PIN_MISMATCH` x2, `BENCH_VERDICT`, `BENCH_INPUT_MISMATCH`, `BENCH_OUTPUT_MISMATCH`, `BENCH_UNOPTIMIZED`, `BENCH_CLOCK` x2 | 06-08 | green (the task verify and the final gate) |
| ten `lfm-*` negatives | `LFM_*` codes | 06-10 | green (the task verify and the final gate) |

---

## Close-out results (plan 06-10)

| Run | Tree | Result |
|-----|------|--------|
| `sh scripts/check --timing` (two runs plus a first one) | `353b83f` | PASS, 65 stages each; stage sums 638 s (load 30), 522 s (load 8); the stage table and the median are in `docs/ci-timings.md` "Phase 6 close-out" |
| `dash scripts/check` | `310d108` | PASS, 65 stages, 508 s |
| `sh scripts/check --selftest` | `310d108` | SELFTEST RESULT PASS, 226 PASS lines, 0 FAIL, 161 s |
| `sh scripts/audit-history --range 4a8c562..HEAD` | first run at `310d108` | one hit (the invented path of the bench-lint path-leak control); after the narrow allowance of `2b094dd`: clean, 41 commits, 442 blobs |
| `sh scripts/linux-repro`, all eight default parts | `310d108` | RESULT PASS in 5148 s: default-awk (mawk 1.3.4), mawk (clang), gawk, gate-gcc, gate-clang, core-boundary-gcc, release-gcc, fuzz-liveness (three plants found and replayed as crashes, clean run ok); each full gate 65 stages PASS and its selftest PASS in the three awk parts |
| projection | `docs/ci-timings-*.tsv` | `ADDED_GATE_S=68`, `ADDED_STEP_S=0`, `PROJECTION_CI_S=540`: at the limit, not over; no cut |
| INTG-01 | `docs-check` | `INTG rows=11 five_with_reproducer=5`; not ticked by this plan (D-264) |
| D-277 | `git diff` of src/core, src/text, ledger, golden over the phase | only the five header comment edits of 06-01 |

---

## Manual-Only Verifications

None by design (AGENTS.md: zero human UAT). Hand-offs, recorded and not acted on by any plan:

| Hand-off | Why it cannot be automated here | Owner action |
|----------|----------------------------------|--------------|
| The first CI run carrying Phase 6 and its efficiency review | CI runs only after an owner-authorised push (D-64 lineage) | authorise the push; review `docs/ci-timings.md` inputs |
| The first run of `staged.yml` (fuzz and bench) | a workflow can be dispatched or scheduled only from the default branch | merge, then dispatch once |
| Decision 7: LibFuturo contract access | the contract is outside the repository; the default is deferred | supply a git-ignored path or authorise read-only sibling access, or leave deferred |
| Release policy and publication (decision 18) | explicit owner authority | none for Phase 6 |
| Hosted-runner facts: pkgconf already installed, the libFuzzer runtime package name | proved only in the container | read the first CI run |

---

## Validation Sign-Off

- [x] Every requirement and criterion row is green from gate output
- [x] Every negative control above was seen red and its evidence line recorded
- [x] The full gate, `--selftest`, the dash run, all default Linux parts and audit-history over the phase range are clean (an unavailable container is recorded as unverified, never passed)
- [x] The projected CI critical path is at or under 540 s, or the plan stopped and reported
- [x] INTG-01 decided by the D-264 rule and the caveat recorded when ticked
- [x] `nyquist_compliant: true`, `wave_0_complete: true`, `status: final` set by plan 06-10 Task 3 only

**Approval:** complete for Phase 6 scope as a local E0 record, 2026-12-01 (plan 06-10); the CI critical path, the staged workflow and decision 7 stay hand-offs
