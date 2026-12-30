<!-- SPDX-License-Identifier: Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# CI timings

This file records how long the CI definition (`.github/workflows/gate.yml`, record 0006) takes on a real run, and what to do with the numbers.
A row is produced by `sh scripts/ci-timings RUN_ID` (a read-only `gh run view`) and pasted here in a normal commit. No bot commits this file and
no timing artifact is uploaded (D-63). The tool also reads a canned file (`sh scripts/ci-timings --tsv FILE`) so that its output is tested offline
by the `ci-timings-controls` stage of `scripts/check`.

## Status

CI-CHECKPOINT: verified (answer: authorised-branch-pr) run 42939483070

The owner decision that allowed the push is recorded here as it was given. Answer option id: `authorised-branch-pr`. The owner's selection, verbatim:
"Push branch + PR, allowlist the 2 paths (Recommended)", chosen in the /gsd-autonomous session on 2026-11-10, answering the question about pushing one
phase branch and opening a pull request for the first CI run. It is not `authorised-branch-pr-and-settings`: no repository setting was changed and no
ruleset was created. The scope was one branch, `gsd/phase-02-deterministic-machine-shell-hucard-boundary-and-fail-closed`, and one pull request into
`main`; `main` was not pushed to, no tag was created, no force-push was used.

Success criterion 5 is verified by one real run: the `gate` job of run 42939483070 (pull request 1, head `f273fed`) concluded success on a GitHub-hosted
`ubuntu-24.04` runner. The evidence tier is E0, repeatability: the run shows that the gate command passes on a second machine class with a second awk
and two compilers, not that any profile is accurate. It is the first GitHub-hosted run of the gate, so it is distinct evidence from the local runs and
from the one-off container run below.

## First run (run 42939483070)

Runner image `ubuntu-24.04`, image version 20261101.360.1 (runner 2.338.2), from the run log. The `Tool versions` step writes cmake, ninja, gcc and clang
versions to the job summary, which `gh` and the Actions API do not return (`output.summary` is null), so those four versions are not recorded here;
add them from the job page if they matter. The awk facts come from the log of the `Second awk gate run` step:

- **Default awk (D-74):** `/usr/bin/gawk` (gawk). The first gate run and the range audit ran under gawk. The dual run therefore exercised mawk as the
  second implementation, which is the dialect the owner's machine and gawk both differ from.
- **Second awk:** `/usr/bin/mawk`. It was already installed on the image, so the `apt-get` fallback did not run (the step log holds no apt output). The
  fallback is untested on this image and cheap; keep it as a guard against an image change.
- **Both full gates passed:** `CHECK RESULT PASS` with 47 stages under gawk, and again under mawk.
- The macOS awk (BWK 20200816) is exercised only by the local runs, so three awk implementations now have evidence, from three places.

Step seconds (from the step timestamps of the job): set up, checkout and tool versions 2 s; `Gate` 37 s; `Range audit` 16 s; `gcc build and conformance`
7 s; `clang build and conformance` 9 s; `Second awk gate run` 25 s. Slowest stages inside the gate, from the gaps between the `CHECK` lines (a
rounded estimate, whole seconds): `build` 7 s (cold), `conformance` 6 s, `sanitizers` 5 s, every other stage 2 s or less.

## Efficiency review of the first run

- **Critical path 100 s, queue 0 s.** One job, so the critical path is the job. The local baseline below was 45 s of wall time on a quiet developer
  machine, so the runner is about 2 times slower than that machine, with `Range audit` and the second awk run added. Compare later rows with this one.
- **No cache, and none justified.** The `Gate` step is 37 s as a whole step, over the 30 s rule of thumb, but it is 47 stages and none of them passes
  7 s, so the time is spread out and there is nothing for a cache to hold: the stages build from source with no downloaded dependency. A cache would
  only hide the cold-start failures the job exists to catch.
- **Possible overlap, not changed.** The `Gate` step's `conformance` stage and the `gcc build and conformance` step both build with the system C compiler
  (gcc on this image) in different build directories, which is about 7 s of repeated work. It is kept: the two directories prove a clean gcc preset
  build, and 7 s is far below any threshold. Revisit if the gate grows.
- **The second awk step is 25 s, the largest piece after `Gate`.** It reruns every stage, which is the point (failure class 4). It could be limited to the
  awk-using stages later, but that would take an inventory of those stages, and the saving is under 25 s. Not changed.
- **`timeout-minutes: 10` against a 100 s critical path.** That is a 6 times margin. A single sample is not enough to tighten it; reconsider after
  three or more rows, when a limit of 5 minutes would still leave a margin of about 3 times. Not changed.
- **`Range audit` is 16 s** on this pull request because the range holds the whole phase (130 commits). A normal pull request holds a few commits, so
  expect it to shrink.
- **Nothing was weakened.** No stage, control, selftest or workflow step was skipped, merged or shortened, and no workflow file changed for this review.

## Timing table

Columns: date (UTC), run id, queue seconds (run start minus run creation), seconds per job, run wall seconds (the latest job end minus the run
start, which is the critical path), and the run conclusion.

| Date (UTC) | Run id | Queue s | Job s | Run wall s (critical path) | Notes |
|------------|--------|---------|-------|----------------------------|-------|
| 2026-11-11 | 42939483070 | 0 | gate=98 | 100 | success |
| 2026-11-11 | 43122980214 | 0 | gate=342 | 344 | success |
| 2026-11-12 | 43275379025 | 0 | gate=853 | 856 | success |
| 2026-11-13 | 43352015009 | 0 | gate-gawk=438, gate-mawk=555, gate=3 | 562 | success |
| 2026-11-14 | 43608553480 | 0 | gate-gawk=474, gate-mawk=478, gate=2 | 483 | success |
| 2026-12-15 | 49566700942 | 0 | gate-gawk=536, gate-mawk=653, gate=3 | 661 | success; Phase 28 tip |
| 2026-12-15 | 49594317378 | 0 | gate-gawk=556, gate-mawk=746, gate=5 | 757 | success; Phase 29 tip |
| 2026-12-15 | 49609287446 | 0 | gate-gawk=684, gate-mawk=680, gate=3 | 693 | success; the `v1.8-preview.1` revision |
| 2026-12-15 | 49640591989 | 0 | gate-gawk=543, gate-mawk=861, gate=3 | 871 | success; last full run before v1.19 |
| 2026-12-17 | 49979368339 | 0 | gate-gawk=611, gate-mawk=935, gate=4 | 944 | success; the `v1.19-preview.1` revision |

## Failure classes the job owns

The `gate` job earns its place by catching what the owner's macOS machine cannot. If a change would stop it catching one of these, it needs a
different job, not a deletion.

1. Differences in `sh`, `awk`, userland and `nm` from macOS: the Linux image has dash, mawk or gawk, GNU tools and ELF symbols.
2. Fresh-clone history dependence: a full clone with no local branches or leftover build files, which the protocol-order check and the range audit read.
3. gcc versus clang diagnostics and undefined behaviour: the gate runs one compiler, and two further steps run each compiler on its own build directory.
4. Awk dialect drift: the gate runs a second time under the other awk implementation.

## Standing protocol

- Every CI run is reviewed for low-hanging efficiency wins (iteration time, runner minutes, redundant steps, caching) without weakening the evidence
  of a job (AGENTS.md, "CI and release: review efficiency after every run"). The result of each review, including "nothing to change", is recorded
  here next to the row it is about.
- Revisit caching when any single step exceeds 30 seconds. Until then there is no cache: measure first.
- Review the gate job's `timeout-minutes` limit (D-61; 10 until plan 03-33, 20 since, then 25 per work job and 5 for the aggregator in the parallel-job change below, first run on CI in run 43352015009) against each recorded critical path. The second gate run and
  the two compiler runs add to the job, so the limit may be too tight or needlessly loose.
- Time is a record and a warning, never a failure of the gate (D-60).

## Pending hand-offs

Each item is a setting on the remote repository. It is applied only with the push checkpoint's authorisation (D-80). The owner's answer was
`authorised-branch-pr`, which does not authorise settings, so none was changed and all three stay pending hand-offs for the owner.

1. Actions default workflow permissions set to read-only. Read-only observation on 2026-11-10 (a GET, no change): already `read`.
2. Actions allowed to approve pull requests: off. Read-only observation on 2026-11-10: already off (`can_approve_pull_request_reviews` false).
3. A branch ruleset on `main` that requires the `gate` check (owner gate, D-64). Read-only observation on 2026-11-10: no ruleset exists.

Items 1 and 2 are already at the wanted values on the repository today, but nothing in the repository pins them, so they stay on the list for the owner
to confirm. Item 3 is not done: `main` is unprotected, and the `gate` check exists now (it ran on pull request 1) so a ruleset can name it.

## Local baseline (a local run, not a CI run)

Measured on 2026-11-10 on the owner's development machine (Apple M5 Pro, 18 cores, macOS 26, BWK awk 20200816, Apple clang 21, cmake 4.4.3) with
`sh scripts/check --timing`, a warm tree (`build/` present, so the `build` stage is an incremental no-op). This is a local baseline for later
comparison. It is not a CI measurement, it has no row in the CI timing table above, and the machine was shared: the load average was about 4 at the
start of this run, and it was between 17 and 32 during earlier runs the same day, when the same gate took 69 s and 84 s and 112 s of wall time for
the same work. The seconds are whole seconds from the gate's own `date +%s` clock, so a stage of 0 took under a second.

Wall time of the commands of the phase-end run: `sh scripts/check` 45 s (47 stages, sum of the stage seconds 45), `sh scripts/check --selftest` 10 s,
`dash scripts/check` 46 s, `sh scripts/audit-history` 50 s (full history, 192 commits). No stage ran longer than 20 s, so no `TIMING_WARN` line was
printed; the longest stage was `sanitizers` at 6 s.

| # | Stage | Seconds (local) | Verdict |
|---|-------|-----------------|---------|
| 1 | preflight | 0 | PASS |
| 2 | ledger-entries | 0 | PASS |
| 3 | ledger-negatives | 1 | PASS |
| 4 | ledger-samples | 1 | PASS |
| 5 | decision-records | 0 | PASS |
| 6 | decision-negatives | 0 | PASS |
| 7 | profile-records | 1 | PASS |
| 8 | profile-negatives | 0 | PASS |
| 9 | filename-controls | 1 | PASS |
| 10 | empty-expect-controls | 0 | PASS |
| 11 | provenance | 0 | PASS |
| 12 | provenance-negatives | 1 | PASS |
| 13 | licences | 0 | PASS |
| 14 | licence-negatives | 1 | PASS |
| 15 | protocol-order | 0 | PASS |
| 16 | protocol-negatives | 3 | PASS |
| 17 | score-controls | 1 | PASS |
| 18 | results | 0 | PASS |
| 19 | results-negatives | 0 | PASS |
| 20 | ingest-controls | 1 | PASS |
| 21 | flatten-controls | 0 | PASS |
| 22 | cancel-controls | 1 | PASS |
| 23 | outcome-controls | 0 | PASS |
| 24 | rights-tree | 1 | PASS |
| 25 | rights-negatives | 3 | PASS |
| 26 | audit-synthetic | 4 | PASS |
| 27 | inventory | 1 | PASS |
| 28 | inventory-negatives | 1 | PASS |
| 29 | workflow | 0 | PASS |
| 30 | workflow-negatives | 0 | PASS |
| 31 | docs-claims | 0 | PASS |
| 32 | docs-claims-negatives | 1 | PASS |
| 33 | ci-timings-controls | 0 | PASS |
| 34 | build | 0 | PASS |
| 35 | outcome-sync | 0 | PASS |
| 36 | conformance | 5 | PASS |
| 37 | sanitizers | 6 | PASS |
| 38 | excluded-mode-controls | 0 | PASS |
| 39 | record-lint | 0 | PASS |
| 40 | record-lint-negatives | 1 | PASS |
| 41 | core-boundary | 0 | PASS |
| 42 | core-boundary-negatives | 2 | PASS |
| 43 | determinism | 1 | PASS |
| 44 | determinism-negatives | 1 | PASS |
| 45 | fixtures | 1 | PASS |
| 46 | fixture-negatives | 0 | PASS |
| 47 | named-controls | 5 | PASS |

### Container run (one-off, not CI)

`sh scripts/linux-repro` ran the gate in a throwaway Ubuntu 24.04 container (linux/amd64, emulated on this arm64 Mac; gcc 13.3.0, clang 18.1.3,
cmake 3.28.3, mawk 1.3.4, gawk 5.2.1, dash as `sh`). The whole one-off run took 802 s: install and the six parts. Each full gate took 193 s
(default awk, gcc), 207 s (mawk, clang) and 216 s (gawk, gcc), plus a selftest each, from a cold `build/`. The emulated numbers are not a prediction
for a GitHub runner: the heaviest stages there were `named-controls` (19 to 20 s), `conformance` (17 to 20 s), `protocol-negatives` (15 to 17 s) and
`audit-synthetic` (15 to 16 s), against 3 to 5 s here. The container run is a one-off and has no row in the CI timing table.

### Efficiency review of this baseline

- **Where the time goes.** The gate is a long tail of many stages of 0 to 3 s with a few of 4 to 6 s (`sanitizers`, `named-controls`, `conformance`,
  `audit-synthetic`). No stage is near the 30 s per step threshold (D-61) that would justify a cache, so none is added: measure first.
- **Spawn cost, not cmake.** An earlier warm run the same day spent about 30 s of user CPU and about 38 s of system CPU (more than the wall time because the
  compilers and ninja run in parallel), and system time larger than user time points at process creation (`sh`, `awk`, `git`, `grep`), not compiling. The `build` stage is 0 s warm and 2 s cold.
  The compile-heavy stages (`sanitizers`, `conformance`, `named-controls`, which build the runner and the toy cores) are real evidence and not
  repeated work.
- **Load dominates the variance.** The same gate took 45 s on a quiet machine and up to 112 s when other processes loaded it, so a single local
  number is a noisy proxy for CI. Read the first CI row against this baseline only after allowing for runner speed.
- **Nothing was weakened.** No stage, control or selftest was skipped, merged or shortened to save time.
- **What would be tried before adding a cache** (only if a CI step passes 30 s): first, whether the step is dominated by emulated or cold-start cost
  that a warm runner removes; second, running the two independent compiler builds (`gate-gcc`, `gate-clang`) as one job step instead of two cold
  configures; third, reducing repeated `git` spawns in `protocol-negatives` and `audit-synthetic`. A dependency cache is the last resort, because a
  stale cache hides exactly the cold-start failures the job exists to catch.

## Local baseline after W1 (a local run, not a CI run)

CI for the W1 changes: unverified, pending owner push authorisation (D-64). Nothing of W1 (authored fixtures, the cc65 install step in the workflow,
the README and docs-check rule) has run on a GitHub runner, so this file holds no CI row for it and no CI claim. The first-run row above and its
efficiency review describe the Phase 2 gate only. The workflow now installs cc65 before the Gate step (plan 03-07); the first CI run after an
authorised push will add that apt step to the critical path, and the row for it is to be added then.

Measured on 2026-11-11 on the owner's development machine (Apple M5 Pro, 18 cores, macOS 26.6.2, BWK awk 20200816, Homebrew cc65 2.19 whose `ca65`
prints V2.18) with `sh scripts/check --timing` on a warm tree (`build/` present). The machine was shared and loaded: the load average was about 10 to
13 during the run, so the seconds are an upper-leaning local figure, not a quiet-machine one. The seconds are whole seconds from the gate's own clock.

Target and verdict: the warm target is 120 s for the gate. The run took 62 s of wall time for 50 stages (sum of the stage seconds 62), which is under
the target with a margin of about 58 s. No stage ran longer than 20 s, so no `TIMING_WARN` line was printed; the longest was `sanitizers` at 7 s.
`sh scripts/check --selftest` took 14 s. Against the Phase 2 local baseline above (45 s for 47 stages on a quieter machine), the three added stages
`fixture-build`, `fixture-lint` and `fixture-lint-negatives` cost 0 or 1 s each warm, and `fixtures` grew from 1 s to 2 s (it now runs the
authored image build first, plan 03-06); the rest of the difference (45 s to 62 s) is not separable from machine load, so no regression is claimed.

| # | Stage | Seconds (local) | Verdict |
|---|-------|-----------------|---------|
| 1 | preflight | 0 | PASS |
| 2 | ledger-entries | 1 | PASS |
| 3 | ledger-negatives | 1 | PASS |
| 4 | ledger-samples | 0 | PASS |
| 5 | decision-records | 0 | PASS |
| 6 | decision-negatives | 1 | PASS |
| 7 | profile-records | 0 | PASS |
| 8 | profile-negatives | 1 | PASS |
| 9 | filename-controls | 1 | PASS |
| 10 | empty-expect-controls | 0 | PASS |
| 11 | provenance | 0 | PASS |
| 12 | provenance-negatives | 1 | PASS |
| 13 | licences | 1 | PASS |
| 14 | licence-negatives | 1 | PASS |
| 15 | protocol-order | 0 | PASS |
| 16 | protocol-negatives | 6 | PASS |
| 17 | score-controls | 0 | PASS |
| 18 | results | 0 | PASS |
| 19 | results-negatives | 1 | PASS |
| 20 | ingest-controls | 0 | PASS |
| 21 | flatten-controls | 1 | PASS |
| 22 | cancel-controls | 1 | PASS |
| 23 | outcome-controls | 0 | PASS |
| 24 | rights-tree | 2 | PASS |
| 25 | rights-negatives | 5 | PASS |
| 26 | audit-synthetic | 5 | PASS |
| 27 | inventory | 2 | PASS |
| 28 | inventory-negatives | 1 | PASS |
| 29 | fixture-lint | 0 | PASS |
| 30 | fixture-lint-negatives | 1 | PASS |
| 31 | workflow | 0 | PASS |
| 32 | workflow-negatives | 1 | PASS |
| 33 | docs-claims | 0 | PASS |
| 34 | docs-claims-negatives | 0 | PASS |
| 35 | ci-timings-controls | 0 | PASS |
| 36 | fixture-build | 0 | PASS |
| 37 | build | 0 | PASS |
| 38 | outcome-sync | 1 | PASS |
| 39 | conformance | 6 | PASS |
| 40 | sanitizers | 7 | PASS |
| 41 | excluded-mode-controls | 0 | PASS |
| 42 | record-lint | 0 | PASS |
| 43 | record-lint-negatives | 1 | PASS |
| 44 | core-boundary | 0 | PASS |
| 45 | core-boundary-negatives | 3 | PASS |
| 46 | determinism | 2 | PASS |
| 47 | determinism-negatives | 0 | PASS |
| 48 | fixtures | 2 | PASS |
| 49 | fixture-negatives | 1 | PASS |
| 50 | named-controls | 5 | PASS |

### Efficiency review of the W1 baseline

- **Where the time goes.** The same long tail of short stages as before; the largest are `sanitizers` 7 s, `conformance` 6 s, `protocol-negatives` 6 s,
  and `named-controls`, `audit-synthetic` and `rights-negatives` 5 s each. None is near the 30 s per step threshold (D-61), so no cache is added.
- **The fixture stages are cheap.** `fixture-build` rounds to 0 s (under a second) for the five small authored images; the `fixtures` stage runs the
  image build first (plan 03-06) and takes 2 s. A cold-tree figure was not measured here.
- **Not measured.** A cold tree, the Linux container run and any GitHub runner run were not part of this measurement. The apt install of cc65
  is the one step with no number at all.
- **Nothing was weakened.** No stage, control or selftest was skipped, merged or shortened to save time.

## Toy controls run only their EXPECT cases (quick task 261111-e8l; local runs, not CI runs)

Change: `controls_mode` in `scripts/conformance-run` used to run every toy control (nine of them) against the whole case list (181 cases), while the
judge reads only the case ids in each control's `EXPECT` (1 to 3 ids). Each toy now runs against a cases file cut down to those ids (`filter_cases`),
and an `EXPECT` id that the cut loses is a harness error (exit 2), never a pass. The selftest `mutation-toy-filter` proves that. The verdicts are
unchanged: the outcome of every `EXPECT` id is the same as under the full list (12 ids, all `guest_failure`, same assertion counts; table in the
commit message of the change).

These are local, load-dependent measurements on a shared developer machine, not a CI claim; CI evidence stays unverified, pending owner push
authorisation. The machine was heavily loaded by unrelated jobs, so compare the per-stage seconds below and the same-moment A/B pair, not the totals.

Same-moment A/B of the conformance stage alone (`sh scripts/conformance-run run`, warm build, old script from the parent commit against the new one,
run one after the other; load average is 1, 5 and 15 minutes at the start of each run):

| Run | Script | Wall s | Load average at start |
|-----|--------|--------|-----------------------|
| 1 | old (whole list per toy) | 122 | 13.33 17.68 18.64 |
| 1 | new (EXPECT cases only) | 29 | 27.52 20.16 19.41 |
| 2 | old | 140 | 30.46 21.65 19.98 |
| 2 | new | 25 | 61.64 37.94 26.81 |

Full `sh scripts/check --timing`, before and after (54 stages, all `PASS` in both; the stage line is the TIMING line):

| Measure | Before | After | Note |
|---------|--------|-------|------|
| Load average at start | 24.76 22.07 19.84 | 56.23 39.04 27.65 | the after run saw 2 to 3 times the load |
| Load average at end | 17.79 19.39 19.26 | 62.51 50.14 35.70 | |
| `conformance` s | 122 | 31 | the stage this change touches |
| `sanitizers` s | 47 | 66 | unchanged code; the toy controls do not run in the sanitize mode, so the difference is load |
| Other 52 stages, sum of TIMING s | 131 | 215 | unchanged code; load again (conformance and sanitizers excluded) |
| Sum of TIMING s (all stages) | 300 | 312 | `time`: 4:59.94 before, 5:13.50 after |

Reading: the conformance stage went from 122 s to 31 s although the load was higher, and the A/B pair above, run back to back, agrees (122 and 140 s
before, 29 and 25 s after). The total did not drop in this pair of runs only because the unchanged stages took longer under the heavier load
(`sanitizers` 47 to 66 s, the others 131 to 215 s in sum). A quiet-machine run would show the saving in the total; it was not available here.
Nothing was weakened: no stage, control or selftest was skipped, merged or shortened, and every toy still shows `CONTROL NAME RED_OK`.

## Local baseline after W8 (a local run, not a CI run)

CI for Phase 3: unverified, pending owner push authorisation (D-64). Nothing of Phase 3 has run on a GitHub runner: the only CI run on record is the
Phase 2 run above (pull request 1, head `f273fed`), and about 180 commits have been made since that head (the Phase 2 review fixes and Phase 3). Nothing was
pushed, no pull request was opened and no repository setting changed in plan 03-33. This file holds no CI row for Phase 3 and makes no CI claim for it.

Measured on 2026-11-11 on the owner's development machine (Apple M5 Pro, 18 cores, macOS 26.6.2, BWK awk 20200816, Apple clang 21, cmake 4.4.3), commit
`5221619`, warm tree (`build/` present), with `sh scripts/check --timing`. The machine is shared with unrelated jobs and the load was never quiet, so two
runs are recorded. Run A: 193 s wall (`time -l`: 129 s user, 56 s system), load average 14.9 16.8 23.3 at the start and 15.3 15.3 21.4 at the end.
Run B: 295 s wall (155 s user, 88 s system), load average 49.8 65.4 50.7 at the start and 14.0 36.3 41.8 at the end. All 56 stages passed in both. Single
stage runs at load 12 to 16: `conformance` 37 s (33 s user), `sanitizers` 71 s (62 s user), `determinism` 36 s (32 s user). User time close to wall
time says these three stages are compute, not waiting.

Target and verdict: the warm target is 120 s (D-132). **Missed**: 193 s in the better run (73 s over) and 295 s in the loaded one. Even the user CPU
time of run A (129 s) is above the target, so a quiet machine would not meet it either. Time is a record and never fails the gate. Stages over 20 s,
run A: `conformance` 31 s, `sanitizers` 52 s, `determinism` 30 s (113 s of 192, 59 percent); in run B the same three (55, 65, 24 s). Against the W1
baseline (62 s for 50 stages, `conformance` 6 s, `sanitizers` 7 s, `determinism` 2 s) the growth is these three stages: 234 case files, the
guest cases and the random, chunk and snapshot sweeps run through the machine, and again under ASan and UBSan. Every other stage is 10 s or less in
run A. The Linux columns are the one-off container runs below, cold builds under emulation, and are not comparable with the macOS columns.

