---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 04
subsystem: headless-runner
tags: [run, duospool-run, verify, awk-verifier, headless-stage, agreement-matrix, repeatability, cross-check, flag-effects, negative-controls, missing-artifact, d-252, d-253, d-254, d-255, d-275, d-276, d-277, d-280, t-06-10, t-06-11]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-03 (the runner core, its artifact directory, the canonical manifest and the unsupported test hooks) and plan 06-02 (the .dsin parser and the five twins that the matrix passes to the runner as input scripts)
  - phase: 05-psg-raw-audio
    provides: the independent conformance writers ds_runner --audio-out, --video-out and --trace-out and the declared verdicts of the guest cases
provides:
  - src/runner/verify.c, the verify path: duospool-run --verify DIR and the final outcome and exit code of every run from the same code (D-255)
  - scripts/run-check, the independent awk verifier (verify DIR) and the live matrix (agree)
  - tests/gate/run-check, eleven static mini-roots that hold a manifest and text artifacts only (no binary)
  - the headless stage of scripts/check, and the selftest mutations mutation-run-check-digest and mutation-run-check-missing
affects: [06-05, 06-06, 06-07, 06-08, 06-10]

requirements-completed: [RUN-01]

actuals:
  tokens: 24654
  tasks: 3
  commits: 3
plan_head_before: 68160553622248fcfbd89d8a2e8592d14964f17c
plan_head_after: 9d05ae9814831a57007e314c38135bc31f4501b7

tech-stack:
  added: []
  patterns:
    - "One reader of a manifest decides a directory: the C verify path is both --verify and the last step of every run, so the exit code a run reports is the outcome of re-reading what it wrote, and a manifest never hides a lost record or an artifact that is absent, short, long or altered"
    - "A hostile manifest is read by a bounded, allocation-free reader of exactly the canonical layout (fixed tables, fixed keys, quoted printable ASCII, canonical decimals), and the names of the files that are opened come from a fixed table, never from the manifest text"
    - "Two independent readings of one layout (C and awk) are compared on every directory a matrix produces, and the matrix is compared with the independent writers and values of the conformance runner: the headless stage fails closed when a row family is smaller than the plan names it"
    - "A matrix control is shown able to fail: throwaway mutations of the runner (a PCM header byte) and of the C verifier (the digest compare) turned the matrix red on the right row, and the awk verifier carries two removable rules with selftest mutations"

key-files:
  created:
    - src/runner/verify.c
    - scripts/run-check
    - tests/gate/run-check/ (claims-missing, digest-mismatch, manifest-shape, missing-file, no-manifest, path-in-manifest, precedence, short-file, ok-minimal, ok-not-present, ok-recorded-failure)
  modified:
    - src/runner/main.c, src/runner/duospool_run.h, CMakeLists.txt, scripts/check

key-decisions:
  - "06-04: a verify returns the highest precedence of the recorded outcome, the check of the artifacts (not present, absent, short, long or another sha256 is missing_artifact) and what the manifest tables imply (lost above zero is harness_failure); the C and awk verifiers apply one rule"
  - "06-04: RUN_OUTCOME_PRECEDENCE is raised when the recorded outcome has a lower precedence than the manifest's own tables imply (a pass that records lost records, a pass with an expected artifact that is not present); an ordinary deleted file under a recorded pass is RUN_MISSING_FILE alone"
  - "06-04: a run that is cancelled or ends in harness_failure keeps its manifest outcome as judged and verifies as that outcome; a harness_failure run with an artifact that was never opened (expected, not present) verifies clean at harness_failure"
  - "06-04: the matrix reads every expected value from the flattened conformance cases, src/runner/outcomes.def, src/core and scripts/conformance-run, so nothing about a case is typed in the script; the core's refusal names of the flag rows were read from boot.c and boot_order.def when the rows were written and are kept in step by a membership check against refusals.def"
  - "06-04: the copier-prefixed image row of the plan cannot hold (the core refuses a declared copier header in every case); the row asserts the core's refusals instead (see the deviation)"

duration: about 85 minutes wall on a shared host at load 15 to 126 (the Task 2 gate ran at load 35 to 126)
completed: 2026-11-15
---

# Phase 6 Plan 04: The verify path, the awk verifier and the headless stage Summary

