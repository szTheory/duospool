---
phase: "06"
slug: "headless-runner-installed-consumer-proof-and-staged-verifica"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-14"
signed: ""
---

# Phase 6 - Validation Strategy

> Per-phase validation contract for the headless runner, the installed-consumer proof and the staged verification (06-CONTEXT D-236..D-277). Created unsigned at planning time; plan 06-09 Task 3 fills the status column from gate output and signs it. The plans `06-01-PLAN.md` to `06-09-PLAN.md` are authoritative for stage names, case ids and verify commands.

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
| **Linux** | `LINUX_REPRO_PARTS="gate-gcc gate-clang core-boundary-gcc"` (06-01), `"gate-gcc gate-clang mawk"` (06-03), `"gawk mawk"` (06-05), `"gate-gcc gate-clang"` (06-06), `gate-gcc` (06-07), `"fuzz-liveness gate-gcc"` (06-08), all default parts including `fuzz-liveness` and `dash scripts/check` in 06-09 Task 3 |
| **Runtime baseline** | `docs/ci-timings.md` "Phase 6 close-out": baseline B0 from 06-01, the new stage seconds, the projection (540 s stop rule); no time is a pass or fail criterion except the stop rule of plan 06-09 |

---

## Sampling Rate

- **After every task commit:** the task's own verify from its plan, plus `sh scripts/check --stage build`
- **Before the commit of a task that edits CMake, presets, `scripts/check`, `core-boundary-check`, `docs-check` or `workflow-check`:** the full `sh scripts/check`
- **After every plan:** `sh scripts/check`, `--selftest`, audit-history over the plan's range, and the Linux part named in the plan
- **06-09 Task 3:** the phase-gate set (`--timing`, dash, `--selftest`, all default Linux parts, audit-history over the phase range)
- **Never:** two gates concurrently in one checkout; a HARNESS_WALL watchdog on a loaded host is re-run unchanged
- **Max feedback latency:** a narrow verify stays under about 2 minutes except the container runs

---

## Requirement and Success-Criterion Map

| Row | Behaviour proved | Automated check | Control that turns it red | Plan | Status (gate output) |
|-----|------------------|-----------------|---------------------------|------|--------|
| RUN-01 / SC1 | Runner takes content, profile, input script and a bound; separate artifacts; absent artifact is missing_artifact | stage `headless` (10 agreement rows, repeat at 2^20 and 2^18, byte equality with `ds_runner --audio-out` and `--video-out`) | 14 `HEADLESS_NEG` controls; `mutation-run-check-digest`, `mutation-run-check-missing` | 06-03 | pending |
| D-256 | One `.dsin` parser, total, closed errors, twins equal the awk flattener | cases `script_parse_rows`, `script_refusal_coverage`, `script_twin_pad_2btn_*` (gate and sanitize) | the 13 refusal codes each observed; a drifted twin fails an assertion | 06-02 | pending |
| D-239..D-249 | Public header, nine functions, pin, wrapper never allocates | stages `public-api-negatives`, `public-api` (`ds_api_test` under gate and sanitize) | 12 header negatives, 5 archive negatives, `mutation-public-api-pin`, `mutation-public-api-nm`, the `api-malloc` boundary case | 06-01 | pending |
| PKG-01 / SC2 | Independent consumer built against the installed prefix with the source and build trees deleted | stage `consumer-proof` (pass line, two processes, evidence equal to the runner, relocation, psg_tone structure, run-cli) | stage `consumer-negatives` (10 controls incl. `abi_mismatch`), `mutation-pkg-rmsrc`, `-leak`, `-reloc`, `-allowlist` | 06-04, 06-05 | pending |
| D-236 | Decision 12 owner-recorded: static archive, one header, pc file, runner, Linux and macOS | `decision-records`, `decision-negatives`, `preflight`, `docs-claims`, `workflow-negatives` (install step) | the preflight and docs-check tool rules | 06-04 | pending |
| CI-02 / SC3 | Loader and script fuzzing staged outside the PR path; a crash input replays in the fast gate | stage `fuzz-replay` (ASan and UBSan replay of seeds and regress files), `LINUX_REPRO fuzz-liveness`, `workflow-negatives` | 3 plants (heap, shift, trap), 12 `fuzz-check` negatives, 4 `WF_STAGED` negatives, `mutation-fuzz-check-*`, `mutation-workflow-staged` | 06-06, 06-08 | pending |
| PERF-01 / SC4 | Named workloads record identity, build, input, warm-up, measurements and uncertainty; correctness asserted in the same run | stage `bench-check` (check mode, determinism of the assert tables, golden record) | 12 `BENCH_CTL` controls incl. the toy core mutant and `BENCH_UNOPTIMIZED`; 12 `bench-lint` negatives; `mutation-bench-lint-rates` | 06-07 | pending |
| INTG-01 / SC5 | LibFuturo fit as reproducible cases, no dependency, LibFuturo side assumed | `docs-claims` (the LFM layer), the INTG line (`five_with_reproducer=5`) | 10 `lfm-*` negatives, `mutation-docs-lfm-pin` | 06-09 | pending |
| D-275, D-278 | Stage count and timing documented once; every stage runs in both CI jobs (no stage skip); shared install and build; 540 s rule | the Phase 6 close-out section, the 540 s projection, `--stage consumer-proof` and `--stage bench-check` in both jobs' command | no skip helper or skip line exists in `scripts/check` | 06-09 | pending |
| D-277 | No machine behaviour, epoch, serial, ds_text or golden change | `git diff --name-only <phase-base>..HEAD -- src/core src/text ledger tests/conformance/golden` lists only header comment edits | the conformance, determinism and golden stages stay unchanged | all | pending |

