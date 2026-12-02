# Phase 6 plan check 3 (gsd-plan-checker, round 3)

Phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica. Plans checked: 06-01 to 06-10 and 06-VALIDATION.md at 8dd8f75 (revision of plan check 2; orchestrator errata D-281 strictly increasing times and D-282 stack-protector symbols are in 06-CONTEXT).
Checked against 06-CONTEXT (D-236..D-282), the ROADMAP Phase 6 section (goal, criteria 1-5), REQUIREMENTS RUN-01, PKG-01, CI-02, PERF-01 and INTG-01, AGENTS.md, CLAUDE.md, and the repository at HEAD (read-only: scripts/check run_controls, checker, run_stage and stage_ci_timings_controls,
scripts/core-boundary-check and core-boundary.allow, src/core/io.c and input_refusals.def, docs/ci-timings.md, STATE.md, .gitignore, build/gate/libds_core.a).

Result: ISSUES FOUND, 0 blockers, 3 warnings, 9 info. Verdict: PASS.
All seven round-2 findings are resolved in the plan text (list below). No property that the phase goal needs is missing, no verify can pass as written while the property fails, and no step would make an executor fail without a local, discoverable fix.
The three warnings sit in one new piece of machinery, scripts/ci-projection and its two baselines (06-01 Step 0, 06-10 Task 2 and 3). They are cheap to close with a few sentences and are listed so that the orchestrator can fold them in as an erratum or the executor can record them as deviations.
Nothing in them can make a correctness claim lie: the projection is a cost estimate whose real measurement is the first CI run, which the plans already hand off.

## Mechanical checks run

- verify.plan-structure: all ten plans exit 0, valid true, errors [], warnings [], baseline_findings [] (25 tasks: 3,2,2,3,2,2,3,3,2,3; every task has files, action, verify, done). frontmatter.get parses must_haves, depends_on and files_modified of 06-10 (the blank line inside its files_modified list is harmless).
- files_modified equals the union of the task <files> in all ten (script). Entry counts: 01 20, 02 22, 03 12, 04 7, 05 15, 06 9, 07 17, 08 12, 09 12, 10 13. New in this round: scripts/core-boundary.allow and docs/ci-timings-b0.tsv in 06-01; scripts/ci-projection, tests/gate/ci-projection/, docs/ci-timings-final.tsv,
  docs/ci-timings-cut.tsv and docs/ci-timings-cut.txt in 06-10 (the two cut files are conditional but listed, so creating them is not a deviation).
- depends_on: 01 [], 02 [01], 03 [02], 04 [03], 05 [01,04], 06 [05], 07 [01,02], 08 [04,05], 09 [07,08], 10 [01..09]. Acyclic, no forward reference, waves 1..10, one plan per wave (every plan edits scripts/check), so no same-wave coupling can arise. The order-only edges (07 after 06, 08 after 07) are in
  preconditions, as before.
- The 25 <automated> blocks were extracted and run through sh -n, bash -n and dash -n: all clean (no output). Every line except the last of each block ends in && (script); no loop spans lines; the longest block line is 359 characters (06-05 Task 1); no block has a non-ASCII byte; no block
  contains || echo, || true or 2>/dev/null.
  The 06-10 Task 2 awk programs and the 06-01 baseline awk were run against synthetic input on this host (BSD awk): the pkg-install count prints n=0 on today's scripts/check, the B0 row test passes a 58-plus-2 file and fails an empty one.
- Stage and selftest names: every --stage name in a verify exists at HEAD or is registered by the same or an earlier task (public-api-negatives 06-01 T1, public-api T2, headless 06-04 T2, consumer-proof 06-06 T1, consumer-negatives T2, fuzz-replay 06-07 T3, bench-check 06-08 T3; ci-timings-controls, docs-claims,
  workflow, licences and the rest are at HEAD). Every --selftest name is added by the task that uses it or an earlier one (mutation-public-api-pin T1, -nm T2, mutation-pkg-rmsrc/-leak/-reloc/-allowlist 06-06 T2, mutation-fuzz-check-vacuous/-manifest 06-07 T3, mutation-ci-projection-cap and mutation-docs-lfm-pin 06-10).
  The stage count is 58 at HEAD (run_stage lines) plus seven new stages (public-api, public-api-negatives, headless, consumer-proof, consumer-negatives, fuzz-replay, bench-check) = 65; 06-10, 06-VALIDATION and the 540 s script agree.