**One bounded, allocation-free reader of run.manifest that makes an absent, short, long or altered artifact missing_artifact (never a pass) and is also the source of every run's own final outcome and exit code; an independent awk
verifier that prints the same outcome name on 39 live directories and 11 static mini-roots; and a headless stage whose live matrix compares the runner's artifacts with the conformance runner's independent writers (five stream
cross-checks) and values (four time and progress comparisons), shows eleven flag effects and 26 negative controls, and fails closed when a row family is too small. This completes RUN-01. Every green here is E0 repeatability: no
accuracy, compatibility or hardware claim.**

## Performance

- 3 tasks, 3 commits in 6816055..9d05ae9 (44 files, 2,685 insertions, 4 deletions; 38 of the files are the mini-roots). `src/core`, `src/text`, `ledger` and `tests/conformance/golden` are untouched (D-277): no DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION, ds_text format or golden change.
- The stop rule did not fire: all three tasks are committed, the outcomes match the conformance verdicts for the fixtures, every negative control gives its named outcome, the runner stream digests equal the ds_runner outputs and two chunk sizes give identical artifacts. No sign of context pressure or repetition appeared after Task 2, so the named split (06-11 taking Task 3) was not used.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | e14212a | src/runner/verify.c, --verify DIR, the final outcome of a run from the same code, the CMake source list |
| 2 | 97d2822 | scripts/run-check verify, eleven static mini-roots, the headless stage (one live run, both verifiers, the controls), the two selftest mutations |
| 3 | 9d05ae9 | scripts/run-check agree (the live matrix) and the headless stage that runs it and refuses a dead matrix |

