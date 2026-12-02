---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 01
subsystem: public-api
tags: [pkg, public-header, provisional, pin, wrapper, public-api-check, libduospool, nm, core-boundary, api-test, baseline-b0, d-239, d-249, d-282]
status: complete

requires:
  - phase: 05-psg-raw-audio
    provides: the private core headers ds_core.h, ds_obs.h, ds_serial.h, the PSG and PCM sinks, the DSV1 block, the refusal sets
provides:
  - include/duospool/duospool.h, the first public header, provisional 0.x, nine functions, abi 1
  - api/duospool.api, the reviewed function list and the one pin line
  - src/api/duospool.c, the wrapper over the private core, no allocation, no writable static
  - the static archive target duospool (core compiled again plus src/api, hidden visibility, PIC)
  - scripts/public-api-check with the static layers, --print-pin, --archive and --canned
  - stages public-api-negatives and public-api in scripts/check, core-boundary-check over src/api, ds_api_test with 27 pinned cases
  - docs/ci-timings-b0.tsv, the Phase 6 baseline B0
affects: [06-05, 06-06, 06-07, 06-08, 06-10]

requirements-completed: []
requirements-advanced: [PKG-01, CI-02]

actuals:
  tokens: 37000
  tasks: 3
  commits: 4
plan_head_before: 4a8c562c88cc5ef82a3a8c968513ecd26458d10a
plan_head_after: 18bb39f379d173d7e465671683fd53b680b57f94

tech-stack:
  added: []
  patterns:
    - "The public header is checked as a text (pin, tokens, includes, guard, no callback, provisional and thread words, standalone C and C++ compile) and as an archive (nm and section facts), never by extracting identifiers from comment-stripped C"
    - "Archive writability is judged by section, not by nm type letters: nm -m on Darwin, objdump -h on Linux with a non-zero Size rule, because a PIC archive keeps const pointer tables in .data.rel.ro sections that GNU nm types d"
    - "Per-format canned tool text in mini-roots (a format word file overrides uname), plus real-tool tiny archives, so each parser is exercised on every host"
    - "The wrapper copies every host struct into a local of the core's own type, and a host struct that overlaps the machine block is refused through a stand-in content pointer so the core refuses in its own order"

key-files:
  created:
    - include/duospool/duospool.h
    - api/duospool.api
    - src/api/duospool.c
    - scripts/public-api-check
    - tests/api/api_test.c
    - tests/api/CASES
    - docs/ci-timings-b0.tsv
    - tests/gate/public-api/ (29 mini-roots)
    - tests/gate/core-boundary/api-malloc, tests/gate/core-boundary/ok-api
  modified:
    - CMakeLists.txt, scripts/check, scripts/core-boundary-check, scripts/core-boundary.allow, scripts/linux-repro
    - src/core/ds_core.h, ds_obs.h, ds_psg.h, ds_vdc.h, ds_timer.h (comment wording only)

key-decisions:
  - "06-01: duospool_boot writes its result on a refusal (status, field index, NULL machine), exactly as ds_boot does; every other public refusal writes nothing into machine, sinks, descriptors, result or event arrays"
  - "06-01: a host request or result struct that overlaps the machine block is refused as load.memory_invalid in the core's own order by a stand-in content pointer into the block, because the core only sees the wrapper's local copies"
  - "06-01: the status codes are the core's own numbers in the domains LOAD 1, RUN 2, INPUT 3 (MODEL 4, STIM 5, SNAPSHOT 6 reserved), so duospool_refusal_name needs no table and the drift check is the round trip against the core names"
  - "06-01: archive undefined symbols are judged against scripts/core-boundary.allow, which now holds the stack-protector pair (D-282); core-boundary-check compiles with the protector off and is unaffected"

duration: about 8 h wall, most of it gates and a machine sleep on a shared host at load 14 to 130
completed: 2026-11-15
---

# Phase 6 Plan 01: The provisional public header, its pin, the wrapper and the public-api stage Summary

**One hand-written provisional header with exactly nine functions and a sha256 pin, a wrapper over the private core that never allocates, a static libduospool.a that holds nine duospool_ globals beside ds_ ones and no writable
data, a public-api stage whose static, archive and wrapper-test layers are each shown red-able, core-boundary-check over src/api, and the baseline B0 for plan 06-10. Every green here is E0 repeatability; the independent consumer
of plan 06-06 is the first proof of the header's shape.**

## Performance