- Stale-number scan: threat-id ranges and the D-280 numbering are consistent in all ten plans; two stale predecessor citations remain (info 1). ASCII: 0 non-ASCII bytes in the ten plans, 06-CONTEXT and 06-VALIDATION; no line of 400 or more (longest 399, in 06-VALIDATION). The only
  scratch-path matches (06-08 Task 2, 06-10 Task 3) are the patterns of greps that forbid such paths, and docs/ci-timings.md and 06-VALIDATION hold none today, so those two greps are green at the start.
- Requirement tick guard: .planning/REQUIREMENTS.md line 97 reads "- [ ] **INTG-01**", so the 06-10 verify pattern for a ticked box can match and the not-ticked assertion is not vacuous.
- estimate-check --calibrated (budget 100,000, confidence low, sample_count 0): 06-01 110k (1.1x, over), 06-07 110k (1.1x, over), 06-02 70k, 06-03 85k, 06-04 95k, 06-05 80k, 06-06 100k, 06-08 100k, 06-09 90k, 06-10 100k. Over budget is a warning by rule; both plans now carry an explicit
  acceptance and a named stop point (round 2 warning 5, below).
- Executed here (narrow, read-only, in the session scratch directory): nm -P -g, -P -u and -m on build/gate/libds_core.a (every data symbol is (__DATA,__const) or text, the undefined set is the memory builtins, ___chkstk_darwin, ___stack_chk_fail and ___stack_chk_guard); three tiny
  archives built with the host cc and ar (a clean const pointer table with -fPIC gives (__DATA,__const) and no undefined symbol; a writable initialised global gives (__DATA,__data); an extra duospool_ global is listed by nm -P -g; a function with a local array references the stack-protector pair), 0.15 s for all three; the allow-list parse and
  the comm -23 subtraction in scripts/core-boundary-check read.
- Not run (by instruction): the full gate, Docker, linux-repro, any build of the new targets. No Linux host here: the Linux statements below are inference. .planning/state.json was hashed before and after (unchanged).

## Round 2 resolution (every blocker and warning, against the plan text)

- Blocker 1, D-279 (b) false for equal times. Resolved by: D-281 in 06-CONTEXT. 06-07 T1: the predicate is "all events on port 1, no UP with DOWN, no LEFT with RIGHT, times strictly increase" and fails the exec otherwise; must_haves carry D-281 and say equal times must still give success
  or a typed refusal. T2: a seed with two port-1 events at one time (refused input.order) and a port-2 seed (refused input.port). T3: FUZZ_PREDICT with exactly three rows (valid, port 2, equal time); stage guard "fewer than three" and verify n == 3. Checked against src/core/io.c: the core
  refuses at < previous, and at == previous with port <= previous port; ports 2 to 5 have no pad; so the predictable set is exactly the one the plan states. The equal-time seed also catches a wrong (non-decreasing) predicate, because the replay under ASan and UBSan would fail the harness
  on its own prediction Status: resolved (info 4: the refusal names are not pinned).
- W1, stack-protector symbols. Resolved by: 06-01 T2: the archive keeps the protector; scripts/core-boundary.allow gains __stack_chk_fail and __stack_chk_guard on their own entries with a comment line giving the reason; allow file added to files_modified and to the task files; negatives
  per format with malloc (archive-undef-darwin and -linux); ok-stack-protector-darwin and -linux (the pair plus memcpy) must pass; the real gate-built archive run on the host and in the Linux part is the live check. Underscore handling is right: the Darwin spelling strips to the same name
  Status: resolved (info 5).
- W2, Linux section rule. Resolved by: 06-01 T2: a section is writable only with a non-zero Size; .data.rel.ro*, .rodata*, .text* never; COMMON stated as an nm notion, not an objdump section; canned ok-sections-linux (a gcc-style member with empty .data and .bss and a non-empty
  .data.rel.ro.local) must stay clean; three real tiny archives with the host cc and ar (extra global, writable global, clean const pointer table with -fPIC) give API_ARCHIVE_EXTRA, API_WRITABLE and a clean STATUS on every host. Feasible on macOS (measured above) and on the Linux images
  (cc, ar, nm and objdump from binutils, which the container and the hosted image carry); about 0.15 s Status: resolved.
