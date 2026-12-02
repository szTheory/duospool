---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 02
subsystem: runner-input-script
tags: [run, dsin, input-script, parser, closed-error-set, refusal-table, coverage-kind, twin, drift-control, d-256, d-257, d-276, d-277, t-06-05, t-06-06, t-06-07]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-01 (the provisional public header, the archive target and the public-api stage; this plan touches none of them)
  - phase: 03-huc6280-cpu-bus-timer-interrupts-and-2-button-pad
    provides: the input schedule of the core (DS_INPUT_MAX, DS_PORT_COUNT, the CD BIOS mask layout), the TOML pad scripts, conformance-flatten --inputs and the INPUT rows the runner loads
provides:
  - src/runner/script.h and script.c, ds_script_parse, the one C parser of the .dsin input script (pure, total, no library number or string function)
  - src/runner/script_refusals.def, the closed set of 13 error codes
  - tests/conformance/scriptkinds.c with the kinds script_parse, script_refusal_coverage (deferred) and script_twin
  - cases script_parse_rows, script_refusal_coverage, five script_twin_pad_2btn_* twins and the two drift controls, all in REQUIRED
  - five .dsin twins of the pad scripts under tests/conformance/inputs
affects: [06-03, 06-04, 06-07, 06-10]

requirements-completed: []
requirements-advanced: [RUN-01, CI-02]

actuals:
  tokens: 20000
  tasks: 2
  commits: 2
plan_head_before: bc150404edf190cb80e1df57030bfe4e3d3d9cfe
plan_head_after: b8477357938391769ecd88d6f745a9c262b2a9cd

tech-stack:
  added: []
  patterns:
    - "A hand-written parser of user text is total by construction: an explicit length, no terminator assumed, a fixed order of passes (size, bytes, CR, line length, header, lines, count, end, trailing), numbers read digit by digit with the room that is left divided, never a wider type, and no function of the C library for numbers or strings"
    - "Two parsers of one format are kept honest by a twin comparison against the older parser, field by field, plus drift controls that perturb the parse in memory and pass only when the comparator reports exactly that difference"
    - "A closed error set is a .def read through X-macros by the parser, its name table and the coverage kind, and the coverage kind (deferred, D-86 pattern) requires every code observed at least twice by the table"

key-files:
  created:
    - src/runner/script.h
    - src/runner/script.c
    - src/runner/script_refusals.def
    - tests/conformance/scriptkinds.c
    - tests/conformance/cases/script_parse_rows.toml
    - tests/conformance/cases/script_refusal_coverage.toml
    - tests/conformance/cases/script_twin_pad_2btn_correct.toml, _glitch, _late, _none, _wrong
    - tests/conformance/cases/script_twin_drift_move.toml, script_twin_drift_drop.toml
    - tests/conformance/inputs/pad_2btn_correct.dsin, _glitch, _late, _none, _wrong
  modified:
    - CMakeLists.txt, tests/conformance/runner.c, tests/conformance/runner.h, tests/conformance/REQUIRED

key-decisions:
  - "06-02: the pass order of D-256 is size, bytes outside 0x20 to 0x7E other than LF and CR, carriage returns, line length, header, event lines, event count, end line, trailing text, and the first error found is the one reported"
  - "06-02: the last segment of a buffer that does not end in LF is a line for the byte and length passes and never an event line, so a script that stops there is no_end (or trailing when end came before it); no_end carries the line number of the LF count plus one"
  - "06-02: a field that is not made of digits is the error of its own field (number for AT, port for PORT, button for a token); the structure of the line (syntax) is judged first"
  - "06-02: the limits of a script are tied to the core's by static asserts in script.c (which includes ds_core.h), not in script.h, so the header keeps to stddef and stdint"
  - "06-02: script_refusal_coverage requires every code observed by at least two script_parse rows (the boundary and one past it), not only one"

duration: about 55 minutes wall on a shared host at load 11 to 38
completed: 2026-11-15
---

# Phase 6 Plan 02: The .dsin parser, its closed error set, the table-driven refusal kind and the twins Summary

**One pure and total C parser of the .dsin input script with 13 closed error codes and a fixed pass order, a literal table of 128 rows (753 assertions) that observes every code at least twice at the exact boundaries of its limits, and five hand-transcribed .dsin twins of the pad scripts compared field by field with the awk
flattener rows on every gate run, with two drift controls that show the comparator able to fail. No library number parsing, no machine behaviour change. Every green here is E0 repeatability.**

## Performance

