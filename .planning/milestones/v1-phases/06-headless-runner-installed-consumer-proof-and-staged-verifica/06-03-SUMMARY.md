---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 03
subsystem: headless-runner
tags: [run, duospool-run, headless, chunk-loop, artifacts, manifest, trace, dsv1, byte-budget, signals, test-hooks, outcomes-def-move, d-250, d-251, d-252, d-253, d-254, d-255, d-257, d-277, t-06-08, t-06-09, t-06-12, t-06-13, t-06-14]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-02 (ds_script_parse and its closed error set, which the runner reads a .dsin script with) and plan 06-01 (the provisional public header, whose ABI number macro the runner prints)
  - phase: 05-psg-raw-audio
    provides: the DSPE, DSPA and DSVR stream layouts, the DSV1 block and the raw sinks the runner drains
provides:
  - the user binary duospool-run (target ds_headless, sources src/runner/main.c, artifact.c, dsv1.c, script.c), linked to ds_text and ds_core only
  - the artifact directory of D-253 (progress.tsv, time.txt, video.dsvr, psg.dspe, pcm.dspa, trace.insn, trace.dev, identity.record, run.manifest written last)
  - src/runner/outcomes.def, the single outcome source moved out of tests/conformance, with outcome-sync, conformance-ingest, scripts/check and the seven mini-roots following
  - the exit codes as outcome ordinals, the byte budget, the cancelled run and three unsupported test hooks
affects: [06-04, 06-05, 06-06, 06-08, 06-10]

requirements-completed: []
requirements-advanced: [RUN-01]

actuals:
  tokens: 19000
  tasks: 2
  commits: 2
plan_head_before: 51ae56b03dc651eb8dcd8f563a0f245b0814edc0
plan_head_after: a64ba2b70402a336ce3ab696a6b9f706b2f95711

tech-stack:
  added: []
  patterns:
    - "A manifest written last is the completeness marker: every artifact has a table with expected, present, bytes, records, lost and sha256, and a run that is killed leaves no manifest, which reads as incomplete and never as pass"
    - "Everything that can be found before the run is found before OUT is touched: usage, ROM and script reads, boot, model, input schedule and the budget estimate, so a refusal leaves nothing on disk and exit 3"
    - "A chunked run drains chunk-sized sinks into hashed files after every ds_run call and never truncates: lost above zero stops the run as harness_failure naming the artifact"
    - "A cancel flag set by signal() is checked only between chunks, and the test hook raises the signal itself after N chunks, so the cancelled control is deterministic and never a race"

key-files:
  created:
    - src/runner/main.c
    - src/runner/artifact.c
    - src/runner/dsv1.c
    - src/runner/duospool_run.h
  modified:
    - CMakeLists.txt, scripts/check, scripts/conformance-ingest, scripts/outcome-sync
  moved:
    - tests/conformance/outcomes.def to src/runner/outcomes.def, and the seven mini-root copies under tests/gate/outcome-sync and tests/gate/outcome-names

key-decisions:
  - "06-03: every failure that can be found before the run starts happens before OUT is created, so a boot refusal, a refused model, a malformed script or an over-budget estimate leaves no directory; a failure after OUT exists (a lost record, the counted budget, a write error) still ends with a finished manifest of outcome harness_failure"
  - "06-03: the stop token of the manifest and of time.txt is one of until, callback, cancelled or aborted (aborted: a harness failure ended the run early); the reason is a token without spaces, for example dsv1_done_all_pass, lost_psg, budget, signal or a core refusal name"
  - "06-03: the DSPA stream header takes first and sample_mclk from the sink header of the first call, so the runner repeats no knowledge of the first frame; the cancel flag is checked after a chunk, never before the first, so a run always holds one chunk"
  - "06-03: --expect is optional (D-251: the default is every artifact but trace) and --verdict is required; --stop-on-verdict is a stop on the DSV1 done state and is allowed with --verdict none"

duration: about 45 minutes wall on a shared host at load 10 to 20
completed: 2026-11-15
---

# Phase 6 Plan 03: The headless runner core duospool-run Summary

**One user binary that takes a ROM, a profile, an optional .dsin script and an absolute machine-time bound, runs the core in 2^20-clock chunks, and writes progress rows, machine time with stop reason and overshoot, raw video, the PSG log, raw audio, the opt-in instruction and device trace and an identity record as separate hashed files with a canonical manifest written last;
exit codes are the outcome ordinals of the moved outcomes.def, the byte budget refuses before and stops during a run, and SIGINT and SIGTERM give a valid cancelled manifest. Every verdict line carries evidence=E0-repeatability-only: this is repeatability evidence and no claim about accuracy or hardware.**

## Performance