---

## Per-Task Verification Map

| Task | Plan | Wave | Requirement | Threat ref | Automated command | Status |
|------|------|------|-------------|------------|-------------------|--------|
| 06-01 T1 | 06-01 | 1 | PKG-01, CI-02 | T-06-02, T-06-03 | `sh scripts/check --stage public-api-negatives` and `--selftest mutation-public-api-pin` | pending |
| 06-01 T2 | 06-01 | 1 | PKG-01 | T-06-01, T-06-03 | `--stage public-api`, `--stage core-boundary`, `--stage core-boundary-negatives` | pending |
| 06-01 T3 | 06-01 | 1 | PKG-01 | T-06-01, T-06-04 | `--stage public-api` (APITEST lines pinned to `tests/api/CASES`), `--selftest mutation-public-api-nm` | pending |
| 06-02 T1 | 06-02 | 2 | RUN-01, CI-02 | T-06-05, T-06-07 | `--stage conformance` (`script_parse_rows`, `script_refusal_coverage`) | pending |
| 06-02 T2 | 06-02 | 2 | RUN-01, CI-02 | T-06-06 | `--stage conformance`, `--stage sanitizers` (five twin cases) | pending |
| 06-03 T1 | 06-03 | 3 | RUN-01 | T-06-08, T-06-09, T-06-13 | `--stage outcome-sync`, `--stage outcome-controls`, a first `duospool-run` pass line | pending |
| 06-03 T2 | 06-03 | 3 | RUN-01 | T-06-10, T-06-11, T-06-12, T-06-14 | `duospool-run --verify` on a good, a deleted-artifact and an absent directory | pending |
| 06-03 T3 | 06-03 | 3 | RUN-01 | T-06-11 | `--stage headless`, `--selftest mutation-run-check-digest`, `mutation-run-check-missing` | pending |
| 06-04 T1 | 06-04 | 4 | PKG-01 | T-06-15, T-06-16, T-06-18 | `sh scripts/pkg-install --out build/pkg` and its three check steps | pending |
| 06-04 T2 | 06-04 | 4 | PKG-01 | T-06-17 | `--stage preflight`, `docs-claims`, `workflow-negatives`, `licence-negatives`, `decision-records` | pending |
| 06-05 T1 | 06-05 | 5 | PKG-01 | T-06-19, T-06-20, T-06-21 | `--stage consumer-proof`, `--stage headless` (`HEADLESS_XOPT`) | pending |
| 06-05 T2 | 06-05 | 5 | PKG-01 | T-06-20, T-06-22 | `--stage consumer-negatives`, four `mutation-pkg-*` selftests | pending |
| 06-06 T1 | 06-06 | 6 | CI-02 | T-06-25 | `--stage build` (`ds_fuzz_replay`), the fuzz preset configure and library build | pending |
| 06-06 T2 | 06-06 | 6 | CI-02 | T-06-23, T-06-24 | `sh scripts/fuzz-check`, `--stage licences`, `--stage rights-tree` | pending |
| 06-06 T3 | 06-06 | 6 | CI-02 | T-06-25, T-06-26 | `--stage fuzz-replay`, `mutation-fuzz-check-vacuous`, `mutation-fuzz-check-manifest` | pending |
| 06-07 T1 | 06-07 | 7 | PERF-01 | T-06-27, T-06-30 | `ds_bench --selftest-stats`, a Debug `--mode measure` refusal | pending |
| 06-07 T2 | 06-07 | 7 | PERF-01 | T-06-28, T-06-29 | `sh scripts/bench --check`, `sh scripts/bench-lint` | pending |
| 06-07 T3 | 06-07 | 7 | PERF-01 | T-06-27 | `--stage bench-check`, `--selftest mutation-bench-lint-rates` | pending |
| 06-08 T1 | 06-08 | 8 | CI-02 | T-06-34 | `LINUX_REPRO_PARTS=fuzz-liveness sh scripts/linux-repro` | pending |
| 06-08 T2 | 06-08 | 8 | CI-02 | T-06-31, T-06-32, T-06-33 | `--stage workflow`, `workflow-negatives`, `--selftest mutation-workflow-staged` | pending |
| 06-09 T1 | 06-09 | 9 | INTG-01 | T-06-35, T-06-36 | `--stage docs-claims`, `docs-claims-negatives`, `--selftest mutation-docs-lfm-pin` | pending |
| 06-09 T2 | 06-09 | 9 | INTG-01 | T-06-38 | `--stage docs-claims`, `--stage consumer-proof`, `--stage bench-check`; no stage-skip mechanism exists (D-278) | pending |
| 06-09 T3 | 06-09 | 9 | INTG-01 | T-06-35, T-06-37 | the phase-gate set; `--stage ci-timings-controls` | pending |

