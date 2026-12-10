---
phase: quick-261201-uqm
plan: 01
type: execute
wave: 1
depends_on: []
files_modified:
  - scripts/check
autonomous: true
requirements: [V1-AUDIT-WARNING-1]
estimate:
  tokens: 60000
  raw_tokens: 40000
  tasks: 3
  confidence: low

must_haves:
  truths:
    - "A full `sh scripts/check` run whose run_stage list lacks a stage_* function that scripts/check defines prints a distinct line CHECK_STAGE_NOT_RUN <function> and then CHECK RESULT FAIL, exit 1."
    - "The expected stage set is read from the stage_* function definitions in scripts/check itself, so it is independent of the run_stage lines and of docs/ci-timings-final.tsv."
    - "--stage NAME runs are unchanged: the inventory comparison runs only on a full run."
    - "A selftest mutation (mutation-stage-inventory) deletes one run_stage line from a copy and proves CHECK RESULT FAIL; deleting the tagged verdict line as well proves it is that line that catches it (PASS again)."
    - "A must-fail control inside the existing named-controls stage proves the comparison reports a missing stage, reports none for a complete list, and reports NO_STAGE_FUNCTIONS for a file with no stage functions."
    - "Full-gate runtime is unchanged: the comparison is one awk pass over scripts/check; the control is a few awk passes over a canned file."
  artifacts:
    - path: "scripts/check"
      provides: "inventory_missing, ran_fns bookkeeping in run_stage, tagged verdict line, inv_control, selftest mutation-stage-inventory"
  key_links:
    - from: "scripts/check"
      to: "scripts/check"
      via: "run_stage appends the stage function to ran_fns; the verdict compares ran_fns with the stage_* definitions found by inventory_missing"
---

<objective>
Make the `scripts/check` verdict fail closed on its own stage inventory (v1 milestone audit WARNING 1, `.planning/milestones/v1-MILESTONE-AUDIT.md`): deleting a `run_stage` line must produce `CHECK RESULT FAIL`, not `CHECK RESULT PASS`.

Purpose: core value is evidence that a gate cannot pass vacuously. Today 65 `stage_*` functions are registered by 65 `run_stage` lines, but the 65 floor lives only in `docs/ci-timings-final.tsv` (read by `ci-projection`), so a silently dropped stage still prints PASS.
Output: one edited file, `scripts/check`: runner bookkeeping, a new verdict failure line, a must-fail control, and a selftest mutation.
</objective>

<execution_context>
@~/.claude/gsd-core/workflows/execute-plan.md
@~/.claude/gsd-core/templates/summary.md
</execution_context>

<context>
@.planning/STATE.md
@AGENTS.md
@.claude/CLAUDE.md
@scripts/check

Facts verified while planning (HEAD):
- `scripts/check` is POSIX sh plus awk, `set -eu`, `LC_ALL=C`. `here` is the scripts directory, `root` its parent, `tmp` a mktemp dir.
- `run_stage NAME FUNCTION` is defined at about line 4896; it returns early when `only_stage` is set and differs from NAME, sets `stage_ran=1`, runs the function, appends to `build/gate/results.tsv`. The 65 `run_stage` calls are at about lines 4961-5025; the verdict is at about lines 5027-5043. `only_stage=""` and `stage_ran=0` are initialised at about lines 4927-4928.
- 65 column-0 definitions match `^stage_[a-z0-9_]*()` and 65 lines match `^run_stage ` [HEAD=65 EXPECT=65 for both; both must stay 65].
- Selftest mutations live in `selftest()` (about lines 2287-4890), each guarded by `if st_want NAME; then st_ran=1 ...`, printing `SELFTEST NAME PASS` or `SELFTEST NAME FAIL (...)` and setting `failed=1`. The last mutation is `mutation-bench-lint-rates`, followed by the usage-error line for an unmatched NAME. The `mutation-run-controls` mutation (about line 2356) is the pattern for a mini root: `mini="$tmp/selftest/mini"`, `cp -R "$here" "$mini/scripts"`, run `sh "$mini/scripts/check"`; there the copy's `root` is `$mini`, so its `build/gate` is made inside the mini root and the real tree is not touched. Pattern for tagged-line deletion: line-end tag, `grep -c` before/after, `grep -v ... > .mutated`, `mv`.
- Tokens that a selftest greps for must not appear in an unanchored form in the selftest's own lines: use `$`-anchored or `^`-anchored patterns, or build the token from two pieces (as `mutation-run-controls` does).
- Controls live inside existing stages (for example `lc_nosha_control` called by `stage_licence_negatives`, printing `CONTROL BROKEN ...`). `stage_named_controls` (about line 2063) is the host for this plan's control; adding a call there adds no stage, so the 65 count and `docs/ci-timings-final.tsv` are untouched.
</context>

