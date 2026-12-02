# Phase 6 plan check 1 (gsd-plan-checker, round 1)

Phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica. Plans checked: 06-01 to 06-09 and 06-VALIDATION.md at cd0c484 (planning commits 11924b1 and cd0c484). Checked against 06-CONTEXT (D-236..D-278; the D-278 erratum wins over D-275), the ROADMAP Phase 6 section (goal, criteria 1-5), REQUIREMENTS RUN-01, PKG-01, CI-02, PERF-01 and INTG-01,
AGENTS.md, CLAUDE.md, and the repository at HEAD (read-only: scripts/check, core-boundary-check, conformance-run, determinism-run, workflow-rules.awk, licence-check, CMakeLists.txt, CMakePresets.json, the core headers, the conformance cases, docs/ci-timings.md).

Result: ISSUES FOUND, verdict REVISE. 1 blocker, 16 warnings, 14 info.
The plan set is well built. Every locked decision has a home, the stage list is exactly the D-275 set with D-278 honoured (no skip helper, no job-keyed handling), all 23 verify blocks parse under sh, bash and dash, and most negative controls can express what they claim. One property blocks execution as written:
- Success criterion 1 and RUN-01 name the trace artifact, and no verify in 06-03 asks the runner for it, compares it with the conformance writer, or deletes it. RUN-01 is ticked at 06-03 on that evidence.
The warnings fall into three groups: decisions whose verify is prose or absent (max-bytes, flags, header comments, artifact content), cross-platform and late-evidence risks for the first Linux runs (PIC archive under the nm writable rule, canned nm text, gcc -O2 -Werror, mawk), and an economics rule (540 s) that is enforced only by prose and looks likely to fire.

## Mechanical checks run

- verify.plan-structure: all nine plans exit 0, valid true, errors [], warnings []. 23 tasks (3,2,3,2,2,3,3,2,3), every task has files, action, verify and done. The baseline notations sit in <verification>, outside the judged zone (baseline_findings [] in all nine).
- files_modified equals the union of the task <files> in all nine plans (script). Counts: 01 17, 02 20, 03 15, 04 15, 05 9, 06 17, 07 12, 08 12, 09 9 (several entries are directories or tiny data files).
- depends_on: 01 [], 02 [01], 03 [02], 04 [01,03], 05 [04], 06 [01,02], 07 [03,04], 08 [06,07], 09 [01..08]. Acyclic, no forward reference. Waves 1..9, one plan per wave because every plan edits scripts/check; waves 6 and 7 sit above max(depends_on)+1 by design (info 6).
- The nine plans, 06-CONTEXT and 06-VALIDATION have 0 non-ASCII bytes and 0 lines of 400 or more characters. No scratch or home path appears in a plan (the one hit in 06-09 is the pattern of a grep that forbids such paths).
- <automated> blocks: 23 extracted and run through sh -n, bash -n and dash -n: all clean. Every line except the last of each block ends in &&; the only loop (06-02 Task 2, the five twin cases) is on one line. No pipe hides a checker's exit status (pipes are used only for counts).
- Stage and selftest names: every --stage in a verify exists at HEAD (preflight, docs-claims, workflow, workflow-negatives, licences, licence-negatives, provenance, provenance-negatives, decision-records, decision-negatives, rights-tree, input-check, inventory, outcome-sync, outcome-controls, fixture-build, conformance, sanitizers, core-boundary,
  core-boundary-negatives, ci-timings-controls) or is registered by the same or an earlier task. Every --selftest name is registered by the task that uses it or an earlier one. Stage count at HEAD: 58 run_stage lines; the only "58 stages in all" prose is scripts/check:1012, so the 06-09 verify (65 stages present, 58 absent) is satisfiable.
- Repository claims checked and true: ds_core.h line 5 and five other files carry the stale "no public header" wording (6 files, as the 06-01 baseline says); tests/conformance/outcomes.def is referenced by runner.c (two includes), outcome-sync, conformance-ingest and scripts/check (six code lines), with 7 mini-root copies; the seven default bindings, the
  profile id, the ds-proto* fixtures, the case verdicts (ds_proto_badsum and predone guest_failure, nodone timeout, wrongid harness_failure), the spr_limit (id 26, 8 checks, 7,500,000) and psg_tone (id 27, 10 checks, 12,000,000) parameters, and all seven REQUIRED ids pinned by the LFM rows exist; the arithmetic 262 x 1365 = 357,630 and 263 x 1365 = 358,995,
  357,630 / 192 = 1862 r126, 358,995 / 192 = 1869 r147 is right; ADR 0009 is the next free number; gate.yml equals its ok-gate copy and the cc65_line rule accepts an extra package; preflight supports the a|b form and docs-check DOCS_TOOL_MISSING reads the README, so pkgconf in preflight plus README is enough.
