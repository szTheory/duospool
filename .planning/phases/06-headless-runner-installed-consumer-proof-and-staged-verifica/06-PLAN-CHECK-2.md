# Phase 6 plan check 2 (gsd-plan-checker, round 2)

Phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica. Plans checked: 06-01 to 06-10 and 06-VALIDATION.md at 871ac56 (revision of plan check 1; orchestrator errata D-279 and D-280 in 06-CONTEXT). Checked against 06-CONTEXT (D-236..D-280), the ROADMAP Phase 6 section (goal, criteria 1-5),
REQUIREMENTS RUN-01, PKG-01, CI-02, PERF-01 and INTG-01, AGENTS.md, CLAUDE.md, and the repository at HEAD (read-only: scripts/check, scripts/linux-repro, scripts/core-boundary-check and core-boundary.allow, scripts/licence-check, scripts/lib/workflow-rules.awk and workflow-check, CMakeLists.txt, CMakePresets.json,
src/core/io.c and input_refusals.def, ds_obs.h, ds_core.h, refusals.def, the conformance runner and cases, docs/ci-timings.md, STATE.md).

Result: ISSUES FOUND, verdict REVISE. 1 blocker, 6 warnings, 11 info.
The revision resolves round 1's blocker and 13 of its 16 warnings in the plan text; the other three (nm layer on Linux, the 540 s rule, the scope of 06-01 and 06-07) are resolved in design but leave residuals, listed below. The split of 06-03 into 06-03 and 06-04, the trace row, the PCM first field, the flag-effect rows,
the time and progress comparisons, the canned-nm format word, the CR reachability, the twin drift controls and the CONSUMER_NEG reason echo are all present and checkable. The plan set is otherwise ready.
One property blocks execution as written:
- The D-279 (b) prediction of the script harness (06-07 Task 1 and Task 3) is false for two events at the same time on port 1: the core refuses them (`order`), the harness would require acceptance. The first staged fuzz-script run would report a false crash, and nothing in the plans runs the script harness under the engine before that. The wording came from
    D-279 itself, so the fix needs an orchestrator erratum. Round 1's warning 7 used the same incomplete wording ("non-decreasing time"); this round corrects it from src/core/io.c.

## Mechanical checks run

- verify.plan-structure: all ten plans exit 0, valid true, errors [], warnings []. 25 tasks (3,2,2,3,2,2,3,3,2,3); every task has files, action, verify and done. baseline_findings [] in all ten (the notations sit in <verification>, outside the judged zone). must_haves parse through frontmatter.get.
- files_modified equals the union of the task <files> in all ten (script). Entry counts: 01 18, 02 22, 03 12, 04 7, 05 15, 06 9, 07 17, 08 12, 09 12, 10 8 (several entries are directories or tiny data files).
- depends_on: 01 [], 02 [01], 03 [02], 04 [03], 05 [01,04], 06 [05], 07 [01,02], 08 [04,05], 09 [07,08], 10 [01..09]. Acyclic, no forward reference, waves 1..10, one plan per wave because every plan edits scripts/check. Waves 7 and 8 sit above max(depends_on)+1 by design; the order-only edges (07 after 06, 08 after 07) are in preconditions, not depends_on
    (round 1 info 6, unchanged).
- Same-wave coupling does not arise (one plan per wave). scripts/check, CMakeLists.txt, CMakePresets.json, scripts/linux-repro, scripts/licence-check, README.md, scripts/run-check, scripts/pkg-install and scripts/fuzz are each edited by more than one plan, always in different waves and always listed in the editing plan's files_modified.
  The stage count prose is touched only by 06-10 (D-275). No intermediate commit registers a stage whose inputs arrive in a later task (06-01 registers public-api-negatives in Task 1 and public-api in Task 2; 06-04 headless in Task 2 and its matrix in Task 3; 06-06 consumer-proof in Task 1 and consumer-negatives in Task 2).
- The 25 <automated> blocks were extracted and run through sh -n, bash -n and dash -n: all clean. Every line except the last of each block ends in &&; the only loop (06-02 Task 2, the seven twin cases) is on one line and ends in done &&; no line is 400 characters or more. A stub of the rundb and rund function chain with the exit-status test idiom passes
    under sh, bash and dash.
- Stage and selftest names: every --stage in a verify exists at HEAD (preflight, docs-claims, docs-claims-negatives, workflow, workflow-negatives, licences, licence-negatives, provenance, provenance-negatives, decision-records, decision-negatives, rights-tree, input-check, inventory, outcome-sync, outcome-controls, fixture-build,
  conformance, sanitizers, core-boundary, core-boundary-negatives, ci-timings-controls, build) or is registered by the same or an earlier task. Every --selftest name used is added by the task that uses it or an earlier one (mutation-public-api-pin in 06-01 T1, -nm in T2, run-check-digest and -missing in 06-04 T2, pkg-* in 06-06 T2, fuzz-check-* and
    workflow-staged, bench-lint-rates, docs-lfm-pin).
  scripts/check accepts --selftest NAME, --stage NAME and --timing as the plans use them. Registration anchors exist: 58 run_stage lines at HEAD (3828-3885), named-controls is the last, fuzz-replay goes right after sanitizers, public-api after core-boundary-negatives. 58 + 7 = 65 matches 06-10.