<tasks>

<task type="tracer">
  <name>Task 1: Compare registered stages with defined stage functions in the full-run verdict</name>
  <files>scripts/check</files>
  <action>
Edit `scripts/check` in four places. Use Edit, scoped replacements only.

1. Define a function `inventory_missing SCRIPT RANLIST` in the runner section, just above the comment block of `run_stage`. It runs one awk program over SCRIPT. RANLIST is passed with `-v` as a space-separated word list and split into a set. For every line that begins at column 0 with `stage_` followed by `[a-z0-9_]+`, optionally spaces, then `[(][)]` (use this bracket form, not escaped parentheses, for mawk/gawk/BWK portability), take the leading identifier with `match` and `substr`, count it as defined, and print it on its own line if it is not in the set. In the END block, when zero stage functions were defined print exactly `NO_STAGE_FUNCTIONS` (a gate that finds no stages to expect must not pass vacuously). Comment line above the function states the contract: the expected set comes from the function definitions, never from the run_stage lines, so a deleted run_stage line is visible (v1 audit WARNING 1).

2. Initialise `ran_fns=""` next to `stage_ran=0` (just above the argument loop).

3. In `run_stage`, immediately after `stage_ran=1`, append the function name: `ran_fns="$ran_fns $fn"`. The append is after the `only_stage` early return, so it records only stages that actually executed; the comparison is gated to full runs below.

4. In the verdict, after the `if [ -n "$only_stage" ]; then ... fi` block and before the `errs`/`fails` checks, add two lines. First: `inv_miss=$(inventory_missing "$here/check" "$ran_fns") || { echo "HARNESS_ERROR cannot read the stage inventory" >&2; exit 2; }`. Second, a single physical line ending with the exact trailing tag `# rule-stage-inventory` (single line so the selftest can delete it cleanly and leave valid sh): `[ -z "$inv_miss" ] || { for im in $inv_miss; do echo "CHECK_STAGE_NOT_RUN $im"; done; fails=$((fails + 1)); }   # rule-stage-inventory`. The new failure line is distinct from `CHECK <stage> FAIL`. The existing `fails > 0` branch then prints `CHECK RESULT FAIL` and exits 1. Because it is before the `errs` check, a harness error (exit 2) still wins, as today.

Also extend the header comment of `scripts/check` (the stdout/exit lines near the top) with one line: a full run also prints `CHECK_STAGE_NOT_RUN <function>` for every stage_* function defined in this file that no run_stage line ran, and fails per D-30 fail-closed intent (no D-ID invented; cite "v1 audit WARNING 1" only). Do not alter the 65 run_stage lines, any stage function, or `docs/ci-timings-final.tsv`.

Do not use the tag literal anywhere else, and keep every other line that mentions it from ending in that literal, so a `$`-anchored grep matches exactly the one verdict line.
  </action>
  <verify>
    <automated>sh scripts/check --stage ledger-entries && test "$(grep -c '^stage_[a-z0-9_]*()' scripts/check)" = 65 && test "$(grep -c '^run_stage ' scripts/check)" = 65 && test "$(grep -c '# rule-stage-inventory$' scripts/check)" = 1</automated>
  </verify>
  <done>--stage runs behave as before (exit 0, one CHECK line); the stage and run_stage counts are still 65 [HEAD=65 EXPECT=65]; exactly one line ends with the verdict tag [HEAD=0 EXPECT=1]. The end-to-end proof of the failing verdict is Task 3.</done>
</task>