- Executed here (narrow, read-only): pkgconf 3.0.9 follows a moved prefix through ${pcfiledir} and --exact-version passes for the right version and fails for 0.999.0; env -i cc builds with an empty environment on this macOS (Apple clang 21) with no DEVELOPER_DIR, SDKROOT or HOME; src/core and src/text compile clean at -O2 -fwrapv with the gate warning set
  and -Werror under clang (gcc 13 not available here); the Mach-O core objects hold no global without the ds_ prefix.
- Measured: a Debug conformance case costs 0.26 s (spr_limit, 7.5M clocks), 0.11 s (psg_tone) and 0.04 s (ds_proto) through ds_runner --only. estimate-check --calibrated (budget 100,000, confidence low): 06-01 110k (1.1x), 06-03 130k (1.3x), 06-06 110k (1.1x) are over budget; 06-02 70k, 06-04 80k, 06-05 100k, 06-07 100k, 06-08 90k, 06-09 100k are not.
- .planning/state.json was hashed before and after the tool calls: unchanged.
- Not run (by instruction): the full gate, Docker, linux-repro, any build of the new targets.

## Decision coverage (D-236..D-278)

| Decision(s) | Carried by | Verify strength |
|-------------|------------|-----------------|
| D-236 | 06-04 T2 | strong: DOCS_TOOL_MISSING turns red if README lacks pkgconf while preflight lists it; decision-records, README row grep, byte-copy cmp |
| D-237 | 06-09 T1 | strong: no verified row (awk gate), LFM_VERIFIED_NO_REF negative |
| D-238 | 06-04 T2, 06-06 T2 | strong for include, api, consumer, packaging and the fuzz data; data files elsewhere see info 5 |
| D-239 | 06-01 T1, T2 | partial: includes, tokens, inline, float and bool are checked; extern C guards and "no callback" are not (warning 10) |
| D-240, D-241 | 06-01 T1-T3 | strong: manifest has 9 lines, DUOSPOOL_API count equals the manifest, archive nm equals the manifest |
| D-242, D-243, D-244 | 06-01 T2, T3 | strong: 26 APITEST cases pinned in tests/api/CASES, static asserts, name round trip |
| D-245 | 06-01 T1 | prose only, no check (warning 10) |
| D-246, D-247 | 06-01 T1, T2; 06-04 T1 | strong; the nm layer has warnings 3 and 4 |
| D-248 | 06-01 T2 | strong; ds_text absence not asserted (info 7) |
| D-249 | 06-01 T1; 06-05 | prose only until the consumer exists (warning 10) |
| D-250 | 06-03 T1 | strong: --version grep, build, pass line |
| D-251 | 06-03 T1-T3 | partial: blocker 1 (trace); warning 1 (--model, --seed, --byte-order, --header, --mapper unexercised) |
| D-252 | 06-03 T1-T3 | strong: ordinals, outcome-sync, deterministic self-raise control (exit 5) |
| D-253, D-254 | 06-03 T1-T3 | chunk equivalence, lost > 0 and missing-artifact controls are strong; blocker 1 and warning 2 for what is not compared |
| D-255 | 06-03 T2, T3 | strong except --max-bytes (warning 1) |
| D-256, D-257 | 06-02; 06-03 | strong: 13 codes, boundaries, 5 twins, ROM and script caps; warnings 14 and 15 |
| D-258 | 06-04 T1 | strong: allow-list, relocation, leak scan and planted controls; preset flags not asserted (info 7) |
| D-259, D-260, D-261 | 06-05 T1, T2 | strong: pass line twice, evidence equal to the in-tree runner, sources absent, relocation, 12 controls, 4 selftest mutations; warnings 5 and 6 |
| D-262, D-263 | 06-09 T1 | strong: 11 rows, pins resolved, arithmetic recomputed, 10 negatives |
| D-264 | 06-09 T3 | mechanical rule applied by the executor (warning 13) |
| D-265, D-266 | 06-06 T1 | partial: warning 7, info 13 |
| D-267, D-268, D-269 | 06-06 T2, T3; 06-08 T1 | strong: ASan and UBSan replay, 12 corpus negatives, 3 plants in the fast gate and in the container |
| D-270 | 06-08 T2 | strong: WF_STAGED with 4 negatives, byte copy, pin count, no needs |
| D-271..D-274 | 06-07 T1-T3 | strong: 12 BENCH_CTL controls, toy mutant, Debug refusal, golden record, lint negatives |
| D-275 | all | strong: seven stages and nothing else; 65 against about 63 is reconciled in 06-09 |
| D-276 | all | strong in design (a mutation selftest per awk checker); evidence on mawk is late (warning 9) |
| D-277 | all | strong: goldens, epoch, serial and determinism stages stay as they are; a neutrality diff in each plan's verification |
| D-278 | 06-05, 06-09 T2 | strong for "no skip"; the shared build has no failing check (warning 16) |