- W3, 540 s rule. Resolved by: 06-01 Step 0 writes docs/ci-timings-b0.tsv from build/gate/results.tsv plus two measured @ rows (verified by awk: at least 58 stage rows and exactly 2 @ rows); 06-10 T2 adds scripts/ci-projection and eight mini-roots with a cap mutation; 06-10 T3 copies the
  final results.tsv, runs --auto and requires the PROJECTION_CI_S line (positive integer) and any CUT_ line to be in docs/ci-timings.md exactly; a cut needs a measured cut file and a note; the verify chain fails on exit 1 or 2 of the script Status: resolved in design; warnings 1 to 3
  concern the script's inputs, the measurement protocol and the control protocol.
- W4, single pkg-install call site. Resolved by: 06-06 T2 routes the four selftests through the same pkg_build_once helper and runs the mutated copy through the copy's own path, and says the helper is the only line the 06-10 count sees; 06-10 T2 counts non-comment lines with
  $here/pkg-install (exactly one) and with pkg_build_once (at least four). No other plan calls pkg-install from scripts/check (grep over 06-01..06-04 and 06-07..06-09: none) Status: resolved (info 2, info 6).
- W5, 06-01 and 06-07 scope. Resolved by: kept whole on purpose: both stop rules name the stop point (after 06-01 Task 2; after 06-07 Task 1), the numbers 06-11 and 06-12, and say why a second renumbering was not chosen; 06-10 names its own after Task 2; a third split goes to the
  orchestrator Status: accepted (info 7).
- W6, STATE.md. Resolved by: .planning/STATE.md now reads "Current Plan: 1" and "Total Plans in Phase: 10" (commit 8dd8f75) Status: resolved.

Round 2 info items folded in this round: 2 (06-10 now lists eight default Linux parts; 06-VALIDATION Linux row now names 06-02 gate-gcc), 3 (the nine CONSUMER_PROOF labels are named in the 06-06 action), 4 (the release-gcc dispatch, validation loop, usage and head comment are named in
06-05), 5 (06-01 says D-277 wins over any tidy-up and stops), 7 (the toy control passes when BENCH_OUTPUT_MISMATCH is among the printed codes and the exit is 1), 11 (one base, 483 s). Round 2 info 7 (the trace.dev pin), 8, 9 and 10 stand unchanged and are not re-raised.

## Review of the new machinery

scripts/ci-projection and its baselines (06-01 T1 Step 0, 06-10 T2 and T3):
- Existence in time: docs/ci-timings-b0.tsv is written and committed by 06-01 Task 1 (before any edit, from a full --timing run, with its own verify); docs/ci-timings-final.tsv is written by 06-10 Task 3 from the final full run; ci-projection exists after 06-10 Task 2, so Task 3 can run
  --auto. Neither file is typed: 58 rows of build/gate/results.tsv come from run_stage, and only the two @ rows are measured wall seconds
  that the executor appends. The script cannot authenticate them (no commit, date or load in the file), so authenticity is process, not mechanism (warning 2).
- Order hazard that the plans already close: every sh scripts/check run, including --stage runs, truncates build/gate/results.tsv, so a copy taken after a --stage run holds one row; the 65-row floor makes that a CIP_MIN_STAGES exit 2 instead of a silent low figure. Good. A copy taken after
  the later dash run is also a full run, so either is valid.
- Cap is not vacuous: the 06-10 Task 3 verify runs sh scripts/ci-projection --auto first in the && chain, so exit 1 (above 540) or exit 2 stops it; the over-no-cut and cut-over mini-roots and the mutation that deletes the rule-cap line make the rule load-bearing; a docs line must equal the
  script output. Boundary: no control sits at 540 or 541 (a > against >= slip is possible), which the executor's selftest does not cover; cheap to add.