- 2 tasks, 2 commits in bc15040..b847735 (22 files, 1280 insertions, 2 deletions). The files changed are exactly the plan's files_modified set. `src/core`, `src/text`, `ledger`, `tests/conformance/golden`, every TOML input script, the flattener, input-rules.awk and every script under `scripts/` are untouched (D-277: no DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION, ds_text format or golden change).
- The stop rule did not fire: the corpus is green and `grep -E '(strto|scanf|atoi|atol)' src/runner/script.c` is empty. No evidence of context pressure, repetition or truncated output appeared after Task 1, so the named split (06-11 taking the twins) was not used.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | b26abf7 | script.h, script.c, script_refusals.def, scriptkinds.c (script_parse, script_refusal_coverage), the CMake wiring, runner.c and runner.h registration, two cases and their REQUIRED lines |
| 2 | b847735 | the five .dsin twins, kind script_twin, the five twin cases and two drift controls, seven REQUIRED lines |

## The pass order (script.c, pinned by the precedence rows)

1. size: a length above 65,536 is too_large at line 0 (exactly 65,536 passes this pass)
2. bytes: any byte outside 0x20 to 0x7E other than LF and CR is non_ascii at its line (NUL, TAB, 0x7F and every byte from 0x80 included; CR is deliberately outside the class so the next pass sees it)
3. carriage returns: the first CR is cr (a CRLF file is cr at line 1)
4. line lengths: more than 160 characters, the LF not counted, is line_too_long
5. header: line 1 is exactly `duospool-input 1` (an empty buffer is header at line 1)
6. event lines in order up to the first line that is exactly `end`: structure first (an empty line, a leading, trailing or doubled space, fewer than three fields: syntax), then AT (number), PORT (port), then the button tokens left to right (button, duplicate_button)
7. event count against min(cap, 1,024): too_many at the line of the first event past the limit
8. end line: none terminated by LF is no_end (a missing final LF is this case), the line being the number of LF bytes plus one
9. any text after the end line is trailing, at the line after it

Planner choices where the context was silent (all pinned by rows): an unterminated last segment is never an event line; a field that is not digits is the error of its own field; PORT and AT accept leading zeros as digits (`01`, a 20-digit AT of zeros and a one); code 0 has no name (the name function returns NULL for it as for
any code that is not a row); on a refusal `*n` is 0 and the entries of the event array below the limit may have been written and mean nothing (documented in script.h); NULL buffer is an empty buffer, NULL event array is a cap of 0, NULL count and error pointers are allowed.

## The row table by code (script_parse_rows: 128 rows, 753 assertions, E0)