- Flags and tools a verify uses exist: ds_runner --only, --cases, --audio-out, --video-out, --trace-out (runner.c, audiokinds.c, videokinds.c; --trace-out runs the case to its deadline, which matches ds_proto's until_mclk 4000000 and a runner run without --stop-on-verdict); conformance-run run --preset; core-boundary.allow format; the outcomes.def references
    (runner.c two includes, outcome-sync, conformance-ingest, six lines of scripts/check, seven mini-root copies).
- Repository facts the plans cite, checked and true: the PCM header carries first at +16 (ds_obs.h), first = ceil(T0 / 192); DSPE and DSPA stream headers 17 and 33 bytes; DS_VID_MAX_DOTS 682; DS_ROM_CAP 1048576; DS_REFUSAL_SLOTS 32 so codes 1..31 cover the load names; model_params.def has four rows with two allowed values; the zero power-up policy refuses a
    seed
  (powerup_seed_unexpected) and mapper_undeclared exists; ds_instance_size, ds_instance_align, ds_field_name, ds_sha256 incremental calls exist; cases ds_proto, ds_proto_badsum, nodone, predone, wrongid, pad_2btn_*, psg_tone, spr_limit, video_spr_limit, audio_tone_golden (fixture psg-tone, until 12,000,000) exist; the toy psg-atten-max exists; the checkout
    pin
  3d3c42e5aac5ba805825da76410c181273ba90b1 is gate.yml's; schedule and workflow_dispatch are not forbidden triggers (only pull_request_target and workflow_run), and needgate=1 applies to gate.yml only, so staged.yml meets the existing rules; ADR 0009 is the next free number; the figures 474, 478, 483, 76, 81, 186 and 221 in 06-10 are in docs/ci-timings.md.
- linux-repro facts: the default parts list is six (default-awk mawk gawk gate-gcc gate-clang core-boundary-gcc); the in-container apt line already holds pkg-config, perl, clang, libclang-rt-18-dev, llvm-18, cmake, ninja-build, binutils, mawk and cc65; gawk is installed lazily, so a part run without gawk (core-boundary-gcc, release-gcc, fuzz-liveness) runs
    the stock mawk; preset_part fits release-gcc
  (it reads build/release/CMakeCache.txt); the PASS counter regex [a-z-]* accepts release-gcc and fuzz-liveness; 06-09 names the dispatch, validation loop, usage text and head comment edits for fuzz-liveness.
- Stale-number scan: every "06-NN" citation in the ten plans, VALIDATION and the ROADMAP Phase 6 section was read against the D-280 numbering; none is stale. Stop-rule splits are 06-11 then 06-12 everywhere; 06-10 is the LibFuturo plan in every citation; the threat-id ranges listed in 06-01 match each plan's own register (T-06-01 to T-06-38); the ROADMAP
    says twelve controls for 06-06 and 20 for 06-04, as the plans do.
- Line length and text: the ten plans, 06-CONTEXT and 06-VALIDATION have 0 non-ASCII bytes and 0 lines of 400 or more characters (longest 399, in 06-VALIDATION). The only scratch-path matches (06-08 Task 2, 06-10 Task 3) are the patterns of greps that forbid such paths.
- Scope-reduction scan (v1, simplified, static for now, stub, placeholder, hardcoded, minimal, for now, would take and the like): no hit that reduces a locked decision.
- estimate-check --calibrated (budget 100,000, confidence low, sample_count 0): 06-01 110k (1.1x, over), 06-02 70k, 06-03 85k, 06-04 95k, 06-05 80k, 06-06 100k (1.0x), 06-07 110k (1.1x, over), 06-08 100k (1.0x), 06-09 90k, 06-10 100k (1.0x).
- Executed here (narrow, read-only): the D-279 prediction against src/core/io.c (the order clause); nm -P -u on the existing gate-built build/gate/libds_core.a; a clang cross-compile of a PIC object to ELF (clang --target x86_64-unknown-linux-gnu) inspected with llvm-objdump -h and llvm-nm; Apple clang with default flags on a function with a local array; the
    06-10 Task 3 awk against degenerate documents.
- Not run (by instruction): the full gate, Docker, linux-repro, any build of the new targets. No Linux host and no gcc 13 here: the two Linux statements marked "inference" below are not measured.
- .planning/state.json was hashed before and after the tool calls: unchanged.

## Round 1 resolution (every blocker and warning, against the plan text)

| R1 item | Resolved by | Status |
|---------|-------------|--------|
| Blocker 1, trace artifact | 06-04 T3: ds_proto row with --expect progress,time,trace (11 agreement rows); HEADLESS_XCHECK of the five streams against ds_runner --audio-out, --video-out and --trace-out (floor 5, the verify pins trace.insn); a delete-trace.insn negative (6); build/gate/traces removed and absent; 06-03 T1 writes both trace files | resolved |
| W1, flags and --max-bytes | 06-03 T2 verify: --max-bytes 4096 exits 3 with no OUT, seed under zero refused, seeded run, unknown and omitted mapper, unknown model, cancel hook, bad chunk size; 06-04 T3: mid-run budget control, seed repeat and a different digest for seed 8, model in identity.record with bound_by, tg16 and copier_512 refusals, a copier image that boots | resolved |
| W2, progress.tsv and time.txt | 06-04 T3 HEADLESS_TIMEPROG (4): time.txt machine_time and stop against the RESULT line of ds_runner --only, last progress row done with pass equal to the check count | resolved |
| W3, nm layer on a PIC archive | 06-01 T2: section-based writability (nm -m on Darwin, objdump -h per member on Linux, .data.rel.ro* not writable), recorded in the checker head comment; public-api added to the core-boundary-gcc part of 06-01's own Linux run | resolved in design; residuals are warnings 1 and 2 |
| W4, canned nm text per host | 06-01 T2: a format word file in each mini-root overrides uname, per-format canned files, a darwin and a linux variant of each of five archive negatives, two real tiny-archive controls with the host cc and ar | resolved |
| W5, abi_mismatch grep | 06-06 T2 prints `CONSUMER_NEG NAME ok exit=N reason=TEXT`; the verify greps the exact abi-mismatch line | resolved |
| W6, PCM first | 06-01 T1 puts first in the sink descriptor before the pin, T3 case run_pcm_first_index, 06-06 reads it | resolved |
| W7, D-266 reading | orchestrator ruling D-279 recorded; 06-07 carries (a) and (b) | process resolved; the (b) prediction is wrong (blocker 1) |
| W8, 540 s rule | PROJECTION_CI_S and CUT_PROJECTION_CI_S lines and a failing verify; test-clock controls capped (one workload, 50,000 clocks, expected stage cost about 8 s stated); the two CI-only build steps counted and B0 measured in 06-01; cut candidates named | resolved with a residual (warning 3) |
| W9, first gcc -O2 and mawk runs | 06-05 adds the release-gcc part and runs it in that plan; mawk runs in 06-04, 06-06, 06-07, 06-08, 06-09; 06-01's public-api runs under the stock mawk in core-boundary-gcc | resolved |
| W10, header shape and prose | 06-01 T1 codes API_NO_EXTERN_C, API_CALLBACK, API_NO_PROVISIONAL, API_NO_THREAD_STATEMENT with four mini-roots | resolved |
| W11, scope | 06-03 split into 06-03 and 06-04 (D-280, 85k and 95k); 06-01 and 06-07 stay at 110k | partly resolved (warning 5) |
| W12, STATE.md | standing rule added, Total Plans in Phase set to 10 | partly resolved (warning 6) |
| W13, INTG-01 tick | 06-10: the executor records five_with_reproducer and the caveat, never ticks, reverts an early tick; the verify asserts the checkbox is unticked | resolved |
| W14, CR reachability | 06-02 T1: non_ascii excludes CR, precedence rows (CRLF gives cr, CR plus a high byte gives non_ascii), must_haves updated | resolved |
| W15, twin drift | 06-02 T2: script_twin_drift_move and script_twin_drift_drop must pass only when the comparator reports a difference | resolved |
| W16, shared install and build | 06-10 T2 verify: one pkg-install call site, a ds_bench-only build line, 65 stages, no skip helper | resolved in intent; the count cannot pass as written (warning 4) |

Round 1 info items folded in: 3 (raw bytes unless the name ends in .hex), 4 (identity.record is a manifest table and dropped from the cross-build comparison), 8 (CI-02 caveat in 06-09's SUMMARY), 9 (separate option sets for the trap plant), 10 (--test-sink-records recorded as a deviation), 11 (a re-pin at ABI 1 is a recorded deviation), 14 (revert step in
  every SUMMARY).

## Decision coverage (D-236..D-280)

| Decision(s) | Carried by | Verify strength |
|-------------|------------|-----------------|
| D-236 | 06-05 T2 | strong: preflight and docs-check DOCS_TOOL_MISSING, decision-records, README row grep, byte copy of gate.yml |
| D-237 | 06-10 T1 | strong: no verified row (awk), LFM_VERIFIED_NO_REF negative |
| D-238 | 06-05 T2, 06-07 T2 | strong for include, api, consumer, packaging and the fuzz data (info 6) |
| D-239, D-240, D-241 | 06-01 T1-T3 | strong: guard, callback, provisional and thread words, tokens, includes, nine-function count, archive nm equals the manifest |
| D-242, D-243, D-244 | 06-01 T2, T3 | strong: 27 APITEST cases pinned in tests/api/CASES, static size asserts, refusal round trip, no write on refusal |
| D-245 | 06-01 T1, T2 | the thread statement is a word check; no writable global is the nm layer (warnings 1, 2) |
| D-246, D-247 | 06-01 T1, T2 | strong in the static layers; the archive layer has warnings 1 and 2 |
| D-248 | 06-01 T2 | strong; ds_text absence from the archive is not asserted (info 8) |
| D-249 | 06-01 T1 (API_NO_PROVISIONAL), 06-06 | strong |
| D-250, D-251, D-252 | 06-03 T1, T2; 06-04 T1 | strong: flags with effects, exit ordinals, outcome-sync, deterministic self-raise |
| D-253, D-254, D-255 | 06-03, 06-04 | strong: trace, chunk equivalence at two sizes, lost, budgets, missing-artifact, time and progress compared |
| D-256, D-257 | 06-02; 06-03; 06-04 | strong: 13 codes, boundaries, five twins plus drift controls, ROM and script caps |
| D-258 | 06-05 T1 | strong: allow-list, relocation, leak scan and planted controls |
| D-259, D-260, D-261 | 06-06 T1, T2 | strong: pass line twice, evidence equal to the runner, sources absent, relocation, 12 controls, 4 selftest mutations |
| D-262, D-263, D-264 | 06-10 T1, T3 | strong: 11 rows, pins and arithmetic recomputed, 10 negatives; D-264 applied by the verifier |
| D-265 | 06-07 T1 | strong |
| D-266 | 06-07 T1-T3 | loader strong; the script harness has blocker 1 |
| D-267, D-268, D-269 | 06-07 T2, T3; 06-09 T1 | strong: ASan and UBSan replay, 12 corpus negatives, 3 plants in the fast gate and in the container; the apt fallback for the runtime package is not built (info 9) |
| D-270 | 06-09 T2 | strong: WF_STAGED with 4 negatives and a selftest, byte copy, pin count, no needs |
| D-271, D-272, D-273, D-274 | 06-08 T1-T3 | strong: 12 BENCH_CTL controls, toy mutant, Debug refusal, golden record, lint negatives |
| D-275 | 06-01 T1 (B0), all plans, 06-10 T3 | the seven stages and nothing else; the 540 s check has warning 3 |
| D-276 | every plan | strong in design: a mutation selftest per awk checker and a mawk run per checker before the last plan |
| D-277 | neutrality diffs in 06-01, 06-03, 06-04, 06-07, 06-08 and 06-09 verification sections | strong (info 5 notes one contingency in 06-01 T2) |
| D-278 | 06-06 T1 helper, 06-10 T2 | no skip helper, no skip line; the sharing check has warning 4 |
| D-279 | 06-07 T1, T3 | (a) strong; (b) blocker 1 |
| D-280 | numbering in all plans, ROADMAP, VALIDATION | clean (stale scan above) |

## Criteria and requirements trace

| Criterion | Requirement | Plans | Completes | Status |
|-----------|-------------|-------|-----------|--------|
| 1 | RUN-01 | 06-02, 06-03, 06-04 | 06-04 | covered, trace included |
| 2 | PKG-01 | 06-01, 06-05, 06-06 | 06-06 | covered; warnings 1, 2 sit in the 06-01 layer |
| 3 | CI-02 | 06-01, 06-02, 06-07, 06-09 | 06-09 | covered; blocker 1 sits in the 06-07 script harness |
| 4 | PERF-01 | 06-08 | 06-08 | covered |
| 5 | INTG-01 | 06-10 | the verifier, by D-264 | covered |

Tick rules: every id of the five appears in some plan's requirements field. RUN-01 completes at 06-04 (06-03 carries requirements_advanced); PKG-01 at 06-06; PERF-01 at 06-08; CI-02 at 06-09; INTG-01 is advanced by 06-10 and never ticked by an executor (the verify asserts the box is empty; an early tick from the plan-complete step is reverted). Plans that
  advance without completing (01, 02, 03, 05, 07, 10) carry requirements_advanced
and the revert step; plans that complete keep exactly their id. No plan edits ROADMAP.md or STATE.md by hand.

## Blockers (these properties must hold before execution)

1. [context_compliance, verification_derivation; D-279 (b); 06-07 Task 1 and Task 3; 06-CONTEXT D-279] The script harness requires acceptance only for event sets that the core accepts. On the populated port 1 the times must be strictly increasing, because the core refuses two events at one time unless the second port is greater, and two events on port 1
     never differ in port.
   Evidence:
   - 06-07 Task 1 (action and must_haves): "when every event is on port 1, no event holds both UP and DOWN or both LEFT and RIGHT, and the times do not decrease, the push must succeed". D-279 (b) says "non-decreasing times".
   - src/core/io.c, ds_input_push: `events[i].at < events[i - 1u].at || (events[i].at == events[i - 1u].at && events[i].port <= events[i - 1u].port)` returns input.order. input_refusals.def row order: "the times are not non-decreasing, or two events share a time and the second's port is not greater than the first's".
   - ds_script_parse has no order rule (D-256 keeps it in the core), so a script with two port-1 events at the same AT parses, satisfies the harness's three conditions, and is refused by the core: the harness fails the exec on its own prediction. libFuzzer reaches such an input within seconds (the dictionary and a duplicated line); the staged fuzz-script job
       would report a crash on its first run.
   - Nothing in the plans sees it earlier: the committed script seeds are strictly increasing (the pad_2btn_correct twin is 0, 140000, 320000, 510000), FUZZ_PREDICT has two rows, and 06-09's liveness runs the three plants, not the script harness, under the engine.
   - The wording is the orchestrator's (D-279), and round 1's warning 7 repeated it; the planner implemented the ruling faithfully. This is a defect in the ruling, so the route needs an erratum, not only a plan edit.
   Fix (one route): an erratum to D-279 that says strictly increasing times on port 1 (equal times need a strictly greater port); change the 06-07 predicate; add a seed with two equal-time port-1 events that parses and is refused with a named input.order, and a third FUZZ_PREDICT row for it.
   Another route: take the verdict from a differential call of the private ds_input_push on a second fresh machine, so no rule is transcribed and the harness cannot drift from the core.

## Warnings (these properties should hold)

1. [cross_platform, verification_derivation; D-247, D-248; 06-01 Task 2] The public-api undefined-symbol layer is satisfiable by the archive that the gate preset actually builds, on every host the gate runs on, and how it is satisfied is a recorded choice.
   Evidence:
   - Measured here: nm -P -u build/gate/libds_core.a (built by the gate preset on this macOS host) lists ___stack_chk_fail and ___stack_chk_guard. scripts/core-boundary.allow holds memcpy, memmove, memset, memcmp, bzero (Darwin) and __chkstk_darwin (Darwin) only. CMakeLists.txt adds no -fno-stack-protector; core-boundary-check passes it to its own compile,
       which is why its scan never sees the symbols.
   - 06-01 Task 2 builds libduospool.a from the same global flags and makes API_UNDEF fire on any undefined symbol outside core-boundary.allow, and its verify runs the stage on the host: the first run is red.
   - On Ubuntu gcc, which enables the stack protector by default, __stack_chk_fail is expected for the same reason (inference, not run here).
   - The choice has a security side (CLAUDE.md: content is an attack surface): dropping the protector from the shipped library to satisfy a symbol list is a different decision from allowing two host-provided symbols. core-boundary.allow is not in 06-01's files_modified.
   Fix (one route): allow __stack_chk_fail and __stack_chk_guard as platform-limited entries with a justification line, and add scripts/core-boundary.allow to the files list; the other route (a compile option on the duospool target) is a recorded decision, not a silent one.

2. [cross_platform, control expressivity; D-247; 06-01 Task 2] The Linux section rule counts a member as writable only when it holds a non-empty writable data section.
   Evidence:
   - The rule reads: ".data and .data.* other than .data.rel.ro*, .bss*, .tdata, .tbss and COMMON are writable". It has no size condition, and COMMON is not an objdump -h section (it is an nm type).
   - GNU as, and so gcc output, emits .data and .bss of size 0 in every object (inference; no gcc here). A clang-built PIC object does not: llvm-objdump -h of a cross-compiled object shows .data.rel.ro and neither .data nor .bss. The rule as written would therefore mark every gcc-built member writable.
   - The controls are canned linux text and two real tiny archives, all expecting a writable positive; no control asserts that a clean archive stays clean, so only the real archive in 06-01's own Linux part would show it, after three commits.
   Fix (one route): require a nonzero Size on the objdump -h line, and add one clean tiny-archive control (a const pointer table built with -fPIC) that must give STATUS public-api ok on each host.

3. [verification_derivation, economics; D-275, D-278; 06-10 Task 3] The 540 s stop rule is enforced from numbers that a command recomputes or reads from the measured run, and a missing, empty, non-numeric or zero projection fails.
   Evidence:
   - The verify is `awk -F= '/^PROJECTION_CI_S=/ { p = $2 + 0; hp = 1 } /^CUT_PROJECTION_CI_S=/ { c = $2 + 0; hc = 1 } END { v = hc ? c : p; exit !(hp && v <= 540) }' docs/ci-timings.md`. Run against synthetic documents it exits 0 for PROJECTION_CI_S= (empty), PROJECTION_CI_S=abc, PROJECTION_CI_S=0, and for a 560 projection followed by an empty
       CUT_PROJECTION_CI_S= line; it fails only for a typed number above 540.
   - N is typed by the executor; nothing ties it to the --timing lines, the B0 table or the build-step measurements, and a CUT line overrides the projection without any record that a cut was applied.
   - The planner's own estimate is 540 to 580 s, so the check is the one most likely to be tested.
   Fix (one route): write the inputs as machine-readable lines (the base, the added local gate seconds summed by awk from the copied TIMING table, the added build-step seconds), have the verify recompute N with the stated formula and require equality, require a positive integer, and accept a CUT line only beside a line that names the cut applied.

4. [task_completeness; D-278; 06-10 Task 2] The narrow verify can pass as written.
   Evidence: it requires `awk '/pkg-install/ && $0 !~ /^[ \t]*#/ { n++ } END { exit !(n == 1) }' scripts/check`. 06-06 Task 1 adds the pkg_build_once line (1) and 06-06 Task 2 says each of the four selftests (mutation-pkg-rmsrc, -leak, -reloc, -allowlist) "builds one scratch prefix with the real script", inside selftest() in the same file, which adds at
     least one more line naming pkg-install. As the plans describe it n is 2 or more, and the plans require every narrow verify exactly as written.
   Fix (one route): count the call sites that the property is about, for example the pkg_build_once calls in the three stage functions and one `sh ... pkg-install --out` in the helper, or say in 06-06 that the selftests go through the same helper and keep the count.

5. [scope_sanity; 06-01, 06-07] Each plan fits one executor session, or its split is declared up front.
   Evidence: estimate-check --calibrated gives 06-01 110k and 06-07 110k against the 100k budget (1.1x each, confidence low). 06-01 has 3 tasks and 18 file entries (header, manifest, wrapper, checker, 31 mini-roots, wrapper tests, five header comment edits, a Linux part edit); 06-07 has 3 tasks and 17 entries (six C files, two CMake files, three checkers and
     a corpus). Round 1's pre-split fix was applied to 06-03 only.
   Both plans carry stop rules with a named split point (after 06-01 Task 2, after 06-07 Task 1) and the numbers 06-11 and 06-12.
   Fix (one route): pre-split the two (06-01 Task 3 and the 06-07 corpus and stage tasks are the natural cut), which needs a renumbering erratum like D-280; or accept the risk explicitly in the plans.

6. [tooling precondition; standing rules] The plan-complete step can parse STATE.md.
   Evidence: STATE.md line 32 reads "Current Plan: Not started" and line 33 "Total Plans in Phase: 10". The standing rule says to keep both lines numeric, which holds for the second only. Before 05-01 ran, STATE.md read "Current Plan: 1" and "Total Plans in Phase: 10".
   Fix (one route, an orchestrator action, not a plan edit): set Current Plan to 1 before 06-01 starts.

## Info

1. Dimension 8 is skipped by its rule (no RESEARCH.md; 06-FANOUT-REPORTS.md is research input only). Check 8a holds in all 25 tasks and 8e holds (06-VALIDATION.md exists, draft and unsigned by design, signed by 06-10 Task 3). Check 8f was not scored: no probe was supplied and no plan carries <fails_when>, as in Phases 5 and 5.1. Several verifies exceed 30 s
     by design (stage builds, the release install, container runs).
2. Counts differ between prose and lists: 06-VALIDATION says 16 header negatives (15 negatives plus ok-minimal are listed in 06-01 Task 1) and its Linux row omits 06-02's gate-gcc part; 06-10 says the default Linux list is "the six and fuzz-liveness", and after 06-05 and 06-09 it is eight parts (the six, release-gcc, fuzz-liveness). Every verify floor is met
     by the listed items (06-04 lists 22 negatives for a floor of 20).
3. 06-06 Task 1: the verify greps five CONSUMER_PROOF labels (pass-line, relocation, evidence-equal, sources-absent, pcm-structure) that the action does not name; the action says only "NAME ok per step". Name them in the action so the executor cannot pick others.
4. 06-05 Task 2 adds the release-gcc part without saying that the case dispatch, the host-side validation loop, the usage text and the head comment change (06-09 says so for fuzz-liveness). The first gcc -O2 -Werror build of never-optimised core code may need warning fixes in src/core; those would be behaviour-neutral edits outside files_modified: record
     them as deviations, and the determinism and golden stages are the guard (D-277).
5. 06-01 Task 2 lets the executor make a non-ds_ core global internal when it is used in one file only, while the plan's prohibitions and its neutrality line forbid any src/core .c change. Round 1 measured no such global on Mach-O, so the contingency is unlikely; say which rule wins.
6. Standing rule text says controls and test data carry 0BSD, but licence-check requires SPDX MIT OR Apache-2.0 on every .c, .h and .def under tests/ (tests/licence excepted), which covers the mini-root headers and sources of tests/gate/public-api and tests/gate/core-boundary; the licences stage catches a wrong id on the first gate run.
7. 06-04: the xcheck floor of 5 can be met without trace.dev if an extra audio or video row is added; the verify pins only the trace.insn line. 06-08: the toy control expects code=BENCH_OUTPUT_MISMATCH; if the toy also changes the final-state digest, two codes print and the plan does not say which the control reads. State the precedence.
8. Shape facts not asserted (round 1 info 7, unchanged): ds_text is not in the archive (the nm rule accepts ds_text_*), the release preset really is -O2 with no shim and no sanitizer, and the consumer includes only the public header.
9. D-267 mentions an apt fallback for the libFuzzer runtime package "guarded like the cc65 install"; 06-09 Task 2 installs the package named from the runner's clang major with no fallback. The hosted-runner package name is a recorded hand-off, so a miss is a first-run failure, not a gate failure.
10. Container cost: 06-09 Task 1's verify embeds a container run (build of the fuzz preset plus three finds and replays under emulation, likely close to the 10-minute foreground cap), and the phase now runs the full gate under mawk or gawk in six container parts (docs/ci-timings.md records 1,120 s for a mawk part at Phase 5.1). Only 06-10 says to run in the
      background; the same applies to 06-04, 06-06, 06-07, 06-08 and 06-09.
11. 06-10 Task 3 projects from 483 s while the text also says to take the larger job (478 s) plus the 2 s aggregator (480 s); the 3 s difference is the run's own overhead. State one base.

## Structured issues

```yaml
issues:
  - plan: "06-07"
    task: "1,3"
    dimension: context_compliance
    severity: blocker
    required_property: "The script harness requires acceptance only for event sets the core accepts: on port 1 strictly increasing times (equal times need a strictly greater port), no UP with DOWN, no LEFT with RIGHT; other parsed sets are held to a typed answer only (D-279 as corrected)"
    description: "06-07 and D-279 (b) say non-decreasing times; ds_input_push (src/core/io.c) refuses at == previous at with port <= previous port, so two port-1 events at one time parse and are refused as input.order, and the harness fails its own prediction. The staged fuzz-script job would report a false crash on its first run; no seed or liveness row
      exercises it."
    fix_hint: "erratum to D-279 (strictly increasing), change the predicate, add an equal-time seed and a third FUZZ_PREDICT row; or use a differential ds_input_push oracle"
  - {plan: "06-01", task: 2, dimension: cross_platform, severity: warning, required_property: "the public-api undefined-symbol layer is satisfiable by the archive the gate preset builds on every host, as a recorded choice", description: "the gate-built core archive has undefined ___stack_chk_fail and ___stack_chk_guard on this host (nm -P -u),
      core-boundary.allow does not list them, CMake adds no -fno-stack-protector, and Ubuntu gcc enables the protector by default (inference); the stage is red on its first run",
     fix_hint: "allow the two symbols as platform entries with a justification and add scripts/core-boundary.allow to files_modified; or record a compile option on the duospool target"}
  - {plan: "06-01", task: 2, dimension: cross_platform, severity: warning, required_property: "the Linux section rule counts only non-empty writable data sections", description: "the rule has no size condition; GNU as emits empty .data and .bss in every object (inference); the controls all expect a positive and none a clean archive; COMMON is not an objdump
      -h section", fix_hint: "require a nonzero Size and add a clean tiny-archive control on each host"}
  - {plan: "06-10", task: 3, dimension: verification_derivation, severity: warning, required_property: "the 540 s rule is enforced from recomputed or measured numbers and fails on a missing, empty, non-numeric or zero projection", description: "the awk verify passes for PROJECTION_CI_S= empty, =abc, =0 and for 560 followed by an empty CUT_PROJECTION_CI_S=
      line; N is typed by the executor and tied to no measurement", fix_hint: "machine-readable inputs, recompute N in the verify, require a positive integer, CUT only with a named cut"}
  - {plan: "06-10", task: 2, dimension: task_completeness, severity: warning, required_property: "the narrow verify can pass as written", description: "n == 1 for non-comment lines naming pkg-install in scripts/check; 06-06 adds the helper line and four selftests that build a prefix with the real script, so n is 2 or more", fix_hint: "count the helper call
      sites in the stage functions, or route the selftests through the helper"}
  - {plan: "06-01", dimension: scope_sanity, severity: warning, required_property: "each plan fits one executor session or its split is declared up front", description: "06-01 and 06-07 are 110k (1.1x) against 100k with 18 and 17 file entries and 3 tasks; only 06-03 was pre-split; stop rules with 06-11 and 06-12 exist", fix_hint: "pre-split with a
      renumbering erratum, or accept the risk explicitly"}
  - {plan: "phase", dimension: task_completeness, severity: warning, required_property: "the plan-complete step can parse STATE.md", description: "STATE.md says Current Plan: Not started (Total Plans in Phase is 10); Phase 5 started from Current Plan: 1", fix_hint: "orchestrator sets Current Plan to 1 before 06-01"}
  - {plan: "phase", dimension: nyquist_compliance, severity: info, required_property: "Dimension 8 scored", description: "skipped by rule (no RESEARCH.md); 8a holds, 8e holds, 8f not scored (no probe, no fails_when as in Phases 5 and 5.1)", fix_hint: "none"}
  - {plan: "06-VALIDATION", dimension: task_completeness, severity: info, required_property: "prose counts and Linux rows match the plans", description: "16 header negatives against 15 plus ok-minimal; the Linux row omits 06-02 gate-gcc; 06-10 says six default Linux parts where the list will hold eight", fix_hint: "align the prose"}
  - {plan: "06-06", task: 1, dimension: task_completeness, severity: info, required_property: "the labels a verify greps are named in the action", description: "CONSUMER_PROOF pass-line, relocation, evidence-equal, sources-absent and pcm-structure are in the verify only", fix_hint: "name them in the action"}
  - {plan: "06-05", task: 2, dimension: task_completeness, severity: info, required_property: "the release-gcc part is added everywhere a part is named, and src/core warning fixes are deviations", description: "dispatch, validation loop, usage and head comment are not named for release-gcc; first gcc -O2 -Werror build of the core may need neutral warning
      fixes outside files_modified", fix_hint: "say so as 06-09 does for fuzz-liveness; record any core edit as a deviation guarded by the determinism and golden stages"}
  - {plan: "06-01", task: 2, dimension: context_compliance, severity: info, required_property: "the non-ds_ core global contingency and the no src/core .c change prohibition do not conflict", description: "T2 allows making a core global internal; the prohibition and the neutrality line forbid any src/core .c change", fix_hint: "state which rule wins"}
  - {plan: "phase", dimension: context_compliance, severity: info, required_property: "the SPDX id of test sources under tests/ follows licence-check", description: "standing rule says controls are 0BSD; licence-check requires MIT OR Apache-2.0 for .c, .h and .def under tests/ except tests/licence", fix_hint: "none required; the licences stage catches it"}
  - {plan: "06-04", task: 3, dimension: verification_derivation, severity: info, required_property: "the trace.dev cross-check is pinned", description: "the floor of 5 can be met without trace.dev; the verify pins trace.insn only. 06-08: two codes may print for the toy control", fix_hint: "pin trace.dev, state the code precedence"}
  - {plan: "06-01", dimension: verification_derivation, severity: info, required_property: "shape facts have checks", description: "ds_text absent from the archive, release preset flags, consumer includes are not asserted", fix_hint: "optional greps"}
  - {plan: "06-09", task: 2, dimension: context_compliance, severity: info, required_property: "the D-267 apt fallback is built or recorded as a hand-off", description: "no fallback for the libFuzzer runtime package; the hosted package name is a recorded hand-off", fix_hint: "none required"}
  - {plan: "phase", dimension: scope_sanity, severity: info, required_property: "long container runs are scheduled", description: "06-09 T1 verify embeds a container run; six full-gate container parts across the phase; only 06-10 says background", fix_hint: "say background in each plan with a container part"}
  - {plan: "06-10", task: 3, dimension: scope_sanity, severity: info, required_property: "one base for the projection", description: "483 s run wall against 478 s plus 2 s aggregator", fix_hint: "state one base"}
```

## Recommendation

REVISE. Round 3 follows.
- Blocker 1 needs an orchestrator erratum to D-279 (strictly increasing times on port 1) before the planner edits 06-07 Task 1 and Task 3; it is a two-line change plus one seed and one FUZZ_PREDICT row.
- Warnings 1 and 2 are small additions to 06-01 Task 2 (an allow-list decision and a size condition with one clean-archive control) and are cheapest before the executor meets them on the first host run.
- Warnings 3 and 4 are verify rewrites in 06-10; warning 6 is one orchestrator edit to STATE.md.
- Warning 5 is the only one that costs a decision: pre-split 06-01 and 06-07 (a renumbering erratum) or accept the 1.1x risk with the stop rules as written.
- Everything else (the stage set and its order, D-278, the install and consumer procedure, the staged workflow and its rule, the benchmark controls, the LibFuturo record, the neutrality rules, the tick rules, the renumbering) is ready for execution.