- Formula: base + added gate seconds x 84 / 100 + added step seconds is the standard-precedence reading of the prose and the arithmetic is integer awk (portable to mawk, gawk and the macOS awk). 186 s CI against 221 s local for sanitizers (docs/ci-timings.md) is the stated ratio source,
  the base 483 s is the Phase 5.1 critical path in that file. See warnings 1 and 2 for what is not pinned.
- Mini-roots under tests/gate/ci-projection: the directory shape fits run_controls (case dirs, ok- prefix, one code per EXPECT, optional files reached through --dir), and the existing stage keeps its own flat files in tests/gate/ci-timings untouched. The checker protocol that run_controls
  enforces is not stated for this script (warning 3).
- D-282 and core-boundary-check: the allow file is read as comment lines skipped, first TAB field the name, an optional second field naming a platform; undefined symbols are subtracted with comm -23 against sorted whole names, so two added names can allow only those two exact names and
  cannot suppress any other finding. core-boundary-check compiles with -fno-stack-protector,
  so the names are inert there. The only widening is that a hand-written reference to __stack_chk_fail in src/core would now pass that check (info 5).
- pkg_build_once counting: the literal that 06-10 counts is $here/pkg-install, the repository's own spelling for calling a sibling script; the plans do not spell it in 06-06 (info 2). The selftests, the stage calls and the helper are described so that the count is exactly one.
- Real tiny archives: three cc plus ar builds, no network, about 0.15 s on this host, and no tool that the Linux images lack; the macOS nm output prints member header lines and blank lines for archives, which the checker must skip (an executor detail).
- FUZZ_PREDICT: three rows in the action, the stage guard, the verify (n == 3) and 06-VALIDATION; FUZZ_PLANT 3, FUZZ_HEX at least 4, FUZZ_PROMOTE 2 likewise consistent.

## Decision coverage (D-236..D-282)

D-236..D-280 are carried as in round 2 (same tasks, same verify strength; the table of round 2 holds). Changes and additions:

| Decision | Carried by | Verify strength |
|----------|------------|-----------------|
| D-247 (nm layer) | 06-01 T2 | strong on the static layers and the canned negatives; the section rule is proved on both formats and by real archives; the real archive on this host is the live check (D-282 makes it satisfiable) |
| D-266, D-279, D-281 | 06-07 T1, T2, T3 | the predicate, the equal-time seed and the replay of it under ASan and UBSan; a wrong predicate fails the replay (info 4 for what is not pinned) |
| D-275, D-278 | 06-01 Step 0, 06-06 T1, T2, 06-10 T2, T3 | the seven stages and nothing else; one install; the 540 s rule is mechanical with the three warnings below |
| D-282 | 06-01 T2 | strong: the pair is allowed on both formats, malloc still fails on both, the allow file carries the reason, the protector stays on |
| D-277 | neutrality diffs in 06-01, 06-03, 06-04, 06-07, 06-08, 06-09 | unchanged; 06-01 now says the contingency stops the plan |

## Criteria and requirements trace

| Criterion | Requirement | Plans | Completes | Status |
|-----------|-------------|-------|-----------|--------|
| 1 | RUN-01 | 06-02, 06-03, 06-04 | 06-04 | covered |
| 2 | PKG-01 | 06-01, 06-05, 06-06 | 06-06 | covered |
| 3 | CI-02 | 06-01, 06-02, 06-07, 06-09 | 06-09 | covered |
| 4 | PERF-01 | 06-08 | 06-08 | covered |
| 5 | INTG-01 | 06-10 | the verifier, by D-264 | covered (reproducer form; the verify asserts the box is unticked) |

Every requirement id of the five appears in some plan's requirements field. Tick rules unchanged from round 2.

## Warnings (these properties should hold; execution can proceed)