---

## Wave 0 Requirements

None. No test framework is added: the gate, its checkers and its mini-root conventions already exist (`run_controls`, `tests/gate`, `tests/docs`, `tests/workflow`, `tests/licence`, the toy machinery). The one new tool prerequisite is pkgconf or pkg-config (preflight, D-236); the first container proof of it is the gawk part of 06-05.

---

## Negative controls seen red (gate output)

To be filled from gate output by 06-09 Task 3, one evidence line each. Every control below must be seen turning its stage red (or giving its named outcome) before the file is signed.

| Control | Expected evidence | Plan | Seen |
|---------|-------------------|------|------|
| `header-edit-no-repin`, `abi-macro-mismatch`, token, include and compile cases | `API_HEADER_CHANGED`, `API_ABI_MISMATCH`, `API_TOKEN`, `API_INCLUDE`, `API_COMPILE_C` | 06-01 | pending |
| `archive-extra`, `-missing`, `-namespace`, `-writable`, `-undef`; `api-malloc` | `API_ARCHIVE_EXTRA`, `API_ARCHIVE_MISSING`, `API_NAMESPACE`, `API_WRITABLE`, `API_UNDEF`, `CB_UNDEF_SYMBOL` | 06-01 | pending |
| the 13 script refusal codes and the 160, 161, 1024, 1025, 65536, 65537 boundaries | each code observed by a `script_parse_rows` row; coverage kind green | 06-02 | pending |
| delete, truncate, flip, no manifest, garbled manifest; non-empty OUT; bound too small; bad profile, script, ROM; omitted verdict; SIGTERM hook; tiny sink | exits 6, 6, 6, 6, 3, 3, 2, 3, 3, 3, 3, 5, 3 with the named outcome | 06-03 | pending |
| extra file, planted source path, baked pc, header removed, wrong exact version, sed-edited ABI macro, four broken ROMs, suppressed artifact, leaky debug archive | `PKG_ALLOWLIST`, `PKG_LEAK`, `PKG_RELOC`, build failure, nonzero, `reason=abi_mismatch` exit 3, outcomes 1, 2, 1, 3, exit 6, leak count above 0 | 06-04, 06-05 | pending |
| the three plants and the clean replay; hex negatives; 12 corpus negatives | sanitizer text for heap and shift, signal death for trap, exit 0 without the flag; exit 2; `FUZZ_*` codes | 06-06 | pending |
| three engine-found plants replayed through the driver | `LINUX_REPRO fuzz-liveness PASS`, three `FUZZ_LIVENESS plant=` lines | 06-08 | pending |
| pull request trigger, push trigger, dispatch inputs, matrix in `staged.yml` | `WF_STAGED` each | 06-08 | pending |
| wrong sink pin, wrong steps pin, wrong machine_time pin, bad ROM, wrong ROM sha, toy mutant, Debug measure, backwards clock, zero-length sample | `BENCH_OUTPUT_MISMATCH`, `BENCH_PIN_MISMATCH` x2, `BENCH_VERDICT`, `BENCH_INPUT_MISMATCH`, `BENCH_OUTPUT_MISMATCH`, `BENCH_UNOPTIMIZED`, `BENCH_CLOCK` x2 | 06-07 | pending |
| ten `lfm-*` negatives | `LFM_*` codes | 06-09 | pending |

---

## Close-out results (plan 06-09)

To be filled by 06-09 Task 3 from gate output: the `--timing` stage table against B0, dash result, selftest PASS count, each Linux part line and duration, the audit-history result over the phase range, the stage count (65), the projected CI critical path and the 540 s verdict, the INTG-01 decision, the size-shape check of every added file.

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

- [ ] Every requirement and criterion row is green from gate output
- [ ] Every negative control above was seen red and its evidence line recorded
- [ ] The full gate, `--selftest`, the dash run, all default Linux parts and audit-history over the phase range are clean (an unavailable container is recorded as unverified, never passed)
- [ ] The projected CI critical path is at or under 540 s, or the plan stopped and reported
- [ ] INTG-01 decided by the D-264 rule and the caveat recorded when ticked
- [ ] `nyquist_compliant: true`, `wave_0_complete: true`, `status: final` set by plan 06-09 Task 3 only

**Approval:** unsigned (plan 06-09 signs it)