| # | Stage | Run A s (mac) | Run B s (mac) | Linux gawk+gcc s (emulated) | Linux mawk+clang s (emulated) | Verdict (mac) |
|---|-------|---------------|---------------|-----------------------------|-------------------------------|---------------|
| 1 | preflight | 0 | 0 | 1 | 1 | PASS |
| 2 | ledger-entries | 1 | 8 | 7 | 6 | PASS |
| 3 | ledger-negatives | 2 | 10 | 14 | 11 | PASS |
| 4 | ledger-samples | 1 | 5 | 2 | 3 | PASS |
| 5 | decision-records | 0 | 1 | 2 | 1 | PASS |
| 6 | decision-negatives | 1 | 2 | 10 | 9 | PASS |
| 7 | profile-records | 1 | 0 | 1 | 0 | PASS |
| 8 | profile-negatives | 1 | 1 | 9 | 9 | PASS |
| 9 | filename-controls | 1 | 1 | 4 | 3 | PASS |
| 10 | empty-expect-controls | 0 | 1 | 3 | 3 | PASS |
| 11 | provenance | 0 | 0 | 1 | 1 | PASS |
| 12 | provenance-negatives | 2 | 3 | 10 | 9 | PASS |
| 13 | licences | 3 | 7 | 16 | 16 | PASS |
| 14 | licence-negatives | 1 | 3 | 5 | 6 | PASS |
| 15 | protocol-order | 0 | 1 | 2 | 2 | PASS |
| 16 | protocol-negatives | 6 | 17 | 30 | 30 | PASS |
| 17 | score-controls | 1 | 1 | 6 | 4 | PASS |
| 18 | results | 0 | 0 | 1 | 1 | PASS |
| 19 | results-negatives | 0 | 1 | 3 | 2 | PASS |
| 20 | ingest-controls | 2 | 1 | 10 | 9 | PASS |
| 21 | flatten-controls | 1 | 1 | 9 | 7 | PASS |
| 22 | cancel-controls | 1 | 2 | 3 | 3 | PASS |
| 23 | outcome-controls | 1 | 0 | 2 | 1 | PASS |
| 24 | rights-tree | 2 | 7 | 14 | 11 | PASS |
| 25 | rights-negatives | 7 | 13 | 40 | 33 | PASS |
| 26 | audit-synthetic | 5 | 15 | 44 | 36 | PASS |
| 27 | inventory | 5 | 9 | 53 | 42 | PASS |
| 28 | inventory-negatives | 1 | 3 | 13 | 12 | PASS |
| 29 | fixture-lint | 0 | 0 | 1 | 0 | PASS |
| 30 | fixture-lint-negatives | 1 | 3 | 7 | 7 | PASS |
| 31 | input-check | 0 | 0 | 2 | 2 | PASS |
| 32 | input-check-negatives | 2 | 4 | 14 | 13 | PASS |
| 33 | xasm | 0 | 0 | 0 | 0 | PASS |
| 34 | opcode-oracle | 0 | 0 | 0 | 0 | PASS |
| 35 | opcode-oracle-negatives | 1 | 1 | 3 | 3 | PASS |
| 36 | xasm-negatives | 0 | 1 | 3 | 3 | PASS |
| 37 | workflow | 0 | 0 | 1 | 1 | PASS |
| 38 | workflow-negatives | 1 | 3 | 10 | 8 | PASS |
| 39 | docs-claims | 0 | 1 | 1 | 3 | PASS |
| 40 | docs-claims-negatives | 1 | 1 | 8 | 6 | PASS |
| 41 | ci-timings-controls | 0 | 1 | 1 | 1 | PASS |
| 42 | fixture-build | 1 | 2 | 6 | 5 | PASS |
| 43 | build | 0 | 0 | 5 | 8 | PASS |
| 44 | outcome-sync | 0 | 1 | 2 | 2 | PASS |
| 45 | conformance | 31 | 55 | 136 | 156 | PASS |
| 46 | sanitizers | 52 | 65 | 147 | 146 | PASS |
| 47 | excluded-mode-controls | 1 | 0 | 3 | 2 | PASS |
| 48 | record-lint | 0 | 0 | 1 | 1 | PASS |
| 49 | record-lint-negatives | 1 | 1 | 8 | 5 | PASS |
| 50 | core-boundary | 3 | 3 | 18 | 17 | PASS |
| 51 | core-boundary-negatives | 4 | 3 | 30 | 26 | PASS |
| 52 | determinism | 30 | 24 | 54 | 45 | PASS |
| 53 | determinism-negatives | 0 | 0 | 2 | 1 | PASS |
| 54 | fixtures | 6 | 5 | 33 | 23 | PASS |
| 55 | fixture-negatives | 1 | 0 | 5 | 3 | PASS |
| 56 | named-controls | 10 | 7 | 38 | 34 | PASS |
| | sum of stage seconds | 192 | 294 | 854 | 792 | |

### Container run after W8 (one-off, not CI)

Two local one-off container runs of `scripts/linux-repro` (ubuntu:24.04, linux/amd64 emulated on this arm64 Mac, cold `build/`, host load 16 to 33
and shared with another project's container). They are local runs, never CI claims.

- **Two earlier runs (both stopped, part `gawk`, gawk 5.2.1, gcc 13.3.0, cmake 3.28.3):** together they found two defects that macOS never showed, both
  fixed in plan 03-33. The first run: gcc 13 reported `-Werror=format-truncation` in five places of the conformance runner and the `build` stage failed
  (fixed in commit `249860b`, then checked with part `gate-gcc`, 79 s, passed). The second run: UBSan reported `memcpy` of zero bytes through a null
  pointer at `obskinds.c:854` and the `sanitizers` stage failed (fixed in commit `5221619`). Each was stopped during its selftest, the tree was fixed
  and the run repeated.
- **Final run, part `gawk` (real script):** gate exit 0, 56 stages PASS in 856 s (sum of stage seconds 854), selftest exit 0 (113 SELFTEST lines, no FAIL),
  the part about 1250 s with the install. Slowest stages: `conformance` 136 s, `sanitizers` 147 s, `determinism` 54 s, `inventory` 53 s,
  `audit-synthetic` 44 s, `rights-negatives` 40 s, `named-controls` 38 s, `fixtures` 33 s.
- **Final run, part `mawk` (a scratch copy of the script with the selftest omitted, because CI does not run it):** mawk 1.3.4, clang 18.1.3. Gate exit 0,
  56 stages PASS in 793 s (sum 792): `conformance` 156 s, `sanitizers` 146 s (so the sanitizers stage also passes under clang 18 on Linux), `determinism`
  45 s. The whole part took 870 s. The scratch copy is not committed; it differs from `scripts/linux-repro` only in the selftest line and the repository root.
- **Reading:** the Linux gate now passes under the two awk implementations and the two compilers of the CI job, as a local run. The numbers are about
  4 to 8 times the expected runner times (see the calibration below) and are not a prediction of a runner.

### Estimated CI critical path for the Phase 3 gate (an estimate, not a measurement)

There is no CI row for the Phase 3 gate, so the job time is estimated. The only calibration is the Phase 2 pair (47 stages): the one-off container
gates took 216 s (gawk, gcc) and 207 s (mawk, clang), and the real runner took 37 s (`Gate`) and 25 s (`Second awk gate run`), a factor of 5.8 and 8.3.
Compute-heavy stages scale less than process-spawning ones (`conformance`: 17 to 20 s emulated against 6 s on the runner, a factor of 3), and the three
compute stages are now 39 to 44 percent of the gate, so the factor is applied per group: 5.8 or 8.3 for the spawn-bound stages and 3 to 5 for the three
compute stages. This is one calibration point and an emulator, so the uncertainty is wide, at least plus or minus 50 percent.

| Part of the job | Low s | Central s | High s | Basis |
|-----------------|-------|-----------|--------|-------|
| Set up, checkout (full clone), tool versions | 7 | 8 | 10 | Phase 2 run: 2 s for the first part; the full clone is larger now |
| Install cc65 (`apt-get update` and install) | 10 | 20 | 30 | not measured anywhere; a guess, the one step with no number |
| Gate (gawk, gcc, cold build) | 147 | 175 | 201 | 854 s emulated, scaled as above |
| Range audit (pull request only) | 30 | 45 | 60 | 16 s for 130 commits in run 42939483070; the first pull request of this branch holds about 370 |
| gcc build and conformance | 23 | 35 | 45 | the `conformance` stage again, in a second build directory |
| clang build and conformance | 26 | 40 | 52 | same, clang 18 |
| Second awk gate run (mawk, gcc) | 95 | 135 | 170 | 792 s emulated, scaled as above |
| **Job** | **338 (5.6 min)** | **458 (7.6 min)** | **568 (9.5 min)** | |

A local cross-check gives the same order: the local gate took 193 to 295 s, and the runner was about 0.8 times the local figure in Phase 2 (37 s against
45 s), which puts `Gate` at 155 to 240 s and the job at about 8 to 11 minutes. So the estimate runs from about 6 to 11 minutes, and the old limit of
10 minutes sits inside it. **`timeout-minutes: 10` is not safe for the first Phase 3 run.**

### Efficiency review after W8 (decisions)

- **`timeout-minutes` raised from 10 to 20** in `.github/workflows/gate.yml`, the smallest safe change (a limit only bounds a hung job, so a higher limit
  costs nothing when the job is healthy). 20 is about twice the high estimate. The 14 mini-roots of `tests/workflow` were regenerated by the same text
  replacement (each differs from the real file by exactly the lines it differed by before; `ok-gate` is byte-identical to the real file) and
  `workflow`, `workflow-negatives` pass. Tighten it after three recorded Phase 3 rows, as the protocol above says.
- **The second awk run stays a whole gate run.** The awk-call census (a shim for `awk` first on PATH, each stage run alone on macOS, 5736 calls, a lower
  bound) shows 52 of 56 stages run awk; only `preflight`, `empty-expect-controls`, `protocol-order` and `build` run none. The heavy stages are not an
  exception: `conformance` makes 675 awk calls (about 240 parses of the case files with `toml-subset.awk`), `sanitizers` 584, `fixtures` 707, `inventory`
  847 (that stage is awk-bound, 53 s emulated). The only stage that could be dropped from the second run without losing awk coverage in practice is
  `sanitizers`, whose awk work repeats `conformance`'s (the same case parsing; one result-judging call differs), a saving of about
  25 to 40 s of the estimated job. That needs a skip mechanism in `scripts/check` that the gate's fail-closed rule discourages, and the stage does run
  awk, so it is **not** done. Revisit when the first Phase 3 row exists; no failure class (awk dialect, sh and userland, history, compilers) is dropped.
- **Sanitizers under the second compiler (a note, not changed).** CI runs the `sanitizers` stage only under the default `cc`, which is gcc on the runner,
  in both gate runs. The container runs show clang 18 + UBSan passes on Linux (146 s emulated, perhaps 30 to 50 s on a runner), and the first
  container run showed that the compiler matters: gcc's UBSan reported a null-pointer `memcpy` that the macOS clang run never flagged. Two ways to get
  clang's sanitizers: add a third run (about 30 to 50 s), or make the second awk run use clang as `cc` (no extra minutes, but a failure of that run would
  no longer say whether awk or the compiler caused it; `scripts/linux-repro` already pairs mawk with clang). Neither is applied without the owner's
  say, and the first Phase 3 row should come first.
- **The gcc and clang steps repeat `conformance`.** Each rebuilds in its own directory and runs all cases again (an estimated 35 to 40 s each). They
  prove a clean preset build with the strict warning flags under each compiler, and this plan's gcc findings show the value of that. Not changed.
- **`Range audit`** will be long on the first pull request (hundreds of commits) and short on a normal one.
- **Nothing was weakened:** no stage, control, selftest or workflow step was skipped, merged or shortened.
- **Next action:** after the owner authorises a push and the first Phase 3 run exists, add its row to the table above with `sh scripts/ci-timings RUN_ID`,
  compare it with the estimate here, and decide the timeout, the second-awk subset and the sanitizers-under-clang question from that row.

### Optional WLA-DX cross-check (one local run, not CI)

WLA-DX 10.7 from the Homebrew core bottle was installed locally (reversible, outside the repository), `sh scripts/xasm-check --rows 234` was run with
`wla-huc6280` and `wlalink` on PATH, and the tool was then uninstalled. The WLA path had never run. First run: `XASM_WLA_FAILED` (the generated text
wrote the accumulator `inc a`, which WLA reads as an operand named `a`). After spelling accumulator INC and DEC as `ina` and `dea` (commit `f845a1c`) it
assembled all 234 rows and printed one mismatch: **233 rows equal the table, 1 differs**, `BRK` (expected `00` and padding, WLA emitted `00 00`, two
bytes). So `wla=equal` was never printed. This is an observation about one external tool, not a verdict on the table or on ca65, and the reason (a
second signature byte for `BRK`) is a guess that was not checked against the WLA documentation. **No cross-assembler identity claim is made.** Nothing
of WLA is committed and its output was discarded. It was uninstalled because, while it is on PATH, the `xasm` stage of the gate reports the BRK mismatch
and fails; the next step is an owner choice (accept a recorded WLA exception for `BRK`, or leave the optional check unused).

## First Phase 3 CI run (run 43122980214, pull request 2)

Authorised by the owner on 2026-11-11 (answer: "Push as a new branch and PR (Recommended)"): one new branch, `gsd/phase-03-huc6280-cpu-bus-timer-interrupts-and-2-button-pad`,
and one pull request into `main`, with fix-forward commits to the same branch. No repository setting was changed, `main` and the Phase 2 branch were not touched, no tag
was pushed, nothing was force-pushed. The evidence tier is E0, repeatability: the run shows that the Phase 3 gate command passes on a second machine class with a second
awk and two compilers, not that any profile is accurate. This section supersedes the "unverified, pending owner push authorisation" statements above for the Phase 3 gate
as of head `52a3558`. The last head of the branch (the commit that adds this section) has its own run, which is not recorded here.

Three runs, because the first two failed on the first hosted run of the Phase 3 code. Both failures were found only on a GitHub runner (gcc 13 on glibc, `-std=c11 -pedantic -Werror`):

| Run | Head | Job s | Conclusion | Cause |
|-----|------|-------|------------|-------|
| 43122131107 | `2b8a7e6` | 42 | failure | `tests/conformance/reviewkinds.c` called `strtok_r`, which is POSIX and not declared in strict ISO C11 mode (implicit declaration, `-Werror`); the `build` stage failed and the stages that need the runner binary failed after it |
| 43122733150 | `306bae3` | 36 | failure | the same file, `-Werror=format-truncation` on a `%s` into an 8-byte buffer (the length was checked, but not where the compiler could see it) |
| 43122980214 | `52a3558` | 342 | success | both fixed forward: a by-hand comma split (an empty field is now refused, which is stricter) and a `%.2s` conversion |

Both fixes are in `tests/conformance/reviewkinds.c` only, no check was weakened, and the macOS gate passes with them. The apt `cc65` step and the fixture hash pins were not the problem in any run.

**Fixture assembler on the runner.** `apt-get install cc65` installed Ubuntu `cc65 2.19-1`; `ca65` and `ld65` print `V2.18 - Ubuntu 2.19-1` (checked in an Ubuntu 24.04 container with the same package; the runner log prints only the package line), the same
`V2.18` identity that the Homebrew 2.19 bottle prints on the owner's machine. `fixture-build` (21 images) and `fixtures` passed in all three runs and in both awk runs, so the hash pins in the fixture manifest,
which were taken from the Homebrew bottle on macOS, reproduce with the Ubuntu package. That is repeatability across two builds of the same assembler release, not an independent oracle.
The gcc and clang versions are written only to the job summary, which the API does not return, so they are not recorded here (Ubuntu 24.04 ships gcc 13 and clang 18).

Awk: the default was `/usr/bin/gawk` for the first run and the `Range audit`; the second gate run used `/usr/bin/mawk` through the shim. Both full gates printed `CHECK RESULT PASS` (56 stages each). The `apt-get` fallback for the second awk did not run (mawk was already installed).

Step seconds of the green run (from the step timestamps; the run was queued 0 s and the job ran 342 s, the run 344 s):

| Step | Seconds | Share of job |
|------|---------|--------------|
| Set up job, checkout (full clone), tool versions | 4 | 1 percent |
| Install cc65 (`apt-get update` and install) | 8 | 2 percent |
| Gate (gawk, gcc, cold build) | 119 | 35 percent |
| Range audit (the whole branch: 334 commits over `main`, because pull request 1 is not merged) | 37 | 11 percent |
| gcc build and conformance (preset `gate-gcc`) | 31 | 9 percent |
| clang build and conformance (preset `gate-clang`) | 37 | 11 percent |
| Second awk gate run (mawk, gcc) | 104 | 30 percent |

Slowest stages inside the gate, from the gaps between the `CHECK` lines (whole seconds, a rounded estimate), gawk run then mawk run: `sanitizers` 46 and 43, `conformance` 33 and 24, `determinism` 19 and 19; every other stage 2 s or less
(`build` 1 s cold, `fixture-build` under 1 s, `inventory` 2 s, `core-boundary-negatives` 2 s). Those three stages are 98 s of the 119 s and 86 s of the 104 s. The job critical path is the single job, 344 s.

### Efficiency review of the first Phase 3 run

- **Against the estimate above (low 338, central 458, high 568 s):** the real job, 342 s, sits at the low end. `Install cc65` took 8 s (estimate 20), `Gate` 119 s (175), `Second awk` 104 s (135).
  The estimate was too high by about a quarter, so its scaling factors were too pessimistic for the runner.
- **`timeout-minutes: 20` is realistic, not too generous.** 20 minutes is 3.5 times the 344 s critical path. The Phase 2 review asked for about 3 times. The limit only bounds a hung job. Not changed. After three recorded
  Phase 3 rows, 15 minutes (2.6 times) would still leave a margin, and that is the most that should be considered.
- **The second awk run stays a whole-gate run.** 52 of 56 stages run awk, the run found no mawk-only difference, and it costs 104 s (30 percent of the job). The one candidate is `sanitizers` (43 s in this run), whose awk
  work repeats `conformance`'s, but it needs a skip mechanism that the fail-closed rule discourages, and a single green run is not a reason to remove a failure class. Not changed.
- **Sanitizers under clang as well: not yet.** The sanitizers stage runs under gcc only, in both runs, and passed. A third clang run would add about 45 s (13 percent). The CI evidence for the Phase 3 code is two failures that
  were compiler warnings, which the clang step (which passed on its first try) did not share, so gcc is the compiler that has shown differences; no clang-only UB finding exists. The zero-minute alternative is to pair the second awk run with clang
  (as `scripts/linux-repro` does), at the price that a failure no longer says whether awk or the compiler caused it. That is an owner choice and no workflow change was made on speculation.
- **Caching: no candidate.** Cc65 is an 8 s apt install (a cache restore costs about as much). The compile is cheap (`build` 1 s cold). Every step over 30 s (`Gate`, `Range audit`, `gcc`, `clang`, `Second awk`) is test execution of the
  gate itself, not a download or a build artefact, so there is nothing to cache without caching results, which would hide the evidence the job exists to produce.
- **Overlap now over the threshold.** The `gcc build and conformance` step (31 s) repeats the `Gate` step's `conformance` stage: `cc` on the image is gcc, and the preset `gate-gcc` differs from `gate` only by naming gcc.
  It pins the compiler if `cc` changes, and it proved a clean strict-flag build here, so it stays. Revisit if the job needs to get shorter.
- **A strict-flag gap on macOS.** Both CI-only failures would have been caught locally by a gcc strict build; `sh scripts/linux-repro` does that but is a one-off and was last run before the file existed. A tiny gcc syntax check in a container,
  with real compilation (`-fsyntax-only` misses `-Wformat-truncation`), found nothing else at the gate's `-O0`. At `-O2` (not a gate preset) gcc reports `-Wformat-truncation` in `tests/conformance/buskinds.c:110` and `digkinds.c:299`; recorded, not changed.
- **Nothing was weakened.** No stage, control, selftest or workflow step was skipped, merged or shortened.

## First Phase 4 CI run (run 43275379025, pull request 3)

Authorised by the owner on 2026-11-12 (answer: "Stacked PR on the Phase 3 branch (Recommended)"): one new branch, `gsd/phase-04-vce-vdc-raw-video`, and one pull request whose base is the Phase 3
branch (the head of pull request 2), so the diff shows only Phase 4, with fix-forward commits to the same branch. The workflow has no branch filter on `pull_request`, so it runs for a base that is not `main`
(it did). No repository setting was changed, `main`, the Phase 2 and Phase 3 branches and their pull requests were not touched, no tag was pushed, nothing was force-pushed, nothing was merged.
The evidence tier is E0, repeatability: the run shows that the Phase 4 gate command passes on a second machine class with a second awk and two compilers, not that any profile is accurate.
This section supersedes the "unverified, pending owner push authorisation" statements in the Phase 4 sections above. The head that adds this section has its own run, which is not recorded here.

One run, one green result, no fix-forward: the strict-flag gcc defects of Phase 3 did not recur, because `LINUX_REPRO_PARTS='gate-gcc gate-clang core-boundary-gcc' sh scripts/linux-repro` had run on the pushed tree first (all three parts passed, 88 s, emulated).

| Run | Head | Job s | Conclusion | Notes |
|-----|------|-------|------------|-------|
| 43275379025 | `cb2ddeb` | 853 | success | queue 0 s, run 856 s; both full gates printed `CHECK RESULT PASS` with 57 stages; default awk gawk, second awk mawk (already installed, so the apt fallback did not run) |

Runner image `ubuntu-24.04`, image version 20261101.360.1 (runner 2.338.2), the same as the Phase 3 run. The fixture assembler is the Ubuntu `cc65` package again; `fixture-build` and `fixtures` passed in both gate runs,
so the fixture hash pins (taken on macOS) reproduce on the runner, including the Phase 4 video fixtures. That is repeatability across two builds of one assembler release, not an independent oracle.

Step seconds (from the step timestamps; Phase 3 first green run in the last column):

| Step | Seconds | Share of job | Phase 3 run |
|------|---------|--------------|-------------|
| Set up job, checkout (full clone), tool versions | 3 | 0 percent | 4 |
| Install cc65 (`apt-get update` and install) | 10 | 1 percent | 8 |
| Gate (gawk, gcc, cold build) | 339 | 40 percent | 119 |
| Range audit (the Phase 4 range over the Phase 3 base, 79 commits) | 15 | 2 percent | 37 (334 commits) |
| gcc build and conformance (preset `gate-gcc`) | 74 | 9 percent | 31 |
| clang build and conformance (preset `gate-clang`) | 80 | 9 percent | 37 |
| Second awk gate run (mawk, gcc) | 330 | 39 percent | 104 |

Slowest stages inside the gate, from the gaps between the `CHECK` lines (whole seconds, a rounded estimate), gawk run then mawk run, with the Phase 3 gawk figure in brackets: `sanitizers` 172 and 170 (46), `conformance` 72.5 and 71.6 (33),
`determinism` 61.6 and 61.8 (19). Those three stages are 306 s of the 339 s gate and 304 s of the 330 s second run (90 percent and 92 percent). Every other stage is 3.1 s or less: `video-check` 1.8 s, `build` 1.5 s cold,
`fixture-build` 1.0 s, `fixtures` 3.0 s, `named-controls` 2.1 s, `core-boundary` 3.1 s. The job critical path is the single job, 856 s.

### Efficiency review of the first Phase 4 run

- **Against Phase 3:** the job went from 342 s to 853 s (2.5 times); the gate step alone from 119 s to 339 s (2.8 times). All of the growth is three stages that run the cases through the machine, and again under ASan and UBSan: `sanitizers`
  (46 to 172 s), `conformance` (33 to 72.5 s) and `determinism` (19 to 61.6 s). The runner is about as fast as the owner's loaded development machine for these stages (local 62 to 84 s for `conformance`, 146 to 216 s for `sanitizers`).
  The Phase 4 D-176 estimate of +35 s wall (+20 to +60) for the gate was far too low once measured on a runner.
- **`timeout-minutes: 20` is now too tight.** 1200 s against an 856 s critical path is a margin of 1.4 times, where the Phase 2 and Phase 3 reviews asked for about 3 times and the Phase 3 run had 3.5 times. The limit only bounds a hung job,
  but a runner that is 40 percent slower than this one would kill a healthy run and report a failure that is not a defect. Not changed here (it is a recorded decision, D-61, and this review changed no workflow file); the recommendation for the owner
  is 30 minutes, or the parallel-job lever below, which would bring the critical path under 9 minutes and make 20 minutes safe again.
- **The D-176 job trigger fired.** The trigger "the CI job over 600 s with lever (1) not recovering it" is met: 853 s, with lever (1) (toy executables linked against shared object libraries, commit `3a974b4`) applied. The `conformance` stage is also still over its 60 s
  trigger (72.5 s). The A/B effect of lever (1) on a cold runner cannot be separated from this single run (no run exists without it, and `build` itself is 1.5 s cold, so cold compilation is not what is slow); no further lever was applied.