- 2 tasks, 2 commits in 51ae56b..a64ba2b (17 files, 1751 insertions, 26 deletions; the seven mini-root files are renames). `src/core`, `src/text`, `ledger` and `tests/conformance/golden` are untouched (D-277): no DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION, ds_text format or golden change.
- The stop rule did not fire: both tasks are committed, `ds_proto` passes through the runner with every artifact written, and each flag effect of Task 2 is verified. No sign of context pressure or repetition appeared, so the named split (06-11 taking Task 2) was not used. The runner is not the PKG-01 consumer and says so in its --version text.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | d88cad5 | outcomes.def moved with every reference; ds_headless target; CLI, boot, chunk loop at 2^20, artifact writers including trace, DSV1 judge, manifest |
| 2 | a64ba2b | --max-bytes with the estimate and the counted budget, SIGINT and SIGTERM, the three unsupported test hooks (--chunk-mclk, --test-raise-after-chunks, --test-sink-records) |

Method note: the whole of main.c was written first; the Task 1 commit holds it with the Task 2 features cut out (a mechanical strip of a saved copy), Task 1's narrow verify and the full gate ran on that reduced tree, and the full file was restored for Task 2, whose narrow verify and the plan-end gates ran on the final tree. No check, control or literal was weakened.

## The exit-code map (ordinals of src/runner/outcomes.def)

| Exit | Outcome | When |
|------|---------|------|
| 0 | pass | a done DSV1 block of all passing checks (verdict dsv1), or an observe-only run (verdict none) that finished |
| 1 | guest_failure | an invalid state, trailer, sum, result byte or summary, an error flag, a failing or not-run check |
| 2 | timeout | the bound was reached with no DSV1 block, or a block that was not done and had no fault |
| 3 | harness_failure | every usage error (no file created), an unreadable or oversize ROM, a script or boot or model refusal, a budget estimate over the limit, an OUT that is not new or empty, a lost record, the counted budget, a write error, a block whose id or check count differs from the request |
| 4 | skip | never produced: the runner has no skip flag |
| 5 | cancelled | SIGINT or SIGTERM seen between chunks, finished manifest |
| 6 | missing_artifact | not produced by this plan; the verify path of 06-04 produces it |

Outcome precedence inside the runner is the D-255 order (harness_failure, cancelled, missing_artifact, guest_failure, timeout, pass); the final outcome comes straight from the judge in this plan, and 06-04 moves it onto the verify path.

## The artifacts and the manifest layout (the contract 06-04 reads)

Fixed names in OUT, created with fopen mode wbx after OUT was proved new (mkdir) or an empty directory (lstat, never a link or a file): progress.tsv, time.txt, video.dsvr, psg.dspe, pcm.dspa, trace.insn, trace.dev, identity.record, run.manifest. Streams are written chunk by chunk; time.txt and identity.record after the last chunk; the manifest last.