- Tasks 3, plus one Rule 3 fix commit. 4 commits in 4a8c562..18bb39f: 3529 insertions and 19 deletions over 159 files (135 are mini-root files). `src/core` changed in five header comments only; no .c file, no ledger, golden, DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION or ds_text change (D-277).
- The stop rule did not fire: the header compiles standalone, the wrapper tests and every negative pass, at most nine functions, no install. The named split point after Task 2 was not used.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | c79dc48 | header, manifest, public-api-check static layers, 16 mini-roots, public-api-negatives, mutation-public-api-pin, docs/ci-timings-b0.tsv |
| 2 | 56d15d6 | src/api/duospool.c, the duospool target, core-boundary-check over src/api, the allow-list pair, the archive layer, 13 canned mini-roots, the public-api stage, mutation-public-api-nm |
| 3 | 2a07d64 | ds_api_test and CASES, the CMake test target, the stage extension under the gate and sanitize presets, the Linux part, the five header comments |
| fix | 18bb39f | the selftest scratch trees also copy include/ and tests/api (Rule 3, see Deviations) |

## Baseline B0 (D-275, Phase 6 projection input for 06-10)

Measured on the clean tree at 4a8c562 on a shared developer host (25 login sessions), file docs/ci-timings-b0.tsv (the 58 stage rows of build/gate/results.tsv plus the rows @clang-build and @gcc-build). Local readings, not a CI claim, and load-noisy; 06-10 should treat them as an upper-ish reference, not a floor.

| Reading | Seconds | Load average (1, 5, 15 min) before then after |
|---------|---------|-----------------------------------------------|
| sh scripts/check --timing, 58 stages PASS | 591 | 21.5 37.5 43.1 then 14.4 26.6 36.4 |
| cold clang build and conformance (rm -rf build/gate-clang, conformance-run run --preset gate-clang) | 161 | 57.0 37.2 43.4 then 44.3 46.2 46.6 |
| cold gcc build and conformance (same with gate-gcc) | 99 | 44.3 46.2 46.6 then 23.7 38.7 43.6 |

Stages at 10 s or more: sanitizers 227, conformance 150, determinism 75, audit-synthetic 10, inventory 15, video-check 14, audio-check 19. Dated 2026-11-15 UTC (host clock).
An earlier first set of readings (gate 771 s at load 22 to 33, clang 567 s during a load spike of 129, gcc 6797 s across a machine sleep) was discarded and re-measured; the 771 s gate reading is not used.

New stage cost from sh scripts/check --timing on the final tree (full gate 622 s at load 14 to 31, so the totals differ from B0 by host noise, not by a measured effect): public-api 6 s (5 s and 2 s in the earlier runs, the 2 s
before ds_api_test existed), public-api-negatives 8 s (2 to 10 s across runs: 29 mini-roots, each with a C and a C++ header compile), core-boundary-negatives 5 s (4 s at B0). The sanitizers stage read 250 s against 227 s at B0
with the preset's default build now also compiling the core a second time and the wrapper and tests; the part due to those extra units was not isolated from load, so the figure is unresolved, to be remeasured by 06-10.

## The function list (api/duospool.api, abi 1, pin sha256 1ca8c8f16ae80be9f56755554abe72dbf033fbda274237dcaf89816e73c369ad)

duospool_abi_version, duospool_boot, duospool_digest, duospool_input_push, duospool_machine_align, duospool_machine_size, duospool_peek_ram, duospool_refusal_name, duospool_run. Nine, sorted; the header declares exactly these (checked by name, not only by count).

Types: opaque duospool_machine; duospool_binding {name, value}; duospool_boot_request (80 bytes), duospool_boot_result (16), duospool_input_event (16), duospool_sink (56, kind PSG or PCM, capacity, data and the counters count,
lost, seq, bytes, first), duospool_run_request (32), duospool_run_result (32). Every struct the host fills for a call starts with struct_size then reserved (zero); the two result structs and the event array element do not (the abi
version is their compatibility check). Sizes and offsets are asserted in the wrapper, with a 64-bit host assumed.

## The status mapping (every code is an existing core code)

| Call | Domain | Codes |
|------|--------|-------|
| boot | LOAD 1 | the core's load refusals unchanged, plus load.request_invalid (field index none) for a bad struct size, a nonzero reserved word, an unknown, repeated or NULL binding, a count above the field count, a NULL array with a count |
| input_push | INPUT 3 | the core's input refusals unchanged (queue_full is also returned for a count above 1024 or a NULL list with a count, before any copy) |
| run | RUN 2 | the core's run refusals unchanged, plus: instance_null, request_null, struct_size and reserved for the request and each descriptor, sink_unsupported for a count above two, an unknown or repeated kind, memory_invalid for a NULL descriptor array with a count or a host struct or buffer that overlaps the machine block or another written host range |
| peek_ram | RUN 2 | instance_null for a NULL machine, memory_invalid for a NULL output, an offset or length out of the 8 KiB (checked by subtraction, so a length that wraps is refused) or an output inside the machine block |
| digest | RUN 2 | memory_invalid for a NULL argument or an output inside the machine block |
| refusal_name | any | the core string for LOAD, RUN and INPUT codes 1 to 31, NULL for code 0, an unknown code, a reserved or unknown domain |