The message of 97d2822 says "nine negatives and two ok samples"; the directory holds eight negatives and three ok samples (the plan's nine cases are ok-minimal and eight negatives, and two more ok samples were added as guards against a verifier that flags a legitimate failing run).

## The verify path (src/runner/verify.c)

`duospool-run --verify DIR` prints `VERIFY outcome=NAME evidence=E0-repeatability-only` (a reason line on standard error unless the outcome is pass) and exits with the outcome ordinal. The same function (`dsr_verify_dir`) runs after the manifest of every run has been written; the printed outcome and the exit code of the run are its result, and the manifest keeps the outcome as judged.

| Directory | Result | Exit |
|-----------|--------|------|
| no DIR, or no run.manifest in it | missing_artifact (manifest_absent) | 6 |
| manifest larger than 64 KiB, not the canonical layout, a file name that is not the fixed one, a claims table that is absent or altered, an outcome name outside outcomes.def, no final LF, a stray line | harness_failure (manifest_oversize, manifest_shape_*) | 3 |
| an artifact expected and present in the manifest but absent, short, long, or with another sha256 | missing_artifact (artifact_absent, artifact_short, artifact_long, artifact_digest) | 6 |
| an artifact expected but not present in the manifest | missing_artifact (artifact_not_present) unless the recorded outcome outranks it | 6 |
| a recorded lost count above zero | harness_failure (lost_recorded) | 3 |
| everything holds | the recorded outcome (as_recorded): pass 0, guest_failure 1, timeout 2, harness_failure 3, cancelled 5 | its ordinal |

The reader takes one bounded read, then reads lines of exactly the layout artifact.c prints (tables in a fixed order and keys in a fixed order, quoted strings of printable ASCII without quote or backslash, canonical decimals with
no library number parsing, `bind_` and `model_` lines between seed and until_mclk), and uses no allocation. The file digests use the core's incremental sha256 over a 64 KiB buffer and read at most the recorded size plus one byte.

Throwaway local proof that the run's exit code comes from this path (a copy of main.c that deleted trace.insn just before the verify call, built in a scratch directory, never committed): the run printed `outcome=missing_artifact reason=artifact_absent` and exited 6 while its manifest still said `outcome = "pass"`.

## The awk verifier (scripts/run-check verify)

Reads run.manifest by line against the same layout, takes the file names from its own fixed table, recomputes size and sha256 with the host tool (one call of the sha tool and one of wc per directory) and prints violations,
`OUTCOME NAME` and `STATUS run-check ok`. Codes: RUN_NO_MANIFEST, RUN_MISSING_FILE, RUN_SHORT_FILE (a size that differs, short or long), RUN_DIGEST, RUN_MANIFEST_SHAPE, RUN_PATH, RUN_CLAIMS, RUN_OUTCOME_PRECEDENCE. No interval
expression, gensub, asort or strtonum; sizes, counts and digests are compared as strings. Static mini-roots (text artifacts and a manifest only; their sha256 values were computed with the host tool at authoring time):

| Case | EXPECT or must pass | Printed outcome |
|------|---------------------|-----------------|
| ok-minimal | passes | pass |
| ok-recorded-failure | passes (a recorded guest_failure is a clean directory) | guest_failure |
| ok-not-present | passes (a harness_failure run whose time.txt was never opened) | harness_failure |
| missing-file | RUN_MISSING_FILE | missing_artifact |
| short-file | RUN_SHORT_FILE | missing_artifact |
| digest-mismatch | RUN_DIGEST | missing_artifact |
| no-manifest | RUN_NO_MANIFEST | missing_artifact |
| manifest-shape | RUN_MANIFEST_SHAPE (a leading zero in a decimal) | harness_failure |
| path-in-manifest | RUN_PATH (a file name `../time.txt`) | harness_failure |
| claims-missing | RUN_CLAIMS (the manifest ends before the claims table) | harness_failure |
| precedence | RUN_OUTCOME_PRECEDENCE (a pass that records lost = 3) | harness_failure |

`mutation-run-check-digest` deletes the lines tagged rule-digest and the digest-mismatch control flips; `mutation-run-check-missing` does the same for rule-missing and the missing-file control; both are PASS, and both show the unmutated control met and ok-minimal passing first.

## The agreement matrix (HEADLESS_AGREE): the expected outcome is read from the case

Each row runs the case's authored image, deadline and DSV1 id and check count (all read from build/gate/cases.tsv) through duospool-run with the r1 bindings and the zero power-up policy. The expected outcome is the verdict the case declares: a `verdict=NAME:REASON` item is NAME, a `fail-set` item is guest_failure, and a declaration with neither is pass.

| Row | Case and artifacts expected | Declared by the case | Outcome and exit |
|-----|-----------------------------|----------------------|------------------|
| ds_proto | ds_proto, progress, time, video, psg, pcm | `id=1` | pass, 0 |
| ds_proto_trace | ds_proto, progress, time, trace | `id=1` | pass, 0 |
| ds_proto_badsum | ds_proto_badsum | `verdict=guest_failure:checksum` | guest_failure, 1 |
| ds_proto_predone | ds_proto_predone | `verdict=guest_failure:checksum` | guest_failure, 1 |
| ds_proto_nodone | ds_proto_nodone | `verdict=timeout:deadline` | timeout, 2 |
| ds_proto_wrongid | ds_proto_wrongid | `verdict=harness_failure:differs` | harness_failure, 3 |
| pad_2btn_correct | pad_2btn_correct with its .dsin twin | `id=14;padlog;pad-order=...` | pass, 0 |
| pad_2btn_wrong | pad_2btn_wrong with its .dsin twin | `fail-set=1,4,7,8,9,10,11,12` | guest_failure, 1 |
| pad_2btn_none | pad_2btn_none with no script | `fail-set=1,7,8,9,10,11,12` | guest_failure, 1 |
| psg_tone | psg_tone, progress, time, psg, pcm | `id=27` | pass, 0 |
| spr_limit | spr_limit, progress, time, video | `id=26` | pass, 0 |

The C verifier and the awk verifier print the same outcome name for every row (HEADLESS_VERIFIERS lines, 39 in all: the 11 rows, the six repeat runs, the three cross-check and expect runs, the flag runs and the tampered copies), and the exit code of the C verifier is the ordinal of that name.

## Repeatability (HEADLESS_REPEAT, E0, not correctness)

ds_proto, psg_tone and spr_limit were each run three times: the first run, a second run, and a run with `--chunk-mclk 262144` (2^18) against the default 2^20. For each case all artifact files and run.manifest have equal sha256 across the three directories, and the three runs each give the declared outcome. Equal digests prove the same bytes, not that they are right.

## Cross-checks with the independent writers (HEADLESS_XCHECK)

The three output directories of ds_runner (build/gate/audio, video, traces) are made and emptied by the matrix and removed by it and by the stage. The case ids are read from scripts/conformance-run (ao_id, vo_id and the
--trace-out argument). The host sha256 and size of the runner file equal those of the file the conformance writer wrote for the same case, and every stream except trace.dev is longer than its header.

| Runner artifact | Conformance writer and case | Runner run |
|-----------------|-----------------------------|------------|
| psg.dspe | ds_runner --audio-out audio_tone_sel0 (.dspe) | psg-tone, 12,000,000 bound, --stop-on-verdict |
| pcm.dspa | ds_runner --audio-out audio_tone_sel0 (.dspa) | the same run |
| video.dsvr | ds_runner --video-out video_vce_pal | vce-pal, 4,000,000 bound, --stop-on-verdict |
| trace.insn | ds_runner --trace-out ds_proto (.insn) | the ds_proto_trace row, no stop |
| trace.dev | ds_runner --trace-out ds_proto (.dev, empty: ds_proto touches no logged window) | the same run |

Throwaway mutation seen red (scratch copy, not committed): changing one byte of the PCM header in artifact.c made `CONTROL BROKEN xcheck audio_tone_sel0 pcm.dspa` and the stage red; changing the C verifier to ignore the digest made `CONTROL BROKEN verifiers neg_flip_pcm (C verifier 'pass' exit 0, awk verifier 'missing_artifact')`.

## Time and progress against independent values (HEADLESS_TIMEPROG)

time.txt machine_time and stop equal the RESULT fields of `ds_runner --cases build/gate/cases.tsv --only ID`, and the last progress.tsv row is the done state `a5` with pass equal to the check count of the case and fail and notrun 0.

| Case | machine_time and stop (RESULT and time.txt agree) | Last progress row |
|------|---------------------------------------------------|-------------------|
| ds_proto | 4000020 until | a5, pass 8 of 8 |
| spr_limit | 7500006 until | a5, pass 8 of 8 |
| psg_tone | 12000036 until | a5, pass 10 of 10 |
| pad_2btn_correct | 800028 until | a5, pass 12 of 12 |

## Stop semantics per conformance case (clarifies the 06-03 hand-off)

The 06-03 summary's stop paragraph names "the audio kind (psg_tone)" and "the video kind (spr_limit and the other scenes)" as the cases that stop at the DSV1 done block, and the instruction to this plan read that as the cases
psg_tone and spr_limit. Those are the names of the fixtures (psg-tone and spr-limit). The CASES psg_tone and spr_limit are kind `guest`, and the generic guest kind calls ds_run to its deadline with no stop callback; the audio and
video kind cases that stop at the done block are audio_tone_sel0 and video_vce_pal. The RESULT lines settle it.

| Case (kind) | RESULT line | --stop-on-verdict in the matrix |
|-------------|-------------|---------------------------------|
| ds_proto, ds_proto_badsum, _nodone, _predone, _wrongid (guest) | 4000020, 4000008, 4000044, 4000020, 4000020, all until | no |
| pad_2btn_correct, _glitch, _late, _none, _wrong (guest) | 800028, 800028, 800028, 800004, 800028, all until | no |
| psg_tone (guest) | machine_time=12000036 stop=until | no |
| spr_limit (guest) | machine_time=7500006 stop=until | no |
| audio_tone_sel0 (audio) | machine_time=9747960 stop=callback | yes (the cross-check run and its HEADLESS_FLAG row) |
| video_vce_pal (video) | machine_time=3500052 stop=callback | yes (the cross-check run and its HEADLESS_FLAG row) |

Using --stop-on-verdict for psg_tone or spr_limit would have made time.txt read callback and an earlier time than the RESULT line, so the TIMEPROG rows would have been red. The runner's callback is the same test (state byte A5
with complement 5A), and the two flag rows `stop_on_verdict_audio_tone_sel0` and `stop_on_verdict_video_vce_pal` compare time.txt of those runs with the RESULT fields of the audio and video cases: both equal.

