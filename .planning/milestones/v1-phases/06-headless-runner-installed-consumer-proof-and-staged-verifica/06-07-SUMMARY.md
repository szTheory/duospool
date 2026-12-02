---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 07
subsystem: fuzz-fast-path
tags: [ci, fuzz, loader, script, replay, hex-corpus, promote, planted-regression, asan, ubsan, fuzz-check, mini-roots, d-265, d-266, d-267, d-268, d-269, d-279, d-281, d-276, t-06-23, t-06-24, t-06-25, t-06-26]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-01 (the public header and the archive), plan 06-02 (ds_script_parse and the .dsin twins), plan 06-04 (the copier-header hand-off) and plan 06-06 (the header proved by the independent consumer, unchanged)
provides:
  - tests/fuzz: ds_fuzz_loader (public header only, structure-aware), ds_fuzz_script (ds_script_parse and duospool_input_push), the libFuzzer shim, ds_fuzz_replay (engine-free driver, also --hex and --unhex) and plant.c (trap, heap, shift behind --plant)
  - the hand-written hex corpus (23 loader seeds, 16 script seeds, 3 plant triggers, an empty regress MANIFEST) and scripts/fuzz-check with nine codes and 22 mini-root controls
  - scripts/fuzz promote (confirms the crash, writes the hex file and the MANIFEST row)
  - the stage fuzz-replay (after sanitizers), the fuzz preset and the DS_FUZZ option, two selftest mutations
affects: [06-09, 06-10]

requirements-advanced: [CI-02]
requirements-completed: []

actuals:
  tokens: 40300
  tasks: 3
  commits: 4
plan_head_before: 93db9e0753eb3ef8eb1c5775f459fb0898e090ec
plan_head_after: 9d9cd0f806df2b6646f16e167c92281a9bba3f08

tech-stack:
  added: []
  patterns:
    - "A fuzz target is a plain function over bytes with invariants; a crash or a broken invariant (exit 1) is the failure, so the same function serves a libFuzzer shim and an engine-free replay driver"
    - "The corpus is text only: hex files with a 0BSD header, a TSV MANIFEST with the sha256 of the decoded bytes, caps on file, count and tree, and a checker that reads the replay log so a silent or one-sided replay is red"
    - "A planted bug lives in test code, is reached only through an explicit flag, a 32-bit magic and a condition read from the core's answer, and is shown by a red replay with the sanitizer's own text and a green replay of the same file without the flag"
    - "The loader harness reaches the library through the public header only; the one source that needs a private header (script.c) is its own object library, so a harness that reached for ds_core.h would not compile"

key-files:
  created:
    - tests/fuzz/fuzz.h, target_loader.c, target_script.c, libfuzzer_main.c, replay_main.c, plant.c
    - tests/fuzz/seeds/loader (23 hex files), tests/fuzz/seeds/script (16), tests/fuzz/plant (3), tests/fuzz/regress/MANIFEST
    - scripts/fuzz-check, scripts/fuzz
    - tests/gate/fuzz-check (22 mini-roots), tests/licence/ok-fuzz, tests/licence/fuzz-seed-no-spdx
  modified:
    - CMakeLists.txt, CMakePresets.json, scripts/check, scripts/licence-check

key-decisions:
  - "06-07: the script prediction of D-279 is checked as corrected by D-281: port 1 only, no opposite directions, STRICTLY increasing times must be accepted by duospool_input_push; equal times, a port other than 1 and a decreasing time must still answer success or a typed refusal"
  - "06-07: a refusal of the loader is judged by its name in the LOAD domain, a field index that is DUOSPOOL_NO_FIELD or below 64 (the public header names no field count), no machine, and a host memory block byte-identical against a 0xA5 poison"
  - "06-07: the libFuzzer shim reads a plant in either spelling, --plant NAME or --plant=NAME; the single-argument form is the one for an engine command line, because an engine reads a bare word as a corpus directory"
  - "06-07: fuzz-check has an --opts file (a cap in place of the real cap, and the replay log) so that a mini-root control needs no half-megabyte file; the real stage never passes it"

duration: about 2 hours of wall time at host load 6 to 18 (the three full gates and the selftest about 35 minutes of it, the container part in the background)
completed: 2026-11-15
---