- **The second awk run is 39 percent of the job and found nothing mawk-specific again.** The levers that keep the failure class and cut the critical path, in order of value: (a) run the second awk gate as a parallel second job instead of a later step: runner minutes stay
  the same (plus about 13 s of repeated set-up) and the critical path drops from 856 s to about 520 s (the Gate, range audit, gcc and clang steps are 521 s with set-up) while the second job takes about 343 s; (b) pair the second awk run with clang (as `scripts/linux-repro` does) at the price that
  a failure no longer says whether awk or the compiler caused it. Neither was applied: both change the workflow, which is the owner's decision, and no change was made on one green run.
- **Sanitizers run twice.** The ASan and UBSan stage (172 s and 170 s) is 40 percent of the job in total. Its only awk-dependent part is the same conformance runner that the `conformance` stage covers, so a skip in the second run is the largest single saving (about 170 s)
  but needs a skip mechanism, which the fail-closed rule discourages. Applying D-176 lever (2) (two policies instead of three) to the sanitize preset would save only about 4 to 5 s of 172 s and removes seed evidence, so it is not worth it.
- **Caching: still no candidate.** Cc65 is a 10 s apt install; every long step is test execution, not a download or a build product, so a cache would have to hold results, which would hide the evidence the job exists to produce.
- **Overlap.** The `gcc build and conformance` step (74 s) repeats the `Gate` step's `conformance` stage (`cc` on the image is gcc, and `gate-gcc` differs only by naming gcc); the `clang` step (80 s) is the only run of the conformance stage under clang. The gcc step pins the compiler if `cc` changes and
  proved a clean strict-flag build; it stays. If the job needs to be shorter, the first candidate after the parallel second job is running the gcc and clang steps as two parallel jobs.
- **New stage cost.** `video-check` (added in Phase 4) is 1.8 s per gate run. The Phase 4 video fixtures and cases cost in `conformance`, `sanitizers` and `determinism`, not in a stage of their own.
- **Nothing was weakened.** No stage, control, selftest, case or workflow step was skipped, merged or shortened, and no workflow file changed for this review.

## Owner hand-off list after Phase 3 (recorded once)

Automated and not to be re-asked: every stage, case family, control and selftest added in Phase 3 (56 stages, 113 selftest lines on Linux, the
README claim-word rules and their controls). What only the owner can do or confirm:

1. **Push and pull request authorisation (D-64).** The Phase 2 review-fix commits and every Phase 3 commit (about 180 commits after `f273fed` at the time of
   writing) are local only. CI evidence for them is pending: it needs an authorised push, and the first Phase 3 run then needs the review above.
2. **Three remote settings** (see the pending hand-offs above, unchanged): Actions default workflow permissions read-only, Actions not allowed to
   approve pull requests, and a branch ruleset on `main` requiring the `gate` check.
3. **CODEOWNERS handle:** `@szTheory` was taken from the local git config and is awaiting confirmation.
4. **ADR 0008 (evidence-tier policy)** is still `proposed-default`. The seven supported entries were promoted under that default; confirming or
   changing it is an optional ask.
5. **Optional hardware captures:** not needed for any current claim.
6. **`CLAUDE.md` Technology Stack section** still reads as an unadopted Rust proposal ("research proposal, NOT a decision") while decision 0001
   governs the language and build system. Recorded only; it was not edited.
7. **Optional WLA-DX:** whether to record a `BRK` exception so the optional cross-check can print `equal` (see above).

## Phase 4 measurement spike (plan 04-05; a local run, not a CI run)

CI for Phase 4: unverified, pending owner push authorisation (D-64). Nothing of Phase 4 has run on a GitHub runner and this section makes no CI claim. It is the one measurement D-176 asks plan 04-05 for: the cost of the gate after the first video slice (plans 04-01 to 04-04, 04-18 and 04-19, and the tasks of 04-05), the quiet measure that research F-8 defines for the cut-line trigger, and the
comparison with the D-176 estimates.

Measured on 2026-11-12 on the owner's development machine (Apple M5 Pro, 18 cores, macOS 26.6.2, BWK awk 20200816, Apple clang 21, cmake 4.4.3), on commit `bf53edc` plus the uncommitted files of plan 04-05 Task 3 (the two toys, the `--video-out` rule and its case, the ledger pin), warm tree (`build/` present), with `/usr/bin/time -l sh scripts/check --timing`, once.
The machine is shared with unrelated jobs and was not quiet: load average 11.2 9.0 8.1 at the start and 14.4 10.4 8.8 at the end. All 56 stages passed.

| Measure | This run | Phase 3 run A (W8 section) | D-176 estimate |
|---------|----------|----------------------------|----------------|
| Wall time of `sh scripts/check --timing` | 224 s | 193 s | +35 s central (+20 to +60) over the Phase 3 gate at the end of Phase 4 |
| User CPU (`time -l`), the quiet measure of F-8 | 178.6 s (system 39.6 s) | 129 s (system 56 s) | not estimated; the cut line of D-180 reads "warm quiet gate over 150 s" |
| `conformance` stage | 45 s | 31 s (33 s in the CI row) | about 47 s central, 60 s high, staging trigger 60 s |
| `sanitizers` stage | 88 s | 52 s | not estimated |
| `determinism` stage | 36 s | 30 s | not estimated |

Verdicts, recorded and never failed (D-60, D-63): the warm target of 120 s (D-132) is missed again (it was missed at Phase 3 close, and even the user CPU of run A was above it). By the F-8 measure the cut-line trigger, user CPU over 150 s, is **over** at 178.6 s: +49.6 s of user CPU and +31 s of wall time since the Phase 3 baseline, with six of the 19 plans of Phase 4 done and
the seventh in progress, so the D-176 central
estimate of +35 s wall for the whole phase is already used up in user CPU terms. The growth is mostly two stages: `sanitizers` (+36 s: the conformance cases run again under ASan and UBSan) and `conformance` (+14 s), then `determinism` (+6 s); every other stage is 5 s or less in both runs. The machine was loaded, so a quieter run would read lower in wall time, but the user CPU, which the loaded
machine inflates much less, is the number the trigger uses, and one run is all this spike makes. The conformance stage, 45 s, is under the 60 s staging trigger of D-176. The decision on the cut line is plan 04-11's (the check point), not this plan's.