## Flag effects (HEADLESS_FLAG: each compared, not only parsed)

| Row | Effect seen |
|-----|-------------|
| seed_repeat | `--seed 7` under seeded-prng-v1 run twice: every file and the manifest are identical and the identity record [machine] digest lines are equal |
| seed_changes_digest | `--seed 8` gives a different [machine] digest line |
| model_tma_zero | the first model row of model_params.def with two allowed values is tma_zero (bus_latch or a_unchanged); `--model tma_zero=a_unchanged` appears in identity.record with value "a_unchanged" and bound_by "run-request", in the manifest as `model_tma_zero`, and not in the run without the flag |
| byte_order_tg16_vs_pce | `--byte-order tg16` against the pce binding: exit 3, load.profile_mismatch (check_byte_order, boot_order.def: a declaration that differs from the binding), no OUT |
| byte_order_tg16_declared | tg16 declared and bound: exit 3, load.byte_order_unsupported |
| header_copier_vs_refuse | `--header copier_512` against the refuse binding, on a 512-byte prefixed image: exit 3, load.profile_mismatch (check_header) |
| header_copier_declared | copier_512 declared and the binding content_copier_header=declared-512: exit 3, load.header_unsupported |
| header_none_prefixed | the same prefixed image (262,656 bytes) under `--header none`: exit 3, load.size_not_bank_multiple |
| stop_on_verdict_audio_tone_sel0, stop_on_verdict_video_vce_pal | time.txt equals the RESULT fields, stop callback |
| expect_subset | `--expect progress`: the directory holds exactly identity.record, progress.tsv and run.manifest, the other artifacts are expected no, and it verifies as pass |