## Criteria and requirements trace

| Criterion | Requirement | Plans | Completes | Status |
|-----------|-------------|-------|-----------|--------|
| 1 | RUN-01 | 06-02 (parser), 06-03 | 06-03 | blocker 1; warnings 1, 2 |
| 2 | PKG-01 | 06-01, 06-04, 06-05 | 06-05 | covered; warnings 5, 6 |
| 3 | CI-02 | 06-01, 06-02, 06-06, 06-08 | 06-08 | covered; info 8 |
| 4 | PERF-01 | 06-07 | 06-07 | covered |
| 5 | INTG-01 | 06-09 | 06-09 by the D-264 rule | covered; warning 13 |

Tick rules: every id of the five appears in some plan's requirements field. Plans that advance but do not complete (01, 02, 04, 06) carry requirements_advanced and a revert step after plan-complete, the Phase 5 precedent (info 14); 03, 05, 07, 08 keep exactly their own id; 06-09 keeps INTG-01 only if five_with_reproducer is 5 and adds the caveat text. No
early tick is planned. No plan edits ROADMAP.md or STATE.md by hand.

## Blockers (these properties must hold before execution)

1. [requirement_coverage; ROADMAP criterion 1, RUN-01, D-253] The headless stage fails when the trace artifact is missing, empty or different from the conformance trace writer.
   Evidence:
   - ROADMAP criterion 1 lists "trace" among the separate artifacts; RUN-01 says "and trace as separate artifacts"; D-253 names trace.insn and trace.dev; 06-03 Task 1 action writes them.
   - D-251 makes trace opt-in (--expect default is all except trace). The Task 1 verify uses --expect progress,time,video,psg,pcm. The Task 3 matrix names expect lists only for psg_tone (psg and pcm) and spr_limit (video). `grep -n -i trace 06-03-PLAN.md` finds no verify, matrix row, XCHECK or negative that touches it.
   - The cross-check list is psg.dspe, pcm.dspa and video.dsvr against ds_runner --audio-out and --video-out. The oracle for trace already exists: ds_runner --cases FILE --trace-out CASE_ID writes build/gate/traces/CASE_ID.insn and .dev and prints record counts and sha256 (runner.c head comment; conformance-run trace_out_check).
   - A runner that never writes a trace, or writes zeros, passes every 06-03 verify, and RUN-01 is ticked at 06-03.
   Fix (one route):
   - Add a ds_proto row with --expect progress,time,trace to the agreement matrix and a HEADLESS_XCHECK that compares the runner's trace.insn and trace.dev sha256 with the files ds_runner --trace-out ds_proto writes.
   - Add a HEADLESS_NEG that deletes trace.insn (6).
   - Raise the matrix floors, and have the stage remove build/gate/traces afterwards (the conformance stage requires it absent).

## Warnings (these properties should hold)

1. [verification_derivation; D-255, D-251, T-06-14] Every accepted flag and the byte budget have an observable effect that a verify checks.
   Evidence: --max-bytes (default 256 MiB, "estimated before and counted during") is the only mitigation of T-06-14 and appears in no verify or negative (the 15 listed negatives have none). --model, --seed, --mapper, --byte-order tg16 and --header copier_512 are never passed by any verify or matrix row, so a flag that parses and is ignored passes everything.
   Fix (one route): a negative with a tiny --max-bytes on a trace-expected run (3, no file written) and one crossing the budget mid-run; one positive row per flag family (for example --seed with a seeded power-up binding, recorded in the manifest, repeatable across two runs).

2. [verification_derivation; criterion 1 "guest-progress markers", "machine time with stop reason and overshoot"] progress.tsv and time.txt content is compared with an independent value.
   Evidence: T1 checks test -s progress.tsv; the matrix checks outcome names (from the same dsv1.c decode), repeatability and, for three artifacts, the conformance writer. A progress.tsv of zeros and a wrong machine_time pass. The conformance RESULT line already prints machine_time and stop for the same case (measured: spr_limit machine_time=7500006 stop=until).
   Fix (one route): in HEADLESS_AGREE assert the last progress.tsv row against the DSV1 summary of the case (done, pass 8 or 10, fail 0) and compare time.txt machine_time and stop with the RESULT fields of the same conformance case.