1. [verification_derivation; D-275, D-278; 06-10 Task 2 scripts/ci-projection and its mini-roots] The projection arithmetic is pinned by a control, and the script rejects inputs that would silently lower the figure.
   Evidence:
   - The formula is prose ("483 plus the added gate seconds times 84 divided by 100, rounded, plus the added step seconds"); (483 + added) x 0.84 is a possible misreading. Every mini-root EXPECT names one code. No control asserts a printed number, and the Task 3 verify checks only a
     positive integer and equality with the doc line that was copied from the same script,
     so a wrong formula passes every check.
   - Input gaps: no code covers a missing @clang-build or @gcc-build row in either file (ADDED_STEP_S would silently shrink); the verdict column is not required to be PASS (a stage that ERRORs early lowers the sum); a B0 stage absent from the final file is not named as a defect; the floor
     "fewer than 65 stage rows" does not say which file it applies to (B0 has 58 by design)
     or that @ rows are excluded; "a negative total is clamped to zero" does not say which total; the deltas are signed, so a stage that is faster in the final run offsets slower ones (see warning 2).
   Fix (one route): give ok-within an expected-output file with invented inputs and hand-computed numbers (for example ADDED_GATE_S=25 and PROJECTION_CI_S=504) compared byte for byte; add CIP_NUMERIC (or a new code) for a missing @ row, a non-PASS verdict and a B0 stage missing from the final
   file; say that the 65 floor applies to the final and cut files and excludes @ rows; add one mini-root at exactly 540 and one at 541.

2. [verification_derivation, economics; D-275; 06-01 Task 1 Step 0, 06-10 Task 3] B0 and final are comparable measurements, so the difference reflects the phase and not the host.
   Evidence:
   - ADDED_GATE_S sums final minus B0 over every stage, including the stages the phase never touches. docs/ci-timings.md shows those stages moving by tens of seconds with host load (sanitizers 146 to 216 s local, conformance 62 to 84 s, determinism 52 to 95 s; load average 17 to 24 in one
     run and 56 to 62 in another). B0 is taken at the start of 06-01 and the final run at the end of 06-10; the plans say to note the load and
     nothing more. At 84 percent a 50 s swing of the sanitizers stage alone moves the projection by 42 s, about the width of the 540 to 580 band the planner expects, so the rule can stop the plan or pass it on load alone.
   - The @ rows are the wall time of conformance-run run --preset gate-clang and gate-gcc, which build incrementally in build/gate-clang and build/gate-gcc. Whether those directories are cold, stale or warm is not said; the CI steps are cold, and 06-10 adds the two deltas although each
     step sits on a different job (conservative, info 8).
   - Nothing else (no run id, commit or date) ties a tsv to a run.
   Fix (one route): sum only the new stages and the named slower stages, or clamp each delta at zero; remove build/gate-clang and build/gate-gcc before both measurements; record the load in the SUMMARY next to each file (already asked) and, if the projection falls within about 40 s of 540,
   repeat the B0 measurement in the same session as the final one.

3. [task_completeness; 06-10 Task 2 against scripts/check run_controls and checker] The script follows the repository checker protocol, so its mini-roots run as controls.
   Evidence:
   - run_controls passes every case through the checker wrapper, which turns an exit 0 without an EXPECT_OK, STATUS or RECORDS line into CHECKER_DEAD (exit 2) and turns any exit 2 into HARNESS_ERROR; a checker answers --expect CODE with EXPECT_OK and exit 0 when the observed codes match (core-boundary-check, line 284).
   - 06-10 Task 2 lists the output lines ADDED_GATE_S=, ADDED_STEP_S=, PROJECTION_CI_S=, the exit codes 0, 1 and 2 and an --expect option, but no STATUS line and no EXPECT_OK, and it makes malformed input exit 2. As written, the ok- cases print no marker, and the three exit-2 cases
     (empty-seconds, non-numeric, zero-stages) are harness errors rather than controls unless --expect maps them to exit 0.
     The Task 2 read_first lists no analog checker and no run_controls. 06-01's public-api-check spells all of this out; this script does not.
   - The first run of the Task 2 verify would be red (ERROR for the stage) and is fixable in place, so this is a warning; it is the one place where the plan text is less specific than its own analogs.
   Fix (one route): add a sentence that scripts/ci-projection prints STATUS ci-projection ok on a clean run, answers --expect CODE with EXPECT_OK and exit 0 for any detected code including the exit-2 class, and add run_controls and scripts/core-boundary-check to the read_first.

## Info