The expected refusals were read from the core's rules when the rows were written (src/core/boot.c, boot_order.def, refusals.def) and are checked as members of refusals.def on every run.

## Negative controls (HEADLESS_NEG: 26, each gives its named outcome and exit)

After a good run with every artifact expected (all six, trace included), a copy of its directory is tampered with and both verifiers must print the named outcome:

| Control | Outcome and exit |
|---------|------------------|
| delete pcm.dspa | missing_artifact, 6 |
| truncate pcm.dspa to 1000 bytes | missing_artifact, 6 |
| flip one byte of pcm.dspa | missing_artifact, 6 |
| delete run.manifest | missing_artifact, 6 |
| delete trace.insn | missing_artifact, 6 |
| delete identity.record | missing_artifact, 6 |
| truncate run.manifest to half | harness_failure, 3 |
| record a lost count of 1 | harness_failure, 3 |
| a path (`../pcm.dspa`) in the manifest | harness_failure, 3 |

Runs: a non-empty OUT (3, out_not_empty, the file untouched); a bound too small (timeout, 2); an unknown profile (3, load.profile_unknown); a malformed script with a carriage return (3, script.cr); a ROM one byte over the core cap
(3, load.too_large) and one over the runner's read cap (3, rom_too_large); an omitted --verdict (3, usage_missing_verdict); an unknown flag (3, usage_unknown_flag); `--verdict none` (0, judged_by "none" recorded, observe_only, all
artifacts verified); the self-raise hook after two chunks (5, signal, verifies as cancelled); the tiny sink on psg_tone (3, lost_psg, the lost count in the manifest); `--max-bytes 4096` with trace expected (3, budget_estimate, no
OUT) and `--max-bytes 1000` with video on spr_limit (3, a finished manifest with outcome harness_failure and reason budget); `--seed` under the zero policy (3, load.powerup_seed_unexpected); an unknown mapper (3,
load.mapper_unsupported); an unknown model (3, model.unknown_name); a bad chunk size (3, usage_chunk_mclk). Every refused-before-the-run row also checks that no OUT directory was created.

The matrix counts in the final line of build/gate/headless.out: `HEADLESS_COUNTS agree=11 repeat=3 xcheck=5 timeprog=4 flag=11 neg=26 verifiers=39`. The stage turns a matrix below agree 11, neg 20, xcheck 5, timeprog 4, flag 6, or
with no repeat line, or without the lines `HEADLESS_XCHECK ds_proto trace.insn ok` and `HEADLESS_VERIFIERS ds_proto ok`, into a harness error (exit 2): a dead matrix is never a pass.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug in the plan, D-277] The copier-prefixed image does not boot**
- **Found during:** Task 3, reading the core's rules for the flag rows
- **Issue:** the plan's flag row says a copier-prefixed image with `--header copier_512` and the content_copier_header binding set to the copier value "boots and gives pass". The core refuses it in every case: boot.c check_header
  returns load.header_unsupported for a declared copier_512 even when the binding matches (LED-LOAD-0002: a header is never stripped or detected; the conformance case ref_header_copier512 pins that refusal). Making it boot would
  change machine behaviour, which D-277 forbids.
- **Fix:** the flag rows assert the core's actual rules for the prefixed image: load.profile_mismatch against the refuse binding, load.header_unsupported with the declared-512 binding, load.size_not_bank_multiple under `--header none`. The flag is still shown to reach the core and to change the result; nothing was loosened to make a row pass.
- **Files modified:** scripts/run-check
- **Commit:** 9d05ae9
- **For the planner:** 06-07 lists "a copier-header image with the header declared" among the ACCEPTED loader seeds. The core refuses it (load.header_unsupported), so that seed belongs to the refused class there; both accepted and refused outcomes still occur through the other seeds.