## Accomplishments

- Header and manifest (c79dc48): provisional 0.x, thread statement, E0 statement, 64-bit statement, extern C guards, DUOSPOOL_API on every function, no core name, no inline, no float, no bool, no callback, no include beyond stddef.h and stdint.h. A header edit without a re-pin is red; so is a macro that differs from the pin.
- Wrapper and archive (56d15d6): the archive has 9 duospool_ globals, every other global ds_ prefixed, no writable section, undefined symbols within core-boundary.allow plus the stack-protector pair. The same check runs on macOS (nm -m) and, in the container, on GNU objdump -h output.
- Wrapper tests (2a07d64): 27 cases, all PASS under the gate preset and under the sanitize preset (ASan and UBSan; with leak detection on Linux).

## The negative controls seen red (each named in a gate or selftest run)

| Control | Evidence |
|---------|----------|
| 15 static mini-roots | header-edit-no-repin API_HEADER_CHANGED; abi-macro-mismatch API_ABI_MISMATCH; token-internal-prefix, token-inline, token-float, token-bool API_TOKEN; include-other API_INCLUDE; compile-error API_COMPILE_C (invalid C, valid C++, so it gives one code); func-count-ten API_FUNC_COUNT |
| 15 static mini-roots (cont.) | manifest-malformed API_MANIFEST_MALFORMED; pin-missing API_PIN_MISSING; no-extern-c API_NO_EXTERN_C; callback API_CALLBACK; no-provisional API_NO_PROVISIONAL; no-thread-statement API_NO_THREAD_STATEMENT. ok-minimal passes, which shows the pin machinery alive |
| 10 archive mini-roots, a darwin and a linux variant each | archive-extra API_ARCHIVE_EXTRA, archive-missing API_ARCHIVE_MISSING, archive-namespace API_NAMESPACE, archive-writable API_WRITABLE, archive-undef (malloc) API_UNDEF |
| 3 ok archive mini-roots | ok-sections-linux (gcc-style member with empty .data and .bss and a non-empty .data.rel.ro.local stays clean), ok-stack-protector-darwin and -linux (the stack-protector pair plus memcpy pass, D-282) |
| 3 real-tool tiny archives built per host | extra duospool_ global API_ARCHIVE_EXTRA, writable initialised global API_WRITABLE, clean PIC const pointer table passes with ARCHIVE duospool_globals=2 |
| core-boundary over src/api | api-malloc CB_UNDEF_SYMBOL (a malloc in src/api), ok-api passes; a core file that includes duospool/duospool.h is still CB_INCLUDE (shown in a scratch run) |
| selftest | mutation-public-api-pin (delete the rule-pin line, header-edit-no-repin flips), mutation-public-api-nm (delete the rule-writable lines, both archive-writable controls flip while ok-sections-linux stays clean), both PASS in the full selftest (213 PASS lines, exit 0, 249 s) |
| stage level | a stale line added to tests/api/CASES turned the public-api stage red with API_TEST_CASES and API_TEST_TOTAL; restored and green |

## The wrapper tests (tests/api/CASES, 27 names, ds_api_test is not the independent consumer)

abi_version_matches_macro, machine_size_and_align, boot_ds_proto_ok, boot_null_memory, boot_short, boot_misaligned, boot_overlap_content (inside, and touching on both sides: booted; one byte in: refused), boot_overlap_request,
boot_overlap_result, boot_bad_struct_size, boot_reserved_nonzero, boot_unknown_binding, boot_duplicate_binding, run_psg_tone_sinks_twice_identical, run_sink_memory_reuse, run_sink_duplicate_kind, run_sink_over_capacity (PSG and
PCM limits, a third sink, an unknown kind), run_null_machine, run_null_request, run_chunk_equivalence, peek_ram_bounds, peek_ram_reads_dsv1_block, run_pcm_first_index, digest_equals_core_digest, input_push_late_and_state,
refusal_names_round_trip (22 LOAD, 7 RUN, 6 INPUT names, equal to the core's both ways, NULL elsewhere), no_write_on_refusal (time_wrap, struct_size, reserved, descriptor reserved, NULL buffer: result, descriptors, sink memory and
machine digest unchanged). The DSV1 read is a repeatability read of the block layout, not a judge.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Selftest scratch trees did not build**
- **Found during:** the plan-end full selftest after Task 3
- **Issue:** mutation-drop-precedence, mutation-pad-order-assert and mutation-restore-skip-field build an unmutated scratch tree from CMakeLists.txt, src and tests/conformance. The new duospool and ds_api_test targets also need include/ and tests/api/api_test.c, so the scratch builds failed ("the unmutated scratch tree does not build")
- **Fix:** the three scratch roots now also copy include/ and tests/api/api_test.c; no mutation, control or check was changed or weakened. The three selftests PASS and the full selftest was re-run on the final tree
- **Files modified:** scripts/check
- **Commit:** 18bb39f