1. Two stale predecessor citations (D-280 numbering): 06-05 loads 06-03-SUMMARY.md and its precondition says "06-01 and 06-03 are committed" while depends_on is [06-01, 06-04] and its checks (grep headless scripts/check) need 06-04; 06-08 says "06-03 and 06-05 are committed (06-07 by
   order)" with depends_on [06-04, 06-05]. The checks are right; the prose and the SUMMARY a 06-05
   executor reads should be 06-04's.
2. Labels and literals that only a verify spells: HEADLESS_XOPT (06-06 T1 verify and 06-VALIDATION, not the action; the round 2 info 3 class), the literal $here/pkg-install that 06-10 counts, and the text target ds_bench that 06-10 greps for in scripts/check (06-08 says only that the stage
   builds ds_bench in the gate preset). Each is self-correcting at the first run; naming them in the owning action removes the iteration.
3. 06-VALIDATION: the header still reads D-236..D-280, there is no row for D-281 or D-282, and it says 16 header negatives (15 negatives plus ok-minimal; round 2 info 2).
4. FUZZ_PREDICT replays the three seeds and requires script-ok, but the refusal names (input.order for the equal-time seed, input.port for the port-2 seed) are not pinned in the REPLAY line or the stage, and no control shows the success-prediction branch alive. D-281 is enforced by the
   replay (a non-decreasing predicate would fail on the equal-time seed); a seed typo, or a dead branch, would not be seen.
5. D-282 entries in the shared allow file: unscoped (the guard symbol is not referenced on x86_64 Linux, harmless), inert in core-boundary-check because it compiles with the protector off, and a hand-written __stack_chk_fail in src/core would now pass that check. Keep the reason on its own
   comment line: a comment after a TAB on an entry line is read as a platform name and drops the entry on every host.
6. 06-06 T1 moves the prefix for the relocation step, and the prefix is now shared by headless, consumer-proof and consumer-negatives (D-278). Say that the step works on a copy or moves it back, also on failure; the full gate before the 06-06 Task 1 commit would show it, a stage run alone would not.
7. 06-01 Task 2 is the heaviest single unit of the phase (wrapper, CMake target, boundary check over src/api, the nm layer, about 13 more mini-roots in two formats, three real archives, the stage and a selftest) and the declared split point comes after it; there is no named cut inside it
   (wrapper and boundary check first, nm layer second).
8. @clang-build and @gcc-build are summed although the two steps sit on different CI jobs and only the job on the critical path pays its own delta: the figure is conservative by up to the smaller delta.
9. Dimension 8 is skipped by its rule (no RESEARCH.md); 8a and 8e hold; 8f is not scored (no probe, no <fails_when>, as in Phases 5 and 5.1). Dimensions 7c, 11 and 12 are skipped (no RESEARCH.md map, no open questions file, no PATTERNS.md). CLAUDE.md compliance: authored fixtures only, no
   new dependency beyond the owner-recorded pkgconf, the core boundary kept (the runner and the wrapper sit outside src/core).

## Structured issues