Seconds per stage (whole seconds from the gate's own clock, so 0 means under a second; run A is the macOS run A of the W8 table above, same 56 stage names):

| # | Stage | Run A s | This run s |
|---|-------|---------|------------|
| 1 | preflight | 0 | 1 |
| 2 | ledger-entries | 1 | 0 |
| 3 | ledger-negatives | 2 | 1 |
| 4 | ledger-samples | 1 | 1 |
| 5 | decision-records | 0 | 0 |
| 6 | decision-negatives | 1 | 1 |
| 7 | profile-records | 1 | 0 |
| 8 | profile-negatives | 1 | 1 |
| 9 | filename-controls | 1 | 0 |
| 10 | empty-expect-controls | 0 | 0 |
| 11 | provenance | 0 | 1 |
| 12 | provenance-negatives | 2 | 0 |
| 13 | licences | 3 | 2 |
| 14 | licence-negatives | 1 | 1 |
| 15 | protocol-order | 0 | 0 |
| 16 | protocol-negatives | 6 | 4 |
| 17 | score-controls | 1 | 0 |
| 18 | results | 0 | 0 |
| 19 | results-negatives | 0 | 0 |
| 20 | ingest-controls | 2 | 1 |
| 21 | flatten-controls | 1 | 1 |
| 22 | cancel-controls | 1 | 1 |
| 23 | outcome-controls | 1 | 0 |
| 24 | rights-tree | 2 | 2 |
| 25 | rights-negatives | 7 | 4 |
| 26 | audit-synthetic | 5 | 4 |
| 27 | inventory | 5 | 4 |
| 28 | inventory-negatives | 1 | 1 |
| 29 | fixture-lint | 0 | 0 |
| 30 | fixture-lint-negatives | 1 | 1 |
| 31 | input-check | 0 | 1 |
| 32 | input-check-negatives | 2 | 1 |
| 33 | xasm | 0 | 0 |
| 34 | opcode-oracle | 0 | 0 |
| 35 | opcode-oracle-negatives | 1 | 0 |
| 36 | xasm-negatives | 0 | 1 |
| 37 | workflow | 0 | 0 |
| 38 | workflow-negatives | 1 | 1 |
| 39 | docs-claims | 0 | 0 |
| 40 | docs-claims-negatives | 1 | 0 |
| 41 | ci-timings-controls | 0 | 1 |
| 42 | fixture-build | 1 | 1 |
| 43 | build | 0 | 0 |
| 44 | outcome-sync | 0 | 0 |
| 45 | conformance | 31 | 45 |
| 46 | sanitizers | 52 | 88 |
| 47 | excluded-mode-controls | 1 | 0 |
| 48 | record-lint | 0 | 0 |
| 49 | record-lint-negatives | 1 | 1 |
| 50 | core-boundary | 3 | 2 |
| 51 | core-boundary-negatives | 4 | 2 |
| 52 | determinism | 30 | 36 |
| 53 | determinism-negatives | 0 | 0 |
| 54 | fixtures | 6 | 5 |
| 55 | fixture-negatives | 1 | 1 |
| 56 | named-controls | 10 | 6 |
| | sum of stage seconds | 192 | 224 |

What this plan's own cases cost, measured one at a time with `ds_runner --only ID` (macOS gate preset, then the sanitize preset): `vdc_fold` 0.33 s and 1.2 s, `observer_vce_pal` 0.74 s and 2.6 s (three policies, three modes, five sink configurations), `vid_noninterference` 0.17 s and 0.6 s, `snapshot_restore_video` 2.2 s and 5.4 s, `chunk_equiv_video_vce_pal` 0.10 s and 0.38 s,
`video_out_rights` and the `--video-out` step well under a second; about 3.6 s and 10 s together. The two new toys each recompile one core unit and run their EXPECT cases (five and three cases), which is inside the `conformance` stage.

### Efficiency review of the spike (decisions)

- **`snapshot_restore_video` is the largest new case and was cut once already.** A restore costs about 0.7 ms (a 92 KB snapshot, the poison, the restore and the member compare), so restoring at every stop of the 1364 and 1366 schedules over the whole 4,000,000-clock run was 20,352 restores and 83 s. Two changes made it 2.2 s: the restored target is now the instance the chain left
  one restore ago (no boot per restore), and the case runs the first 600,000 clocks (about 440 lines, which hold both control register writes and the start of the palette writer), where every stop of the two line-sized schedules is still restored and the 7-clock schedule is restored at every 251st stop and at every stop that falls on a multiple of 1365 (75 stops over the three policies). Not
  reduced further: it is 5 percent of the `conformance` stage. The first lever if the stage nears 60 s is `until_mclk` 600,000 to 300,000 on this case.
- **The sanitize preset is now the largest stage (88 s, 39 percent of the gate wall time).** It repeats the conformance cases under ASan and UBSan; the five new cases cost about 10 s of it. Lever, if the CI job nears 600 s: run the video fixtures under the sanitizers with two policies, the second D-176 lever. Not applied: one local run is not a CI measurement, and no stage was weakened.
- **D-176 levers in order, not applied:** (1) link the toy executables against a shared archive of the runner objects and recompile only the mutated core unit (CMake only); (2) run video fixtures under two policies (zero and one v3 seed). The conformance stage is under its 60 s trigger, and the CI job is unmeasured for Phase 4, so neither is applied.
- **Nothing was weakened.** No stage, control or selftest that existed before this plan was skipped, shortened or removed to save time. The one run length that was cut (`snapshot_restore_video`, above) belongs to a case this plan added, and the cut case keeps every stop of its two line-sized schedules.

## Checkpoint A (plan 04-13; local runs, not CI runs)

CI for Phase 4: unverified: no push authorised (D-64). Nothing of Phase 4 has run on a GitHub runner and this section makes no CI claim. It is the checkpoint A record (the cut line of D-180) that D-176 asks plan 04-13 for: the cost of the gate after the background half of the video work (plans 04-01 to 04-12, 04-17 to 04-19 and the three tasks of 04-13), the quiet measure of
research F-8, the staging
levers of D-176, and the cut-line triggers, each as fired, not fired or unmeasured. The cut itself is decided by the orchestrator and the owner, not here.

Measured on 2026-11-12 on the owner's development machine (Apple M5 Pro, 18 cores, macOS 26.6.2, BWK awk 20200816, Apple clang 21, cmake 4.4.3). **The machine was shared with unrelated jobs and was never quiet: the one-minute load average read between 7 and 43 during these runs.** No quiet window was available and none was waited for, as asked. User CPU is much less sensitive
to load than wall time, but not
insensitive (the same gate read 262 s, 301 s, 374 s and 467 s of user CPU in four runs at load 7 to 43), so every figure below is recorded as measured and is load-dependent.

| Run | What | Wall s | User CPU s | System s | Load average (1 min) at start and end |
|-----|------|--------|------------|----------|---------------------------------------|
| A | `/usr/bin/time -p sh scripts/check --timing`, warm tree, at `5b71676` (task 1 of this plan); the F-8 quiet measure | 397.3 | 301.3 | 79.1 | 21.3 and 14.7 |
| B | the same at `3a974b4` (lever 1 applied; its first build of the new object libraries is inside this run) | 469.9 | 374.4 | 60.1 | 11.0 and 13.5 |
| D | the final run: `/usr/bin/time -p sh scripts/check --timing` at `4620936`, the last commit of this plan before the close-out; the quietest of the runs (load 7.4 at start), so the F-8 figure to read | 321.2 | 262.4 | 45.3 | 7.4 and 9.5 |
| dash | `/usr/bin/time -p dash scripts/check` at `5b71676` | 388.7 | 291.0 | 67.2 | not recorded |
| C | a gate run at `9c6b565` that overlapped the Linux container run; contended, not used for any trigger | 1016.9 | 467.5 | 123.6 | high (container emulation) |

All 57 stages passed in every run (`video-check` is the 57th stage, added in Phase 4). Seconds per stage (whole seconds from the gate's own clock; run A and run B above; the 04-05 spike section above has the same stage names with 56 stages and, at that time, a gate of 224 s wall and 178.6 s user CPU):

| # | Stage | Run A s | Run B s |
|---|-------|---------|---------|
| 1 | preflight | 0 | 0 |
| 2 | ledger-entries | 2 | 1 |
| 3 | ledger-negatives | 3 | 1 |
| 4 | ledger-samples | 1 | 1 |
| 5 | decision-records | 0 | 0 |
| 6 | decision-negatives | 2 | 1 |
| 7 | profile-records | 0 | 0 |
| 8 | profile-negatives | 3 | 1 |
| 9 | filename-controls | 0 | 0 |
| 10 | empty-expect-controls | 1 | 1 |
| 11 | provenance | 1 | 0 |
| 12 | provenance-negatives | 2 | 1 |
| 13 | licences | 4 | 2 |
| 14 | licence-negatives | 1 | 0 |
| 15 | protocol-order | 0 | 1 |
| 16 | protocol-negatives | 8 | 4 |
| 17 | score-controls | 1 | 0 |
| 18 | results | 0 | 0 |
| 19 | results-negatives | 0 | 1 |
| 20 | ingest-controls | 2 | 1 |
| 21 | flatten-controls | 2 | 0 |
| 22 | cancel-controls | 2 | 2 |
| 23 | outcome-controls | 0 | 0 |
| 24 | rights-tree | 4 | 2 |
| 25 | rights-negatives | 7 | 4 |
| 26 | audit-synthetic | 8 | 5 |
| 27 | inventory | 9 | 6 |
| 28 | inventory-negatives | 2 | 1 |
| 29 | fixture-lint | 0 | 0 |
| 30 | fixture-lint-negatives | 2 | 2 |
| 31 | video-check | 4 | 2 |
| 32 | input-check | 0 | 0 |
| 33 | input-check-negatives | 3 | 1 |
| 34 | xasm | 0 | 0 |
| 35 | opcode-oracle | 0 | 0 |
| 36 | opcode-oracle-negatives | 0 | 1 |
| 37 | xasm-negatives | 2 | 1 |
| 38 | workflow | 0 | 0 |
| 39 | workflow-negatives | 2 | 1 |
| 40 | docs-claims | 0 | 0 |
| 41 | docs-claims-negatives | 1 | 1 |
| 42 | ci-timings-controls | 0 | 0 |
| 43 | fixture-build | 3 | 1 |
| 44 | build | 1 | 1 |
| 45 | outcome-sync | 0 | 0 |
| 46 | conformance | 84 | 67 |
| 47 | sanitizers | 152 | 216 |
| 48 | excluded-mode-controls | 1 | 1 |
| 49 | record-lint | 0 | 1 |
| 50 | record-lint-negatives | 1 | 6 |
| 51 | core-boundary | 3 | 4 |
| 52 | core-boundary-negatives | 4 | 6 |
| 53 | determinism | 55 | 95 |
| 54 | determinism-negatives | 0 | 1 |
| 55 | fixtures | 6 | 13 |
| 56 | fixture-negatives | 0 | 2 |
| 57 | named-controls | 8 | 11 |
| | sum of stage seconds | 397 | 470 |

The warm target of 120 s (D-132) is missed again, as it was at Phase 3 close and at the 04-05 spike. Compared with the spike (six plans done: conformance 45 s, sanitizers 88 s, determinism 36 s, user CPU 178.6 s) the growth sits in the same three stages: `conformance` 62 to 84 s, `sanitizers` 146 to 216 s and `determinism` 52 to 95 s, with every other stage at 11 s or less.
The wall figures of those three stages
swing by a factor of 1.4 between runs A and B on the same code, which is the load, not the code.

Where the `conformance` stage goes (warm tree, `ds_runner` alone with the same arguments as the gate, 315 RESULT lines): 51.2 s wall and 48.2 s user for the cases, so the other 24 s of the stage (72.5 s user for `sh scripts/check --stage conformance` at load 13) are the toy controls (25 toys, each run on its EXPECT cases only), the hash sweep and the host hash steps. This
plan's own new cases cost, one at a time with
`ds_runner --only ID` in the gate preset: `vdc_poweron_policy_diff` 1.1 s user (5 fixtures and the control under 3 policies, 6 million clocks each), `vdc_random_regs` 0.3 s (32 programs), `chunk_equiv_random32_video` 1.5 s; the VDC and VCE traffic that `rp_build` now carries leaves `chunk_equiv_random32` at 3.0 s and `observer_random` at 4.1 s. The two largest cases of the phase so far are
`snapshot_restore_video_bg` (6.4 s) and `snapshot_restore_video` (2.3 s).

### D-176 staging levers (trigger: the CI job over 600 s, or `conformance` over 60 s)

The `conformance` trigger fired: the stage read about 67 s after plan 04-12 (orchestrator note), 84 s in run A, 67 s in run B and 62 s in run D at the lowest load (79.4 s wall and 72.5 s user for the stage alone at load 13). The CI job time is unmeasured (no push). The levers are applied in order, each in a separate commit that weakens no evidence:

| Lever | Trigger | Status | Before and after |
|-------|---------|--------|------------------|
| (1) link the toys against shared object libraries (CMake only) | fired (`conformance` over 60 s) | **applied** in `3a974b4` | cold build of the 25 `ds_toy_*` targets in a fresh directory (1,200 compile steps before, 73 after): 8.4 s wall and 47.1 s user CPU before, 0.8 s and 3.3 s after; all 25 controls stay RED_OK with the identical listing in `build/gate/controls.txt` |
| (2) video fixtures under two policies instead of three | fired, not applied | recorded | drops the third policy from the restore, non-interference and observer runs of video fixtures: about 4 to 5 s of the stage by the timings above, not enough alone for a 67 to 84 s stage to reach 60 s, and it removes seed 2 runs from evidence; `vdc_poweron_policy_diff` would cover the power-on dimension |
| (3) drop one chunk schedule from the video cases | fired, not applied | recorded | each video chunk case costs under 1 s except the restore cases; the saving is smaller than (2). |
| (4) move the Linux container run and `vdc_random_regs` to a scheduled job | not reached | recorded | `vdc_random_regs` costs 0.3 s plain and about 1 s sanitized; the container run is already a local one-off outside the CI job. |

Lever (1) does not shorten a warm local gate (a warm toy build compiles only the mutated units, so the stage reads the same within load noise); it removes the cold compile of every toy, which is the CI case (a fresh clone) and every edit of a runner header, which used to recompile every runner unit once per toy. Whether it recovers anything on a runner is for the first CI run
to say (unmeasured, D-64).
`timeout-minutes` stays 20. Nothing was weakened: no stage, control, selftest or case was skipped, shortened or removed to save time; `chunk_equiv_random32_video` and `vdc_poweron_policy_diff` are additions.

### Cut-line record (D-180)

| Trigger | Measure | Result |
|---------|---------|--------|
| more than two plans needed a revision plan | revision plans created to fix a defect found in review or verification: 0 (04-20 and 04-21 are unused; 04-17 is a planned split and 04-18 and 04-19 are stop-rule splits, which do not count) | **not fired** |
| the warm quiet gate over 150 s | user CPU of one `sh scripts/check --timing` run: 262.4 s (run D, load 7), 301.3 s (run A) and 374.4 s (run B), at load 11 to 43; the 04-05 spike had read 178.6 s with six plans done | **fired** (1.7 to 2.5 times the threshold; not a quiet-machine figure, so load-dependent) |
| the CI job over 600 s with lever (1) not recovering it | no push is authorised (D-64) | **unmeasured** |
| the owner prefers an earlier pull request | a question for the orchestrator | **unmeasured here** |

Recommendation: take the cut. One trigger is measured as fired, on a figure (262 s at load 7) that the load would have to inflate by three quarters to explain, and the spike at plan 04-05 was already over it with a third of the phase done. If the cut is taken, plans 04-14 to 04-16 become 4.1-01 to 4.1-03 of an inserted Phase 4.1 (the orchestrator inserts it), the README and
04-VALIDATION.md text written in this plan is the Phase 4 close-out
for the background scope, and VID-06 stays open for the sprite rows (plan-check info 4).

### Other results recorded at the checkpoint

Each result below is a local one-off on the development machine, not a CI claim; no CI run exists.

| Check | Result | Detail |
|-------|--------|--------|
| `sh scripts/check` (the runs A and B above) | PASS, 57 stages | warm; see the tables |
| `dash scripts/check` | PASS | 388.7 s wall and 291.0 s user at `5b71676`, and again 478.9 s wall and 335.6 s user on the tree after the ledger and README promotions (load 15 to 20) |
| `sh scripts/check --selftest` | PASS | 145 mutations PASS, no FAIL; 60 s wall |
| `sh scripts/audit-history --range 925662a..HEAD` | clean | 59 commits, 606 blobs, 2,252 blob-path pairs, at `5b71676`; the commits after it are re-audited in the plan SUMMARY |
| `sh scripts/linux-repro`, part `default-awk` (stock mawk 1.3.4, gcc 13) | PASS | the whole gate (57 stages) in 1,489 s and `--selftest` (145) in the container |
| part `mawk` (mawk 1.3.4, clang 18) | PASS | gate in 960 s and `--selftest` |
| part `gawk` (gawk 5.2.1, gcc 13) | PASS | gate in 805 s and `--selftest` |
| part `gate-gcc` (`-std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror`) | PASS | |
| part `gate-clang` (clang 18, the same flags) | PASS | |
| part `core-boundary-gcc` | PASS | |

The six parts ran under emulation (linux/amd64 on an arm64 host), 4,572 s in all, on the tree of this plan with its ledger, README and VALIDATION edits (the CMake change of lever 1 and every C change of the plan were in it); only this section of `docs/ci-timings.md` was written afterwards.

### Efficiency review inputs (AGENTS.md: review after each CI run; no CI run exists yet)

- **`sanitizers` is the largest stage** (152 s and 216 s, 33 to 46 percent of the wall time): it reruns the conformance cases under ASan and UBSan. The cheapest next lever is lever (2) applied to the sanitize preset only (video fixtures under two policies), which keeps the plain-preset evidence whole; not applied here, one local run under load is not a CI measurement.
- **`determinism` is the second** (55 to 95 s, it builds and runs the gate twice to compare); unchanged by this plan.
- **Toy controls:** lever (1) removes the cold compile (43.8 s of user CPU); the 25 toys still run their EXPECT cases only.
- **The second-awk and Linux runs** are whole-gate runs in a container under emulation (see the table above) and stay local one-offs, not CI jobs.
- Nothing was weakened to save seconds.

## Parallel second awk job (quick task, unverified on CI until pushed)

CI evidence for this change: **unverified until the owner authorises a push** (D-64). Nothing below has run on a GitHub runner. The workflow change, the `workflow-check` rules and the
numbers in the "expected" column are local work and an estimate; the "before" column is measured. The evidence tier of any later run stays E0, repeatability.

**What changed in `.github/workflows/gate.yml`** (quick task 261112-ci-parallel-awk). The efficiency review of the first Phase 4 run named the parallel second awk job as the best lever (runner minutes unchanged, critical path cut). It is applied as three jobs:

| Job | Name | Steps | Timeout |
|-----|------|-------|---------|
| `gate-gawk` | `gate-gawk` | checkout, tool versions, cc65 install, `Gate` (image default awk, gawk on the 2026-11 image), `Range audit` (pull requests only), gcc build and conformance | 25 min |
| `gate-mawk` | `gate-mawk` | checkout, tool versions, cc65 install, the gate under the other awk through the unchanged PATH shim and apt fallback (mawk on that image), clang build and conformance | 25 min |
| `gate` | `gate` | `needs` both, `if: always()`, one step that fails unless `needs.gate-gawk.result` and `needs.gate-mawk.result` are both exactly `success`; no checkout | 5 min |

The compiler steps are split so that the two jobs balance on the measured numbers (gate plus range audit plus gcc build in one, second awk run plus clang build in the other). The clang step
still runs under the default awk, as it did as a step of the single job, so no evidence moved. The mawk-versus-gawk selection logic is unchanged: it compares the default awk with `gawk` and
uses the other one, and the apt fallback for a missing second awk is still explicit and fail-closed. No action was added, `actions/checkout` is still pinned to the same full SHA,
`permissions: contents: read` is at the top and in each job, and there is no cache.

**Required check name: the owner hand-off is unchanged.** The branch ruleset on `main` still requires the check named `gate` (pending hand-off 3, "Pending hand-offs" above). The aggregator
job is named exactly `gate`, so the check the ruleset names exists under the same name; `gate-gawk` and `gate-mawk` are new check names that the ruleset does not need to list. The aggregator
uses `if: always()` and reads each result because a needed job that was skipped or cancelled makes a needs-only job skip, and a skipped required check reads as passing; only the result
`success` passes. No setting was changed and none is requested by this change. Whether a ruleset that already requires `gate` matches the aggregator is only confirmed by a real run after the
owner pushes.

**Before (measured) and expected after (estimate).** Seconds, from the two Phase 4 runs on identical code (run 43275379025 and run 43278274460, same runner image; run-to-run spread was 23 percent):

| Step | Run 1 | Run 2 | New home |
|------|-------|-------|----------|
| Set up job, checkout, tool versions | 3 | 5 | both jobs (paid twice) |
| Install cc65 | 10 | 10 | both jobs (paid twice) |
| Gate (gawk) | 339 | 419 | `gate-gawk` |
| Range audit | 15 | 18 | `gate-gawk` |
| gcc build and conformance | 74 | 93 | `gate-gawk` |
| clang build and conformance | 80 | 120 | `gate-mawk` |
| Second awk gate run (mawk) | 330 | 381 | `gate-mawk` |
| Job, one job (the critical path) | 853 | 1048 | |

| | Run 1 basis | Run 2 basis |
|---|---|---|
| `gate-gawk` expected | 3 + 10 + 339 + 15 + 74 = 441 | 5 + 10 + 419 + 18 + 93 = 545 |
| `gate-mawk` expected | 3 + 10 + 330 + 80 = 423 | 5 + 10 + 381 + 120 = 516 |
| `gate` aggregator (runner start, two echo and test lines) | about 5 to 10 | about 5 to 10 |
| Run wall, expected (before: 856 and 1051) | about 450 | about 555 |
| Total runner seconds, expected (before: 853 and 1048) | about 870 | about 1075 |

The critical path falls by about 400 s on run 1 numbers and about 500 s on run 2 numbers (about 47 percent). The first estimate of about 520 s (all four serial steps of the first job in one
job, the second awk run in the other) is the worse split; this split is better balanced (within 20 to 30 s of each other). Total runner minutes stay about the same (the duplicated checkout,
tool versions and cc65 install add about 13 to 15 s, the aggregator a few more). Job startup and queueing for a second runner are not in the estimate; a busy hosted pool could add to it. The
25 minute limit is about 2.7 times the slower expected job (the old 20 minute limit was 1.14 times the slower measured run), and `timeout-minutes` now exists on every job.

**What to check on the first run after a push:** both work jobs and the aggregator appear and the aggregator's name is `gate`; the longer of the two work jobs against 440 to 550 s; the cc65
and checkout cost twice; the aggregator going red when a work job is forced to fail (a one-off and read-only observation, not a requirement); and the awk of each job in the `Tool versions`
summary and the `Gate under the other awk` log. `scripts/ci-timings` already prints one `name=seconds` entry per job, so no tool change is needed to record the row.

**`workflow-check` after this change.** New rules: every job needs `timeout-minutes` from 1 to 30 (`WF_NO_TIMEOUT`), a `runs-on`, its own `permissions: contents: read`, and, unless it is
`gate`, a checkout and a step that runs `sh scripts/check`; the cc65 install must come before the gate command in each job that runs it; the job `gate` must be named `gate`, need exactly the
other jobs, carry `if: always()`, test each needed result with `test "$VAR" = success`, and run nothing else and skip nothing (`WF_AGGREGATOR`). The 14 older mini-roots were regenerated from
the new file (each differs from it by the same mutation as before; `ok-gate` is byte-identical), 17 mini-roots were added (31 in all), and 14 selftests (`mutation-workflow-timeout`,
`-job-runner`, `-job-perm`, `-job-checkout`, `-job-gate`, `-agg-missing`, `-agg-name`, `-agg-if`, `-agg-needs`, `-agg-result`, `-agg-line`, `-agg-oneline`, `-agg-step-if`, `-agg-skipped`)
each delete one tagged rule line and show the control flip. `mutation-workflow-agg-skipped` is the aggregator that treats a skipped job as success turning a control red.

**Not applied here, still open:** pairing the second awk run with clang (changes what a failure says), a skip of `sanitizers` in the second run (needs a skip mechanism), and running the gcc
and clang steps as their own jobs (each would pay set-up again and the two work jobs are already balanced). The caching verdict (no candidate) and "nothing was weakened" stand: no stage,
control, selftest or case was removed, and both awk implementations and both compilers still run the same steps as before.

## Phase 4.1 levers (plan 04.1-01; local runs, not CI runs)

CI evidence for this section: **none**. Nothing here has run on a GitHub runner (D-64: the owner authorises pushes), and the parallel second awk
job of the quick task above is still unverified on CI. The tier of every figure is E0, repeatability on one local machine under load. Phase 4.1
plans add no case beyond the sprite cases they list (D-180 cut, checkpoint A), so before the first sprite case lands the remaining levers (2) to
(4) of D-176 are applied in order, each in its own commit and each without weakening evidence (D-176: nothing is weakened to save seconds).

**Before (measured at `f9d9d69`, the commit before this plan, warm tree).** `/usr/bin/time -p sh scripts/check --timing`: 461.6 s wall, 344.3 s
user CPU, 68.7 s system; all 57 stages passed; load average 10 at the start and 22 at the end (a shared machine, never quiet). Stage seconds that
matter: `conformance` 86, `sanitizers` 212, `determinism` 71, `named-controls` 19, `fixtures` 10, every other stage 5 or less. The two triggers
read: `conformance` 86 s against the 60 s trigger of D-176 (fired) and the gate at 344 s user CPU against the 150 s trigger of D-180 (fired,
load-dependent as at checkpoint A). Wall time and stage seconds swing by a factor of up to 1.4 between runs of the same code, so the per-case
figures below (user CPU of one `ds_runner --only ID` run in the gate preset, load 20 to 29) are the stable evidence of what a lever removes.

| Lever | Trigger | Status | Where |
|-------|---------|--------|-------|
| (1) toys link shared object libraries | fired | applied at checkpoint A (`3a974b4`) | CMake only; cold build of 25 toys 47.1 s to 3.3 s user CPU |
| (2) video fixtures under two policies | fired (`conformance` 86 s over 60 s) | **applied** in this plan | see lever (2) below |
| (3) drop one chunk schedule from the video chunk cases | fired (`conformance` 86 s after lever (2)) | **applied** in this plan, **reverted** by the Phase 4.1 review fix I-06 | see lever (3) below |
| (4) move `vdc_random_regs` and the Linux container run to a scheduled job | fired (`conformance` still 86 s after lever (3)) | **recorded, not applied** | see lever (4) below |

### Lever (2): two policies in the video non-interference, restore and observer runs

- **What changed.** `VD_POLICIES_VIDEO` (2) in `tests/conformance/runner.h`: `vid_noninterference`, `snapshot_restore_video` and
  `snapshot_restore_video_bg` run the policies zero and seeded-prng-v3 seed 1; `observer_vce_pal` lists the same two fragments in its `policies` key.
- **Per case user CPU, before and after** (the stable measure): `snapshot_restore_video_bg` 5.04 to 3.65 s, `snapshot_restore_video` 1.85 to 1.11 s,
  `observer_vce_pal` 1.21 to 0.72 s, `vid_noninterference` 0.26 to 0.16 s: 2.7 s in all.
- **The gate with the lever** (same load class, not the same load): `conformance` 83 s (86 s before), 305.6 s user CPU and 391.9 s wall (344.3 s
  and 461.6 s before). Only the per-case figures measure the lever; the gate figures moved with the load as much as with the code.
- **Why no evidence is weakened.** The power-on dimension of the five video fixtures is carried by `vdc_poweron_policy_diff`, which keeps all three
  policies (zero, seeds 1 and 2) and compares the verdict RAM and every record from the first judged frame, with the never-initialised palette
  image as the control that must differ. The guest cases of the video fixtures (`vce_pal`, `vce_dot`, `bg_*`, `vdc_*`), `vdc_vram`,
  `vdc_satb_data` and the CPU fixtures keep three policies. No control, toy, literal case or REQUIRED id was removed. What is given up is the third
  policy, seed 2, in the video non-interference, restore and observer runs.

### Lever (3): the schedule 3072 dropped from the video chunk cases

- **Trigger.** `conformance` still read 83 s after lever (2) (the 60 s trigger of D-176), so the next lever applies.
- **What changed.** `chunk_equiv_video_vce_pal` and `chunk_equiv_video_bg_scroll` run the schedules 7, 1364, 1366 and one frame (`vframe`) instead of
  those and 3072; `chunk_equiv_random32_video` runs 1364, 1366 and `vframe`. The two schedules that straddle a line event (1364 and 1366) stay, as the
  plan requires; the CPU chunk cases keep 3072 (it is also the timer prescaler step there).
- **Per case user CPU, before and after** (same session, load 12 to 20): `chunk_equiv_video_vce_pal` 0.11 to 0.12 s, `chunk_equiv_video_bg_scroll` 0.53 to
  0.52 s, `chunk_equiv_random32_video` 1.41 to 1.32 s: about 0.1 s in all, which is inside the run-to-run noise. A schedule run is cheap next to the
  boot, the fixture run and the stream copy of a case; the saving is real but not worth a second of the stage.
- **The gate with the lever:** `conformance` 86 s, 309.1 s user CPU, 393.3 s wall, load 12 (the lever (2) run read 83 s, 305.6 s and 391.9 s at load 18 to 20).
  The stage did not move beyond noise: it does not reach 60 s by any of the levers of D-176 that weaken nothing.
- **Why only a little evidence is given up.** Three of the four schedules of the three cases (1364, 1366 and the frame, plus 7 where it ran) are unchanged; 3072 was a
  period that is neither a divisor nor a neighbour of the 1365-clock line and added no phase that 7, 1364 and 1366 do not reach. A record stream compared across
  schedules, the restore cases and `chunk_equiv_random32` (which keeps all its CPU schedules) are unchanged. This is recorded as an applied lever whose measured value is
  about 0.1 s, so that the efficiency review after the first Phase 4.1 CI run can restore the schedule at no real cost.
- **Reverted (Phase 4.1 review fix I-06).** The code review found the saving inside the noise and the schedule a real loss of coverage, so the three cases run 3072 again (`git show 3cdd6da` reversed for the case files); see
  "Phase 4.1 review fixes" below.

### Lever (4): `vdc_random_regs` and the Linux container run to a scheduled job (recorded, not applied)

The plan applies this lever only if the PR gate keeps an equivalent check through the existing excluded-mode machinery and the move needs no file outside the
task list; and it never drops `vdc_random_regs` from the evidence. Neither condition can be met, so the lever is not applied.

- **`vdc_random_regs` is a REQUIRED case and costs 0.35 s** in the gate preset (about 1 s under the sanitizers): 0.4 percent of the 86 s stage. The excluded-mode machinery
  (`tests/conformance/EXCLUDED_IN_MODE`, D-78) knows the mode `sanitize` only, and its rule is that a listed case must be REQUIRED, must pass in the gate mode and must not
  run in the excluded mode. A scheduled job would need a new mode, a new `schedule:` trigger in `.github/workflows/gate.yml` (the workflow has none, and
  `workflow-check` has rules for the jobs it has) and a case that the PR gate no longer runs. That drops a REQUIRED case from the PR evidence for 0.35 s, which D-176 and the plan forbid.
- **The Linux container run is not in the CI job.** `scripts/linux-repro` is a local one-off (about 80 s for the `gate-gcc` part under emulation); nothing in the workflow runs a
  container, so moving it saves no CI time. It stays a local step of every plan that edits C.
- **Where the stage time goes** (warm tree, gate preset, per case user CPU from the runs above): `ds_runner` over all 315 cases is about 50 s; the toy controls and the host steps are the rest. The
  largest single cases are `observer_random` 4.1 s and `chunk_equiv_random32` 3.0 s (checkpoint A figures), `snapshot_restore_video_bg` 3.7 s and `snapshot_restore_video` 1.1 s (this plan);
  no other video case is above 1.4 s. No lever of D-176 that
  weakens nothing reaches a 60 s stage: levers (2) and (3) together remove about 2.8 s, lever (4) 0.35 s.

### Result and recommendation

| Measure | Before (`f9d9d69`) | After lever (3) | Note |
|---------|--------------------|-----------------|------|
| `conformance` stage | 86 s | 86 s | load 10 to 22 and 12; the trigger is 60 s |
| `sh scripts/check --timing`, user CPU | 344.3 s | 309.1 s | load-dependent; the per-case figures are the measure of the levers |
| `sh scripts/check --timing`, wall | 461.6 s | 393.3 s | load-dependent |
| sum of the per-case user CPU removed | | about 2.8 s | levers (2) and (3) |

The levers of D-176 that weaken no evidence are exhausted: the stage stays over its 60 s trigger and the gate over the 150 s trigger of D-180, both on a loaded development
machine. The sprite cases of Phase 4.1 therefore land on a gate that is only 2.8 s cheaper than before; the cost of the cases themselves is recorded in the plan summaries. The
remaining candidates are decisions for the efficiency review after the first CI run of Phase 4 and 4.1, with the CI job time in hand: the second awk run's share (the parallel job of the quick task
already cuts the critical path), a skip of the `sanitizers` stage in the second awk run (needs a skip mechanism, which the fail-closed rule discourages) and the cost of the toy controls. None is applied here.

## Phase 4.1 plan 04.1-02: the cost of the sprite limit cases (local runs, not CI runs)

The plan adds four cases (`spr_limit`, `mutate_sweep_spr_limit`, `video_spr_limit`, `video_fault_sweep_spr_limit`), grows `vdc_stat` from 21 to 27 checks and adds the tenth toy (`vid-spr-limit`). No lever
is applied here and no case beyond those the plan lists was added. Per case user CPU, one `ds_runner --only` run each on a warm tree (gate preset, loaded development machine, so only the ratios mean anything):

| Case | Before | After | Note |
|------|--------|-------|------|
| `spr_limit` (guest, 3 power-on policies) | none | 0.22 s | 8 checks, 6.8 million master clocks to the verdict, deadline 7.5 million |
| `mutate_sweep_spr_limit` (9 runs of the image) | none | 0.64 s | one run per check and the unmutated image |
| `video_spr_limit` (2 policies, 15 groups) | none | 0.24 s | 19 frames of records |
| `video_fault_sweep_spr_limit` | none | 0.15 s | one run, faults applied in memory |
| `vdc_stat` | 0.14 s | 0.19 s | 27 checks, 5.55 million clocks to the verdict (was 21 checks, about 2.3 million) |
| `mutate_sweep_vdc_stat` (28 runs instead of 22) | 0.76 s | 1.69 s | the longer guest and 6 more checks |
| `vdc_poweron_policy_diff` (7 ROMs instead of 6) | | 2.31 s | `spr-limit@2` added; the before figure was not measured |

The sum of the new and the changed cases is about 2.3 s of user CPU more than before (1.25 s new cases, 1.0 s for `vdc_stat` and its sweep, the rest for the policy diff and the toy), against a stage of 60 to 90 s on this machine: about 3 percent. The toy
`vid-spr-limit` runs 4 cases and one extra toy binary build. `conformance` read 88 s on the full gate run at the second task commit and 155 s at the third (other jobs were running on the machine; the trigger is 60 s); `sh scripts/check --timing` read 424 s and 479 s user CPU on those runs (the trigger of D-180 is 150 s). Both
triggers were already over at 04.1-01, so this plan only adds to a recorded excess; the efficiency review after the first CI run decides what to stage.

## Phase 4.1 close-out (plan 04.1-03; local runs, not CI runs)

CI for Phase 4.1: unverified: no push is authorised (D-64). Phase 4 (pull request 3, run 43275379025) has its CI record above; nothing of Phase 4.1 and nothing of the parallel second awk job (quick task 261112-ci-parallel-awk) has run on a GitHub runner, and this section makes no CI claim.
Every figure below is a local run on the owner's development machine (Apple M5 Pro, 18 cores, macOS, BWK awk, Apple clang, cmake) on 2026-11-12 at the tree of `0dc6fa1`, whose code equals the close of plan 04.1-02. No time here is a pass or fail criterion; the evidence tier of every run is E0, repeatability.
**The machine was shared and never quiet: the one-minute load average read 25.3 at the start of the gate run and 33.1 after it** (the highest of the three phases that were measured), so the user CPU and the stage seconds below are upper figures and are not comparable with a quiet run.

| Run | What | Result | Wall s | User CPU s | System s | Load average (1 min) |
|-----|------|--------|--------|------------|----------|----------------------|
| 1 | `sh scripts/check --timing`, warm tree | PASS, 57 stages | 766.9 | 413.2 | 125.8 | 25.3 at start, 33.1 at end |
| 2 | `sh scripts/check --selftest` | PASS, 174 mutations, no FAIL | 394.3 | 61.6 | 113.6 | 33.1 at start |
| 3 | `dash scripts/check` (the gate under a second shell) | PASS, 57 stages | 731.0 | 435.1 | 124.7 | not recorded at start, 21.6 at end |
| 4 | `sh scripts/audit-history --range f9d9d69..HEAD` (`f9d9d69` is the commit before the first commit of plan 04.1-01) | clean | | | | 12 commits, 101 blobs, 2,075 blob-path pairs |
| 5 | `sh scripts/linux-repro`, all six default parts, one-off container run (linux/amd64 under emulation), see the table below | PASS, `LINUX_REPRO RESULT PASS` | 4,867 | | | host load about 20 |

Run 5 in detail (Ubuntu 24.04.5, cmake 3.28.3; one-off local runs, not CI claims; the working tree at `0dc6fa1` was copied into the container at the start, so every part judged the README and ledger texts of this plan; only this section, `04.1-VALIDATION.md` and the SUMMARY were written afterwards):

| Part | Awk, compiler | Result | Detail |
|------|---------------|--------|--------|
| `default-awk` | mawk 1.3.4, gcc 13.3 | PASS | the whole gate, 57 stages, in 1,299 s, and `--selftest` |
| `mawk` | mawk 1.3.4, clang 18.1.3 | PASS | the gate in 978 s and `--selftest` |
| `gawk` | gawk 5.2.1, gcc 13.3 | PASS | the gate in 1,019 s and `--selftest` |
| `gate-gcc` | gcc 13.3, `-std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror` | PASS | build of the preset |
| `gate-clang` | clang 18.1.3, the same flags | PASS | build of the preset |
| `core-boundary-gcc` | gcc 13.3 | PASS | `STATUS core-boundary ok` |

The second awk is covered by the `mawk` and `gawk` parts (BWK awk on the development machine, mawk and gawk in the container); no awk-specific defect showed.

Sizes against the ROM shapes of `scripts/audit-history`: none of the 62 files added or changed since `f9d9d69` has a size of at least 4,096 that is a multiple of 8,192 or 512 more than one (the shapes ROM-SIZE-8K and ROM-SIZE-HDR); the largest file
added or grown in Phase 4.1 is `tests/conformance/videokinds.c` (194,574 bytes, from 189,578) and the largest new file is `fixtures/src/spr_basic.vexp` (14,062 bytes). No ROM-like file exists: the sprite fixtures are assembled in the gate and never
committed.

### The stage seconds of this run

Whole seconds from the gate's own clock (57 stages, sum 766): the stages over 20 s are `sanitizers` 303, `determinism` 103, `conformance` 91, `fixtures` 65 and `named-controls` 41; every other stage is 16 s or less. All 57:
preflight 0, ledger-entries 2, ledger-negatives 4, ledger-samples 0, decision-records 1, decision-negatives 2, profile-records 0, profile-negatives 3, filename-controls 1, empty-expect-controls 0, provenance 1, provenance-negatives 5, licences 12, licence-negatives 3, protocol-order 1, protocol-negatives 13,
score-controls 1, results 1, results-negatives 1, ingest-controls 3, flatten-controls 2, cancel-controls 2, outcome-controls 1, rights-tree 8, rights-negatives 16, audit-synthetic 16, inventory 11, inventory-negatives 2, fixture-lint 0, fixture-lint-negatives 2, video-check 9, input-check 0, input-check-negatives 2,
xasm 0, opcode-oracle 0, opcode-oracle-negatives 1, xasm-negatives 1, workflow 0, workflow-negatives 3, docs-claims 1, docs-claims-negatives 1, ci-timings-controls 0, fixture-build 3, build 1, outcome-sync 0, conformance 91, sanitizers 303, excluded-mode-controls 1, record-lint 0, record-lint-negatives 5,
core-boundary 9, core-boundary-negatives 7, determinism 103, determinism-negatives 1, fixtures 65, fixture-negatives 4, named-controls 41.

### Checkpoint A, the 04.1-01 levers and this run side by side

| Measure | Checkpoint A, run D (quietest, load 7) | 04.1-01 start (`f9d9d69`) | 04.1-01 after lever (3) | 04.1-01 close (Task 4) | 04.1-02 close (Task 3) | This run (load 25 to 33) |
|---------|----------------------------------------|---------------------------|-------------------------|------------------------|------------------------|--------------------------|
| `sh scripts/check --timing` wall s | 321.2 | 461.6 | 393.3 | 307.1 | not recorded | 766.9 |
| user CPU s | 262.4 | 344.3 | 309.1 | 249.5 | 479 | 413.2 |
| `conformance` stage s | 62 | 86 | 86 | 59 | 155 | 91 |
| `sanitizers` stage s | 146 | not recorded | not recorded | not recorded | 369 | 303 |
| `determinism` stage s | 52 | not recorded | not recorded | not recorded | not recorded | 103 |
| REQUIRED ids | 315 | 318 | 318 | 326 | 330 | 330 |

The columns come from different load levels (7 to 33), so the rows do not rank the code; the per case figures below are the stable measure of what Phase 4.1 added. The best figures of the phase are the 04.1-01 close (249.5 s user CPU, `conformance`
59 s, during a plan whose runs read a load of 10 to 22) and checkpoint A run D (262.4 s, 62 s); this run is the worst because the machine was the busiest.

### What the sprite cases added

Phase 4.1 added 12 REQUIRED ids (318 to 330), 2 guest ROMs (34 to 36 of the limit 40; the image of `bg_enab` was edited, not added), one toy (the 26th control, `vid-spr-limit`, the tenth and last video toy of D-173) and 6 checks to `vdc_stat` (21 to
27). User CPU of one `ds_runner --only ID` run each, gate preset, warm tree, at load 18 to 25 (the same method as the 04.1-02 table; only the ratios mean anything):

| Case | User CPU s | Note |
|------|-----------|------|
| `spr_basic` (6 checks, 3 policies) | 0.14 | |
| `video_spr_basic_solid` | 0.11 | 2 policies |
| `video_fault_sweep_spr_basic` | 0.06 | |
| `mutate_sweep_spr_basic` | 0.20 | one run per check and the unmutated image |
| `video_spr_basic_asym` | 0.10 | |
| `video_fault_sweep_spr_basic_asym` | 0.05 | |
| `vdc_satb_data_spr` | 0.09 | |
| `video_spr_basic_golden` | 0.09 | |
| `spr_limit` (8 checks, 3 policies) | 0.17 | |
| `video_spr_limit` | 0.18 | |
| `video_fault_sweep_spr_limit` | 0.11 | |
| `mutate_sweep_spr_limit` | 0.47 | 9 runs |
| the 12 new cases | 1.77 | about 2 percent of the 91 s `conformance` stage |
| `vdc_stat` (27 checks) | 0.14 | changed: was 21 checks |
| `mutate_sweep_vdc_stat` (28 runs) | 1.22 | changed: was 22 runs |
| `vdc_poweron_policy_diff` (7 ROMs) | 1.68 | changed: `spr-basic` and `spr-limit` added |

The 12 new cases cost 1.77 s of user CPU in all. The three changed cases cost 3.0 s now; what Phase 4.1 added to them is not separable (the figures of the 04.1-02 table were 0.14 s and 0.76 s for `vdc_stat` and its sweep before the OR and CR rows,
and no figure was taken for the policy diff before). Levers (2) and (3) of 04.1-01 removed about 2.8 s of user CPU, so the net effect of Phase 4.1 on the plain-preset cases is within a few seconds of zero. Under the sanitizers each case costs about 3
to 4 times its plain figure, and the sprite pass runs once per displayed line only while a scene has SB set, so the quiet gate grew by a few seconds, not by a stage of its own. The sprite cost cannot be read from the stage seconds above, which move
by 30 to 50 percent with the load.

### D-176 and D-180 trigger status after the levers

| Trigger | Measure | Result |
|---------|---------|--------|
| `conformance` over 60 s (D-176) | 59 s at the 04.1-01 close (load 10 to 22), 62 s at checkpoint A (load 7), 91 s in this run (load 25 to 33) | **fired on a loaded machine, borderline on a quieter one**; levers (1), (2) and (3) are applied, lever (4) is recorded and not applied (it would remove a REQUIRED case from the PR evidence for 0.35 s) |
| CI job over 600 s with lever (1) not recovering it (D-176) | Phase 4: 853 s (run 43275379025, before the parallel second awk job); Phase 4.1: **unmeasured** (no push, D-64) | Phase 4 fired (recorded above); Phase 4.1 unverified |
| warm quiet gate over 150 s user CPU (D-180) | 249.5 s (04.1-01 close), 262.4 s (checkpoint A run D), 413.2 s (this run) | **fired**, 1.7 to 2.8 times the threshold; no quiet-machine figure exists and none was waited for |
| more than two revision plans | 0 revision plans in Phase 4.1 (04.1-04 and 04.1-05 unused) | not fired |

Nothing is weakened by any trigger: no stage, control, selftest or case was skipped, shortened or removed to save time, and no time is ever a gate failure.

### Efficiency review inputs for the first CI run that includes Phase 4.1 (AGENTS.md: review after each CI run)

- **Record on the first run after an owner-authorised push:** the three job times (`gate-gawk`, `gate-mawk` and the aggregator `gate`) against the 440 to 550 s expected for the two work jobs, the per stage seconds of the `Gate` step
  (`scripts/ci-timings` prints them), and whether the aggregator is named `gate`. The Phase 4 job was 853 s as one job; the 12 new cases add under 2 s of user CPU to `conformance`, which is inside the 23 percent run-to-run spread seen on the runner.
- **`sanitizers` is still the largest stage** (303 s here, 172 s on the runner at Phase 4): lever (2) is already applied to every video run (two policies), so the remaining candidates are a skip in the second awk run (needs a skip mechanism, which the fail-closed rule discourages) and nothing cheaper; the sprite cases add under 2 s of it.
- **The schedule 3072 can be restored** to `chunk_equiv_video_vce_pal`, `chunk_equiv_video_bg_scroll` and `chunk_equiv_random32_video` at about 0.1 s if the CI job time is acceptable (lever (3) measured about 0.1 s, inside the noise).
- **`conformance` and the toys:** 26 toy controls run only their EXPECT cases; lever (1) keeps the cold compile out of the CI case. The 04.1-02 toy added one binary build and 4 EXPECT cases.
- **The second awk and Linux runs** are whole-gate runs: the Linux container parts above are local one-offs (about 75 minutes for all six under emulation) and are not in the CI job, so they cost no CI time; the two awk implementations on the runner are the parallel jobs of the quick task, unverified until pushed.
- **The best remaining lever on the evidence so far** is the same as at the Phase 4 review: the parallel second awk job, already applied and unverified. A skip of `sanitizers` in the second awk run is the next, and it needs the owner's decision on the fail-closed rule.
- Nothing was weakened to save seconds, and no workflow file changed in this plan.

## Phase 4.1 review fixes (local runs, not CI runs)

CI for these fixes: unverified, no push is authorised (D-64). The figures are user CPU of one `ds_runner --only ID` run each in the gate preset on a warm tree, on the shared development machine (loaded, so only the ratios
mean anything), E0.

- **Lever (3) reverted (review fix I-06).** `chunk_equiv_video_vce_pal` and `chunk_equiv_video_bg_scroll` run 7, 1364, 1366, 3072 and one frame again, and `chunk_equiv_random32_video` runs 1364, 1366, 3072 and one frame: 0.19 s,
  0.85 s and 2.19 s in this session (0.12, 0.52 and 1.32 s at the lever measurement under another load; the difference is the load, the schedule itself is about 0.1 s).
- **Four sprite invariance cases (review fix M-04, security flag U-02).** The video chunk, restore, observer and non-interference cases ran only vce-pal, bg-scroll and random programs, none of which sets SB. Each kind takes one ROM and
  one deadline per case, and the sprite scenes of spr-limit need a deadline (1.9 to 7.5 million clocks) that the vce-pal cases (0.6 and 4 million) do not have, so one case per kind was added instead of a ROM list:

| Case | Kind | Deadline (master clocks) | User CPU s | Note |
|------|------|--------------------------|-----------|------|
| `chunk_equiv_video_spr_limit` | chunk_equiv | 7,500,000 | 1.11 | 1364, 1366, 3072 and one frame; the kind compares past the guest's done state (D-95), so the whole guest runs |
| `vid_noninterference_spr_limit` | vid_noninterference | 1,900,000 | 0.31 | 2 policies, four sink shapes |
| `observer_spr_limit` | observer | 1,900,000 | 1.34 | 2 policies, whole, chunk:7 and stop:5000; the 7-clock chunks of spr-limit run here |
| `snapshot_restore_video_spr` | snapshot_restore_video | 1,900,000 | 1.07 | schedule 3072, 1,236 restores over 2 policies, 12 of them at a stop with sprite flags pending (the new item `sprite-pend` requires at least one per policy) |
| the four new cases | | | 3.83 | about 4 percent of a 90 s `conformance` stage |

The `vid-palette-mask` toy runs one more EXPECT case (`video_spr_basic_solid`, review fix M-03, about 0.1 s). Nothing was weakened to save time and no gate stage or rule changed.

## First Phase 4.1 CI run and first run of the parallel second awk job (run 43352015009, pull request 4)

Authorised by the owner on 2026-11-12 (answer: "Stacked PR on PR 3"): one new branch, `gsd/phase-04.1-vdc-sprites`, and one pull request whose base is the Phase 4 branch (the head of pull request 3).
The local Phase 4.1 history held the Phase 4 docs commit only as a cherry-pick (f169102 of 505c875, the same tree), so the owner chose one `git merge --no-ff` of the Phase 4 head on the new branch (22cfe3f). Its tree equals the Phase 4.1 head's tree.
No setting was changed. `main`, the Phase 2, 3 and 4 branches and pull requests 1 to 3 were not touched. No tag was pushed, nothing was force-pushed and nothing was merged.
The evidence tier is E0, repeatability. The run shows that the Phase 4.1 gate passes on a second machine class under two awk implementations and two compilers. It does not show that any profile is accurate.
This section supersedes the "unverified on CI" statements in the "Parallel second awk job" and Phase 4.1 sections above, as of head 22cfe3f. The head that adds this section has its own run, which is not recorded here.

One run, one green result, no fix-forward. The three-job shape ran as designed on its first hosted run:

| Job | Started | Seconds | Conclusion | Notes |
|-----|---------|---------|------------|-------|
| `gate-gawk` | 02:25:04 | 438 | success | default awk `/usr/bin/gawk`, `CHECK RESULT PASS`, 57 stages |
| `gate-mawk` | 02:25:04 | 555 | success | `awk for this gate run: /usr/bin/mawk` through the shim (already installed, so the apt fallback did not run), `CHECK RESULT PASS`, 57 stages |
| `gate` (aggregator) | 02:34:21 | 3 | success | started 2 s after `gate-mawk` ended; printed `gate-gawk: success` and `gate-mawk: success` |

Queue 0 s. Run wall 562 s, which is the critical path (`gate-mawk` plus the aggregator). Runner seconds in total: 996.
Both work jobs ran on runner image `ubuntu-24.04` 20261101.360.1 (the same image as the Phase 4 runs), with the Ubuntu `cc65 2.19-1` package. `fixture-build` and `fixtures` passed in both jobs, so the fixture hash pins (taken on macOS) reproduce on the runner, including the Phase 4.1 sprite fixtures.

Step seconds (from the step timestamps), with the single-job Phase 4 run 1 (43275379025) for comparison:

| Step | `gate-gawk` | `gate-mawk` | Phase 4 run 1 (one job) |
|------|-------------|-------------|-------------------------|
| Set up job, checkout (full clone), tool versions | 3 | 6 | 3 |
| Install cc65 | 9 | 14 | 10 |
| Gate (gawk) | 339 | | 339 |
| Range audit (35 commits over the Phase 4 base) | 3 | | 15 |
| gcc build and conformance | 82 | | 74 |
| Gate under the other awk (mawk) | | 414 | 330 |
| clang build and conformance | | 120 | 80 |

Slowest stages inside the gate, from the gaps between the `CHECK` lines, gawk job then mawk job, with Phase 4 run 1 (gawk) in brackets: `sanitizers` 153.7 and 195.3 (172), `conformance` 82.2 and 97.1 (72.5), `determinism` 69.4 and 83.5 (61.6).
Those three stages are 305 s of the 339 s gawk gate and 376 s of the 414 s mawk gate (90 and 91 percent). Every other stage is 3.0 s or less in the gawk job: `video-check` 1.9 s, `build` 1.3 s cold, `fixture-build` 1.1 s. In the mawk job `build` took 6.1 s and `video-check` 2.1 s.

### Efficiency review of the first run of the three-job shape

- **The parallel split works.** The critical path fell from 856 s and 1051 s (the two Phase 4 runs as one job) to 562 s: 294 s (34 percent) and 489 s (47 percent) shorter. Runner seconds stayed about the same (996, against 853 and 1048), as the estimate said.
  562 s is 7 s above the top of the expected band of about 450 to 555 s. The `gate-mawk` job (555 s) was above its expected 423 to 516 s, and `gate-gawk` (438 s) was 3 s under its expected 441 to 545 s.
- **The two jobs did not balance on this run: 438 s against 555 s, where the estimate expected 20 to 30 s between them.** The gap does not come from mawk. Every C-heavy stage in the mawk job was slower by the same factor:
  `sanitizers` 1.27 times, `conformance` 1.18 times and `determinism` 1.20 times. `build` was 6.1 s against 1.3 s, and the clang step 120 s against the gcc step's 82 s (in Phase 4 run 1, on one machine, it was 80 s against 74 s).
  In Phase 4 run 1, where both awks ran on the same machine, mawk was the faster gate (330 s against 339 s). The likely cause is a slower runner draw for `gate-mawk`. This was not confirmed: the log does not print the CPU model or core count.
  With two runners the critical path is the slower of two draws, so the run-to-run spread already measured (23 percent on identical code) now applies to each job separately.
- **The aggregator reports correctly on success.** It is named `gate`, so the check name that the pending ruleset hand-off asks for exists. It ran only after both legs (`needs`), took 3 s, and printed both results.
  From the workflow text, it fails when a leg fails. With `if: always()` it runs even when a needed job failed, was cancelled or was skipped. Its step runs under the default `shell: sh -eu {0}`, and `test "$GAWK_RESULT" = success` exits 1 for any other result, which fails the step, the job and the `gate` check.
  `scripts/workflow-check` (`WF_AGGREGATOR`) and the selftest `mutation-workflow-agg-skipped` enforce this shape. The failure path was not exercised on CI on purpose; no leg was broken to observe it.
- **Timeouts.** 25 minutes (1500 s) is 2.7 times the slower job (555 s), and 5 minutes is far above the aggregator's 3 s. Not changed.
- **D-176 job trigger.** Both work jobs were under 600 s on this run (438 s and 555 s), so the CI-job trigger did not fire for Phase 4.1. The margin for `gate-mawk` is 45 s, so a slower runner draw can still cross it. This is a record, not a new decision.
- **Phase 4.1 cost on the runner.** The gawk gate took 339 s, the same as Phase 4 run 1, after 16 sprite and invariance cases were added. Within the gate, `conformance` rose by 10 s and `sanitizers` fell by 18 s, which is inside the runner spread. There is no sign of a sprite stage cost.
- **Duplicated set-up.** Checkout, tool versions and cc65 install are paid twice: 12 s in `gate-gawk` and 20 s in `gate-mawk`, about 3 percent of runner seconds. A cache is still not worth it (a 9 to 14 s apt install).
- **Low-hanging levers, none applied (each changes the workflow, which is the owner's decision):**
  (a) Print `nproc` and the CPU model in the `Tool versions` step: one line per job and no time cost. Future reviews could then tell a slow runner from a code regression; today this review can only infer it.
  (b) Move the clang build and conformance step (120 s here) into a third parallel job. On this run the critical path would have been about 440 s instead of 562 s, for about 20 s more runner set-up. The balance estimate for two jobs only holds if both runners are equally fast, and this run shows they need not be.
  (c) Skip `sanitizers` in the mawk leg: about 150 to 195 s, the largest single saving. It still needs a skip mechanism, which the fail-closed rule discourages, and the owner's decision.
  Pairing the second awk with clang is no longer a lever, because the jobs are already parallel.
- **Nothing was weakened.** No stage, control, selftest, case or workflow step was skipped, merged or shortened, and no workflow file changed for this review.

## Phase 5 baseline (plan 05-01; local runs, not CI runs)

CI for Phase 5: unverified: no push is authorised (D-64). This section makes no CI claim; the evidence tier of every run is E0, repeatability, and no time here is a pass or fail criterion.
The run is the local warm gate on the owner's development machine (Apple M5 Pro, 18 cores, macOS, BWK awk, Apple clang, cmake) on 2026-11-13 at the tree of `3d360ae` (plan 05-01 after its handbook and lever (a) commits; no C file differs from the Phase 4.1 close).
It is the baseline of cut trigger (3) of D-217: at plan 05-08 the cut is taken if the local warm gate user CPU grew more than 25 percent over this figure on the same machine and a comparable load.

| Run | What | Result | Wall s | User CPU s | System s | Load average (1 min) |
|-----|------|--------|--------|------------|----------|----------------------|
| 1 | `sh scripts/check --timing`, warm tree | PASS, 57 stages | 328.2 | 270.0 | 48.0 | 5.7 at start, 9.1 at end |

The machine was quieter than at the Phase 4.1 close-out (load 25 to 33, user CPU 413.2 s there), so the two user CPU figures are not comparable; the 05-08 comparison uses this row. Cut trigger (3) fires above 337.5 s of user CPU (270.0 x 1.25) at a comparable load; a run at a much higher load is recorded beside a quiet re-run, never judged alone.
Stage seconds over 5 s, from the gate's own clock (sum 328): `sanitizers` 142, `conformance` 67, `determinism` 53, `inventory` 6, `video-check` 6, `fixtures` 5, `named-controls` 5; every other stage is 4 s or less.

CI levers (D-215, D-226): lever (a), `nproc` and the CPU model in the tool-versions step of both work jobs, is the separate revertible commit `3d360ae`; the owner says yes or no at publish time. Lever (b), a third parallel clang job, is dropped (it conflicts with `rule-job-gate` and needs cc65 and `fixture-build`), and lever (c) stays rejected.
Without lever (b) the CI critical path is the measured two-leg path of the first Phase 4.1 run, 562 s (`gate-mawk` 555 s, the D-176 job trigger is 600 s per job). The Phase 5 estimate of D-214 (+25 to +50 s) puts it at about 587 to 612 s, so the job trigger may fire for `gate-mawk`; this is recorded against the measured run and is re-measured on the first Phase 5 CI run.

## Phase 5 plan 05-04: fold cost (local runs, not CI runs)

CI for Phase 5: unverified: no push is authorised (D-64). This section makes no CI claim; every run is E0 repeatability, and no time here is a pass or fail criterion (D-214, F-79).
The run is the local warm gate on the same machine as the 05-01 baseline (Apple M5 Pro, 18 cores, macOS, BWK awk, Apple clang, cmake) on 2026-11-13, after the three task commits of plan 05-04 (the PSG synthesis, DSPE and DSPA emission, the audio judge, the D-200 proof set, `--audio-out`, `pcm_cadence` and two toys; 358 conformance cases).
The machine was not quiet: other work held the load average between 11 and 23, so this run is recorded beside the baseline and is not judged against it (a run at a much higher load is never judged alone).

| Run | What | Result | Wall s | User CPU s | System s | Load average (1 min) |
|-----|------|--------|--------|------------|----------|----------------------|
| 05-01 baseline | `sh scripts/check --timing` at `3d360ae` | PASS, 57 stages | 328.2 | 270.0 | 48.0 | 5.7 at start, 9.1 at end |
| 05-03 | `sh scripts/check` at `b24a2e0` (the noise fold in every step) | PASS | 665 | 429.0 | | 22 to 31 |
| 05-04 | `sh scripts/check --timing` after Task 3 | PASS, 57 stages | 657.5 | 501.2 | 114.4 | 22.5 at start, 11.9 at end |

Stage seconds over 5 s of the 05-04 run, from the gate's own clock (sum 657): `sanitizers` 247, `conformance` 143, `determinism` 94, `video-check` 17, `audit-synthetic` 16, `inventory` 15, `rights-tree` 13, `rights-negatives` 11, `protocol-negatives` 8, `named-controls` 7.
The conformance stage alone, run in the same hour at a load of 11 to 15: 97.1 s user CPU, 108.5 s wall (358 cases); after Task 2 (355 cases) 87.8 s, and at the 05-03 tree 74.6 s at a load of about 15 (344 cases). The 14 new cases carry most of the growth: the observer matrix on psg_tone (36 runs), the random chunk programs with the audio sinks (192 runs) and the two toys.

The per-step PSG fold cost: the fold of 05-03 (noise counters, closed-form channel catch-up) runs in every step with or without a sink; plan 05-04 adds only the sample loop, which runs when a pcm sink is attached and visits at most span / 192 + 1 instants per step (at most 4, D-195), each a const sample of six channels.
With every sink attached, chunk_equiv_random32_audio (32 random programs, 6 runs each to 600,000 master clocks, both audio sinks on every call) took 2.39 s user CPU in the runner, about 0.6 microseconds per step all in (the CPU step, the VDC fold, the PSG fold and the sinks), measured at a load of 10 to 13.
Staging trigger status: the conformance stage is not moved; cut trigger (3) of D-217 needs a quiet re-run before it can be judged (501.2 s against the 337.5 s threshold, at a load two to three times that of the baseline); 05-05 or 05-08 re-measures on a quiet machine.

RF-12 and D-227 (the insn sink of opcode_exercise): psg_tone relies on `OX_SINK_RECORDS` 1,048,576. It waits at the power-up low speed (12 master clocks per cycle) in DEX and BNE loops of 3 cycles per instruction on average, and reaches its DSV1 done state at machine time 678,936, under two frames of 262 lines (357,630 master clocks each),
in under 20,000 instructions (about 13,500 in its counted delays, from the loop structure of fixtures/src/psg_tone.s, and the rest in 16,114 cycles of startup and checks at 3 or more cycles each). A 4-cycle wait loop executes about 7,450 instructions per 262-line frame at the low speed, so the sink has room for about 140 frames of waiting; psg_tone uses under 2.

## Phase 5 plan 05-05: the audio-check stage

`audio-check` is the 58th stage (C-1, F-51, PR-18): static, registered right after `video-check` and before the build.
It runs `scripts/audio-check` on this repository, the negative mini-roots of `tests/audio` (one per code, plus `ok-audio` and `ok-inventory`), the generated lex controls of `ac_gen_limits` (with `ok-size-cap`, a valid file of exactly 49,152 bytes) and the exit-2 control of a 49,153-byte `.aexp` (D-230, D-232; the cap rose from 32,768 to 49,152 bytes by D-233 in plan 05-12).

Local runs of plan 05-05 (same machine as the 05-01 baseline, 2026-11-13; E0, no CI claim, no push). The machine was shared all afternoon, so no quiet-machine number exists yet and cut trigger (3) stays unjudged (05-08 re-measures):

| Run | What | Result | Wall s | User CPU s | System s | Load average (1 min) |
|-----|------|--------|--------|------------|----------|----------------------|
| 05-05 Task 1 | `sh scripts/check --timing` (the new stage and the sweep kind) | PASS, 58 stages | 674.6 | 463.0 | 139.2 | 19.6 at start, 10.1 at end |
| 05-05 Task 2 | `sh scripts/check --timing` (forms, judge forms) | PASS, 58 stages | 460.8 | 379.1 | 68.8 | 9.5 at start, 9.6 at end |
| 05-05 Task 3 | `sh scripts/check --timing` (golden role; the plan-end gate) | PASS, 58 stages | 447.9 | 365.3 | 68.1 | 17.6 at start, 15.2 at end |
| 05-05 | `sh scripts/check --selftest` | PASS, 203 PASS lines | 138.2 | 49.7 | 79.9 | |

Stage seconds over 5 s of the Task 3 run (gate clock): `sanitizers` 191, `determinism` 91, `conformance` 76, `fixtures` 10, `named-controls` 8, `inventory` 7, `video-check` 7, `audio-check` 6. The 362 conformance cases include 4 new audio cases (fault sweep, judge forms, golden, hash-not-verdict).

## Phase 5 checkpoint A (plan 05-08; local runs, not CI runs)

CI for Phase 5: unverified: no push is authorised (D-64). No Phase 5 commit has run on a GitHub runner, so this section makes no CI claim; every run is E0 repeatability and no time here is a pass or fail criterion (D-214).
It is the checkpoint A record of D-216 and D-217: the phase-gate set run once over plans 05-01 to 05-07 and 05-12, the cost against the D-214 budgets, and the figures that cut triggers (2) and (3) need. The cut itself is decided by the orchestrator, not here.

Machine: the development machine of the 05-01 baseline (Apple M5 Pro, 18 cores, macOS, BWK awk, Apple clang, cmake), 2026-11-13, at the tree of `29f9016` (the last commit of plan 05-07), after a restart of the machine.
**The machine was never quiet.** Unrelated jobs (another project's emulated Linux container gate, a container VM, indexing) held the one-minute load average between about 6 and 18 during every run below. A quiet window (load under 4) was waited for, about 9 minutes before the restart and 9 after it, and did not come.
Every figure is therefore load-confounded and is recorded with its load. To keep the trigger (3) comparison like for like anyway, the 05-01 baseline tree (`3d360ae`) was measured again, warm, in a scratch clone outside the repository, between two runs of this tree in the same half hour.

| Run | Tree | What | Result | Wall s | User CPU s | System s | Load (1 min): start, end; mean of 20 s samples |
|-----|------|------|--------|--------|------------|----------|------------------------------------------------|
| 05-01 baseline (recorded) | `3d360ae` | `sh scripts/check --timing`, warm | PASS, 57 stages | 328.2 | 270.0 | 48.0 | 5.7, 9.1 |
| B0 | `3d360ae` (scratch clone, cold) | the same, the warm-up of the clone | PASS, 57 stages | 356.3 | 289.1 | 63.8 | 21.7, 13.0 (it overlapped the dash run) |
| A | `29f9016` | `/usr/bin/time -p sh scripts/check --timing`, warm | PASS, 58 stages | 384.3 | 316.8 | 55.1 | 15.2, 8.2; mean 11.5 (7.4 to 15.1) |
| B | `3d360ae` (scratch clone, warm) | the same, right after run A | PASS, 57 stages | 317.4 | 264.2 | 43.1 | 8.2, 11.1; mean 12.9 (8.2 to 17.8) |
| C | `29f9016` | the same, right after run B | PASS, 58 stages | 376.4 | 317.1 | 47.8 | 11.1, 10.4; mean 7.7 (5.8 to 11.1) |
| dash | `29f9016` | `/usr/bin/time -p dash scripts/check`, the first run after the restart | PASS, 58 stages | 495.9 | 403.5 | 66.5 | 10.3, 9.9; it overlapped run B0 for about 4 minutes |
| selftest | `29f9016` | `sh scripts/check --selftest` | SELFTEST RESULT PASS, 207 PASS lines (206 rows) | 109.3 | 38.8 | | 10.7, 10.7 |
| audit | `f6afede..29f9016` | `sh scripts/audit-history --range` (the Phase 5 range) | clean: 37 commits, 383 blobs, 2,431 blob-path pairs | 37.4 | 12.9 | | |

The earlier Phase 5 plan-end figures, each from its SUMMARY, all at a higher or shifting load and none judged alone:

| Plan | Run | Wall s | User CPU s | Load (1 min) |
|------|-----|--------|------------|--------------|
| 05-02 | `sh scripts/check` at `da22578` (sinks, no PSG fold yet) | 313.7 | 264.3 | 7.6 to 8.4 |
| 05-03 | `sh scripts/check` at `b24a2e0` (the noise fold in every step) | 665 | 429.0 | 22 to 31 |
| 05-04 | `--timing` after Task 3 (synthesis, emission, the judge) | 657.5 | 501.2 | 22.5 to 11.9 |
| 05-05 | `--timing`, plan end | 447.9 | 365.3 | 17.6 to 15.2 |
| 05-06 | `--timing` before the Task 1 commit, and at plan end | 402.8 and 644.8 | 331.5 and 450.2 | 11.6 to 9.6, and 8.3 to 15.5 |
| 05-12 | `--timing`, plan end | 472.8 | 371.9 | 10.6 to 10.5 |
| 05-07 | `--timing`, plan end | 415.0 | 334.4 | 13.8 to 9.5 |

**Cut trigger (3), the local warm gate user CPU.** This tree reads 316.8 s and 317.1 s (runs A and C, mean load 11.5 and 7.7).
Against the recorded 05-01 baseline (270.0 s) that is +17.4 percent; against the baseline tree measured in the same half hour (run B, 264.2 s at mean load 12.9) it is +20.0 percent. The trigger fires above +25 percent: 337.5 s on the recorded figure, 330.3 s on run B.
Both comparisons are under it, by 20.4 s and 13.2 s. The two runs of this tree differ by 0.3 s at mean loads of 11.5 and 7.7, and run B reads 5.8 s below its 05-01 figure, so at this load range the user CPU figure moved by about 2 percent; the comparison is load-confounded, and the confounder is stated, not removed.
This is the first of two bracketed pairs: the second pair, taken two hours later, reads +32.4 percent, so trigger (3) is borderline; see "Trigger (3) again" under the cut-line record below.

Stage seconds of 5 s or more (the gate's own clock):

| Stage | 05-01 baseline | B (`3d360ae`) | A (`29f9016`) | C (`29f9016`) |
|-------|----------------|---------------|---------------|---------------|
| `sanitizers` | 142 | 135 | 168 | 169 |
| `conformance` | 67 | 62 | 76 | 76 |
| `determinism` | 53 | 58 | 62 | 62 |
| `audio-check` | | | 8 | 5 |
| `video-check` | 6 | 5 | 8 | 5 |
| `inventory` | 6 | 5 | 6 | 5 |
| `fixtures` | 5 | 5 | 5 | 6 |
| `named-controls` | 5 | 5 | 6 | 7 |
| sum of all stages | 328 | 317 | 384 | 377 |

Against run B the Phase 5 growth sits in `sanitizers` (+25 percent, +33 s), `conformance` (+23 percent, +14 s) and `determinism` (+7 percent, +4 s), plus the new `audio-check` stage (5 to 8 s; D-214 estimated about 2 s). Every other stage is 4 s or less in all four runs.
The 53 audio, `psg_` and `aud_` cases run in about 7 s wall in one plain `ds_runner` invocation of the gate preset (the baseline run of the scratch mutant sweep below, load about 10), so most of the growth is the PSG fold that runs in every guest step since 05-03 and the six audio toys, not the audio cases themselves.

Budget rows of D-214 at this checkpoint (after 05-07; the handbook section 9 carries the same table):

| Budget | Before Phase 5 | Phase 5 target | At checkpoint A |
|--------|----------------|----------------|-----------------|
| Gate stages | 57 | 58 | 58 |
| Constants rows / CROWS_MAX | 34 / 40 | 49 / 64 | 49 / 64 |
| Withheld ids | 35 | 42 | 42 |
| Regions | 21 | 24 | 24 |
| Toys | 26 | 33 (32 after a cut) | 32 (6 of the 7 audio toys; psg-lfo-shift is 05-09's) |
| Conformance REQUIRED cases | 334 | about 379 to 394 | 388 |
| Guest ROMs / OX_ROMS_MAX | 36 / 40 | 39 / 48 | 38 / 48 |
| DSV ids | 1..26 | 27, 28, 29 | 27 (psg_tone) and 28 (psg_mod) used; 29 (psg_lfo) waits for 05-09 |
| Ledger entries / REQUIRED lines | 63 / 63 | 75 / 75 | 75 / 75 |
| Local warm gate user CPU | 270.0 s (05-01) | +10 to +20 percent; cut trigger (3) above +25 percent | 316.8 to 357.6 s: +20.0 and +32.4 percent in two same-hour pairs; runner instructions +22.2 and +25.2 percent (see the cut-line record) |
| CI critical path | 562 s (`gate-mawk` 555 s, 4.1 run) | about 587 to 612 s; D-176 job trigger 600 s per job | unverified (no CI run); estimate below: about 525 to 670 s |

**CI critical path estimate (an estimate, not a measurement; unverified until an owner-authorised push, D-64).** Each step of the first Phase 4.1 run (run 43352015009) is scaled by the local growth of the matching stages, run B to runs A and C: the gate by 1.20 (sum of stage seconds 317 to 380.5), a conformance step by 1.23.
`gate-gawk`: 12 (set-up) + 339 x 1.20 (gate) + 3 (range audit) + 82 x 1.23 (gcc conformance) = about 523 s. `gate-mawk`: 20 + 414 x 1.20 + 120 x 1.23 = about 665 s on a runner draw as slow as that run's mawk leg, or about 528 s on a draw as fast as its gawk leg.
The critical path (the slower leg plus the 3 s aggregator) is therefore about 525 to 670 s, and the 600 s job trigger of D-176 is crossed only by the slow-draw estimate. The estimate is above the D-214 central figure (+25 to +50 s, about 587 to 612 s) because the local growth is about 20 percent rather than the 5 to 9 percent that figure assumed.
Lever (a) (`3d360ae`, `nproc` and the CPU model in the tool-versions step of both jobs; the owner's yes or no at publish time) is what lets the first Phase 5 CI run tell a slow draw from growth.

Linux container parts (`sh scripts/linux-repro`, all six default parts in one run on the tree of `29f9016`, under emulation, linux/amd64 on an arm64 host, Ubuntu 24.04.5; local one-offs, not CI runs). mawk and gawk are the second awk:

| Part | awk and compiler | Result |
|------|------------------|--------|
| `default-awk` | stock mawk 1.3.4, gcc 13.3 | PASS: gate exit 0, 58 stages, 1,493 s; `--selftest` exit 0 |
| `mawk` | mawk 1.3.4, clang 18.1.3 | PASS: gate 58 stages, 1,120 s; `--selftest` exit 0 |
| `gawk` | gawk 5.2.1, gcc 13.3 | PASS: gate 58 stages, 914 s; `--selftest` exit 0 |
| `gate-gcc` | `-std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror` | PASS |
| `gate-clang` | the same flags, clang 18 | PASS |
| `core-boundary-gcc` | gcc 13.3 | PASS |

`LINUX_REPRO RESULT PASS`, 5,142 s in all (16:57 to 18:23, while the scratch mutant sweep of plan 05-08 ran on the host for its first 25 minutes and other jobs held the load at about 10 to 27).

Sizes (ROM-SIZE shapes, audit-history): of the 248 files added or modified in `f6afede..29f9016`, none is 4,096 bytes or more and a multiple of 8,192 or of 8,192 plus 512; the largest are `scripts/check` (247,387 bytes) and `tests/conformance/audiokinds.c` (208,349 bytes).

### Cut-line record (D-217)

The six triggers of D-217 (handbook section 11), each with its evidence. The cut is taken if any fired; the orchestrator takes the decision and performs any Phase 5.1 insertion (gsd-tools), never this plan. A cut is never a gate failure.

| # | Trigger | Measure | Result |
|---|---------|---------|--------|
| 1 | more than two revision plans (05-16 onward) | revision plans created: 0 (no 05-16 or later exists). The one stop-rule split, 05-12 (the event rows of 05-06), does not count (PR-16). The scratch mutant sweep of `src/core/psg.c` (plan SUMMARY) left 3 survivors, each equivalent, so it adds no missing row and no revision plan | **not fired** |
| 2 | either CI work job over 600 s after lever (a) and D-176 lever (1) | no Phase 5 CI run exists (D-64). Estimate above: `gate-gawk` about 523 s, `gate-mawk` about 528 s on a fast runner draw and about 665 s on a draw as slow as the 4.1 run's mawk leg | **unverified, no CI run yet** (at risk on a slow draw) |
| 3 | local warm gate user CPU more than 25 percent over the 05-01 baseline, same machine and load | pair 1 (runs A, B, C): +20.0 percent (+17.4 on the recorded 270.0 s); pair 2 (runs D, E, two hours later): +32.4 percent (+30.9 on 270.0 s); | **borderline**: over +25 percent on two of the four like-for-like measures |
| | | load-independent instructions retired by the runner over all cases: +22.2 percent (gate preset) and +25.2 percent (sanitize preset, the largest stage); load 6 to 18 throughout (below) | |
| 4 | the LFO needs a new model row or a discrepancy the pages cannot settle | 05-09 adds no model row (`model_params.def` is not in its file set; D-205 keeps the D-113 cap of 4). DX-4 (the extension width of P8-8 against w - 16 of P8-7; the read and restart instants) and DX-16 (TRG level or pulse) stay recorded in LED-AUD-0011 and need no settling for 05-09's MAN rows: | **not fired** |
| | | the guest `lfo_static` rows run with LF TRG 1 held (D-219, P8-6), where the level and pulse readings agree, and with w = $18 (+8), where the extension width does not act; the negative case (w $08, 504) is a C-level row and the 12-bit wrap is the ASSUMED marker `lfo_wrap` (ER-15) | |
| 5 | the LFO fold cannot be bounded per D-186 and D-221 | a fold spans at most `ds_max_step_mclk()` (600 clocks, D-221). The coupled pair iterates event by event: at the hostile extreme (d = 3, F = FLF = 1) a fold holds at most about 200 select-1 and 200 select-0 events, | **not fired** (an analytical bound; the loop itself lands in 05-09) |
| | | 14 noise events and 4 samples (RESEARCH section 4), and every iteration advances the instant, so a fold runs at most 600 iterations | |
| 6 | the owner prefers an earlier pull request | none relayed by the orchestrator | **not fired** (none relayed) |

**Trigger (3) again: a second bracketed pair and load-independent counts.** The Task 2 gate of this plan read 357.6 s, higher than runs A and C, so a second pair was taken on the same machine, this tree first and the baseline clone right after (E0, local, not CI):

| Run | Tree | Wall s | User CPU s | System s | Load (1 min): start, end; mean of 20 s samples |
|-----|------|--------|------------|----------|------------------------------------------------|
| Task 2 gate | `ed11619` (the LED-AUD-0008 promotion; no C change) | 450.6 | 357.6 | | 10.2, 13.0 |
| D | the same tree with this section's draft (no C change) | 425.0 | 353.4 | 60.3 | 9.5, 8.5; mean 10.6 (8.8 to 14.6) |
| E | `3d360ae` (scratch clone, warm), right after D | 324.1 | 266.9 | 47.7 | 8.5, 8.0; mean 8.8 (7.1 to 11.0) |

Pair 2 gives +32.4 percent (353.4 against 266.9 s; trigger above 333.6 s), against +20.0 percent for pair 1; the C code is the same in all runs, so the 36 s rise of this tree between the pairs is the machine, not the code (a likely cause, not verified: on Apple silicon a contended job runs partly on the efficiency cores, which costs more user CPU for the same work).
A load-independent measure: `/usr/bin/time -l` on one `ds_runner` invocation over every case of the runner's own case list (the arguments of the `conformance` and `sanitizers` stages, outside the gate, evidence in a scratch directory):

| Runner | This tree | `3d360ae` | Growth |
|--------|-----------|-----------|--------|
| gate preset, 388 against 334 cases | 1,011,970,546,903 instructions, 53.7 s user | 827,865,831,109 instructions, 45.5 s user | +22.2 percent instructions |
| sanitize preset, 386 against 332 cases | 4,076,446,474,923 instructions, 194.9 s user | 3,255,998,018,176 instructions, 127.1 s user | +25.2 percent instructions |

These two runners are most of the `conformance`, `sanitizers` and `determinism` stages (about 80 percent of the gate's seconds). Their work grew by 22 and 25 percent, at the line, while the user CPU of the same work moved by 18 to 53 percent with the load. Trigger (3) is therefore neither clearly fired nor clearly clear.

**Recommendation (a judgment on a borderline trigger; the orchestrator decides): take the cut and move the LFO to an inserted Phase 5.1.** The reasons:
- trigger (3) reads over +25 percent on two of four like-for-like measures, and every measure is already above the D-214 band for the whole phase (+10 to +20 percent) before the LFO lands;
- 05-09 adds the third audio ROM (psg_lfo) with its observer, chunk, restore and non-interference cases, so the next measure would be further over;
- trigger (2) is unverified, and its slow-draw estimate (about 665 s) is over 600 s: a Phase 5 pull request without the LFO gives the first CI measure before more scope lands;
- the cut is clean by design (D-217: the layout is final since 05-03 and the LFO touches only the select-0/1 pair).
If the rule is read strictly as "cut only on a trigger that fired beyond doubt", the outcome is to stay, with 05-09 next; both readings rest on the numbers above.
If the cut is taken: 05-09 becomes plan 5.1-01 of an inserted Phase 5.1 with `psg_lfo` and `psg-lfo-shift`; 05-10 closes Phase 5 with the LFO under DSPE UNMODELLED and runs after 05-08; the ROADMAP criterion 1 wording gains "LFO registers logged and decoded; LFO modulation in 5.1"; the toy count stays 32.
Cut order if more must go (D-217): the LFO first, then `audio_noise_repeat` to two policies; never DDA, period, order or silence rows.

### Efficiency review inputs (AGENTS.md: review after each CI run; no Phase 5 CI run exists yet)

- **`sanitizers` is the largest stage and grew the most** (168 s, 44 percent of the wall time; +33 s against run B). It reruns every conformance case under ASan and UBSan, so the per-step PSG fold is paid there too.
  The cheapest candidate is the D-176 lever (2) pattern for the audio fixtures in the sanitize preset only (two power-on policies instead of three in the observer, restore and non-interference runs); not applied, because one loaded local run is not a CI measurement and the lever drops seed 2 runs.
- **`conformance` (76 s)** grew by 14 s with 54 more cases, six audio toys and the fold in every guest step; the audio cases themselves take about 7 s.
- **`audio-check` (5 to 8 s)** is above its 2 s estimate: it runs the negative mini-roots and the generated lex controls, each a separate awk run.
- **The CI job trigger** is at risk on a slow runner draw (estimate above). If the first Phase 5 CI run crosses 600 s, the D-176 staging order applies before any evidence is dropped; nothing is staged here.
- Nothing was weakened to save seconds: no stage, control, selftest, case or golden was skipped, shortened or removed.

## Phase 5 close-out (plan 05-10; local runs, not CI runs)

CI for Phase 5: unverified: no push is authorised (D-64). No Phase 5 commit has run on a GitHub runner, so this section makes no CI claim; every run is E0 repeatability and no time here is a pass or fail criterion (D-214, D-216).
It closes Phase 5 after the D-217 cut (D-234): the phase-gate set run once over the whole phase (plans 05-01 to 05-08, 05-12 and Task 1 of this plan), trigger (3) re-measured by instruction counts, the D-214 rows with their final values and the inputs of the first Phase 5 CI efficiency review.

Machine: the development machine of the 05-01 baseline (Apple M5 Pro, 18 cores, macOS, BWK awk, Apple clang, cmake), 2026-11-13, at the tree of `d279da8` (Task 1 of this plan: the RULES limits, the LED-AUD-0005 narrowing, the d_hold and R2 row classes, the two unjudged kinds dropped; no core C change after `29f9016`).
The machine was not quiet: another project's sanitizer builds and container jobs held the one-minute load average between about 6 and 48. Every figure carries its load, and none is judged alone.

| Run | Tree | What | Result | Wall s | User CPU s | System s | Load (1 min): start, end; mean of 20 s samples |
|-----|------|------|--------|--------|------------|----------|------------------------------------------------|
| gate | `d279da8` (the same content before its commit) | `/usr/bin/time -p sh scripts/check --timing` | PASS, 58 stages (59 CHECK PASS lines) | 641.6 | 516.5 | 95.5 | 23.3, 8.2; mean 11.7 (6.2 to 23.2) |
| B | `3d360ae` (scratch clone, warm), right after the gate | the same | PASS, 57 stages | 752.7 | 495.2 | 118.6 | 9.8, 15.0; mean 28.9 (9.8 to 47.9) |
| dash (first) | `d279da8` | `/usr/bin/time -p dash scripts/check` | harness error, not a check failure: `conformance` ERROR `HARNESS_WALL seconds=300` (the gate preset's wall watchdog of `conformance-run`) at load 116 to 42 (mean 80.2, peak 129); every earlier stage PASS | 1,473.0 | 551.8 | 139.5 | 116.1, 42.3; mean 80.2 |
| dash (re-run) | `d279da8` | the same, unchanged tree, after the load fell | PASS, 58 stages (59 CHECK PASS lines) | 726.2 | 514.9 | 130.3 | 40.7, 14.7; mean 19.9 (14.3 to 40.7) |
| selftest | `d279da8` | `sh scripts/check --selftest` | SELFTEST RESULT PASS, 207 PASS lines (206 rows) | 281.7 | 76.4 | 138.8 | mean 41.2 (35.6 to 45.1) |
| audit | `f6afede..d279da8` | `sh scripts/audit-history --range` (the Phase 5 range) | clean: 45 commits, 408 blobs, 2,456 blob-path pairs | 68.2 | 23.3 | 32.0 | mean 28.3 |

The pair gate and B is not like for like: B ran at a mean load of 28.9 against 11.7, and the same baseline tree read 264.2 to 266.9 s at checkpoint A (loads 8.8 to 12.9) against 495.2 s here. Its ratio (+4.3 percent) is recorded and not used. Trigger (3) is read from the instruction counts below.

Side by side (user CPU of `sh scripts/check --timing` unless named; each figure from its section of this file or its SUMMARY):

| Run | Tree | Wall s | User CPU s | Load (1 min) | Note |
|-----|------|--------|------------|--------------|------|
| 05-01 baseline | `3d360ae` | 328.2 | 270.0 | 5.7 to 9.1 | the trigger (3) baseline |
| 05-04 | after Task 3 | 657.5 | 501.2 | 22.5 to 11.9 | the fold in every step and the audio judge |
| 05-08 run C | `29f9016` | 376.4 | 317.1 | mean 7.7 | pair 1 partner of run B (264.2 s): +20.0 percent |
| 05-08 run D | `29f9016` + docs | 425.0 | 353.4 | mean 10.6 | pair 2 partner of run E (266.9 s): +32.4 percent |
| 05-10 gate | `d279da8` | 641.6 | 516.5 | mean 11.7 | contended by another project's sanitizer builds |

Stage seconds of 5 s or more of the 05-10 gate (the gate's own clock, sum 642): `sanitizers` 276, `conformance` 131, `determinism` 92, `video-check` 19, `inventory` 11, `audio-check` 10, `protocol-negatives` 9,
`fixtures` 8, `named-controls` 8, `audit-synthetic` 7, `licences` 6, `rights-negatives` 6. Against 05-08 run C (sum 377) every large stage grew with the load, not with the code: this plan changed no core C and added no case.

**Trigger (3) re-measured by instruction counts (05-08 note; the cut is already taken, so the value is recorded,
not decided on).** `/usr/bin/time -l` on one `ds_runner` invocation over every case of the stage's own case list (the arguments of the `conformance` and `sanitizers` stages with a fixed marker seed, evidence in a scratch directory outside the repository), this tree against `3d360ae` in the scratch clone:

| Runner | This tree (`d279da8`) | `3d360ae` | Growth |
|--------|-----------------------|-----------|--------|
| gate preset, 388 against 334 cases, all pass | 1,013,749,079,842 instructions; 87.3 s user (load 14 to 32) | 829,373,426,516 instructions; 74.7 s user (load 32 to 27) | +22.2 percent instructions; [+16.8 percent user] |
| sanitize preset, 386 against 332 cases, all pass | 4,079,081,082,325 instructions; 299.7 s user (load 27 to 33) | 3,259,187,234,727 instructions; 244.8 s user (load 33 to 41) | +25.2 percent instructions; [+22.4 percent user] |

The growth equals the checkpoint A figures (+22.2 and +25.2 percent): the counts of both trees moved by 0.1 to 0.2 percent between the two measurements, which is the repeatability of the method, and this plan's test-code change does not show. The user CPU pair in brackets is the same work at loads of 14 to 41 and is not judged.
Trigger (3) therefore stays where checkpoint A left it: at the +25 percent line in the sanitize preset and under it in the gate preset, above the D-214 band for the whole phase (+10 to +20 percent). The LFO, cut to Phase 5.1, would add the third audio ROM and its proof set to both counts.

Linux container parts (`sh scripts/linux-repro`, all six default parts in one run on the tree of `d279da8`, under emulation, linux/amd64 on an arm64 host, Ubuntu 24.04; local one-offs, not CI runs). mawk and gawk are the second awk:

| Part | awk and compiler | Result |
|------|------------------|--------|
| `default-awk` | stock mawk 1.3.4, gcc 13.3 | PASS: gate exit 0, 58 stages (59 CHECK PASS lines), stage sum 1,956 s; `--selftest` SELFTEST RESULT PASS (207 PASS lines) |
| `mawk` | mawk 1.3.4, clang 18.1.3 | PASS: gate 58 stages, stage sum 2,269 s; `--selftest` PASS |
| `gawk` | gawk 5.2.1, gcc 13.3 | PASS: gate 58 stages, stage sum 1,779 s; `--selftest` PASS |
| `gate-gcc` | `-std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror`, gcc 13.3 | PASS (the test-code change of Task 1, `audiokinds.c`, built clean) |
| `gate-clang` | the same flags, clang 18 | PASS |
| `core-boundary-gcc` | gcc 13.3 | PASS |

`LINUX_REPRO RESULT PASS`, 9,119 s in all (20:02 to 22:34), while the instruction counts above ran on the host for its first 13 minutes and another project's jobs held the host load at 12 to 112 (mean 36), which is why it took longer than the 5,142 s of checkpoint A.

Sizes (ROM-SIZE shapes, audit-history): of the 255 files added or modified in `f6afede..d279da8`, none is 4,096 bytes or more and a multiple of 8,192 or of 8,192 plus 512;
the largest are `scripts/check` (247,387 bytes) and `tests/conformance/audiokinds.c` (208,342 bytes). `psg_tone.aexp` is 41,065 bytes and 190 rows, `psg_mod.aexp` 13,858 bytes and 35 rows, under the 49,152-byte and 512-row cap of D-233.

D-214 budget rows, final for Phase 5 (the handbook section 9 carries the same values):

| Budget | Before Phase 5 | Phase 5 target | Final (05-10) |
|--------|----------------|----------------|---------------|
| Gate stages | 57 | 58 | 58 |
| Constants rows / CROWS_MAX | 34 / 40 | 49 / 64 | 49 / 64 |
| Withheld ids | 35 | 42 | 42 |
| Regions; serial / epoch / text | 21; 8 / 5 / 7 | 24; 9 / 6 / 8 | 24; 9 / 6 / 8 (epoch 6 unreleased until the first push, R11) |
| Toys | 26 | 33 (32 after a cut) | 32 (six audio toys; psg-lfo-shift moved to Phase 5.1) |
| Conformance REQUIRED cases | 334 | about 379 to 394 | 388 |
| Guest ROMs / OX_ROMS_MAX | 36 / 40 | 39 / 48 | 38 / 48 (psg_lfo in Phase 5.1) |
| DSV ids | 1..26 | 27, 28, 29 | 27 (psg_tone) and 28 (psg_mod); 29 (psg_lfo) in Phase 5.1 |
| Ledger entries / REQUIRED lines | 63 / 63 | 75 / 75 | 75 / 75 |
| Local warm gate user CPU | 270.0 s (05-01) | +10 to +20 percent; trigger (3) above +25 percent | not comparable this run (load); instructions +22.2 (gate) and +25.2 percent (sanitize) |
| CI critical path | 562 s (4.1 run) | about 587 to 612 s; job trigger 600 s | unverified (no CI run); checkpoint A estimate 525 to 670 s still holds (no core C change since) |

The cut (D-234): checkpoint A recorded trigger (3) borderline and trigger (2) unmeasured, and the orchestrator took the cut under the owner's D-217 approval. Moved to Phase 5.1: CONTEXT plan 05-09 (the combined counter, TRG, the CTL shifts and F0', `psg_lfo` with DSV id 29, the toy `psg-lfo-shift`, the `psg_lfo` proof set) as plan 05.1-01, and the LFO close-out as 05.1-02.
Phase 5 closes with the LFO under DSPE UNMODELLED: an R9 write with CTL not 0 is logged with that effect bit, select 0 is not modulated, and the 17 LFO clauses of `tests/audio/RULES` are limit lines named `lfo-in-5.1`.

### Efficiency review inputs for the first Phase 5 CI run (AGENTS.md: review after each CI run; no Phase 5 CI run exists yet)

- **The CI critical path is unverified** until the owner authorises a push (D-64). The checkpoint A estimate (`gate-gawk` about 523 s, `gate-mawk` 528 to 665 s by runner draw, against the 600 s job trigger of D-176) stands: this plan added no case and no core C, only test-code and data edits.
- **Lever (a)** (`3d360ae`: `nproc` and the CPU model in the tool-versions step of both work jobs) prints the runner's core count and CPU model in the first run; read it beside each job's seconds to tell a slow runner draw from growth. The owner says yes or no to keeping it at publish time (D-215, D-226).
- **The largest stages** are `sanitizers` (every case under ASan and UBSan, +25.2 percent instructions over the phase) and `conformance` (+22.2 percent); the audio cases themselves are a few seconds, and most of the growth is the PSG fold in every guest step since 05-03.
If the first run crosses 600 s, the D-176 staging order applies before any evidence is dropped; the checkpoint A candidate (two power-on policies for the audio fixtures in the sanitize preset only) is not applied.
- **Push hazard for Phase 5.1 (R11, 05.1-CONTEXT C-08):** a push of Phase 5 before 05.1-01 runs makes epoch 6 public, so the LFO behaviour change of 05.1-01 would need an epoch bump that no 5.1 plan contains; the push decision should weigh it.
- **The wall watchdog of `conformance-run`** (300 s for the gate preset, 900 s for sanitize) tripped once here, in the first dash run at a host load of 80 to 129 from other projects' jobs; the stage takes 131 s at load 12. A CI runner has no such competing load (the 4.1 run's gcc conformance step took 82 s), so no change is proposed.
- Nothing was weakened to save seconds: no stage, control, selftest, case or golden was skipped, shortened or removed.

## Phase 5.1 close-out (plan 05.1-03; local runs, not CI runs)

CI for Phase 5.1: unverified: no push is authorised (D-64). No Phase 5 or Phase 5.1 commit has run on a GitHub runner, so this section makes no CI claim; every run is E0 repeatability and no time here is a pass or fail criterion (D-214, D-216).
It closes the LFO scope that the D-217 cut moved out of Phase 5 (D-234): the phase-gate set run once over plans 05.1-01 and 05.1-02 (HEAD `06498e0`, no code change in this plan), the LFO cost by instructions retired, the D-214 rows with their final values, the D-217 trigger status and the inputs of the first CI efficiency review that carries Phases 5 and 5.1.

Machine: the development machine of the 05-01 baseline (Apple M5 Pro, 18 cores, macOS, BWK awk, Apple clang, cmake), 2026-11-14.
**The machine was never quiet.** Other projects' jobs held the one-minute load average between about 9.5 and 17 during every run below (means 9.5 to 14.0); a quiet window (load under 4) was not available, and none was waited for. Every user CPU figure is load-confounded and is recorded with its load; the like-for-like comparison is by instructions retired.

| Run | Tree | What | Result | Wall s | User CPU s | System s | Load (1 min): start, end; mean of 20 s samples |
|-----|------|------|--------|--------|------------|----------|------------------------------------------------|
| gate | `06498e0` | `/usr/bin/time -p sh scripts/check --timing` | PASS, 58 stages (59 CHECK PASS lines) | 507.0 | 412.2 | 77.5 | 12.9, 10.0; mean 11.6 (9.8 to 14.1) |
| dash | `06498e0` | `/usr/bin/time -p dash scripts/check` | PASS, 58 stages (59 CHECK PASS lines) | 526.7 | 432.7 | 72.9 | 9.8, 10.7; mean 12.7 (9.8 to 16.7) |
| selftest | `06498e0` | `sh scripts/check --selftest` | SELFTEST RESULT PASS, 208 PASS lines, 0 FAIL | 97.1 | 39.5 | 56.0 | mean 9.5 (8.5 to 10.3) |
| audit | `a759c01..06498e0` | `sh scripts/audit-history --range` (the Phase 5.1 range) | clean: 9 commits, 62 blobs, 2,295 blob-path pairs | 5.6 | 2.2 | 2.6 | |
| Task 2 gate | the tree of `cd21482` (README, ledger pins and review comments; no C) | `/usr/bin/time -p sh scripts/check`, before its commit | PASS, 58 stages (59 CHECK PASS lines) | 542.6 | 442.6 | 80.4 | mean 12.1 (9.6 to 14.4); the Linux container run below was running |

The same code read 412.2 s of user CPU in the first run and 442.6 s in the Task 2 gate (+7.4 percent) at mean loads of 11.6 and 12.1 with the container job added: the user CPU of one tree moves by that much with the load alone, which is why trigger (3) below is read from instruction counts.

Side by side (user CPU of `sh scripts/check --timing` unless named; each figure from its section of this file or its SUMMARY):

| Run | Tree | Wall s | User CPU s | Load (1 min) | Note |
|-----|------|--------|------------|--------------|------|
| 05-01 baseline | `3d360ae` | 328.2 | 270.0 | 5.7 to 9.1 | the trigger (3) baseline |
| 05-08 run C | `29f9016` | 376.4 | 317.1 | mean 7.7 | Phase 5 before the close-out |
| 05-10 gate | `d279da8` | 641.6 | 516.5 | mean 11.7 | Phase 5 close-out; contended by another project's sanitizer builds |
| 05.1-03 gate | `06498e0` | 507.0 | 412.2 | mean 11.6 | Phase 5 and Phase 5.1 |

Stage seconds of 5 s or more of the 05.1-03 gate (the gate's own clock, sum 507): `sanitizers` 221, `conformance` 98, `determinism` 80, `video-check` 11, `audio-check` 11, `inventory` 9, `named-controls` 7, `fixtures` 7, `rights-negatives` 6, `protocol-negatives` 6, `audit-synthetic` 6.
Against the 05-10 gate (sum 642, load 11.7) every large stage reads lower although Phase 5.1 added cases: the 05-10 gate was contended by another project's jobs, so the seconds are not compared; the instruction counts below are.

**What Phase 5.1 added, by instructions retired (the 05-08 method).** `/usr/bin/time -l` on one `ds_runner` process over every case of the stage's own case list
(the arguments of the `conformance` and `sanitizers` stages with a fixed marker seed, evidence and records in a scratch directory outside the repository, the sanitize list without its two excluded ids), this tree against `a759c01` in a scratch clone outside the repository.
`a759c01` is the tree right before the first Phase 5.1 code commit: the 05-10 close-out plus the Phase 5 review fixes (WR-01 to WR-07), the LFO-free baseline of this phase. It was built and run in the clone (fixtures, gate run and sanitize run, all passing) before it was counted.

| Runner | This tree (`06498e0`) | `a759c01` | Growth | Recorded for the 05-10 tree (`d279da8`) | 05-01 baseline (`3d360ae`, recorded in the 05-10 section) |
|--------|-----------------------|-----------|--------|-----------------------------------------|-----------------------------------------------------------|
| gate preset, 404 against 388 cases, all pass | 1,066,985,738,947 instructions; 65.7 s user (load 14.0) | 1,011,952,930,656 instructions; 62.6 s user (load 13.6) | +5.44 percent instructions; [+4.9 percent user] | 1,013,749,079,842 (this tree +5.25 percent) | 829,373,426,516 (this tree +28.65 percent) |
| sanitize preset, 402 against 386 cases, all pass | 4,244,446,689,249 instructions; 218.3 s user (load 13.7) | 4,075,547,468,068 instructions; 225.9 s user (load 13.9) | +4.14 percent instructions; [-3.4 percent user] | 4,079,081,082,325 (this tree +4.05 percent) | 3,259,187,234,727 (this tree +30.23 percent) |

Method check: `a759c01` reads 0.18 percent (gate) and 0.09 percent (sanitize) below the figures recorded for `d279da8`, inside the 0.1 to 0.2 percent repeatability that the 05-10 section recorded, so the two measurements are comparable. The user CPU pairs in brackets are the same work at loads of 13.6 to 14.0 and are not judged (the sanitize pair moves the wrong way).

Where the growth sits (instructions retired, the 16 new cases run alone in this tree):

| What | Gate preset | Sanitize preset |
|------|-------------|-----------------|
| growth of the full list over `a759c01` | +55.03 G | +168.90 G |
| the 16 new cases of Phase 5.1 together | 33.16 G (1.9 s user), 60.2 percent of the growth | 131.27 G (7.2 s user), 77.7 percent of the growth |
| the rest, in the 388 existing cases (the coupled LFO branch in every guest step's fold; `psg_fold`, `psg_lfo_trg` and `psg_random_regs` are only 0.22 G of it, the next row) | 21.88 G | 37.63 G |
| `psg_fold`, `psg_lfo_trg` and `psg_random_regs` together | 4.14 G against 3.93 G at `a759c01` (+0.22 G) | |

Each new case run alone (instructions retired, one process each, so every figure carries the runner's own start-up; G = 10^9). The two costliest cases are `observer_psg_lfo` and `chunk_equiv_audio_psg_lfo`, 59 percent of the gate cost and 58 percent of the sanitize cost of the 16 together:

| Case | Gate G | Sanitize G | Note |
|------|--------|------------|------|
| `observer_psg_lfo` | 13.79 | 52.05 | 36 runs of 3.75M clocks (3 modes and 2 policies, the shapes of the observer kind) |
| `chunk_equiv_audio_psg_lfo` | 5.81 | 24.48 | 5 schedules to 8M clocks, the 7-clock schedule included |
| `psg_lfo` | 1.80 | 7.61 | the guest case to 15M clocks |
| `mutate_sweep_psg_lfo` | 1.16 | 4.95 | to 15M clocks |
| `snapshot_restore_audio_lfo` | 1.57 | 6.43 | three restores, the reference run to 3.75M clocks |
| `aud_noninterference_lfo` | 1.56 | 6.36 | three power-on policies to 3.75M clocks |
| `audio_lfo_static`, `_ctl1`, `_needs_sel1`, `_release`, `_dynamic` | 0.98, 0.98, 0.98, 0.98, 0.98 | 4.19, 4.16, 4.15, 4.15, 4.19 | each to its DSV1 verdict at 7.95M clocks |
| `audio_fault_sweep_lfo_static`, `_ctl1`, `_needs_sel1`, `_release`, `_dynamic` | 0.67, 0.56, 0.47, 0.46, 0.62 | 2.98, 2.47, 2.13, 2.10, 2.72 | one case each; 30, 10, 3, 5 and 9 flips |

**Cut triggers of D-217 (handbook section 11) after the LFO landed.** The cut was taken at checkpoint 05-08 (D-234), so the values are recorded and not decided on; a cut is never a gate failure.

| # | Trigger | Measure | Result |
|---|---------|---------|--------|
| 1 | more than two revision plans (05.1-06 onward, or 05-16 onward) | none exists; no stop-rule split (05.1-04, 05.1-05) was needed in Phase 5.1 | **not fired** |
| 2 | a CI work job over 600 s after lever (a) and D-176 lever (1) | no CI run exists (D-64); the checkpoint A estimate scaled by the Phase 5.1 growth gives about 549 s (`gate-gawk`), 554 s and 698 s (`gate-mawk`, fast and slow draw) | **unverified, no CI run yet**; only the slow-draw estimate is over 600 s |
| 3 | local warm gate user CPU over +25 percent of the 05-01 baseline | instructions retired: gate +28.65 percent, sanitize +30.23 percent; full-gate user CPU 412.2 s against 270.0 s is +52.7 percent at load 11.6 against 5.7 to 9.1 | **fired on the instruction measure** (it stood at +22.2 and +25.2 before); recorded, not decided on |
| 4 | the LFO needs a new model row or an unsettleable discrepancy | `model_params.def` is unchanged in Phase 5.1 (D-205); DX-4 and DX-16 stay recorded in LED-AUD-0011; see the select-1 word $08 note below | **not fired** (a reading, named in the README and the ledger) |
| 5 | the LFO fold cannot be bounded | `psg_fold` runs the extreme at d = 3, F1 = FLF = 1: one 600-clock fold holds 200 steps of each counter, equal to 600 one-clock folds; the largest select-1 distance seen is 6,291,443; `psg_random_regs` and `psg_fold` pass under the sanitizers | **not fired** (proved, no longer analytical) |
| 6 | the owner prefers an earlier pull request | none relayed by the orchestrator | **not fired** (none relayed) |

Estimate scaling (trigger 2): the checkpoint A figures (523, 528 and 665 s) times 1.05, the instruction growth since that checkpoint on the heavy stages (the gate runner 1.0528, the sanitize runner 1.0400).
The `dyn` group of `lfo_dynamic` uses the select-1 word $08 (w - 16 = -8), where the extension width of DX-4 acts (the P8-7 reading against the 4 added bits of P8-8); D-184 classes that addition MAN, and the README names the reading.

Reading of trigger (3): the instruction growth over the 05-01 baseline is now over the line in both presets, but about four fifths of it was already there at checkpoint A and in the 05-10 section (the PSG fold runs in every guest step since 05-03),
and the 16 Phase 5.1 cases are 3.1 percent of the sanitize list's instructions. The next cut-order item (D-217: the noise repeat to two policies, never DDA, period, order or silence rows) and the D-176 levers stay unapplied:
the 600 s trigger is a CI job time and no CI run has measured it.

Linux container parts (`sh scripts/linux-repro`, all six default parts in one run on the tree of `06498e0`, under emulation, linux/amd64 on an arm64 host, Ubuntu 24.04; local one-offs, not CI runs). mawk and gawk are the second awk:

| Part | awk and compiler | Result |
|------|------------------|--------|
| `default-awk` | stock mawk 1.3.4, gcc 13.3 | PASS: gate exit 0, 58 stages (59 CHECK PASS lines), 1,119 s; `--selftest` exit 0, SELFTEST RESULT PASS (208 PASS lines) |
| `mawk` | mawk 1.3.4, clang 18.1.3 | PASS: gate 58 stages, 1,235 s; `--selftest` PASS (208 PASS lines) |
| `gawk` | gawk 5.2.1, gcc 13.3 | PASS: gate 58 stages, 1,217 s; `--selftest` PASS (208 PASS lines) |
| `gate-gcc` | `-std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror`, gcc 13.3 | PASS (the gcc 13 format-truncation fix of 05.1-02 holds) |
| `gate-clang` | the same flags, clang 18 | PASS |
| `core-boundary-gcc` | gcc 13.3 | PASS |

`LINUX_REPRO RESULT PASS`, 5,610 s in all (05:42 to 07:15), while the host held a load of 7.5 to 18.7 (mean 11.5) from other projects' jobs and, for about 9 minutes, the Task 2 gate of this plan; it was faster than the 9,119 s of the 05-10 run, which ran at a host load of 12 to 112.

Sizes (ROM-SIZE shapes, audit-history): of the 44 files added or modified in `a759c01..06498e0`, none is 4,096 bytes or more and a multiple of 8,192 or of 8,192 plus 512; the largest are `tests/conformance/audiokinds.c` (233,777 bytes), `tests/conformance/snapkinds.c` (121,381) and `tests/conformance/psgkinds.c` (74,098).
`psg_lfo.aexp` is 11,399 bytes and 46 rows, under the 32,768-byte plan budget and the 49,152-byte and 512-row cap of D-233 (`psg_tone.aexp` 41,065 and `psg_mod.aexp` 13,934 bytes).

D-214 budget rows, final for Phases 5 and 5.1 (the handbook section 9 carries the Phase 5 values and is not edited here):

| Budget | Before Phase 5 | Phase 5 target | Final (05.1-03) |
|--------|----------------|----------------|-----------------|
| Gate stages | 57 | 58 | 58 |
| Constants rows / CROWS_MAX | 34 / 40 | 49 / 64 | 49 / 64 |
| Withheld ids | 35 | 42 | 42 |
| Regions; serial / epoch / text | 21; 8 / 5 / 7 | 24; 9 / 6 / 8 | 24; 9 / 6 / 8 (epoch 6 unreleased until the first push, R11; Phase 5.1 changed none) |
| Toys | 26 | 33 | 33 (seven audio toys; psg-lfo-shift is the 33rd) |
| Conformance REQUIRED cases | 334 | about 379 to 394 | 404 (388 + 16); sanitize list 402 |
| Guest ROMs / OX_ROMS_MAX | 36 / 40 | 39 / 48 | 39 / 48 (psg_lfo is the 39th) |
| DSV ids | 1..26 | 27, 28, 29 | 27 (psg_tone), 28 (psg_mod), 29 (psg_lfo) |
| Ledger entries / REQUIRED lines | 63 / 63 | 75 / 75 | 75 / 75; 15 supported (no promotion in Phase 5.1) |
| Local warm gate user CPU | 270.0 s (05-01) | +10 to +20 percent; trigger (3) above +25 percent | 412.2 s at load 11.6, not comparable; instructions +28.65 (gate) and +30.23 percent (sanitize) |
| CI critical path | 562 s (4.1 run) | about 587 to 612 s; job trigger 600 s | unverified (no CI run); estimate 549 to 698 s |

### Efficiency review inputs for the first CI run that carries Phases 5 and 5.1 (AGENTS.md: review after each CI run; no such CI run exists yet)

- **The CI critical path is unverified** until the owner authorises a push (D-64). The estimate (`gate-gawk` about 549 s, `gate-mawk` 554 to 698 s by runner draw, against the 600 s job trigger of D-176) stands on the instruction growth, not on a CI measurement.
  Lever (a) (`nproc` and the CPU model in the tool-versions step of both work jobs) tells a slow runner draw from growth in that run; the owner says yes or no to keeping it at publish time (D-215, D-226).
- **`sanitizers` stays the largest stage** (221 s of 507 s here, 44 percent) and takes the largest share of Phase 5.1's growth (+168.9 G instructions, 78 percent of it the new cases).
  The cheapest candidate is still the D-176 lever (2) pattern for the audio fixtures in the sanitize preset only: `observer_psg_lfo` alone is 52.05 G there, 40 percent of the new cases' cost and 1.2 percent of the whole list.
  It is not applied, because the local runs are not a CI measurement and the lever drops evidence (a policy run); if the first CI run crosses 600 s the D-176 staging order applies before any evidence is dropped.
- **`conformance` (98 s)** carries 33.2 G of new instructions in the 16 cases; `observer_psg_lfo` (13.8 G) and `chunk_equiv_audio_psg_lfo` (5.8 G) are 59 percent of that.
- **Two ways to read the first run:** the job seconds against `nproc`, to separate the runner draw from growth; and the `conformance` and `sanitizers` step seconds against the 82 s of the first Phase 4.1 gcc conformance step.
- Nothing was weakened to save seconds: no stage, control, selftest, case or golden was skipped, shortened or removed.

## First Phase 5 and 5.1 CI run (run 43608553480, pull request 5)

Authorised by the owner on 2026-11-14 (answer: "Yes, push and open the PR"): one new branch, `gsd/phase-05-psg-raw-audio`, and one pull request whose base is the Phase 4.1 branch (the head of pull request 4). A `git merge --no-ff` of the pull request 4 head on the new branch (f0c0c24) changes no file,
so the pull request shows only Phases 5 and 5.1. No setting was changed. `main`, the Phase 2 to 4.1 branches and pull requests 1 to 4 were not touched. No tag was pushed, nothing was force-pushed and nothing was merged.
The evidence tier is E0, repeatability. The run shows that the Phase 5 and 5.1 gate (58 stages) passes on a hosted runner under two awk implementations and two compilers. It does not show that any profile is accurate. This section supersedes the "CI for Phase 5: unverified" statements above, as of head f0c0c24.

One run, one green result, no fix-forward.

| Job | Started | Seconds | Conclusion | Notes |
|-----|---------|---------|------------|-------|
| `gate-gawk` | 15:08:31 | 474 | success | default awk, `CHECK RESULT PASS` |
| `gate-mawk` | 15:08:31 | 478 | success | the other awk, `CHECK RESULT PASS` |
| `gate` (aggregator) | 15:16:30 | 2 | success | needs both legs |

Queue 0 s. Run wall 483 s, which is the critical path (`gate-mawk` plus the aggregator). Runner image `ubuntu-24.04` 20261111.127.1, a newer image than the Phase 4.1 run (20261101.360.1).

Step seconds, from the step timestamps, with the Phase 4.1 run (43352015009) for comparison:

| Step | `gate-gawk` | `gate-mawk` | Phase 4.1 gawk / mawk |
|------|-------------|-------------|-----------------------|
| Set up job, checkout, tool versions | 8 | 13 | 3 / 6 |
| Install cc65 | 15 | 22 | 9 / 14 |
| Gate (gawk, then mawk) | 364 | 360 | 339 / 414 |
| Range audit | 10 | | 3 |
| gcc build and conformance | 76 | | 82 |
| clang build and conformance | | 81 | 120 |

Slowest gate stages, from the gaps between `CHECK` lines (gawk job, then mawk job): `sanitizers` 186 and 184, `conformance` 76 and 75, `determinism` 66 and 65. Those three are about 328 s of each gate.

### Efficiency review of the first Phase 5 and 5.1 run

- **D-217 trigger 2 did not fire.** Both work jobs were under 600 s (474 s and 478 s). The estimate was 525 to 670 s, so the run came in below the bottom of the band. The margin for the slower job is 122 s. Trigger 2 is therefore not a reason to cut `observer_psg_lfo` or `chunk_equiv_audio_psg_lfo`, and nothing is cut.
- **Trigger 3 (instructions retired) stays recorded.** It fired on the local instruction measure (+28.65 and +30.23 percent over the 05-01 baseline), but the hosted wall time is what the owner's CI constraint is about, and it improved against the Phase 4.1 run.
- **The two jobs balanced.** 474 s against 478 s, where Phase 4.1 had 438 s against 555 s. The earlier gap came from a slow runner draw for `gate-mawk`, as that review suspected. The critical path fell from 562 s to 483 s while the gate grew by one stage and 16 cases, so runner draw, not code growth, dominates the spread between runs.
- **The gate step per job is flat.** gawk 339 s to 364 s (+25 s, +7 percent) over Phase 4.1, which is the growth of the Phase 5 and 5.1 cases and the extra stage on one draw. The mawk gate is faster than the Phase 4.1 draw (414 s to 360 s).
- **Lever (a) output is not in the log.** The `Tool versions` step writes `nproc` and the CPU model to `$GITHUB_STEP_SUMMARY`, which the run log does not contain and the command line cannot read. The summary is visible on the run page only. A follow-up could also print the two lines to the step log. That changes the workflow, so it is the owner's decision, and it is not applied.
- **Timeouts.** 25 minutes (1500 s) is 3.1 times the slower job. Not changed.
- **Duplicated set-up.** Checkout, tool versions and cc65 install are paid twice: 23 s in `gate-gawk` and 35 s in `gate-mawk`, about 6 percent of runner seconds. A cache is still not worth it.
- **Levers (b) and (c) stay unapplied.** Neither is needed at a 483 s critical path.
- **Nothing was weakened.** No stage, control, selftest, case or workflow step was skipped, merged or shortened, and no workflow file changed for this review.

## Phase 6 close-out (plan 06-10; local runs, not CI runs)

CI for Phase 6: unverified. No push is authorised, so no Phase 6 commit has run on a GitHub runner and this section makes no CI claim. Every run is E0 repeatability and no time here is a pass or fail criterion except the measured stop rule of plan 06-10 (D-278), which is computed from files by `scripts/ci-projection` and is an estimate.
Machine: the development machine of the earlier close-outs (Apple M5 Pro, macOS, BWK awk, Apple clang), 2026-12-01. **The machine was never quiet**: other projects' jobs held the one-minute load average between about 8 and 30 during every run below, and the baseline B0 of plan 06-01 was taken at load 14 to 57.
The stage count is now 65: the 58 stages of Phase 5.1 plus `public-api-negatives`, `public-api`, `headless`, `consumer-proof`, `consumer-negatives`, `fuzz-replay` and `bench-check`. D-275 estimated about 63 because it counted each stage and its negatives as one group; the gate runs each as its own stage.
Every stage runs in both CI jobs (D-278): there is no stage-skip helper, no skip line in the gate output and no job-keyed handling in `scripts/check`, `gate.yml` or `workflow-check`.

### The whole-gate readings (sum of the stage seconds of `build/gate/results.tsv`; same tree, large spread)

| Reading | Tree | Gate s | Load (1 min) at start |
|---------|------|--------|-----------------------|
| B0 of plan 06-01 (`docs/ci-timings-b0.tsv`) | `4a8c562` | 591 | 21.5 |
| B0 re-run 1, scratch clone of the pre-phase tree, same session as below | `4a8c562` | 616 | 18.1 |
| B0 re-run 2 | `4a8c562` | 546 | 11.3 |
| final run 1 (`sh scripts/check --timing`) | `c330d7f` | 638 | 30.0 |
| final run 2 (same session as the two B0 re-runs) | `c330d7f` | 522 | 8.0 |

One tree reads 522 s and 638 s, a spread of 116 s, which is wider than the margin to the limit. The projection below therefore uses the stage-wise median (the mean of the two integers, rounded down) of the two final runs, as the plan's load-swing rule asks (the first run alone gives 572 s, the second alone is lower, and neither is a measurement of CI).
`docs/ci-timings-b0.tsv` stays the committed B0 of plan 06-01; the same-session B0 median (the two re-runs, `@clang-build` 98 and `@gcc-build` 99) gives a projection of 536 s against the 540 s below, so the choice of baseline moves the figure by 4 s. The rows `@clang-build` and `@gcc-build` are the cold wall seconds of `sh scripts/conformance-run run --preset
gate-clang` and `gate-gcc` after deleting the build directory, the two CI build steps that now also compile the new executables: 93 and 81 (clang), 95 and 90 (gcc), medians 87 and 92, against 161 and 99 at B0.

### The new stages and the stage deltas

| Stage | Final median s | On its own (`--stage`) s | Note |
|-------|----------------|---------------------------|------|
| `public-api-negatives` | 8 | | 29 mini-roots, each with a C and a C++ header compile |
| `public-api` | 6 | | the archive layer and `ds_api_test` under the gate preset |
| `headless` | 18 | 30 | makes the one scratch install of the gate run when it runs first; the stage alone includes it |
| `consumer-proof` | 2 | 7 | reuses the install made by `headless` |
| `consumer-negatives` | 3 | 7 | reuses the same install |
| `fuzz-replay` | 7 | | the ASan and UBSan replay of seeds and crash inputs |
| `bench-check` | 5 | 9 | builds only the `ds_bench` target, incrementally, in the gate preset |
| the seven | 49 | | |

The measured cost of the shared install and build (D-278): `scripts/pkg-install` run alone takes 4 s, and a package stage run alone pays it (7 s against 2 or 3 s inside the gate), so sharing one scratch install per gate run saves about 4 s for each of the two later package stages. `scripts/check` has one `$here/pkg-install` call site and the three package stages call `pkg_build_once`.
Stage deltas of 3 s or more against the committed B0 (final median, B0): `conformance` 104 against 150, `inventory` 8 against 15, `audio-check` 10 against 19, `video-check` 9 against 14, `audit-synthetic` 6 against 10, `sanitizers` 221 against 227 (B0 227, and 250 in the 06-01 run at load), `licences` 6 against 3, `determinism` 79 against 75. The negative deltas are
the load difference of the two baselines, not a speed-up of the code (Phase 6 changed no machine behaviour, D-277); the projection counts only increases, so they never offset a slower stage.
The stages over 20 s are `conformance`, `sanitizers` and `determinism` as before, and `headless` when run alone (30 s).

### The projection (D-278: derived by script from `docs/ci-timings-b0.tsv` and `docs/ci-timings-final.tsv`, never typed)

`PROJECTION_CI_S = 483 + (ADDED_GATE_S x 84 + 50) / 100 + ADDED_STEP_S`: 483 s is the critical path of the first Phase 5 and 5.1 CI run, ADDED_GATE_S is the sum over every stage of max(0, final minus B0) with a new stage counting in full, 84 percent is the CI-to-local ratio of the sanitizers stage (186 s on CI against 221 s local), ADDED_STEP_S is the same sum over
the two CI build steps, and every stage is counted in both jobs. The planner's estimate before any measurement was 540 to 580 s. `sh scripts/ci-projection --auto` prints:

```
ADDED_GATE_S=68
ADDED_STEP_S=0
PROJECTION_CI_S=540
```

The limit is 540 and the rule fails only above it, so the plan is not stopped and no cut was applied: no stage, control, selftest or case was skipped, moved or shortened, and no `docs/ci-timings-cut.tsv` exists. The figure sits exactly at the limit and is advisory: a 50 s load swing of the sanitizers stage alone moves it by about 42 s, and one tree read 116 s apart
above. The candidate cuts that skip, move or weaken nothing stay unapplied: run the real-run benchmark controls on `bare-spr-limit` only, build each broken-ROM consumer control once per ROM, reuse the sanitize-preset build of the sanitizers stage for `ds_api_test` and `ds_fuzz_replay`, and share the release build between the package stages and the benchmark wrapper.
The first CI run is the real measurement and is a hand-off: the CI critical path is unverified until the owner authorises a push.

### Efficiency review inputs for the first CI run that carries Phase 6 (AGENTS.md: review after each CI run; no such CI run exists yet)

- Compare the critical path (`gate-mawk` plus the aggregator) with 483 s and with the 540 s projection above; the `sanitizers` stage and the two build steps are the largest levers.
- The hosted install of `pkgconf` (the workflow installs it by `apt-get`): its seconds in each job, and whether the package is already on the `ubuntu-24.04` image.
- The libFuzzer runtime package name on the hosted image: `libclang-rt-18-dev` is proved only in the Linux container, and the staged workflow needs it.
- The first run of `staged.yml` (weekly, or dispatched from the default branch): the fuzz-loader and fuzz-script job seconds and whether each reports its liveness plants, and the bench job's first record.
- The `@clang-build` and `@gcc-build` seconds on CI, which now compile `duospool`, `ds_headless`, `ds_bench`, `ds_api_test` and the fuzz replay driver as well.
- Whether the stage seconds of the seven new stages on CI match the local figures above (49 s together), and whether the 84 percent ratio holds for them.

## Phase 11 plan 11-06 timing (local, not CI)

The pre-phase and pre-fixture readings were both warm, local `consumer-proof` stage runs. The final focused readings use the same command with the plan's added input and video controls. Stage seconds are whole-second gate measurements; differences within one second are measurement resolution, not a demonstrated speed change.

| Reading | Tree | `consumer-proof` | `consumer-negatives` | Context |
|---------|------|-----------------|----------------------|---------|
| Pre-phase | `6679e7a2157c1d3a01fe82aca5188fc8ff3f4484` | 5 s | — | Phase 11 plan 11-01 baseline |
| Pre-fixture | `8e96bab612db99c2ea69d3eb9e87eaee0bd2628d` | 5 s | — | Plan 11-06 task 1, before the authored input fixture |
| Final focused | Local tree based on `d3d820d`, with plan 11-06 task 3 changes | 5 s | 5 s | `sh scripts/check --stage NAME --timing`; both stages passed |
| Full gate | Same final tree | 3 s | 3 s | Shared install from `headless`; `CHECK RESULT PASS`, 67 stages, 504 summed stage seconds and 505 s wall |

The final focused `consumer-proof` reading matches both baselines at whole-second resolution. The focused consumer-negatives run is also 5 s. In the full gate, each stage takes 3 s because the package install is reused; the input and video proofs add little to the critical path. The full timed gate passed `conformance` (80 s), `sanitizers` (203 s) and `determinism` (82 s); those three account for 365 of 504 summed stage seconds and emitted the existing timing advisories.

Measurements ran on the shared Darwin arm64 development host: macOS 26.6.2, Apple clang 21.0.0, CMake 4.4.3, Ninja 1.13.2 and pkgconf 3.0.9. The build tree was warm. The load average was sampled after the timed full gate at 7.78 / 8.67 / 7.37, not at its start, so it describes the host but cannot normalize the run. `sh scripts/check --stage consumer-proof --timing` is the reproduction command. Reusing the existing install is the measured low-cost path; no cache, dependency or CI job is justified by two 3-second in-gate stages.

**Hosted CI projection (estimate only):** this phase has no hosted CI run. The Phase 6 projection of 540 s is historical and is not a measurement of the Phase 11 changes; no new hosted projection is claimed from these local timings.

## Phase 16 v1.5 adapter stages (local, not CI)

CI for Phase 16: unverified. No push is authorised, so no Phase 16 commit has run on a GitHub runner. No hosted CI run includes the `libretro`, `libretro-negatives`, `libfuturo` or `libfuturo-negatives` stages, so this section makes no CI claim and no projection. Every reading is E0 repeatability and integration evidence only.

Measured on 2026-12-10 on the shared Darwin arm64 development host: macOS 26.6.2, Apple clang 21.0.0, CMake 4.4.3, Ninja 1.13.2 and pkgconf 3.0.9. Tree `76da194`, warm (`build/` present), with `sh scripts/check --timing`; the one-minute load average was not recorded for this run. The run ended `CHECK RESULT PASS` with 74 stages and 599 summed stage seconds. Stage seconds are whole seconds from the gate's own clock, so 0 means under one second.

| Stage | Seconds | Note |
|-------|---------|------|
| `libretro` | 3 | builds the module and harness and runs the 60-frame two-cycle and contract modes |
| `libretro-negatives` | 3 | twelve log, source and README mutations, including the notice and refused-feature controls |
| `libfuturo` | 3 | re-verifies the vendored body hash and runs the 60-frame fit-check under `env -i` |
| `libfuturo-negatives` | 4 | twelve log, source and README mutations |
| the four | 13 | of the gate's 599 summed stage seconds |

The notice assertions added in Phase 16 cost 0 s at whole-second resolution: they hash a 384 KB and a 16 KB header and run a few fixed-string greps. No cache, dependency or CI job is justified by these readings. `native-host` is macOS-only and is not a CI cost; it is not quoted here as one. The phase-summary readings of 2/4/3/5 s are from other runs and are not mixed into this run.

**Hosted CI projection (estimate only):** this phase has no hosted CI run. The Phase 6 projection of 540 s is historical and is not a measurement of the Phase 16 adapter stages; no new hosted projection is claimed from these local timings.

## Phase 28 and 29 stages and hosted runs (local and hosted)

Local readings, not CI. Measured on 2026-12-15 on the shared Darwin arm64 development host, warm tree, with `sh scripts/check --stage NAME --timing`. The one-minute load average was 16.59 before the first stage and 13.74 after the last, so the host was loaded and the readings are likely higher than on an idle machine. Seconds are whole seconds from the gate's own clock.

| Stage | Seconds | Note |
|-------|---------|------|
| `preview` | 6 | builds the preview module and checks it with the guard and the three-fixture comparison |
| `preview-negatives` | 12 | 35 controls, including the release-script wiring runs with stub docker and gh |
| `console` | 9 | the seven console runs on the gate and the preview module |
| `console-negatives` | 38 | 70 controls; the one stage that crossed the 30 second rule of thumb and printed its timing advisory |
| the four | 65 | |

Hosted runs, read with `sh scripts/ci-timings` (read-only): run 49566700942 (Phase 28 tip) had a critical path of 661 s (gawk job 536 s, mawk job 653 s), and run 49594317378 (Phase 29 tip) had 757 s (gawk 556 s, mawk 746 s). Both concluded success with no queue time. The two rows are in the Timing table above.

**Efficiency review (measured numbers only).** The critical path grew by 96 s between the two tips. The mawk job grew by 93 s and the gawk job by 20 s, so the growth is not only the new stages, and this review does not attribute it to a single cause: the hosted per-step seconds were not read, and the local stage seconds above are from a different machine. The four stages sum to 65 local seconds; `console-negatives` alone is 38 of them. No step crossed 30 seconds on a hosted runner in a way that was measured here, so no cache is added (the standing rule is to measure first). Nothing was changed for speed and nothing was weakened: no control was removed or loosened, and the controls count of `preview-negatives` rose from 33 to 35. The next review should read the per-step seconds of the mawk job of a run that includes `console-negatives`. Every reading is E0 repeatability and integration evidence only.

## Documentation-only fast path (quick task 261215-dfp)

**Why.** A change to `AGENTS.md` paid for the whole gate: two hosted jobs of about 9 to 12 minutes each (critical path 661 s and 757 s at the last two measured tips),
and a local run of about 600 s on a quiet host. The static stages that can read a documentation file take about 6 seconds.

**What changed.** `scripts/change-class` prints `docs-only` only when every changed path is `README.md`, `AGENTS.md`, `PLANNING.md`, `PROVENANCE.md` or a
`docs/**/*.md` file, added or modified as a regular file; everything else (any other path, a deletion, a rename, a mode or type change, an empty diff, a
missing, all-zero or rewritten base, a git failure) prints `full`. `sh scripts/check --docs-only [--base REV]` runs the classifier first, refuses anything but
`docs-only`, then runs ten stages: `decision-records`, `profile-records`, `provenance`, `protocol-order`, `results`, `rights-tree`, `profile-inventory`,
`workflow`, `docs-claims` and `console-readme-text` (the root README limit phrases, the one README check that the full gate runs inside `console`). It prints
the list of skipped stages and ends on `CHECK RESULT PASS (docs-only fast path)`, never the bare `CHECK RESULT PASS` of the full gate. `gate.yml` runs the same
classifier as a step of each work job (no new job, the required check names and the aggregator unchanged): a `docs-only` result skips the cc65 and pkgconf
install, the full gate and the compiler build; a push or pull request that changes anything else, a manual dispatch, and any classifier failure run the full gate
exactly as before. The default of every step is the full gate (an unset variable runs it).

**Measured (local, 2026-12-15, shared Darwin arm64 host, load average 8 to 26).** `sh scripts/check --docs-only --timing` on a scratch documentation diff: 6 s wall
(`rights-tree` 2, `profile-inventory` 2, `protocol-order` 1, the other seven stages 0 at whole-second resolution). The full `sh scripts/check --timing` of the same
tree took 1120 s wall on that loaded host, 25 s of it the new `change-class` stage (its own controls and an end-to-end run of the fast path in a scratch copy).
The new stage is a full-gate cost of about 20 to 30 s on a loaded host; it is skipped on the fast path.

**Hosted, first push (run 49640591989, the commit that adds the fast path).** It touches `scripts/` and `.github/`, so both work jobs logged `change class: full (event: push)`
within a second of the checkout and ran the full gate unchanged: critical path 871 s (gate-mawk 861 s, gate-gawk 543 s, aggregator 3 s), success. This is the proof of the fall-back:
the fast path is not taken for a change to the gate itself. The mawk job is 115 s above the 746 s of the previous measured tip; the hosted `change-class` stage is one of
about 80 stages, so it explains part of the growth at most (this review does not attribute the rest: one run, no repeat). The mawk job remains the critical path by about 320 s
over the gawk job, which is a pre-existing bottleneck outside this task.

**Hosted, second push (run 49643638275, the documentation-only commit that recorded the first run).** Both work jobs logged `change class: docs-only (event: push)`,
skipped the cc65 and pkgconf install, the full gate and the compiler build (step conclusion `skipped`), ran the fast path under their own awk (gawk 18 s, mawk 20 s) and
ended on `CHECK RESULT PASS (docs-only fast path)` with 75 stages listed as skipped; the aggregator took 4 s. Critical path 33 s, success, against 871 s for the full run of
the previous push: a saving of about 838 s (about 14 minutes) of critical path and about 1,365 runner seconds (about 23 runner minutes) for a documentation-only push. The
`Range audit` step is pull-request-only and was skipped on this push, as it is for the full gate.

**Trade-off, stated plainly.** The fast path does not compile or run anything, and it does not run the negative controls of the checkers, the toolchain preflight,
the licence header check, the adapters, the sanitizers or the conformance run, and under CI it skips the gcc and clang builds. That is safe only because a
documentation file cannot change the input of any skipped stage: the allowlist is the set of files that the ten included stages read, so each documentation file
is judged by the stage that owns it (claim words and the documented gate command by `docs-claims`, decision records and their index by `decision-records`,
the register by `provenance`, content shape and ROM-like bytes by `rights-tree`, and so on), and a change to a checker, a stage, a script, a fixture, a profile or
a workflow is never documentation and always runs the full gate. The two-awk evidence is kept: both work jobs still run the fast path, each under its own awk. A
docs-only pass is not a full-gate pass and is labelled so in its final line, in the job log and here. The classifier and the fast path have their own controls in
the full gate (`change-class`: 74 classification cases, four mutants that must turn a control red, and an end-to-end run), so a loosened allowlist, a dropped
fallback or a fast path that prints the full-gate marker turns the gate red. What is not covered: a documentation edit that would only be caught by a skipped stage
is not caught until the next full run (none is known; if one appears, add its owner stage to `docs_only_stage` in `scripts/check` or remove its file from the
allowlist in `scripts/change-class`).

## Review: save-state stages (phase 47, 2026-12-16)

Local measurement, not a hosted run: macOS arm64, load average about 13, one `sh scripts/check --stage NAME --timing` per stage with the gate
build tree already present (`state-fuzz` includes its sanitizer build step).

| Stage | Seconds | What it covers |
|-------|---------|----------------|
| `state` | 3 | module save and resume, the field table |
| `state-negatives` | 7 | 8 controls |
| `state-crossbuild` | 3 | a second build resumes the first one's files, both ways |
| `state-fuzz` | 16 | field table and seeded mutation run under ASan and UBSan |
| `state-golden` | 2 | 14 reference rows and their git history |
| `state-golden-negatives` | 8 | 14 controls |

Sum: 39 s, each under the 20 s warning when run alone. The full `sh scripts/check --timing` that followed, on the same host while its load average
was 21 to 30, read `state` 3, `state-negatives` 10, `state-crossbuild` 5, `state-fuzz` 76, `state-golden` 5 and `state-golden-negatives` 13 s:
`state-fuzz` warned there, as did `change-class`, `console-negatives`, `conformance` (89 s), `sanitizers` (199 s) and `determinism` (139 s).
`state-fuzz` run alone again right after took 14 s, so the 76 s is read as host load; its earlier full-gate figures were 15 and 17 s. Both gate jobs run them on the pull-request path, so hosted critical path grows by about this order;
no hosted figure exists yet. `state-fuzz` is the largest part. No change is proposed until a hosted run is measured. The weekly `fuzz-state`
job is off the pull-request path.

A linux/amd64 container on the same machine (emulated) passed `state`, `state-crossbuild`, `state-golden` and `state-golden-negatives`; that is
a one-off local run, not a CI claim.

## Review: save-state field-list row (phase 47, 2026-12-16)

Local measurement, not a hosted run: macOS arm64, load average about 5 to 12, `--timing` on the single stage with the gate build tree already
present. `state-golden-negatives` read 10 s with 18 controls (10 s with 17 controls before the header-swap control). `state-golden` judges 15
rows and read 2 s.

## Review: hosted save-state stages and the v1.19 preview release (phase 49, 2026-12-17)

Hosted run 49979368339, the first with the save-state stages. Stage seconds are derived from the job log as the time between consecutive `CHECK`
lines; one run, one reading each.

| Stage | gate-gawk job s | gate-mawk job s |
|-------|-----------------|-----------------|
| `state` | 2 | 4 |
| `state-negatives` | 11 | 18 |
| `state-crossbuild` | 2 | 3 |
| `state-fuzz` | 14 | 20 |
| `state-golden` | 1 | 2 |
| `state-golden-negatives` | 9 | 16 |
| the six | 39 | 63 |
| `preview` (now with the two-process save and resume) | 4 | 7 |
| `sanitizers` | 194 | 284 |

- The critical path was 944 s, against 871 s for run 49640591989. The six state stages took 63 s of the slower job. The two runs also differ in runner
  and in other changes, so the 73 s difference is not attributed to the state stages alone.
- In the gate-mawk job the steps were: gate 752 s, then the clang build and conformance 161 s. In gate-gawk: gate 491 s, then the gcc build and
  conformance 79 s. The install of cc65 and pkgconf took 23 s and 12 s.
- The mawk job was slower in every stage read above, including stages that do not depend on awk. The cause was not determined.
- Opportunity, not made here: moving the clang build step to the shorter job would, on this one reading, bring both jobs near 775 s. It changes which
  job owns a failure class and needs its own scope.
- Release step, local on an arm64 host with the build emulated: the `--build-only` package took 205 s and the publish run 166 s. Both build the module
  in the pinned image; no change is proposed.
- No workflow was changed.

## Review: macOS and Windows platform jobs (quick task 261217-0fv, 2026-12-17)

Hosted runs of `platforms.yml` on the task branch, one reading each. Run 49994152575 failed on Windows at CMake configure; run 49998644673 passed both
jobs.

| Job | Run | Queue | Job | Steps |
|-----|-----|-------|-----|-------|
| `platform-macos` (`macos-26`) | 49994152575 | 9 min | 21 min 52 s | checkout 5 s, install tools 8 s, Platform test 21 min 30 s |
| `platform-macos` | 49998644673 | 37 min | 21 min 8 s | |
| `platform-windows` (`windows-2025`) | 49998644673 | under 10 s | 2 min 19 s | checkout 8 s, build cc65 13 s, Platform test 1 min 53 s |

- Neither job runs on a pull request, so the pull-request critical path is unchanged except for the added static stage and the new controls of
  `workflow-negatives` and `preview-negatives`.
- macOS time is almost all the full gate; by the gaps between `CHECK` lines of the first run the largest stages were `sanitizers` 368 s, `conformance`
  157 s and `determinism` 114 s. Tool setup is 8 s, so a cache would buy nothing.
- The hosted macOS queue (9 and 37 min here) dominates the wait for a release proof. Dispatch the run before preparing a release.
- Timeouts are 45 minutes for macOS and 10 minutes for Windows.
- Opportunity, not made here: the macOS job could run a subset like the Windows one. It would drop coverage the owner asked to keep before a release, so
  it needs its own scope.

## Review: refusal hardening stages (phase 75, 2026-12-29)

Local wall seconds on a loaded developer machine (macOS arm64, Apple clang, not CI), as measured before the review. The hosted figures and the changes
that followed are under the table.

| Stage | What it runs | Local wall (not CI) | Load average (18 cores) |
|-------|--------------|---------------------|-------------------------|
| `mutant-sweep` | 222 one-line mutants of the restore validators over one instrumented build | 65 s whole stage (sweep 35 s); 66 to 102 s (sweep 36 to 63 s) on the runs of plan 75-03 | about 25; about 60 to 129 |
| `checkpoint-fuzz` | sanitized build of `ds_checkpoint_fuzz`, 256 fixed-seed inputs, two controls of 64 inputs | 8 s whole stage (seeded run 7 s); 26 s (22 s) on a busier run | about 25; about 83 |

- Both stages run in every gate job, after `state-fuzz` (`checkpoint-fuzz`) and after `conformance` (`mutant-sweep`).
- `mutant-sweep` has a budget of 60 s per gate job, judged on hosted seconds. Over it, the fix is fewer cases per mutant, never fewer mutants.
- `checkpoint-fuzz` time is mostly SHA-256 of the unoptimized sanitizer build (the seal of every capture and restore, and the content hash of every
  reload), so the iteration count is the lever if the hosted figure is high.
- `fuzz-replay` also replays the six checkpoint seeds now: the whole stage took 14 s (load about 24) and 28 s (load about 83).
- The weekly `staged.yml` has one more job, `fuzz-checkpoint` (300 s of libFuzzer plus the tool setup). It is not on the pull request path.

### Hosted figures (pull request 23, ubuntu-24.04)

| Run | Job | `mutant-sweep` stage (sweep) | `checkpoint-fuzz` stage | `Gate` step | Compiler step after it |
|-----|-----|------------------------------|-------------------------|-------------|------------------------|
| 52634319746 (passed) | both | 70 to 75 s (58 to 61 s) | not recorded | job totals 24 min 30 s (gawk), 23 min 25 s (mawk) | |
| 52644247316 (cancelled) | `gate-gawk` | 91 s (76 s) | 7 s | 22 min 14 s, passed | gcc, 2 min 23 s; the job reached its 25-minute limit |
| 52644247316 (cancelled) | `gate-mawk` | 57 s (48 s) | 5 s | 13 min 23 s, passed | clang, 1 min 26 s |

The sweep was at or over its 60 s budget on every hosted job but one. `checkpoint-fuzz` is small there, so its iteration count stays.

### Changes after the review (not yet measured on a hosted runner)

- Fewer cases per mutant, as the budget rule says. A `snapshot.c` or `beam.c` mutant runs the `snapshot_refusal` cases first and is done if they fail
  (138 of 159); only the cases the sweep runs are flattened; the identity mutants share the mutant pool; the stop control waits 2 s, not 5 s.
- Verdicts over the 222 mutants are unchanged, except that one mutant formerly pinned as equivalent is now killed by a new case (204 killed,
  18 equivalent). Local sweep, not CI: 92 s before, 23 to 25 s after, at load averages of 94 to 144 on 18 cores; the whole stage took 41 s at about 110.
- The gcc and clang build-and-conformance steps left the two gate jobs for a third parallel job, `compilers`, which the `gate` check also requires.
  The work-job limit went from 25 to 35 minutes. No coverage moved out of the pull-request path.