3. [cross-platform; D-247, D-248; 06-01 Task 2] The nm "no writable symbol" layer is green on Linux for a PIC archive, and 06-01 proves it there.
   Evidence:
   - D-248 builds libduospool.a with POSITION_INDEPENDENT_CODE ON. core-boundary-check compiles with -fno-pie on purpose and its Linux rule flags nm letters B b C D d G g V v u, local lowercase included.
   - The core holds const pointer tables (Mach-O shows _ds_input_refusal_names, _ds_stim_refusal_names, _ds_model_alloweds, _size_row in __DATA,__const). Under -fPIC on Linux they are expected to land in .data.rel.ro.local, which GNU nm types d (inference; not run here, no Linux host).
   - 06-01's Linux part list (gate-gcc gate-clang core-boundary-gcc) never runs the public-api stage; its first Linux run is the mawk part of 06-03's plan end, two plans later.
   Fix (one route; D-248 stays): judge ELF writability by section (nm --format=sysv or readelf) with .data.rel.ro* and .rodata* as const, record the choice, and run the public-api stage in 06-01's own Linux part.

4. [control expressivity; D-247; 06-01 Task 2] The archive-* negatives behave the same on Darwin and Linux.
   Evidence: the --nm-text seam holds "canned nm output files"; the checker reads nm -m on Darwin and nm -P on Linux and strips a leading underscore only on Darwin. A canned file in one host's format is misread on the other (archive-writable reports nothing, archive-extra reports API_NAMESPACE), so the control is broken on one of the two hosts the gate runs on.
   Fix (one route): make the mini-root name its format (an os word file overriding uname) so the canned text is parsed the same everywhere; keep one real-nm control per host in the stage.

5. [verify_command; 06-05 Task 2] The verify can pass as written.
   Evidence: the last verify greps 'abi_mismatch' in build/gate/consumer-neg.out. The action prints CONSUMER_NEG NAME ok and every control name is hyphenated (abi-mismatch); the string abi_mismatch is the consumer's own reason, which the control line does not echo. The plan requires every narrow verify exactly as written.
   Fix (one route): print the observed reason on the control line (CONSUMER_NEG abi-mismatch ok exit=3 reason=abi_mismatch).

6. [key_links_planned; 06-01 Task 1 against 06-05 Task 1; D-243, D-260] The public sink descriptor carries what the consumer asserts.
   Evidence: 06-05 prints pcm structure=ok only when "the first frame index is 0" and the frame count is within one of machine_time / 192. 06-01 defines the descriptor counters as count, lost, seq and bytes. The core PCM header carries first at +16 (ds_obs.h), the descriptor does not. The consumer cannot read it, so 06-05 would force a header change
     (allowed by D-249, but a re-pin and an ABI bump and a recorded deviation, and the files lists omit the header).
   Fix (one route): add first to the descriptor in 06-01 before the pin, or drop the first-frame assertion from 06-05 and say the count within one is the whole structure claim.

7. [context_compliance, scope reduction; D-266; 06-06 Task 1] The script harness invariant follows the locked wording or a recorded ruling.
   Evidence: D-266: "every accepted event passes duospool_input_push on a freshly booted zero-ROM machine". 06-06 changes this to "success or a typed refusal with a name" and calls it a planner reading. The literal invariant cannot hold (ds_input_push refuses an empty port, and r1 populates port 1 only, so any accepted script with port 2 to 5 is refused),
     so a change is right, but a locked decision is reduced by a plan reading, and "a typed answer" is also what a broken core would give.
   Fix (one route): record an orchestrator ruling like D-278, and strengthen the check: the harness predicts acceptance from the three semantic rules (port populated, no opposite directions, non-decreasing time) and requires the core's answer to agree.

8. [economics; D-275, D-278; 06-07 Task 3, 06-09 Task 3] The 540 s rule is checked by a command and the per-stage budgets are realistic.
   Evidence:
   - 06-09 Task 3's verify tests only that VALIDATION is signed and the close-out heading exists; the projection and the stop are prose, so a 560 s projection passes the verify. The decision to stop would first arise after eight plans are committed.
   - The bench-check budget of about 5 s does not fit the plan: the canned-clock controls (noisy, too_short, golden) run the 3 + 15 protocol per workload. At the measured 0.04 to 0.26 s per Debug iteration that is about 10 s per invocation over three workloads, about 30 s for three controls, about 11 s even on bare-spr-limit only.
   - Added local cost, by this check's rough estimate: public-api (two presets plus 17 mini-roots with compiles) 10 to 15 s, headless (about 30 runs plus xchecks) 10 to 15 s, consumer-proof and negatives (release build of the tree, a second leaky archive build, about 12 consumer compiles) 20 to 40 s, fuzz-replay (ASan seeds, plants, promote) 10 s,
     bench-check 15 to 35 s: about 65 to 115 s local, 55 to 95 s on CI at the 0.84 ratio, so 540 to 580 s against 483 s today.
   - The projection ignores the CI-only steps "gcc build and conformance" and "clang build and conformance", which now compile the new executables too, and the pkgconf install.
   Fix (one route): write the projection as one machine-readable line (PROJECTION_CI_S=N) and make the Task 3 verify fail above 540; cap the test-clock controls (one workload, or the length of the canned clock); count the CI build steps; state the expected delta now so the cut candidates are chosen before 06-09, not after.