# Phase 6 Plan 07: The fuzz fast path, the hex corpus and the planted regression case Summary

**The loader (through the public header only) and the .dsin parser (and then duospool_input_push over its events) each have a structure-aware fuzz target, an engine-free replay driver, a hand-written hex corpus of 39 seeds with both an accepted and a refused outcome per target, a corpus checker with 22 mini-root controls, a promote script that confirms a crash before it writes a file, and a gate stage that replays everything under ASan and UBSan, pins the three D-281 script answers, and shows with three planted bugs that a crash turns the stage red with the sanitizer's own text or a signal death and a clean replay of the same files turns it green. No fuzzing runs in the fast path. Every green here is E0: a saved input no longer crashes the build and the pipeline reports a crash; nothing is claimed about accuracy.**

## Performance

- 3 tasks and 1 Rule 3 fix in 4 commits (93db9e0..9d9cd0f: 252 files, 3,219 insertions, 6 deletions; 161,196 added characters, about 40,300 tokens on the chars/4 scale of the estimate, which said 110,000: the estimate counted the code and the mini-roots as heavier than they were). `src/core`, `src/api`, `src/runner`, `src/text`, `ledger`, `tests/conformance/golden`, `include` and `api` are untouched (D-277): no DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION, ds_text, golden or ABI change (`git diff --name-only 93db9e0..HEAD -- src ledger tests/conformance/golden include api` is empty).
- The stop rule did not fire: replay runs under ASan and UBSan, 20 negatives each give their own code, and both outcomes occur per target. No sign of context pressure, repetition or truncated output appeared at the named split point (after Task 1), so the split plan 06-11 was not used and this plan stays whole.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | d9c58e1 | tests/fuzz (fuzz.h, target_loader.c, target_script.c, libfuzzer_main.c, replay_main.c, plant.c), CMakeLists.txt (the script.c object library, ds_fuzz_replay in every preset, DS_FUZZ, DS_LIBFUZZER_ARCHIVE), CMakePresets.json (the fuzz preset) |
| 2 | b72bf80 | the hex corpus, the plants, the MANIFEST, scripts/fuzz-check, scripts/fuzz, 22 mini-roots, scripts/licence-check (tests/fuzz/{seeds,regress,plant} are 0BSD) and two licence mini-roots |
| 3 | 8b706ce | scripts/check: the stage fuzz-replay, pa_sanitize_build with a target, mutation-fuzz-check-vacuous and mutation-fuzz-check-manifest |
| fix | 9d9cd0f | Rule 3: three selftest scratch trees also copy tests/fuzz (see Deviations) |

## Hand-offs applied