<task type="auto" tdd="true">
  <name>Task 2: Must-fail control for the inventory comparison inside the named-controls stage</name>
  <files>scripts/check</files>
  <behavior>
    - Complete ran list over a canned file of three stage functions: no output.
    - Ran list missing the middle function: output is exactly that function name.
    - Empty ran list: all three names, in file order.
    - Canned file with no column-0 stage function (only an indented definition and a commented one): output is exactly NO_STAGE_FUNCTIONS.
  </behavior>
  <action>
Add a function `inv_control` immediately above `stage_named_controls()` with a comment block in the style of `lc_nosha_control`: it states the contract, "returns 0 when the control holds", and that the live wiring of the verdict is proven by the selftest mutation-stage-inventory.

Body: write a canned script `$tmp/inv-ctl.sh` with printf: three column-0 definitions named `stage_aa`, `stage_bb`, `stage_cc` (each `NAME() {` on one line followed by a closing brace line), plus an indented definition line of a fourth name and a commented-out fifth definition line, both of which must be ignored. Write a second canned file `$tmp/inv-ctl-none.sh` holding only the indented and commented lines. Then call `inventory_missing` four times per the behavior block, capture each result with command substitution, and compare with `[ "$x" = "..." ]` (use `printf` to build the expected multi-line value for the three-name case, via a command substitution of printf with embedded newlines so trailing-newline stripping matches). Return 1 on the first mismatch, 0 otherwise. Variable names carry the `ic_` prefix to avoid clobbering globals (`r`, `exp`, `d`, `name`, `fn` are used by the runner).

In `stage_named_controls`, just before the final `return "$nc_rc"`, add: if `inv_control` does not return 0, print `CONTROL BROKEN stage-inventory (the comparison of defined and run stages did not report a missing stage, or reported one for a complete list)` and set `nc_rc=1` when it is 0 (do not downgrade an existing 2). Per D-58 style this is a control inside an existing stage, not a new stage: do not add a run_stage line and do not rename any function with a stage_ prefix.

Naming: `inv_control` and `inventory_missing` must not begin with `stage_` (that would change the expected set and the 65 count).
  </action>
  <verify>
    <automated>sh scripts/check --stage named-controls</automated>
  </verify>
  <done>`sh scripts/check --stage named-controls` exits 0 and prints `CHECK named-controls PASS`; the stage and run_stage counts are still 65 [HEAD=65 EXPECT=65]; temporarily making `inventory_missing` print nothing (scratch copy only, not committed) turns the stage into `CONTROL BROKEN stage-inventory`, exit 1 (the executor confirms once on a scratch copy by editing the copy under `$TMPDIR`, never the tree).</done>
</task>

<task type="auto">
  <name>Task 3: Selftest mutation mutation-stage-inventory proving a deleted run_stage line turns the verdict red</name>
  <files>scripts/check</files>
  <action>
Add a new block to `selftest()` as the last mutation, directly above the line that turns an unmatched selected NAME into a usage error (after the `mutation-bench-lint-rates` block). Follow the existing shape: `if st_want mutation-stage-inventory; then st_ran=1 ...`, a comment above in the style of its neighbours, and `SELFTEST mutation-stage-inventory PASS` or `SELFTEST mutation-stage-inventory FAIL (alive $st_alive, ...)` with `failed=1`.

Design (the full gate must not run inside a selftest): build a mini root `mini="$tmp/selftest/mini-inv"` (rm -rf, mkdir -p, `cp -R "$here" "$mini/scripts"`). In the copy, stub out the stage execution so a full run is instant while the runner, the bookkeeping and the verdict stay the real code: replace the one line of `run_stage` that reads `if "$fn" > "$tmp/out" 2>&1; then rc=0; else rc=$?; fi` with `rc=0` using sed into a `.mutated` file and `mv`, and require by `grep -c` (anchored with `^  if "\$fn" > `) that the stub line count goes 1 then 0, so a refactor of run_stage fails the selftest loudly instead of running the real gate. Then three runs of `sh "$mini/scripts/check"` (full run, no arguments), each capturing the exit status and output to `$tmp/st.out`:

(1) Alive, unmutated stubbed copy: exit 0, output has `CHECK RESULT PASS`, and no line starting with `CHECK_STAGE_NOT_RUN`. This also proves the stubbed full run itself reaches the verdict.
(2) Delete the single line `run_stage consumer-negatives stage_consumer_negatives` from the copy with `grep -v` on a `^...$` anchored fixed text and require the count goes 1 then 0. The run must exit 1, print `CHECK RESULT FAIL`, and print the line `CHECK_STAGE_NOT_RUN stage_consumer_negatives`. This is the user-visible requirement: a deleted run_stage line produces FAIL.
(3) Additionally delete the tagged verdict line from the copy (`grep -v '# rule-stage-inventory$'`, count goes 1 then 0). The same run must now exit 0 with `CHECK RESULT PASS`: proof that the tagged line, and nothing else, is what catches the deleted stage.

PASS only when every one of those holds; the FAIL message reports the alive flag, the before/after counts and the exit codes. Because the patterns that match script text are `^`- or `$`-anchored, the selftest's own lines (which start with other text and end with a quote or paren) are not matched by them.

Finally run the verification of this plan once each, in this order, and record the results in the SUMMARY: `sh scripts/check --selftest mutation-stage-inventory`, then the full `sh scripts/check` (slow; run in the background once and read the result), then the full `sh scripts/check --selftest` (run once). Do not push.
  </action>
  <verify>
    <automated>sh scripts/check --selftest mutation-stage-inventory</automated>
  </verify>
  <done>`sh scripts/check --selftest mutation-stage-inventory` prints `SELFTEST mutation-stage-inventory PASS` and `SELFTEST RESULT PASS`, exit 0. The full `sh scripts/check` ends `CHECK RESULT PASS` with 65 `CHECK <stage> PASS` lines and no `CHECK_STAGE_NOT_RUN` line, and its runtime is within noise of before. The full `sh scripts/check --selftest` ends `SELFTEST RESULT PASS` with no `SELFTEST ... FAIL` line. `docs/ci-timings-final.tsv` and every `run_stage` line are byte-identical to HEAD (git diff on scripts/check shows only added lines plus the stage_ran/ran_fns edits).</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| gate script text to verdict | The script's own text decides what is expected; an edit that removes a stage is the failure being guarded against |
| selftest scratch copy | Mutations run on a copy under `$tmp`, never on the real tree |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-quick-01 | Tampering | run_stage list in scripts/check | high | mitigate | expected set read from stage_* definitions by inventory_missing; deleted run_stage line yields CHECK_STAGE_NOT_RUN and CHECK RESULT FAIL; proven by mutation-stage-inventory (runs 2 and 3) |
| T-quick-02 | Tampering | removal of a stage function and its run_stage line together | medium | accept | both gone is a visible diff to a reviewed file; the floor of 65 in docs/ci-timings-final.tsv (ci-projection) remains the second, independent check for that case |
| T-quick-03 | Repudiation | vacuous pass if no stage functions are found | medium | mitigate | NO_STAGE_FUNCTIONS is reported and fails the verdict; covered by the inv_control case with no definitions |
| T-quick-04 | Denial of Service | selftest running the real gate | low | mitigate | stage execution stubbed in the scratch copy (line count asserted 1 then 0) so the run is instant |
| T-quick-SC | Tampering | npm/pip/cargo installs | high | accept | no packages are installed by this plan; no install tasks, so no package-legitimacy checkpoint applies |
</threat_model>

<verification>
- `sh scripts/check --selftest mutation-stage-inventory` prints PASS.
- `sh scripts/check --stage named-controls` and `sh scripts/check --stage ledger-entries` pass (full-run-only comparison, --stage unchanged).
- Counts: stage_ definitions 65 and run_stage lines 65 [HEAD=65 EXPECT=65]; tag line count [HEAD=0 EXPECT=1].
- Once at the end: full `sh scripts/check` (CHECK RESULT PASS, 65 stages) and full `sh scripts/check --selftest` (SELFTEST RESULT PASS).
</verification>

<success_criteria>
A deleted run_stage line can no longer yield CHECK RESULT PASS; the expectation is derived from the stage_* definitions in scripts/check, covered by an in-gate must-fail control and a selftest mutation that deletes a run_stage line and demands FAIL, with no new stage and no added heavy work in the full gate.
</success_criteria>

<output>
Create `.planning/quick/261201-uqm-make-scripts-check-fail-closed-on-its-st/261201-uqm-SUMMARY.md` when done
</output>