9. [evidence ordering; D-276, D-267; 06-04, 06-06, 06-07 Linux parts] The first gcc -O2 -Werror build and the first mawk run of each new checker are not left to the last plan.
   Evidence:
   - The release preset is -O2 with the gate warning set and -Werror (gate-base); the repo has only ever built Debug. 06-04's Linux part is gate-gcc, which is Debug. The first container build of the release preset is the gawk part of 06-05. ds_bench and ds_fuzz_replay under gcc -O2 are first built by the staged workflow on a hosted runner (a hand-off).
   - mawk runs of fuzz-check (06-06), bench-lint (06-07), the WF_STAGED rule (06-08) and the LFM layer (06-09) first happen in 06-09 Task 3, after the plans that own them are committed. The macOS awk is neither gawk nor mawk.
   Fix (one route): add a release-gcc part (duospool, ds_headless, ds_bench) to scripts/linux-repro in 06-04, which edits that file anyway; run LINUX_REPRO_PARTS=mawk once at the end of 06-07.

10. [task_completeness; D-239, D-245, D-249; 06-01 Task 1] The header requirements that are shape or prose have a check that fails when they are missing.
    Evidence: the public-api layers cover pin, macro, count, tokens, includes and compiles. Nothing fails when extern "C" guards are missing (the C++ syntax-only compile passes without them), when a function-pointer typedef (callback) appears, or when the head comment lacks "provisional" (D-249) or the thread statement (D-245).
    Fix (one route): three cheap greps in public-api-check with codes and one mini-root each, or a sentence in the plan that these are review-only items.

11. [scope_sanity; 06-03, 06-01, 06-06] Each plan fits one executor session, or its split is declared up front.
    Evidence: 06-03 is 130k (1.3x) with 15 files and three heavy tasks (the whole runner, verify and signals, then two verifiers with a 10-row matrix, 15 negatives and 9 mini-roots); 06-01 is 110k with 17 files, 06-06 110k with 17 files. The stop rules are real and name split points, but splits are by evidence at the 80 percent mark, and a 06-10 split does
      not appear in the depends_on of 06-04 and 06-07, which need the headless stage.
    Fix (one route): pre-split 06-03 at the Task 2 / Task 3 boundary (runner and verify; run-check, the stage and the matrix, completing RUN-01), and list the split in the dependents' depends_on.

12. [tooling precondition; standing rules] The plan-complete step can parse STATE.md.
    Evidence: STATE.md lines 32 and 33 read "Current Plan: Not started" and "Total Plans in Phase: 3" (stale; Phase 6 has 9). 05-01, 05-02, 05-03 and 05.1-01 carry the guard "STATE.md keeps numeric Current Plan and Total Plans in Phase lines"; no Phase 6 plan does, and every plan relies on the plan-complete step.
    Fix (one route): add the guard line to the standing rules, or have the orchestrator set the two lines to numbers before 06-01.

13. [requirement tick; D-264; 06-09 Task 3] The party that ticks INTG-01 is the one D-264 names.
    Evidence: D-264: "The phase verifier decides whether the requirement is ticked, by this rule". 06-09 lists .planning/REQUIREMENTS.md in files_modified and has the executor keep or revert the tick and write the caveat.
    Fix (one route): state that the executor applies the mechanical rule on the verifier's behalf and the verifier re-checks, or leave the checkbox to the verifier and record the INTG line and the caveat text in the SUMMARY.

14. [task_completeness; D-256; 06-02 Task 1] The pass order can be implemented as written.
    Evidence: the second pass flags "a byte outside 0x20 to 0x7E and LF" as non_ascii; a carriage return (0x0D) is such a byte, so the third pass (cr) is unreachable, while the required rows expect CRLF to give cr and script_refusal_coverage demands every code observed.
    Fix (one route): define non_ascii as a byte outside 0x20 to 0x7E other than LF and CR, and pin the CRLF row's code in the precedence rows.

15. [verification_derivation; D-256; 06-02 Task 2] The twin comparison is shown to fail when a twin drifts.
    Evidence: "a drifted twin would fail one assertion" is a claim without a control; the five twin cases only pass. A twin kind that compared the parse with itself would stay green.
    Fix (one route): one gate-level control that perturbs a scratch copy of a twin (one event moved, one dropped) and requires script_twin to fail.

16. [verification_derivation; D-278; 06-09 Task 2] The shared install and build that keeps the heavy stages cheap is checked.
    Evidence: the task asks the executor to "confirm" that the three package stages reach the install only through pkg_build_once and that bench-check builds only ds_bench; the verify checks the absence of a skip helper and the 65-stage prose, not the sharing.
    Fix (one route): a grep that counts one pkg-install call site in scripts/check and a bench-check build line limited to --target ds_bench.