| Hand-off | What was done |
|----------|---------------|
| 06-04: the copier-header seed is refused | The seed 09-copier-declared (a copier header declared and bound declared-512) replays as `refusal boot=load.header_unsupported`, LED-LOAD-0002, the refusal that conformance case ref_header_copier512 pins. Accepted and refused outcomes still both occur through the other seeds (see Deviations) |
| 06-02: no TOML input scripts | The script seeds are .dsin text in hex; 02-pad-2btn-correct is the hex of tests/conformance/inputs/pad_2btn_correct.dsin. Nothing under tests/conformance/inputs/*.toml is replayed |
| The loader goes through the public header, the script target uses ds_script_parse | target_loader.c includes only the public header and fuzz.h; the object library of script.c is the only compile unit that sees src/core, so a loader harness that included ds_core.h would not compile |
| D-281 | FUZZ_PREDICT has exactly three rows (valid, port-2, equal-time) pinning ok, input.port and input.order |
| Plants in test code, a flag, never an environment variable, never in src/core | tests/fuzz/plant.c only; `grep -rn getenv tests/fuzz` and the scan of src for a plant are empty |

## The targets

**ds_fuzz_loader** (public header only). A 12-byte header and the tail (header layout in the head comment of target_loader.c): byte 0 the size class (the 21 boundary lengths of fixtures/manifest/len_*.toml; 18, 19, 20 are the three accepted sizes), byte 1 the copier prefix, the mapper (plain, NULL, sf2, empty), a NULL content pointer and the two memory skews (one byte short, misaligned), bytes 2 and 3 the byte order and header declarations, byte 4 the power-up policy and has_seed, byte 5 the profile id (valid x6, unknown, empty) and revision, byte 6 the seven default bindings with a value choice each and a damage field (a dropped binding, a 300-character value, an empty value), byte 7 a duplicate and an unknown binding name, bytes 8 to 11 the seed. The tail is the code: its last two bytes go to image offset 0x1FFE (the reset vector) and the rest to offset 0x1000 ($F000 with MPR7 at 0); the image is 0xEA (NOP) elsewhere and a 0xC5 prefix when asked. Invariants on every exec: a refusal has a LOAD-domain name, a field index of none or below 64, no machine, and leaves the whole host block byte-identical against 0xA5; an accepted boot returns status 0, no field and the block as the machine; the same request booted into a 0xA5 block and a 0x5A block gives equal digests, runs to 20,000 clocks with no refusal (reason UNTIL, time at or past the bound, overshoot consistent, sink counters consistent) and ends with equal digest, time, steps and sink bytes.

**ds_fuzz_script.** The text is copied into an unterminated buffer of exactly its length and parsed twice into arrays poisoned with different bytes: code, line, count and events must be identical, a refusal has a name, no events and a line at most the LF count plus one, and an accepted parse has no error. The events are pushed to a freshly booted all-zero 256 KiB machine: success or a typed INPUT refusal with a name that leaves the machine block byte-identical, and a success is followed by a bounded run. The prediction (D-279 b, D-281): port 1 only, no UP with DOWN or LEFT with RIGHT, strictly increasing times must be accepted.

**The CONTEXT tension (D-266 as ruled by D-279 and D-281).** D-266 said every accepted event passes duospool_input_push. That cannot hold: r1 populates port 1 only, so a port-2 event is refused by the core by design, and two events at one time on one port are refused as input.order. The harness therefore checks (a) every push answers success or a typed refusal, never a crash or a write on refusal, and (b) the prediction on the set where the core's three rules (port, button combination, strict order of times) are decidable. A throwaway mutation of the predicate to the D-279 wording (`<` instead of `<=`, non-decreasing) turned the stage red on 03-equal-time.hex with `INVARIANT script: the push of a port-1 script of valid combinations with strictly increasing times was refused (D-281)`; the source was restored.

## The replay driver

`ds_fuzz_replay [--plant NAME] TARGET PATH...` (a file, `-` or a directory in name order), `--hex FILE`, `--unhex FILE`. Raw bytes unless the name ends in .hex. The hex reader is bounded untrusted-input code: ASCII only, lines of at most 64 lowercase digits with an even count, `#` comment lines, no empty line, a text budget of 74,752 bytes and 4,096 decoded bytes; a refused file is exit 2 with `HEX_REFUSED` and no REPLAY line. Exit 0, 1 (an invariant failed, the file name is printed) or 2; a sanitizer report or a signal ends it with its own status. `REPLAY TARGET PATH BYTES outcome=refusal|accepted|script-ok` then `boot=NAME` or `parse=NAME push=NAME`, flushed per input, with `REPLAYING PATH` on stderr first so a crash names its file. The driver is 383 lines, not the 80 of the plan: the hex reader, the directory walk and the flags are the lines.

## The corpus (tests/fuzz, 9,917 bytes of text, caps 512 KiB, 24 and 64 files, 1 KiB and 4096 decoded bytes)

Loader seeds, 23 (replayed under ASan and UBSan in the stage, exit 0):

| Outcome | Seeds |
|---------|-------|
| accepted (8) | 01 plain 256 KiB, 02 plain 384 KiB, 03 plain 1 MiB, 04 seeded-prng-v1 with a seed, 05 seeded-prng-v2 with other bindings, 06 seeded-prng-v3 on 384 KiB, 07 seeded-prng-v4 with seed 0, 08 the header only (an all-NOP image) |
| refused (15) | 09 copier declared (load.header_unsupported), 10 512 copier bytes added (size_not_bank_multiple), 11 8193 bytes (size_not_bank_multiple), 12 8192 bytes (size_unsupported), 13 1 MiB plus 512 (too_large), 14 empty, 15 63 bytes (too_short), 16 mapper undeclared, 17 mapper sf2 (mapper_unsupported), 18 unknown profile (profile_unknown), 19 a 300-character binding (bind_not_allowed), 20 byte order tg16 (byte_order_unsupported), 21 a seed with the zero policy (powerup_seed_unexpected), 22 a NULL content pointer (buffer_null), 23 memory one byte short (memory_invalid) |

Script seeds, 16: 8 refused at the parse and 8 script-ok.

| Outcome | Seeds |
|---------|-------|
| refused at the parse (8) | 01 empty (script.header), 10 version 2 (header), 11 no end line (no_end), 12 18446744073709551616 (number), 13 CRLF (cr), 14 run twice (duplicate_button), 15 text after end (trailing), 16 port 0 (port) |
| script-ok (8) | 02 pad_2btn_correct (push ok, the FUZZ_PREDICT valid row), 03 two port-1 events at one time (push input.order, the equal-time row), 04 port 2 (push input.port, the port-2 row), 05 all eight buttons (input.bits), 06 six buttons with no opposite pair (ok), 07 the 20-digit maximum time (ok), 08 a decreasing time (input.order), 09 header and end only (ok) |

Replay counts in the stage: `FUZZ_REPLAY loader files=23`, `FUZZ_REPLAY script files=16`, regress directories absent (zero crashes exist). The three prediction rows: `FUZZ_PREDICT valid ok push=ok`, `FUZZ_PREDICT port-2 ok push=input.port`, `FUZZ_PREDICT equal-time ok push=input.order`.

One-off evidence that an accepted seed runs its code through the reset vector (scratch program over the public header, not committed): the 256 KiB image with the NOP-loop tail (vector $F000) took 626 steps in 20,000 clocks and ended on digest 253e147b, the INC-loop tail 1,333 steps and digest 2b2183e3, and the image with no vector (the NOP fill) 834 steps and digest d8361077: three different machines.

## The planted regression case (D-269; each seen in the stage)

| Plant | Flag | Trigger | With the flag | Without the flag |
|-------|------|---------|---------------|------------------|
| trap | `--plant trap` | 256 KiB accepted boot, magic TRAP | death by signal: status 133 (SIGTRAP, macOS arm64); the stage requires a status above 128 (SIGILL 132 on Linux x86-64) | exit 0, outcome=accepted |
| heap | `--plant heap` | 384 KiB, magic HEAP | `AddressSanitizer: heap-buffer-overflow ... WRITE of size 1 ... in plant_heap plant.c:78` | exit 0, outcome=accepted |
| shift | `--plant shift` | 1 MiB, magic SHFT | `plant.c:87:24: runtime error: left shift of 1 by 31 places cannot be represented in type 'int'` | exit 0, outcome=accepted |

The plant runs use their own option set (no handle_sigtrap), so the trap stays a signal death; the seed replay sets handle_sigtrap on arm64 and print_stacktrace for UBSan. Throwaway mutations, restored byte for byte: the heap magic altered in the trigger file turned the stage red with `FUZZ_PLANT_FAIL heap: with --plant heap the replay of tests/fuzz/plant/heap.hex exited 0 without the expected failure`; a seed with an odd digit count turned it red with `FUZZ_BAD_HEX 4 an odd number of digits on a line`.

## The negatives (all seen giving their own code or exit)

| Layer | Controls | Observed |
|-------|----------|----------|
| tests/gate/fuzz-check mini-roots (stage run_controls over 22 directories, `--ok-prefix --require-negative`) | 2 passing (ok-minimal, ok-with-regress) and 20 negatives: no-seeds FUZZ_TARGET_NO_SEEDS; manifest-missing-row, manifest-row-no-file, manifest-wrong-sha, manifest-wrong-bytes FUZZ_MANIFEST_DRIFT; manifest-dup-row FUZZ_DUP_ROW; file-too-big, regress-too-big, total-too-big, too-many-seeds FUZZ_FILE_TOO_BIG; bad-hex-odd, bad-hex-char, bad-hex-long-line, bad-hex-empty-line, not-a-hex-file FUZZ_BAD_HEX; no-spdx FUZZ_NO_SPDX; unknown-target FUZZ_UNKNOWN_TARGET; replay-empty FUZZ_REPLAY_EMPTY; outcome-all-refused, outcome-all-accepted FUZZ_OUTCOME_VACUOUS | every one exactly its code (the stage and a scratch loop under sh and dash) |
| the hex reader of the driver (FUZZ_HEX, 9) | odd, nonhex, upper, blank, cr, line65, line66, decoded-over-cap (129 lines of 64 digits), text-over-budget | exit 2, a HEX_REFUSED line, no REPLAY line |
| promote (FUZZ_PROMOTE, 2) | crash-roundtrip: the plant heap crash, confirmed under --plant heap, written as 0001-95b2a5f0e8ff.hex with a MANIFEST row, decodes back to the crash file byte for byte, and fuzz-check passes the scratch root; no-crash-refused: the same input without the plant exits 1 and writes nothing | both seen |
| licence-check | tests/licence/fuzz-seed-no-spdx gives SPDX_HEADER_MISSING, ok-fuzz passes | both seen |
| selftest | mutation-fuzz-check-vacuous (outcome-all-refused flips to broken when rule-outcome-vacuous is deleted from a copy), mutation-fuzz-check-manifest (manifest-wrong-sha flips when rule-manifest-sha is deleted) | both PASS |

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The selftest scratch trees did not configure**
- **Found during:** the plan-end full selftest (the first one, after Task 3)
- **Issue:** mutation-drop-precedence, mutation-pad-order-assert and mutation-restore-skip-field build an unmutated scratch tree from CMakeLists.txt, src, include and tests/conformance; the new ds_fuzz_replay target needs the sources of tests/fuzz ("the unmutated scratch tree does not build"). The same shape as the 06-01 fix for tests/api
- **Fix:** the three scratch roots also copy tests/fuzz/*.c and *.h; no mutation, control or check was changed or weakened; the three selftests PASS and the full selftest was re-run on the final tree
- **Files modified:** scripts/check
- **Commit:** 9d9cd0f

**2. [Hand-off from 06-04 - plan seed class] The copier-header seed is a refused seed**
- **Found during:** reading the 06-04 SUMMARY before Task 2
- **Issue:** the plan lists "a copier-header image with the header declared" among the accepted loader seeds; the core refuses a declared copier header (load.header_unsupported, LED-LOAD-0002, pinned by ref_header_copier512), so such a seed cannot be accepted without a machine behaviour change (D-277)
- **Fix:** the seed 09-copier-declared is in the refused class and its REPLAY line carries load.header_unsupported; accepted and refused outcomes both still occur per target (8 accepted loader seeds, 15 refused)
- **Files modified:** tests/fuzz/seeds/loader/09-copier-declared.hex

### Interpretations and additions (recorded, no stop)

- **FUZZ_UNKNOWN_TARGET, FUZZ_NO_SPDX, FUZZ_DUP_ROW** are codes the plan names loosely ("the size, count, SPDX and duplicate codes") or not at all; an unknown target directory (a seed that no replay would reach) has its own code and mini-root.
- **22 mini-roots, 20 negatives** (the plan asked for twelve and ten): each code and each cap has its own control. The caps are overridden in a mini-root through an `opts` file (`seed_count 1`, `regress_bytes 8`, `total_bytes 500`) read only when `--opts` is passed, so no control needs a half-megabyte file; the real stage never passes it.
- **The field index of a loader refusal** is checked against "none or below 64" because the public header names no field count (a check against the real count would need ds_core.h, which the loader harness is built not to see). It is a sanity bound for garbage, not an exact check.
- **Nine hex controls** (the plan names four, the floor is four): upper case, a blank line, a carriage return, a 66-digit line and a text-over-budget file are added; the stage floors are 3 plants, 9 hex, 3 predict and 2 promote lines.
- **promote's flags:** `--bin PATH` (default build/sanitize/ds_fuzz_replay) names the build it must crash, and `--out-root` creates the scratch root if it is absent. The raw crash file is copied to a neutral name before the confirmation so the driver reads raw bytes whatever the crash file was called.
- **A separate object library for src/runner/script.c** (src/core visible to it alone) so that the harness cannot include a private header; ds_fuzz_replay and the DS_FUZZ executables take its objects.
- **The libFuzzer shim aborts on a nonzero target** (an invariant failure is a crash to the engine) and reads `--plant NAME` or `--plant=NAME`.
- **The driver is 383 lines** (the plan said about 80), see above.
- **`ds_fuzz_last`, `ds_fuzz_fail` and the plant selector live in plant.c** (the plan's file list has no common file; every fuzz binary links plant.c, so the shared state fits there).

## Gates (code tree 9d9cd0f; one at a time)

| Gate | Result |
|------|--------|
| Task 1 narrow verify as written (build, replay of a hand-made file, an unknown target exits 2, `cmake --preset fuzz` and `--target duospool`) and the sanitizers stage inside the full gate | PASS (the fuzz preset configures; the library and all harness objects compile under `-fsanitize=fuzzer-no-link,address,undefined`; the libFuzzer link fails on Apple clang for want of `libclang_rt.fuzzer_osx.a`, as the plan says, and is first linked in the container by 06-09) |
| full `sh scripts/check --timing`, Task 1 tree (d9c58e1) | CHECK RESULT PASS, 63 stages, stage sum 509 s at load 11 to 13 |
| Task 2 narrow verify as written (fuzz-check, counts, licences, licence-negatives, rights-tree, build) | PASS |
| Task 3 narrow verify as written (the stage, the five FUZZ_ counts, equal-time and valid lines, both mutations) | PASS |
| full `sh scripts/check --timing`, Task 3 tree (8b706ce) | CHECK RESULT PASS, 64 stages, stage sum 490 s at load 6 to 11 (sanitizers 192, conformance 91, determinism 67, fuzz-replay 7) |
| full `sh scripts/check --timing`, final tree (9d9cd0f) | CHECK RESULT PASS, 64 stages, stage sum 633 s at load 14 to 18 (sanitizers 207, conformance 103, determinism 92, headless 18, fuzz-replay 12, consumer-proof 4, consumer-negatives 3) |
| `sh scripts/check --selftest` (first, on 8b706ce) | FAIL: three scratch trees did not build (Deviation 1); the other 218 PASS |
| `sh scripts/check --selftest`, final tree | SELFTEST RESULT PASS, 222 PASS lines (220 plus the two new mutations), no FAIL |
| `sh scripts/audit-history --range 93db9e0753eb3ef8eb1c5775f459fb0898e090ec..HEAD` | audit-history: clean (4 commits, 93 blobs) |
| dash over scripts/fuzz-check, scripts/fuzz and the stage; shellcheck (warning level) over scripts/fuzz, scripts/fuzz-check | the 22 mini-roots and the stage give the same results under dash; no finding after one SC2034 rename |
| neutrality: `git diff --name-only 93db9e0..HEAD -- src ledger tests/conformance/golden include api` | empty |
| `LINUX_REPRO_PARTS="gate-gcc gate-clang release-gcc mawk" sh scripts/linux-repro` | LINUX_REPRO RESULT PASS, 2166 s (linux/amd64 under emulation, local one-off, not a CI claim): gate-gcc PASS (gcc 13.3.0, `-std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror`: tests/fuzz and the object library of script.c compile clean, ds_fuzz_replay links); gate-clang PASS (clang 18.1.3, the same flags); release-gcc PASS (every default target at -O2 with -Werror, then the install checks `files ok libdir=lib files=7`, `reloc ok`, `leak ok`); mawk PASS (mawk 1.3.4 with clang 18.1.3: gate exit 0, 64 stages PASS, 1328 s, among them `CHECK fuzz-replay PASS` in 21 s, the first second-awk run of fuzz-check and its 22 mini-roots; selftest exit 0 with 222 PASS lines and no FAIL, the two new mutations among them) |

## Stage cost (for the 06-10 projection; host load is high, so the numbers are noisy)

| Stage or item | Seconds | Load and note |
|---------------|---------|---------------|
| fuzz-replay, in the gate | 7, 7, 12 | load 12, 8 and 17; the sanitize build is incremental (about 2 s), the replay of 39 inputs under ASan and UBSan well under a second, the rest the nine hex runs, two promotes, three plant pairs and the 22 mini-roots (about 20 awk processes each) |
| fuzz-replay alone | 6 | `--stage fuzz-replay`, load about 11 |
| the two new selftest mutations | about 2 each | each copies scripts/ and runs the checker twice |
| the whole gate | 509, 490, 633 | 63 then 64 stages; the last at load 14 to 18, so the three figures differ by host noise, not by a measured effect of this plan (sanitizers 230, 192, 207; determinism 65, 67, 92) |

This plan adds about 10 s to the gate (the stage) and compiles five small files and one object more in every preset; 06-10 does the projection against 540 s. The gate stage sums have crept with the load (532, 670 and now 490 to 633 s) and are no evidence for or against the 540 s rule.

## Requirements

CI-02 is advanced and not completed: the fast-path half (a crash input replays in the fast gate under ASan and UBSan from a text corpus, the pipeline is shown red-able by the planted regression case) is done; the staged job and the liveness proof are plan 06-09, which completes CI-02. `requirements.mark-complete` was not run. PERF-01 and INTG-01 stay unticked, RUN-01 and PKG-01 stay ticked.

`git diff .planning/REQUIREMENTS.md` after the roadmap and state tooling: empty (0 lines): no tick was made and nothing needed reverting

.planning/state.json stayed untracked and byte-identical to its saved copy (sha256 418f05b2e2fe) after every tooling call.

## Known Stubs

None. Nothing in the targets, the driver, the corpus or the checker prints placeholder data. The regress directories are absent because no crash exists; that is the stated empty state, not a stub. The broken-windows ledger (.planning/WINDOWS.md) is unchanged.

## Owner items

None for this plan. Hand-offs for the later plans:

- **06-09 (staged workflow, liveness):** on an engine command line the plant is `--plant=NAME` (one argument); the shim aborts on a nonzero target and returns 0 otherwise; run the engine with `-max_len=4096` (the targets cut longer inputs, they do not refuse them); the fuzz preset configures and compiles every object here but its executables are first linked in the container (Apple clang has no libFuzzer runtime); `scripts/fuzz` has only `promote` (liveness and ci are 06-09's); a crash file goes through `sh scripts/fuzz promote TARGET FILE --bin BIN` (and `--plant NAME` for a planted one); the trigger files under tests/fuzz/plant are the reference for what an engine must find (a 12-byte header that gets an accepted boot at the size class of the plant, then the 4-byte magic).
- **06-10:** record the stage seconds above; the stage count is 64 (the docs count is 06-10's); the new awk checker (fuzz-check) is first run under mawk and gawk in the Linux parts (see above), and `scripts/linux-repro` needs no new tool (perl, sha tools, awk, find, sed are already there).

## Threat Flags

None beyond the plan's threat model. T-06-23 (rights) is covered by hand-written seeds under the three caps, 0BSD-headed text, rights-check and audit-history over the tree, and promote taking harness inputs only; T-06-24 (the hex reader) by the bounded reader of the driver and of fuzz-check, nine hex refusals and the bad-hex mini-roots; T-06-25 (a plant that leaks into product code or is switched on by the environment) by plants in tests/fuzz only, an explicit flag, no getenv in tests/fuzz, and the same files required clean without the flag; T-06-26 (a vacuous replay read as a pass) by FUZZ_REPLAY_EMPTY, FUZZ_OUTCOME_VACUOUS, exit 2 for an empty set, the REPLAY count compared with the file count, and accepted seeds whose code runs through the reset vector (one-off evidence above).

## Self-Check: PASSED

Files found: tests/fuzz/fuzz.h, target_loader.c, target_script.c, libfuzzer_main.c, replay_main.c, plant.c, scripts/fuzz-check, scripts/fuzz, tests/fuzz/regress/MANIFEST, the three plant triggers and this SUMMARY; 23 loader seeds, 16 script seeds and 22 mini-roots are present. Commits found as ancestors of HEAD: d9c58e1, b72bf80, 8b706ce, 9d9cd0f. build/sanitize/fuzz-replay.out holds the 19 FUZZ_ lines (2 replay, 3 predict, 3 plant, 9 hex, 2 promote).