| Code | Rows | Boundaries and notes |
|------|------|----------------------|
| accepted | 17 | all eight buttons both orders, none alone, the 20-digit maximum 18446744073709551615 and one below, a 20-digit AT of leading zeros, five ports, an equal or decreasing time and UP with DOWN (the core's business), 1,024 events (also with cap 1,024), a cap of 3 with 3 events |
| too_large | 3 | 65,537 and 65,538 bytes; 65,536 bytes passes the pass (the row is trailing at line 3) |
| header | 12 | empty buffer, LF only, version 2 and 10, capital D, trailing space, no version, a prefix, the end line as header, an event first, a 160-character header line of the wrong text |
| non_ascii | 11 | NUL, TAB, 0x7F, 0x1F, 0x80, UTF-8, in the header, after end; 0x7E is not this error |
| cr | 5 | CRLF file (line 1), line 2, inside a line, a lone CR after end |
| line_too_long | 6 | 160 characters pass (the row is syntax), 161 do not; after an event; an unterminated last line; after end; the header line at 161 |
| syntax | 18 | empty line, one field, no button list, leading, trailing and doubled spaces, only a space, `end ` and `END` and `xend`, a tilde, and the precedence rows |
| number | 11 | 18446744073709551616 and ...625, twenty nines, 21 digits, 21 zeros, letters, negative, hex, a decimal point, a digit then a letter |
| port | 8 | 0, 00, 6, 10, a letter, negative, 26 digits (no overflow) |
| button | 10 | unknown, capital, iii, a prefix, a bad second token, none beside another token (three forms) |
| duplicate_button | 6 | run twice, i ii i, up up, a ninth token, left run left, and the token-order precedence row |
| too_many | 6 | 1,025 and 2,000 events (line 1,026), a cap of 3 with 4 events (line 5), a cap of 1 with 2 events, and the precedence rows |
| no_end | 7 | after an event, header only with and without LF, `end` without final LF, an unterminated event and an unterminated bad event (not a syntax error), an unterminated end after events |
| trailing | 8 | text, an empty line, a second end, an unterminated tail, an event, a bad line (not parsed) after end, 160 characters after end, 65,536 bytes |

19 of the 128 rows are named `prec_*`: one per adjacent pair of passes (size over bytes, bytes over cr both ways round, cr over length, length over header, header over lines, first bad line wins, syntax over number and port, number over port, port over button, token order for button against duplicate_button, lines over count,
count over no_end and trailing, syntax over no_end). Beyond the table: a cap of 0, a NULL event array, a NULL count and error pointer, events never written past the cap (a sentinel check), a NULL buffer, a buffer cut at the header and its LF, and the 13 names round trip by hand-written strings. Every row is parsed twice with
different poison in the event arrays and must give an identical result.

`script_refusal_coverage` (deferred, D-86 pattern) requires every .def member observed by at least two rows, no gap in the name table and the limits 65,536, 1,024, 160 and five ports; 29 assertions, green.

## Mutation checks seen red (local, throwaway, source restored byte for byte)

A one-line mutation of script.c turned script_parse_rows red each time, naming the row: the line limit as `>=` (header_line_160_chars_wrong_text), the overflow test using the whole maximum instead of the room left (number_u64_maximum_plus_one), the none-beside-another test removed (button_none_then_a_button), the trailing test
inverted (size_65536_passes_the_size_pass), CR folded into the byte class (cr_crlf_file), the duplicate test removed (duplicate_run_twice), the no_end line off by one (no_end_after_an_event) and the event limit taken from the cap alone (too_many_1025_events). These are not committed mutation cases (no stage or selftest was
added); they show the table can fail.

## The twin evidence (T-06-06)

Five .dsin files (tests/conformance/inputs/pad_2btn_{correct,glitch,late,none,wrong}.dsin: 4, 10, 4, 0 and 4 events) were transcribed by hand from the TOML scripts, token order as the TOML lists the held buttons. The kind script_twin parses each with ds_script_parse, requires success, and compares the event count and every time,
port and mask with the INPUT rows of conformance-flatten --inputs that the runner already loaded for the case key input: 13, 31, 13, 1 and 13 assertions. All five pass in the conformance stage (gate preset) and in the sanitizers stage (ASan and UBSan). `conformance-flatten --inputs` output before and after is byte-identical (28
lines, cmp clean): no existing input file, flattener or rule file changed.

Seen red by hand: one clock of drift in a twin file (event 3 time), a twin one event short, a twin one event long, a twin the parser refuses (no end line) and a missing twin file (harness_failure), each with its own message. The two drift controls: script_twin_drift_move (the second event of the pad_2btn_correct parse moved by
one clock) passes only if exactly one field differs, script_twin_drift_drop (the last event dropped) only if exactly the count differs and no field of the rest; each first requires the unperturbed comparison to be equal. With the comparator mutated to compare the time of the parse with itself, the five real twins still passed
and script_twin_drift_move failed; with the count comparison removed, script_twin_drift_drop failed. That is the shown ability to fail the plan asked for.

Licence note for the twins: a .dsin has no comment syntax, so a twin carries no in-band licence line. The five twins are data under the licence of their TOML siblings, 0BSD (the fixture and test-data licence of record 0004). The new case files carry the 0BSD SPDX header; script.h, script.c, script_refusals.def and scriptkinds.c carry MIT OR Apache-2.0 and the holder line.

## Gates (final tree b847735, one at a time)

| Gate | Result |
|------|--------|
| narrow verify of Task 1 as written (build, conformance, the two RESULT greps, assertions at least 40, the libc grep, inventory, core-boundary) | PASS, 753 assertions |
| full sh scripts/check --timing before the Task 1 commit (it edits CMakeLists.txt) | CHECK RESULT PASS, 60 stages, 617 s |
| narrow verify of Task 2 as written (flattener cmp, conformance, seven RESULT greps, five .dsin, sanitizers, input-check, inventory, rights-tree) | PASS |
| sh scripts/check --timing, plan end | CHECK RESULT PASS, 60 stages, 638 s |
| sh scripts/check --selftest | SELFTEST RESULT PASS, 213 PASS lines, 127 s |
| sh scripts/audit-history --range bc150404edf190cb80e1df57030bfe4e3d3d9cfe..HEAD | audit-history: clean (2 commits, 26 blobs) |
| LINUX_REPRO_PARTS=gate-gcc sh scripts/linux-repro | LINUX_REPRO RESULT PASS, gate-gcc under gcc 13.3.0 with -std=c11 -pedantic -Werror, 138 s, local one-off, not a CI claim |

## Stage cost (for the 06-10 projection; no stage was added)

This plan adds no stage: its cases run inside the existing conformance, sanitizers and determinism stages. Readings of sh scripts/check --timing on shared host (load 11 to 38): conformance 115 s then 122 s, sanitizers 260 s then 271 s, determinism 97 s then 91 s, inventory 10 and 9 s, core-boundary 3 and 4 s, input-check 1 s,
rights-tree 3 s, licences 4 and 5 s. Against B0 (conformance 150, sanitizers 227, determinism 75) and 06-01 (sanitizers 250) the differences are host noise: the measured cost of the additions is small. script_parse_rows takes 26 ms in the gate build and about 90 ms (process start included) under the sanitize build, the nine new
cases together well under half a second, and compiling script.c plus relinking ds_runner under the sanitize preset takes 0.13 s. The sanitizers figure of 06-01 (250 s against 227 s at B0) is not touched by this plan and remains unresolved for 06-10 to re-measure.

## Deviations from Plan

### Auto-fixed Issues

None. No test, check, control, literal or stop rule was weakened.

### Interpretations and additions (recorded, no stop)

- The plan asks both that script.h include only stddef and stdint and that it carry static asserts tying its limits to the core's DS_INPUT_MAX and DS_PORT_COUNT. The second needs ds_core.h, so the asserts (the event limit, the port limit, and the size and offsets of ds_script_event against ds_input_event) live in script.c, which
  includes ds_core.h for that reason only; script.h keeps to stddef and stdint.
- script.h declares the .def-built enum with `#include "script_refusals.def"`, the same X-macro form as ds_core.h; the "only stdint and stddef" rule is read as the standard headers.
- script_refusal_coverage demands at least two observations per code, stricter than the plan's "every member observed", to enforce the "covers every code at least twice" requirement of the table.
- The twin case keys: the request names the stem (as the plan says) and the input key names the loaded rows; the kind requires them equal, and its expect is `equal`, `drift=move` or `drift=drop`.
- A drift control compares unperturbed first (equal), then requires exactly the perturbation's difference, not merely any difference, so a broken twin cannot make a control pass for the wrong reason.
- The twin comparison is one function with an assert-each switch, so the drift controls and the real twins run the same field comparison.
- 06-07's script fuzz harness and 06-03's runner can include script.h through the private include directory src/runner (ds_runner and the toy runner objects have it; the product archive does not and must not link script.c).

## Requirements

git diff .planning/REQUIREMENTS.md after the roadmap and state updates (roadmap update-plan-progress, state advance-plan, update-progress, record-metric, add-decision, record-session): empty (0 lines). This plan advances RUN-01 (the one user-script parser the runner reads) and CI-02 (the parser the fuzz target of 06-07 fuzzes)
and completes neither: requirements-completed is empty, requirements mark-complete was not run, nothing was kept and nothing needed reverting. .planning/state.json stayed untracked; the state advance-plan call rewrote it (a phase 5.1 status line) and its saved bytes (sha256 418f05b2e2fe) were copied back before the commit.

## Known Stubs

None. Nothing in the parser, the kinds or the twins returns placeholder data.

## Owner items

None. Hand-offs carried forward: 06-03 reads a user script with ds_script_parse from src/runner (it must add script.c to its own target; the public archive must stay free of it); 06-07 builds its script fuzz target on ds_script_parse and must not replay tests/conformance/inputs/*.toml (they are refused at the header; its seeds are .dsin text or hex).

## Threat Flags

None beyond the plan's threat model. T-06-05 (a hostile byte stream into the parser) is mitigated by the total function and the table under ASan and UBSan; T-06-06 (drift between the C parser and the awk flattener) by the five twins and the two drift controls on every gate run; T-06-07 (oversized script, 1,025 events, long
lines) by the caps checked before use and the boundary rows built in memory. No new network, auth or file-access surface: the parser reads no file; script_twin reads one fixed-prefix path under tests/conformance/inputs with a bounded read.

## Self-Check: PASSED

Files found: src/runner/script.h, src/runner/script.c, src/runner/script_refusals.def, tests/conformance/scriptkinds.c, two table case files, seven twin and drift case files, five .dsin twins. Commits found as ancestors of HEAD: b26abf7, b847735. The 9 new case ids are in tests/conformance/REQUIRED and have RESULT pass lines in build/gate and build/sanitize.