## Info

1. Dimension 8 is skipped by its rule (no RESEARCH.md; 06-FANOUT-REPORTS.md is research input only). Check 8a holds in all 23 tasks, 8e holds (06-VALIDATION.md exists, draft and unsigned by design, signed by 06-09 Task 3). Check 8f was not scored: no probe was supplied and no plan carries <fails_when>, as in Phases 5 and 5.1. Check 8b: several verifies
   exceed 30 s by design (stage builds, the release install, the 06-08 container run).
2. Counts differ between prose and lists: 06-01 done says "twelve mini-root negatives" (11 negatives plus ok-minimal); 06-07 done says "eleven negatives" and VALIDATION "12 bench-lint negatives" (9 negatives plus 3 ok cases); VALIDATION says 14 HEADLESS_NEG (15 listed, floor 14) and 10 CONSUMER_NEG (12 listed, floor 10). Every verify floor is met by the listed controls.
3. 06-06 Task 1: the replay driver's rule for hex against binary input is unstated. The verify passes a raw .bin file, seeds and plants are .hex, and liveness replays binary crash files. State "raw bytes unless the name ends in .hex".
4. identity.record carries the build id. If it has a manifest artifact table, the -O2 package manifest (constant word) and the gate manifest ("unset") differ and 06-05's "manifest byte identical" needs that table excluded; if it has none, verify cannot see a missing identity.record. Decide in 06-03.
5. D-238 coverage: staged.yml, MISMATCHES.tsv, tests/bench/*.toml, tests/api/CASES and consumer/expect carry SPDX lines by the plans' standing rule, but licence-check scans only scripts, src and tests C, H and DEF, fixtures, and (after 06-04 and 06-06) include, api, consumer, packaging and the fuzz data. Not a breach.
6. Waves 6 and 7 are above max(depends_on)+1 by design; order-only edges (06-06 after 06-05, 06-07 after 06-06) are in preconditions and context lines, not depends_on. Same-wave coupling does not arise (one plan per wave).
7. Shape facts not asserted: ds_text is not in the archive (the nm rule accepts ds_text_*), the release preset really is -O2, no shim, no sanitizer, and the consumer includes only the public header (the build would catch a private include only if the include path hid it).
8. CI-02 is ticked at 06-08 before any hosted run of staged.yml. CONTEXT allows it ("completable here") and the offline proof is real; an INTG-01 style caveat line in REQUIREMENTS would keep the claim honest.
9. 06-06 Task 3: the seed replay options add handle_sigtrap on arm64, under which ASan reports a trap and exits 1, while the trap plant expects death by signal (status above 128). Use separate option sets.
10. --test-sink-records is a third test hook that CONTEXT does not list (D-251 names --chunk-mclk, D-252 the self-raise). It ships in the installed bin/duospool-run; acceptable, record it as a deviation.
11. The header may need a fix after the pin in 06-01 Task 2 or 3; the files lists omit include/duospool/duospool.h and api/duospool.api. A re-pin at ABI 1 before any consumer is a recorded deviation; say so in the plan.
12. 06-09 Task 3 wall time: docs/ci-timings.md records about 75 minutes for the six container parts under emulation; with fuzz-liveness the set is longer. Run it in the background (the foreground cap is 10 minutes).
13. D-266 invariants (a refusal that writes memory; digests that differ between the 0xA5 and 0x5A fills) have no planted violation; CONTEXT fixes the plants at three, so the invariant exit-1 path is exercised only by seeds.
14. The four non-completing plans (01, 02, 04, 06) list their ids in requirements and rely on the revert step after plan-complete; same as Phase 5. A reviewer should see the git diff .planning/REQUIREMENTS.md line in each SUMMARY.

## Structured issues

```yaml
issues:
  - plan: "06-03"
    task: "1,3"
    dimension: requirement_coverage
    severity: blocker
    required_property: "The headless stage fails when trace.insn or trace.dev is missing, empty or different from the conformance trace writer (criterion 1, RUN-01, D-253)"
    description: "No verify, matrix row, XCHECK or negative requests --expect trace; T1 uses progress,time,video,psg,pcm and the xcheck list is psg, pcm, video. RUN-01 is ticked at 06-03."
    fix_hint: "ds_proto row with --expect progress,time,trace, XCHECK against ds_runner --trace-out ds_proto sha256, a negative deleting trace.insn (6), floors raised, build/gate/traces removed afterwards"
  - {plan: "06-03", task: "2,3", dimension: verification_derivation, severity: warning, required_property: "every accepted flag and the byte budget have a verified effect", description: "--max-bytes (T-06-14 mitigation) and --model, --seed, --mapper, --byte-order, --header are exercised by no verify or negative", fix_hint: "tiny --max-bytes negative, a
      mid-run budget negative, one positive row per flag family"}
  - {plan: "06-03", task: 3, dimension: verification_derivation, severity: warning, required_property: "progress.tsv and time.txt are compared with independent values", description: "only presence, determinism and the outcome name (same decode) are checked; conformance RESULT lines print machine_time and stop", fix_hint: "assert the last progress row
      against the DSV1 summary and time.txt against the RESULT fields"}
  - {plan: "06-01", task: 2, dimension: key_links_planned, severity: warning, required_property: "the nm writable layer is green for a PIC archive on Linux and proved there in 06-01", description: "D-248 PIC plus the Linux letter rule (d counts) and core const pointer tables; 06-01 Linux part omits public-api", fix_hint: "judge by section name with
      .data.rel.ro* as const; run public-api in the 06-01 Linux part"}
  - {plan: "06-01", task: 2, dimension: verification_derivation, severity: warning, required_property: "archive negatives with canned nm text behave identically on Darwin and Linux", description: "--nm-text seam is format and underscore dependent per host", fix_hint: "mini-root names its format (os word file) overriding uname"}
  - {plan: "06-05", task: 2, dimension: task_completeness, severity: warning, required_property: "the narrow verify can pass as written", description: "grep abi_mismatch on consumer-neg.out while control names are hyphenated and the reason is not echoed", fix_hint: "print exit and reason on the control line"}
  - {plan: "06-01", task: 1, dimension: key_links_planned, severity: warning, required_property: "the public sink descriptor carries every field 06-05 asserts", description: "06-05 asserts the first frame index; the 06-01 descriptor has count, lost, seq, bytes only", fix_hint: "add first before the pin, or drop the first-frame assertion"}
  - {plan: "06-06", task: 1, dimension: context_compliance, severity: warning, required_property: "the script harness invariant follows D-266 or a recorded ruling", description: "D-266 every accepted event passes ds_input_push reduced to a typed answer by a planner reading", fix_hint: "orchestrator ruling plus a harness that predicts acceptance from the
      three semantic rules and compares"}
  - {plan: "06-09", task: 3, dimension: scope_sanity, severity: warning, required_property: "the 540 s stop rule is enforced by a command and per-stage budgets are realistic", description: "verify never tests the projection; bench-check 5 s budget against about 10 s per canned-clock invocation; CI build steps omitted; likely 540 to 580 s", fix_hint:
      "PROJECTION_CI_S line and a failing verify above 540; cap test-clock controls; include CI build steps; state the expected delta now"}
  - {plan: "06-04", task: 1, dimension: nyquist_compliance, severity: warning, required_property: "first gcc -O2 -Werror release build and first mawk run of each new checker precede the last plan", description: "release preset first built in a container at 06-05; mawk for fuzz-check, bench-lint, WF_STAGED, LFM only at 06-09", fix_hint: "release-gcc part in
      06-04, LINUX_REPRO_PARTS=mawk at the end of 06-07"}
  - {plan: "06-01", task: 1, dimension: task_completeness, severity: warning, required_property: "extern C guards, no callback, the provisional comment and the thread statement have a failing check or are declared review-only", description: "public-api layers do not cover them (D-239, D-245, D-249)", fix_hint: "three greps with codes and mini-roots, or a review-only note"}
  - {plan: "06-03", dimension: scope_sanity, severity: warning, required_property: "each plan fits one executor session or its split is declared up front", description: "06-03 130k, 15 files, three heavy tasks; 06-01 and 06-06 110k; split not in dependents' depends_on", fix_hint: "pre-split 06-03 at the Task 2 / Task 3 boundary and list it in 06-04 and 06-07"}
  - {plan: "phase", dimension: task_completeness, severity: warning, required_property: "the plan-complete step can parse STATE.md", description: "STATE.md says Current Plan: Not started and Total Plans in Phase: 3; Phase 5 plans carried a numeric-lines guard, Phase 6 plans do not", fix_hint: "add the guard to the standing rules or set the lines before 06-01"}
  - {plan: "06-09", task: 3, dimension: context_compliance, severity: warning, required_property: "INTG-01 is ticked by the party D-264 names", description: "D-264 says the phase verifier decides; 06-09 has the executor keep or revert the tick", fix_hint: "state executor-on-behalf with verifier re-check, or leave the checkbox to the verifier"}
  - {plan: "06-02", task: 1, dimension: task_completeness, severity: warning, required_property: "the pass order is implementable and every code is reachable", description: "CR is outside 0x20-0x7E and not LF, so pass 2 (non_ascii) swallows it and cr is unreachable", fix_hint: "non_ascii excludes CR; pin the CRLF row"}
  - {plan: "06-02", task: 2, dimension: verification_derivation, severity: warning, required_property: "a drifted twin turns the twin kind red", description: "no control; the five cases only pass", fix_hint: "gate control perturbing a scratch copy of a twin"}
  - {plan: "06-09", task: 2, dimension: verification_derivation, severity: warning, required_property: "the shared install and build is checked", description: "verify checks absence of a skip helper and the 65-stage prose, not the sharing", fix_hint: "count one pkg-install call site and a ds_bench-only bench-check build"}
  - {plan: "phase", dimension: nyquist_compliance, severity: info, required_property: "Dimension 8 scored", description: "skipped by rule (no RESEARCH.md); 8a holds, 8e holds, 8f not scored (no probe, no fails_when as in Phases 5 and 5.1)", fix_hint: "none"}
  - {plan: "06-01", dimension: task_completeness, severity: info, required_property: "prose counts match lists", description: "twelve vs 11 negatives (06-01), eleven vs 9 and 12 (06-07, VALIDATION), 14 vs 15 and 10 vs 12 (VALIDATION)", fix_hint: "align the prose"}
  - {plan: "06-06", task: 1, dimension: task_completeness, severity: info, required_property: "the replay driver's hex versus binary rule is stated", description: "verify passes a raw .bin; seeds are .hex; crash files are binary", fix_hint: "raw bytes unless the name ends in .hex"}
  - {plan: "06-03", dimension: cross_plan_data_contracts, severity: info, required_property: "the manifest comparison across builds is well defined", description: "identity.record carries the build id; manifest table for it either breaks XOPT equality or hides a missing file", fix_hint: "decide in 06-03"}
  - {plan: "phase", dimension: context_compliance, severity: info, required_property: "D-238 coverage is enforced where stated", description: "SPDX on staged.yml, MISMATCHES.tsv, tests/bench toml, tests/api/CASES, consumer/expect is by rule text, not by a gate scan", fix_hint: "none required"}
  - {plan: "phase", dimension: dependency_correctness, severity: info, required_property: "wave and depends_on explain the order", description: "waves 6 and 7 above max(dep)+1, order-only edges in preconditions, split plans not in dependents", fix_hint: "none required"}
  - {plan: "06-01", dimension: verification_derivation, severity: info, required_property: "shape facts have checks", description: "ds_text absent from the archive, release preset flags, consumer includes are not asserted", fix_hint: "optional greps"}
  - {plan: "06-08", dimension: requirement_coverage, severity: info, required_property: "CI-02 tick states what ran", description: "ticked before any hosted run of staged.yml", fix_hint: "caveat line as for INTG-01"}
  - {plan: "06-06", task: 3, dimension: verification_derivation, severity: info, required_property: "trap plant and seed replay use compatible sanitizer options", description: "handle_sigtrap on arm64 turns the trap into an ASan exit 1, not a signal death", fix_hint: "separate option sets"}
  - {plan: "06-03", task: 2, dimension: context_compliance, severity: info, required_property: "test hooks are those CONTEXT lists or a recorded deviation", description: "--test-sink-records is new and ships in the installed binary", fix_hint: "record in the SUMMARY deviations"}
  - {plan: "06-01", dimension: task_completeness, severity: info, required_property: "a header fix after the pin is planned", description: "files lists omit the header and the manifest", fix_hint: "allow a re-pin at ABI 1 as a recorded deviation"}
  - {plan: "06-09", task: 3, dimension: scope_sanity, severity: info, required_property: "the long container run is scheduled", description: "about 75 minutes for six parts under emulation plus fuzz-liveness", fix_hint: "run in the background"}
  - {plan: "06-06", task: 1, dimension: verification_derivation, severity: info, required_property: "invariant failure paths are exercised", description: "no planted violation of the poison or digest invariants (CONTEXT fixes three plants)", fix_hint: "none within CONTEXT"}
  - {plan: "phase", dimension: requirement_coverage, severity: info, required_property: "non-completing plans do not tick", description: "01, 02, 04, 06 list ids in requirements and rely on the revert step (Phase 5 precedent)", fix_hint: "show the REQUIREMENTS diff in each SUMMARY"}
```

## Recommendation

REVISE. Round 2 follows.
- Blocker 1 is an addition to 06-03 (one matrix row, one xcheck, one negative, floors); it does not need a ruling.
- Warnings 3, 4, 5, 6, 14 and 15 are small edits to a spec line or a verify command and are best applied with the blocker. Warning 6 is cheapest before the pin is written.
- Warnings 7 and 13 are CONTEXT tensions that need an orchestrator ruling, not a planner choice.
- Warnings 8, 9 and 11 are economics and scheduling: they decide whether the phase ends in a 06-09 stop. Settle the cut candidates and the extra Linux parts now.
- Everything else (the stage set, D-278, the install and consumer procedure, the staged workflow, the benchmark controls, the LibFuturo record, the neutrality rules) is ready for execution.