```yaml
issues:
  - plan: "06-10"
    task: 2
    dimension: verification_derivation
    severity: warning
    required_property: >-
      The projection arithmetic is pinned by a control, and inputs that would silently lower the figure (a missing @ row,
      a non-PASS verdict, a missing B0 stage) are rejected
    description: >-
      The formula is prose; mini-root EXPECT files name codes only; the verify checks a positive integer and equality with a
      doc line copied from the same script, so a wrong formula passes. No code covers a missing @clang-build or @gcc-build
      row, a non-PASS verdict or a missing stage; the 65-row floor does not say which file or whether @ rows count
    fix_hint: >-
      an expected-output file for ok-within with hand-computed numbers; new rejection codes; state the floor's scope;
      mini-roots at 540 and 541
  - plan: "06-01"
    task: 1
    dimension: verification_derivation
    severity: warning
    required_property: >-
      B0 and the final run are comparable measurements, so the difference reflects the phase and not host load or
      build-directory state
    description: >-
      The sum of final minus B0 over every stage includes stages the phase never touches, which docs/ci-timings.md shows
      moving by tens of seconds with load; B0 and final are separate sessions; the @ rows time conformance-run on build
      directories of unspecified warmth; at 84 percent a 50 s swing of one stage is 42 s of the projection
    fix_hint: >-
      sum new and named stages only or clamp deltas at zero; remove the two preset build directories before both
      measurements; repeat B0 beside the final run when the figure is near 540
  - plan: "06-10"
    task: 2
    dimension: task_completeness
    severity: warning
    required_property: >-
      scripts/ci-projection follows the checker protocol that run_controls and the checker wrapper enforce
    description: >-
      run_controls needs a STATUS or EXPECT_OK marker on exit 0 and treats exit 2 as a harness error; the task specifies
      neither, and its three malformed-input mini-roots exit 2 by design, so they are controls only if --expect converts
      them to exit 0
    fix_hint: >-
      state STATUS ci-projection ok and the --expect semantics; add run_controls and an analog checker to read_first
  - plan: "06-05"
    dimension: task_completeness
    severity: info
    required_property: "predecessor citations match depends_on"
    description: >-
      06-05 loads 06-03-SUMMARY and says 06-03 is committed with depends_on [06-01, 06-04]; 06-08 says 06-03 with
      depends_on [06-04, 06-05]
    fix_hint: "cite 06-04"
  - plan: "06-06"
    task: 1
    dimension: task_completeness
    severity: info
    required_property: "labels and literals that a verify reads are named in the owning action"
    description: >-
      HEADLESS_XOPT; the $here/pkg-install spelling that 06-10 counts; the text target ds_bench that 06-10 greps
    fix_hint: "name them in 06-06 T1, the 06-06 helper text and 06-08 T3"
  - plan: "06-VALIDATION"
    dimension: task_completeness
    severity: info
    required_property: "the validation contract names every ruling"
    description: "header says D-236..D-280; no D-281 or D-282 row; 16 header negatives against 15 plus ok-minimal"
    fix_hint: "align"
  - plan: "06-07"
    task: 3
    dimension: verification_derivation
    severity: info
    required_property: >-
      the equal-time and port-2 seeds are shown to be refused with their named codes and the prediction branch is shown alive
    description: "FUZZ_PREDICT requires script-ok only"
    fix_hint: "print the push status in the REPLAY line or add a harness plant for the prediction"
  - plan: "06-01"
    task: 2
    dimension: context_compliance
    severity: info
    required_property: "the D-282 allowance does not widen core-boundary-check beyond the two named symbols"
    description: >-
      exact-name subtraction, inert under -fno-stack-protector; a hand-written call to __stack_chk_fail in src/core
      would pass
    fix_hint: "keep the reason on its own comment line"
  - plan: "06-06"
    task: 1
    dimension: key_links_planned
    severity: info
    required_property: "a stage does not leave the shared prefix moved"
    description: "the relocation step moves the prefix that three stages share"
    fix_hint: "run it on a copy or move back, also on failure"
  - plan: "06-01"
    dimension: scope_sanity
    severity: info
    required_property: "the heaviest task has a named cut"
    description: "Task 2 is the largest unit; the split point is after it"
    fix_hint: "name wrapper plus boundary check, then the nm layer"
  - plan: "06-10"
    task: 3
    dimension: verification_derivation
    severity: info
    required_property: "one critical-path job pays one step delta"
    description: "@clang-build and @gcc-build deltas are summed across jobs"
    fix_hint: "use the larger or document the conservatism"
  - plan: "phase"
    dimension: nyquist_compliance
    severity: info
    required_property: "Dimension 8 scored"
    description: "skipped by rule (no RESEARCH.md); 8a and 8e hold; 8f not scored"
    fix_hint: "none"
```

## Recommendation

PASS. Execute 06-01 to 06-10 in wave order.
- No blocker: the round 2 blocker is closed by D-281 and the 06-07 text, and the other six round 2 items are resolved or explicitly accepted.
- The three warnings are one short erratum to 06-10 Task 2 (the checker protocol, an expected-output control, the input rejections and the floor's scope) and a protocol sentence in 06-01 Step 0 and 06-10 Task 3 (cold build directories for the two @ rows, the delta rule). If the
  orchestrator prefers not to edit, the executors should record them as deviations and apply them when they reach those tasks; the 540 s figure is an estimate in any case and the first CI run is the real measurement.
- The nine info items need no action before execution; items 1 and 2 are one-word edits if a planner pass happens anyway.