- progress.tsv: a header line `machine_time state progress pass fail notrun` (tab separated), then a row at every grid point 2^20 whose call target is below the bound, and one closing row. State is `absent` (no DSV1 magic) or two lowercase hex digits; the rest are decimal, zero when absent. The grid is in the manifest as progress_grid_mclk, so no chunk size changes the file.
- time.txt: `[time]` with until_mclk, machine_time, stop, overshoot (max(0, machine_time - until), computed by the runner), steps (summed by the runner).
- video.dsvr: 19-byte header (duospool-video, NUL, u32 1) then the records; psg.dspe: 17-byte header then 24-byte records; pcm.dspa: 33-byte header (first frame and sample_mclk taken from the first call's sink header) then 8-byte frames; trace.insn and trace.dev: 24-byte records, no header.
- identity.record: ds_text_record of the final machine with the model-binding bits of the request and no run result; it holds the build id, so the cross-build comparison of 06-06 drops it. A --model value prints with bound_by = "run-request".
- run.manifest: tables manifest (format, tool, abi_version, progress_grid_mclk), request (profile, rev, mapper, byte_order, header, has_seed, seed, one bind_FIELD per binding in field order, one model_NAME per model, until_mclk, verdict, stop_on_verdict, expect in fixed order, max_bytes), inputs
  (content_sha256, content_len, input_sha256 or "none", input_events), then artifact_progress, artifact_time, artifact_video, artifact_psg, artifact_pcm, artifact_trace_insn, artifact_trace_dev and artifact_identity (file, expected yes or no, present yes or no, bytes, records, lost, sha256 or
  "none"), outcome (outcome, reason, stop, judged_by dsv1 or none) and claims (tier "E0 repeatability only", statement "no accuracy or hardware claim"). Strings are printable ASCII without quote or backslash, integers decimal, LF only, tables separated by one blank line. The chunk size, a path, a
  pid, a time and the build id appear nowhere in it.

## The byte budget (T-06-14)

`--max-bytes` defaults to 256 MiB and is at most 2^40. Estimate before the first chunk, over the expected artifacts only: pcm (until / 192 + 1) * 8 + 33; psg (until / 6 + 1) * 24 + 17; trace 2 * (until / 6 + 1) * 24; video, progress, time and identity are not estimated. An estimate above the limit
is harness_failure, exit 3, before OUT exists (seen: `--max-bytes 4096` with trace on a 4,000,000 clock bound). During the run the bytes written by every artifact, video included, are summed after each chunk; an overrun ends the run with harness_failure, reason `budget`, a finished manifest and the
files as written so far (seen: `--max-bytes 1000` with video on spr_limit).

## The flag-effect table (each seen, not only parsed)

| Flag | Effect seen | Result |
|------|-------------|--------|
| --seed N under powerup_policy zero | refused by the core (load.powerup_seed_unexpected) | exit 3, no OUT |
| --seed 7 under seeded-prng-v1 | runs; seed 7 twice gives the same identity [machine] digest, seed 8 a different one | exit 0 |
| --mapper omitted, --mapper nosuchmapper | core refusals load.mapper_undeclared and load.mapper_unsupported on the final line | exit 3, no OUT |
| --model no_such_model=1, --model irq_i_sample=bogus | model.unknown_name, model.value_not_allowed | exit 3 |
| --model irq_i_sample=post | identity.record prints value "post" with bound_by "run-request"; the manifest records model_irq_i_sample | exit 0 |
| --max-bytes 4096 with trace expected | budget_estimate before OUT | exit 3, no OUT |
| --test-raise-after-chunks 2 | SIGTERM raised after the second chunk, outcome "cancelled" in the manifest | exit 5 |
| a real SIGTERM and a real SIGINT during a 2^40 clock run | cancelled, finished manifest, progress rows up to the signal | exit 5 |
| --chunk-mclk 3 | usage_chunk_mclk, a value must divide 2^20 | exit 3, no OUT |
| --chunk-mclk 262144 against the default | all nine files of ds_proto, psg_tone and spr_limit (manifest included) have equal sha256 | exit 0 |
| --test-sink-records 1 on psg_tone with psg expected | lost 144 on psg, harness_failure, reason lost_psg, finished manifest | exit 3 |
| an OUT that holds a file, an unknown flag, an omitted --verdict | out_not_empty, usage_unknown_flag, usage_missing_verdict; nothing created or touched | exit 3 |
| --byte-order and --header | passed to the request; the tg16 and copier_512 forms against their bindings are exercised by the 06-04 matrix | not exercised here |

## The stop semantics per conformance case (for 06-04)

The generic `guest` kind of the conformance runner (ds_proto and its four variants, pad_2btn) calls ds_run to its `until` with no stop callback: RESULT stop=until. The audio kind (psg_tone), the video kind (spr_limit and the other scenes), and the bus, cpu and vdc kinds set rq.stop = dsv1_done as a
speed aid: RESULT stop=callback. The agreement and cross-check runs of 06-04 must pass --stop-on-verdict for the second group and leave it off for the first, so that machine_time and stop equal the conformance values. The runner's callback is the same test (state byte A5 with complement 5A).

## Deviations from Plan

### Auto-fixed Issues

None. No test, check, control, literal or stop rule was weakened.

### Interpretations and additions (recorded, no stop)

- `--test-sink-records N` is the one addition the plan names as a deviation: it caps the PSG, instruction and device sink capacities at N records (1 to DS_SINK_MAX_RECORDS) so that the lost-count control is a real one. It ships in the installed binary, labelled unsupported in 0.x in the usage text and the head comment of main.c and documented nowhere else.
- `--expect` is optional with the D-251 default (all but trace), although the plan's flag line lists it; `--verdict` is required and an omitted one is usage_missing_verdict.
- A usage error also prints a verdict line on standard output (`outcome=harness_failure reason=usage_... stop=none evidence=E0-repeatability-only`) beside the usage text on standard error, so every printed verdict carries the E0 label; no manifest and no file is created.
- The plan puts the stop line in the manifest; it is the key `stop` of the `[outcome]` table. A value that is not one of the D-255 keys is therefore present there, between reason and judged_by.
- A cancelled or aborted run still writes a closing progress row, time.txt and identity.record where they were expected, so the manifest lists what exists; a run whose artifact could not be opened ends as harness_failure with a manifest.
- A bound of 0 is accepted (one run call with zero steps); a repeated --expect name is a usage error; a flag value that starts with `--` counts as a missing value.
- The model-binding bits and the profile id are cut from `NAME=VALUE` and `ID:REV` into private buffers of the option block, so the core always sees NUL-terminated strings.

## Gates (final tree a64ba2b, one at a time, host load 10 to 20, so the seconds are noisy)

| Gate | Result |
|------|--------|
| Task 1 narrow verify as written (outcome-sync, outcome-controls, fixture-build, build, the --version grep, the ds_proto run with six artifacts and the four manifest greps) | PASS |
| full sh scripts/check --timing before the Task 1 commit (it edits CMakeLists.txt and scripts/check), on the reduced Task 1 tree | CHECK RESULT PASS, 60 stages, stage sum 574 s |
| Task 2 narrow verify as written (nine runs: pass with trace, over-budget refusal, seed under zero, seeded run, unknown and omitted mapper, unknown model, cancelled, bad chunk size) | PASS |
| sh scripts/check --timing, plan end | CHECK RESULT PASS, 60 stages, stage sum 551 s |
| sh scripts/check --selftest | SELFTEST RESULT PASS, 213 PASS lines, 110 s |
| sh scripts/audit-history --range 51ae56b03dc651eb8dcd8f563a0f245b0814edc0..HEAD | audit-history: clean (2 commits, 10 blobs) |
| LINUX_REPRO_PARTS="gate-gcc gate-clang" sh scripts/linux-repro | LINUX_REPRO RESULT PASS, 82 s: gate-gcc (gcc 13.3 with -std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror) and gate-clang (clang 18.1.3) both build ds_headless; local one-off, emulated, not a CI claim |
| neutrality: git diff --name-only 51ae56b..HEAD -- src/core src/text ledger tests/conformance/golden | empty |
| the public archive: nm of build/gate/libduospool.a for ds_script and dsr_ symbols | none; script.c is in the duospool-run target only |

The mawk part of the Linux script was not run: this plan adds no awk and changes only path strings inside the three scripts; the first mawk evidence of a new awk checker is 06-04's, as its plan names it.

## Stage cost (for the 06-10 projection; no stage was added)

No new stage: the outcome stages are unchanged in meaning (outcome-sync and outcome-controls read 0 s, build read 0 s because the incremental build was warm). Stage seconds of the plan-end run at load 13 to 20: conformance 103, sanitizers 238, determinism 85, inventory 9, video-check 9, audio-check
12, public-api 5, public-api-negatives 6, core-boundary 2, core-boundary-negatives 4, licences 4, rights-tree 3, fixture-build 3. The first full run read conformance 106, sanitizers 245, determinism 95. The new target adds four translation units to every preset build (about a second or two on this
host, not separately timed). The sanitizers figure of 06-01 and 06-02 remains the open item for 06-10 to re-measure on a quiet host.

## Requirements

git diff .planning/REQUIREMENTS.md after the roadmap and state updates: empty (0 lines). This plan advances RUN-01 (a headless run writes every named observation as a separate artifact, the trace included) and completes nothing: requirements-completed is empty, requirements mark-complete was not
run, and RUN-01 is completed by 06-04. .planning/state.json stayed untracked and byte-identical to its saved copy (sha256 418f05b2e2fe) after every tooling call.

## Known Stubs

None. Nothing in the runner prints placeholder data; the only constant that stands in for a measurement is the PCM header fallback (first 0, sample_mclk 192) for a run that was refused before its first call, which a normal run never reaches.

## Owner items

None. Hand-offs for 06-04: the exact manifest and artifact layout above; the stop table above; `--verify` and the awk verifier do not exist yet and the final outcome is the judge's until 06-04 moves it onto the verify path; the 06-04 negative matrix can use the controls already seen here (cancel
hook, tiny sink, both budget forms, seed under zero, unknown mapper and model, bad chunk size) and adds the byte-order, header, over-cap ROM and malformed-script rows.

## Threat Flags

None beyond the plan's threat model. T-06-08 (hostile ROM or script bytes) is covered by the pre-checked reads (the core ROM cap plus 513 bytes, 64 KiB plus one for the script), one bounded buffer each, and the total parser; T-06-09 by OUT new or empty, lstat so a link is refused, fixed names, mode
wbx; T-06-12 by the flag-only handler and the deterministic self-raise; T-06-13 by a manifest writer that has no path, pid, time or build id source; T-06-14 by chunk-sized sinks, the estimate and the counted budget with both controls seen, and lost above zero as harness_failure. The rights note of
D-257 stands: artifacts derived from content inherit its rights, and public CI runs authored fixtures only.

## Self-Check: PASSED

Files found: src/runner/main.c, src/runner/artifact.c, src/runner/dsv1.c, src/runner/duospool_run.h, src/runner/outcomes.def (tests/conformance/outcomes.def absent), and the seven mini-root copies at their new paths. Commits found as ancestors of HEAD: d88cad5, a64ba2b.