### Interpretations and additions (recorded, no stop)

- The boot result is written on a refusal (status, field index, NULL machine), like the core, so the plan's no_write_on_refusal reading "every output argument untouched" holds for run, peek_ram, digest and the machine block of boot, and boot_overlap_result leaves the block identical except the result struct itself, the same exception as the ref_mem_overlap_result case of the core.
- The manifest layer needed two codes the plan did not name for its pin-missing and manifest-malformed mini-roots: API_PIN_MISSING and API_MANIFEST_MALFORMED.
- public-api-check also compares the declared function names with the manifest names (API_FUNC_COUNT), not only the count, by sed over the DUOSPOOL_API declaration lines (no identifier extraction from comment-stripped C).
- The wrapper adds checks the core cannot make over its local copies: host request and result structs and run buffers against the machine block and each other (RUN memory_invalid, LOAD memory_invalid for boot through the stand-in content pointer), and struct_size and reserved checks on each sink descriptor (D-243).
- The real-tool tiny archives are judged against the two-function toy manifest of ok-minimal; the plan text said one-function, which would not match ok-minimal's two functions.
- ds_api_test.c is 896 lines, under the 900-line guard; the first draft was 1112 lines and was restructured, not trimmed of cases.
- Baseline B0 was re-measured after a machine sleep and a load spike spoiled the first readings (see above).
- objdump (binutils) is now a tool the public-api stage needs on Linux hosts, with nm and ar; the container and ubuntu-24.04 already have binutils. It was not added to scripts/preflight or the README because those files are outside this plan; 06-05 adds the pkgconf prerequisite and can add it there.

## Human review item (D-246, stated here and not automated)

A re-pin of api/duospool.api without a bump of DUOSPOOL_ABI_VERSION is a human review item: nothing checks it, there is no git-history check. The header's head comment and the manifest's head comment say so. Plan 06-06's independent consumer is the first proof of the header; a shape change after that proof is allowed (0.x, record 0003).

## Linux part (container, one-off, not a CI claim)

LINUX_REPRO_PARTS="gate-gcc gate-clang core-boundary-gcc" sh scripts/linux-repro: gate-gcc PASS (gcc 13.3.0 with -std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror), gate-clang PASS (clang 18.1.3), core-boundary-gcc
PASS, which now also runs the public-api stage: STATUS core-boundary ok, then CHECK public-api PASS under gcc on linux/amd64 (the PIC archive, the objdump section rule on real GNU output, the three tiny archives, ds_api_test under
the gate preset and under ASan and UBSan with leak detection). 162 s, emulated, mawk 1.3.4.

## Gates (final tree 18bb39f, one at a time)

| Gate | Result |
|------|--------|
| sh scripts/check --timing | CHECK RESULT PASS, 60 stages, 622 s (load 14 to 31) |
| sh scripts/check --selftest | SELFTEST RESULT PASS, 213 PASS lines, 249 s |
| sh scripts/audit-history --range 4a8c562c88cc5ef82a3a8c968513ecd26458d10a..HEAD | audit-history: clean (4 commits, 95 blobs), 15 s |
| the Linux parts | PASS, above |

## Requirements

git diff .planning/REQUIREMENTS.md after the plan-complete tooling: empty. This plan advances PKG-01 and CI-02 and completes neither, so requirements-completed is empty, no id was marked, and nothing needed reverting. .planning/state.json stayed untracked and byte-identical to its saved copy.

## Known Stubs

None. Nothing in the header, wrapper, checker or tests returns placeholder data.

## Owner items

None for this plan. Hand-offs recorded for later plans: the B0 numbers are load-noisy (06-10 should re-measure), and objdump joins nm and ar as a Linux prerequisite of the public-api stage.

## Threat Flags

None beyond the plan's threat model: no new network, auth or file-access surface; the wrapper reads no file, clock or environment.

## Self-Check: PASSED

Files found: include/duospool/duospool.h, api/duospool.api, scripts/public-api-check, src/api/duospool.c, tests/api/api_test.c, tests/api/CASES, docs/ci-timings-b0.tsv, 29 mini-roots under tests/gate/public-api. Commits found as ancestors of HEAD: c79dc48, 56d15d6, 2a07d64, 18bb39f.