**2. [Hand-off clarification] the cases psg_tone and spr_limit do not stop at the DSV1 done block**
- **Found during:** Task 3, reading results.txt and the RESULT lines of `ds_runner --only`
- **Issue:** see the stop table above; the instruction to this plan listed the cases psg_tone and spr_limit as --stop-on-verdict cases, following the fixture names in the 06-03 summary's paragraph.
- **Fix:** --stop-on-verdict is used for the audio and video kind cases only (the cross-check runs), and not for any guest case, which is what makes time.txt equal the RESULT lines.
- **Files modified:** none (the matrix reads the declared stop from the case runs)
- **Commit:** 9d05ae9

### Interpretations and additions (recorded, no stop)

- RUN_OUTCOME_PRECEDENCE is read as "the recorded outcome has a lower precedence than the manifest's own tables imply" (a lost count above zero implies harness_failure; an expected artifact that is not present implies
  missing_artifact). The plan's wording ("the printed outcome must be the higher precedence of the recorded outcome and the artifact check") has no other state that a static mini-root can show; a deleted file under a recorded pass
  is RUN_MISSING_FILE alone.
- A recorded lost count above zero is harness_failure in both verifiers (a manifest cannot hide a lost record, T-06-11); a run that records harness_failure verifies as harness_failure and not as missing_artifact even when an expected artifact was never opened (the higher precedence wins).
- `--root DIR` of `run-check verify` is the same directory as the positional DIR (the mini-root form that run_controls passes); a run-check manifest that is not a regular file is RUN_MANIFEST_SHAPE and, in the C verifier, an unreadable manifest, both harness_failure.
- The pad_2btn_none row runs with no --input at all (the plan's "no script") and takes its expected outcome from the case pad_2btn_none, which declares the explicit empty script and the same fail-set.
- Three more cases than the plan's nine static mini-roots: ok-recorded-failure and ok-not-present guard against a verifier that flags a legitimate failing run; claims-missing and the others are as named.
- The VERIFY line on standard output is exactly the one line of the plan; the reason token goes to standard error unless the outcome is pass.
- The matrix has 26 negative controls (the plan asks for 20), 11 flag rows (6) and 39 verifier rows; the extra tamper controls are delete identity.record, a recorded lost count and a path in the manifest, and the extra run controls are the ROM over the runner's read cap.

## Gates (final tree 9d05ae9, one at a time)

| Gate | Result |
|------|--------|
| Task 1 narrow verify as written (build, a ds_proto run with every artifact and trace, --verify pass, delete trace.insn gives missing_artifact 6, an absent directory 6, the cancel hook 5 and --verify cancelled 5) | PASS |
| full `sh scripts/check --timing` before the Task 1 commit (it edits CMakeLists.txt) | CHECK RESULT PASS, 60 stages, 601 s at load 14 to 40 |
| Task 2 narrow verify as written (the headless stage, nine or more mini-roots, the two selftest mutations, outcome-sync) | PASS |
| full `sh scripts/check --timing` before the Task 2 commit (it edits scripts/check) | CHECK RESULT PASS, 61 stages, 828 s at load 35 to 126 (the host was saturated by other work; conformance 154 s, sanitizers 400 s) |
| Task 3 narrow verify as written (the headless stage with its row counts, mutation-run-check-digest, the conformance stage after the three ds_runner output directories are removed) | PASS |
| `sh scripts/check --timing`, plan end, final tree | CHECK RESULT PASS, 61 stages, stage sum 571 s at load 19 |
| `sh scripts/check --selftest` | SELFTEST RESULT PASS, 215 PASS lines (213 before, plus the two new mutations), 131 s at load 17 |
| `sh scripts/audit-history --range 68160553622248fcfbd89d8a2e8592d14964f17c..HEAD` | audit-history: clean (3 commits, 27 blobs) |
| `LINUX_REPRO_PARTS="gate-gcc gate-clang mawk" sh scripts/linux-repro` | LINUX_REPRO RESULT PASS, 1991 s: gate-gcc PASS (gcc 13.3, strict flags, builds verify.c and ds_headless), gate-clang PASS (clang 18.1.3, same flags), mawk PASS (mawk 1.3.4 with clang 18: gate exit 0, 61 stages PASS in 1257 s, and selftest exit 0) |
| neutrality: `git diff --name-only 6816055..HEAD -- src/core src/text ledger tests/conformance/golden` | empty |
| dash: `dash scripts/run-check agree ...` on a scratch copy of the tree (the matrix as it was before the last ten verifier rows were added, 29 rows), and shellcheck at warning level on run-check | the same counts and no finding (local, not in the gate) |

The Linux run is a local one-off under emulation (linux/amd64 on this machine), not a CI claim. Its mawk part is the first second-awk evidence of the new checker: the whole gate, the headless stage included, and the selftest with
mawk 1.3.4 and clang 18, with sh being dash in that image, so the final tree's matrix also ran under dash. gawk is not in this plan's parts; its first evidence is the gawk part of 06-06.

## Stage cost (for the 06-10 projection; host load is high, so the numbers are noisy)

| Stage | Seconds | Load and note |
|-------|---------|---------------|
| headless, plan-end run | 21 | load 19; the first gate with the matrix; fixture-build 3, the build step 0 (warm), the flatten, the static mini-roots (11 verifier runs) and the matrix |
| headless, Task 2 version (one live run and the mini-roots) | 9 | load 35 to 126 |
| the matrix alone (`run-check agree` on a scratch copy of the tree, warm build) | about 10 | load 20, 39 verifier pairs included |
| headless under mawk and dash in the Linux container | 54 | emulated amd64, not comparable |
| the whole plan-end gate | 571 | 61 stages: conformance 107, sanitizers 214, determinism 73, headless 21, audio-check 15, video-check 14, inventory 14 |

The new stage adds about 21 s to a 550 s gate on this host and none of the existing stages changed in meaning. The 06-10 projection should use the headless figure of the plan-end run, and the sanitizers figure remains the open item to re-measure on a quiet host.

## Requirements

RUN-01 is completed by this plan: a headless run takes content, a profile, an input script and a machine-time bound, writes guest-progress markers, machine time with its stop reason, raw video, raw audio and trace (opt in) as
separate artifacts, and an absent expected artifact is missing_artifact, never a pass; the headless stage is the proof, against independent writers and values, at E0 repeatability. After the plan-end gates passed,
`requirements.mark-complete RUN-01` ticked exactly the checkbox and the traceability row; PKG-01, CI-02, PERF-01 and INTG-01 stay unticked.

`git diff .planning/REQUIREMENTS.md` after the tick, the whole diff (two lines, only RUN-01):

```
-- [ ] **RUN-01**: A headless runner loads content plus a profile and an input script, ...
+- [x] **RUN-01**: A headless runner loads content plus a profile and an input script, ...
-| RUN-01 | Phase 6 | Pending |
+| RUN-01 | Phase 6 | Complete |
```

.planning/state.json stayed untracked and byte-identical to its saved copy (sha256 418f05b2e2fe) after every tooling call.

## Known Stubs

None. Nothing in the verify path or the matrix prints placeholder data. The broken-windows ledger (.planning/WINDOWS.md) is unchanged: no stub, skipped test or unrun verify was left, and the copier row is a corrected assertion rather than a defect.

## Owner items

None. Hand-offs for the later plans: 06-06 can reuse `duospool-run --verify` and the outcome names for `run-cli.sh` (a suppressed artifact gives missing_artifact, exit 6) and adds its HEADLESS_XOPT rows to this stage after the
matrix; 06-07 must move the "copier-header image with the header declared" seed to the refused class (deviation 1); 06-10 records the headless seconds above and the stop table above. The first scheduled CI run and decision 7 are
unchanged hand-offs of the phase.

## Threat Flags

None beyond the plan's threat model. T-06-10 (a hostile manifest) is covered by the bounded read, known keys only, no allocation, the fixed name table, and by the RUN_MANIFEST_SHAPE, RUN_PATH and RUN_CLAIMS static controls and the
half-manifest and path live controls; T-06-11 (a pass without its artifacts, trace and identity included) by the manifest written last, the final outcome from the verify path, the precedence rule, the delete, truncate, flip,
no-manifest, delete-trace and delete-identity controls, a second independent verifier, and the cross-checks against the independent writers. The `--verify` option only reads files by fixed names inside a directory the user names.

## Self-Check: PASSED

Files found: src/runner/verify.c, scripts/run-check, tests/gate/run-check (11 mini-roots, each with its manifest and text artifacts, and an EXPECT for the eight negatives), and this SUMMARY. Commits found as ancestors of HEAD: e14212a, 97d2822, 9d05ae9.

