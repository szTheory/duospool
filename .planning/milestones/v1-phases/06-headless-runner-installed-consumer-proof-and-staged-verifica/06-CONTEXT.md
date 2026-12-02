# Phase 6: Headless Runner, Installed-Consumer Proof and Staged Verification - Context

**Gathered:** 2026-11-14
**Status:** Ready for planning
**Discuss step:** per-decision subagent fan-out (six areas: public header, runner, package and consumer, fuzzing, benchmark, LibFuturo), then one adversarial pass that reconciled the areas. The full reports are in `06-FANOUT-REPORTS.md`. Where a report and this file differ, this file wins. D-numbers continue from D-235.

<domain>
## Phase Boundary

A user outside the source tree installs the core, runs a fixture through the headless runner or an independent consumer, and gets a reproducible verdict with every observation in its own artifact. Staged fuzzing, a benchmark and the LibFuturo fit evaluation run without slowing the fast gate.

In scope (requirements RUN-01, PKG-01, CI-02, PERF-01, INTG-01): the first public header, the headless runner and its artifact set, the install layout, the independent consumer, the loader and input-script fuzz targets with fast-gate crash replay, the named-workload benchmark, and the LibFuturo mismatch record.

Out of scope: any ABI or API freeze (record 0003), a shared library, Windows, wasm, a CMake package config, a registry or release (decision 18), a LibFuturo dependency, any machine-behaviour change (no epoch or serial bump is expected), a macOS CI job.

Evidence tier for everything in this phase is E0 (repeatability). Nothing here proves accuracy.
</domain>

<decisions>
## Implementation Decisions

### Owner answers recorded in this discuss (2026-11-14)

- **D-236 Decision 12 (host/platform targets and package format): accepted as proposed.** A static `libduospool.a`, one hand-written header `<duospool/duospool.h>`, a hand-written `duospool.pc` and `bin/duospool-run`. Linux and macOS, gcc and clang. No shared library, no Windows, no wasm, no CMake package config (the "Also add a CMake config" option was offered and
  not chosen). Nothing is published to any registry and no tarball or CPack is produced. The new tool prerequisite is `pkgconf` (or `pkg-config`), recorded in the README, `scripts/preflight` and `docs-check`; on macOS it is `brew install pkgconf`. Recorded as owner-recorded in the 06-04 plan (an ADR 0009 note or the install section of the README, planner's choice,
  using the next free record number).
- **D-237 Decision 7 (LibFuturo): deferred.** No contract access is granted. The evaluation uses only material already in the repo, every LibFuturo-side statement is `assumed`, and criterion 5 is reported in its "reproducible cases for each concrete mismatch" form with INTG-01 handled by D-262. If the owner later supplies the contract (a git-ignored path outside the
  repo) or authorizes read-only sibling access, the verified rows are updated in place; that never blocks the phase.
- **D-238 Licence wording (decision 8 is already owner-recorded in record 0004).** New code files, the public header and `consumer/` carry the SPDX line `MIT OR Apache-2.0` and the holder line from record 0004. Authored fixtures keep 0BSD. No new grant, no new SPDX identifier, and `licence-check` and `provenance-check` learn the new directories. Installed docs under
  `share/doc/duospool/` are the three existing LICENSE files only.

### Public header and host boundary (research area A, reconciled)

- **D-239 Wrapper, not promotion.** A new hand-written `include/duospool/duospool.h` plus `src/api/duospool.c` implementing it over the private `ds_core.h`, `ds_obs.h` and `ds_serial.h`. The header includes only `<stddef.h>` and `<stdint.h>`, never mentions `ds_`, has no inline bodies, no floats, no `bool`, no callbacks and no `.def` includes, and has `extern "C"`
  guards. `ds_core.h`, `ds_obs.h`, `ds_text.h` stay private and uninstalled. Promoting `ds_core.h` would freeze the 1.2 MiB instance layout and the X-macro set, which record 0003 forbids.
- **D-240 Naming and marker.** Public names are `duospool_*` and `DUOSPOOL_*`. Every function is declared with a `DUOSPOOL_API` macro (extern plus default visibility) so the surface is greppable. `ds_`/`DS_` stays internal and unsupported.
- **D-241 Surface cap: nine functions, no more in Phase 6.** `duospool_abi_version`, `duospool_machine_size`, `duospool_machine_align`, `duospool_boot`, `duospool_input_push`, `duospool_run`, `duospool_peek_ram` (read-only work RAM, bounds-checked, no bus side effect; how a host reads guest-progress markers), `duospool_digest` (32 bytes, E0), `duospool_refusal_name`.
  Public sinks are PSG event log and PCM only, because the consumer asserts PCM grid structure. Not exported in 0.x: snapshot and restore, stop callbacks, `behaviour_epoch`, `build_id`, `model_set`, video/trace/device sinks, `ds_cpu_step`, bus, irq, profile tables, `ds_text`, `ds_sha256`. Each addition needs a consumer need on record and a fuzz target.
- **D-242 Handles and allocation.** `typedef struct duospool_machine duospool_machine;` is opaque. The host supplies the memory (`duospool_machine_size()`, `duospool_machine_align()`); there is no create/destroy and no allocator in the library (D-42 holds through the boundary). Boot refuses short, misaligned or overlapping memory exactly as `ds_boot` does.
- **D-243 Request shape.** Every input struct starts with `uint32_t struct_size; uint32_t reserved;` (reserved must be 0), has fixed-width members and no padding (sizes asserted in `duospool.c`). Profile bindings are `{const char *name; const char *value;}` pairs mapped through `ds_field_name`, so no field enum is public. Machine time is an absolute `uint64_t`
  deadline in OSC1 master clocks. `duospool_run` takes `until_mclk` and an array of sink descriptors (kind, data pointer, capacity); the wrapper decodes the core's little-endian sink headers so the host never parses them.
- **D-244 Refusals.** Every function returns `uint32_t`, 0 = `DUOSPOOL_OK`, otherwise `(domain << 16) | code` with domains LOAD, RUN, INPUT, MODEL, STIM (SNAPSHOT reserved). `duospool_refusal_name()` returns the existing strings ("load.size_not_allowed") and NULL for an unknown code. Consumers compare names, not numbers. No public function aborts, exits or asserts. A
  drift check asserts every row of every core `*.def` refusal file reachable through the API has a public name and none is extra.
- **D-245 Thread and reentrancy statement** in the header comment: one thread at a time per machine; distinct machines on distinct threads are safe (no writable global in core or `src/api`); calls are not reentrant on one machine; the library never calls back, never reads the clock, files or environment, and never allocates.
- **D-246 ABI version and the one pin mechanism.** `#define DUOSPOOL_ABI_VERSION 1u` and `duospool_abi_version()`. Any change to the header text, a struct layout or an API-visible semantic bumps it. The comparison is exact equality, never `<=`. One mechanism only: `api/duospool.api` with a pin line `abi N sha256 H` (sha256 of the header; N must equal the macro) plus
  the reviewed list of public functions. A header edit without a re-pin fails; a re-pin without a bump is a human review item (stated in the plan, not automated). There is no git-history check and no `ABI_STAMP`. The package version is derived from the header macro (`file(STRINGS)` in CMake and the same read in the `.pc` generation), so there is one source: package
  version `0.<abi>.0`.
- **D-247 `public-api` stage** (new, with `public-api-negatives` over `tests/gate/public-api/<case>/` in the existing mini-root style). Checks, in this order: the sha pin; a forbidden-token grep (`ds_`, `DS_`, `inline`, `float`, `double`, `bool`, any include other than stddef/stdint); a standalone compile with `-std=c11 -pedantic -Werror` (and as C++ when a C++
  compiler exists, otherwise skipped with a printed note); on the built archive, an `nm` check that the defined `duospool_*` globals equal the manifest functions exactly, every other global matches `^ds_`, no writable symbol, and undefined symbols are within `core-boundary.allow`. Do NOT extract identifiers from comment-stripped C with awk (brittle on mawk).
  `core-boundary-check` also scans `src/api/*.c` under identical rules with one include exception for `duospool/duospool.h`, with a negative case showing a `malloc` in `src/api` fails.
- **D-248 Linkage.** One static archive `libduospool.a` = core objects plus `src/api` only, built as its own `add_library(duospool STATIC ...)` that compiles the globbed core sources again (measured 0.73 s; the toy-control `ds_core` target and machinery are not touched). `ds_text` is NOT in the archive; the runner links `ds_core` and `ds_text` itself.
  `-fvisibility=hidden`, `POSITION_INDEPENDENT_CODE ON`. `ds_*` symbols stay link-visible in the archive (a static archive cannot hide them portably); the header is the contract. The `CMakeLists.txt` comment "There is no public header and no install rule (D-05)" and any other stale D-05 wording are rewritten in 06-01 and 06-04.
- **D-249 ADR 0003 tension, resolved.** 0003 says the header comes only after a consumer proves the shape. The header lands provisional in 06-01 (a comment says so) and 06-05's independent consumer is its first proof; if 06-05 forces a shape change the header changes (0.x). The posture is unchanged and no new record supersedes 0003; the TOOL-01 spike header stays throwaway.

### Headless runner (research area B, reconciled)

- **D-250 New user binary, not a conformance mode.** Target `ds_headless`, `OUTPUT_NAME duospool-run`, sources in `src/runner/` (`main.c`, `script.c/.h`, `artifact.c`, `dsv1.c`, `verify.c`). It links `ds_core` and `ds_text` only (and the core's `ds_sha256`); no new dependency. The conformance `ds_runner`, `ds_canary` and the toys stay uninstalled and untouched.
  `duospool-run --version` prints "0.x, no stability promise" and the core `abi_version`. The runner is an in-tree consumer of the private core (it reaches `inst->ram8k` in `dsv1.c`); it is not the PKG-01 independent consumer.
- **D-251 CLI, flags only (no config file, so exactly one new C parser).** `duospool-run --rom FILE --profile ID:REV [--bind FIELD=VAL]... [--model N=V]... [--mapper M] [--byte-order pce|tg16] [--header none|copier_512] [--seed N] [--input FILE] --until-mclk N --verdict dsv1:ID:CHECKS|none --expect LIST --out DIR [--stop-on-verdict] [--chunk-mclk N]`. `--expect` is a
  comma list from {progress,time,video,psg,pcm,trace}; the default is all except trace (opt-in, 24 B per instruction). The bound is absolute master clocks, maximum 2^40; there are no frame or millisecond units (`lines_per_frame` is open). `--chunk-mclk` is a test hook labelled unsupported in 0.x and must divide 2^20. `--skip-if-rom-absent` is CUT. An omitted
  `--verdict` is refused.
- **D-252 Exit codes are the ordinals in `outcomes.def` (single source):** 0 pass, 1 guest_failure, 2 timeout, 3 harness_failure, 4 skip, 5 cancelled, 6 missing_artifact. Usage errors exit 3 with no manifest. `outcomes.def` is read by the product runner, so it moves from `tests/conformance` to `src/runner/` (update `outcome-sync`, the CMake include and
  `conformance-ingest`); the planner may instead add an include directory if that is the smaller diff, but product code must not include a test path. SIGINT/SIGTERM use `signal()` (not `sigaction`, which needs a POSIX macro under `-std=c11`) to set a `sig_atomic_t` flag checked between chunks, giving `cancelled` and a partial but valid manifest. The SIGTERM control is
  driven by a deterministic test hook (a self-raise after N chunks), not by a race.
- **D-253 Artifact directory** `OUT/` (must not exist or be empty; ASCII fixed names, never derived from input): `progress.tsv`, `time.txt`, `video.dsvr`, `psg.dspe`, `pcm.dspa`, `trace.insn`, `trace.dev`, `identity.record`, and `run.manifest` written LAST. No manifest means incomplete, never pass. The runner writes the existing byte layouts (DSPE 24-byte records,
  DSPA 8-byte frames, DSVR records, insn/dev records, the canonical stream headers of D-163/D-199) from its own small writer, so the conformance `--audio-out/--video-out` writers become an independent cross-check (a gate comparison of sha256 for the same authored case). Files are created with C11 `fopen(..., "wb")` after the directory-empty check, or `"wbx"` (valid
  C11) where exclusive creation is wanted.
- **D-254 Chunked execution.** A fixed `DS_RUN_CHUNK_MCLK = 2^20` bounds memory; sinks are chunk-sized and drained to files, hashed incrementally with `ds_sha256` after every `ds_run`. Any `lost > 0` is `harness_failure`, never truncation. The core's `overshoot` is per call, so the runner computes `overshoot = max(0, machine_time - until)` and sums steps itself. The
  `progress.tsv` grid (every 2^20 and at the end: machine_time, DSV1 state, progress byte, pass, fail, notrun, read from work RAM $1F00 by the `judge_dsv1` layout, D-124) is a format constant recorded in the manifest so chunk size cannot change the file. `time.txt` is a `[time]` table: until_mclk, machine_time, stop, overshoot, steps.
- **D-255 Manifest and missing-artifact detection.** `run.manifest` is canonical `[table]`/`key = value` with no path, pid or time (D-69 string rule): `[manifest]` format, tool, core abi_version; `[request]` profile, rev, bindings in field order, until_mclk, verdict, expect; `[inputs]` content_sha256, content_len, input_sha256, input_events; one `[artifact_*]` table
  per artifact (file, expected, present, bytes, records, lost, sha256); `[outcome]` outcome, reason, judged_by; `[claims]` tier = "E0 repeatability only", statement = "no accuracy or hardware claim". The content path is never recorded. `duospool-run --verify DIR` and `scripts/run-check` (sh/awk, recomputing with the host sha tool) re-read the directory: an absent
  file, a short file or a digest mismatch is `missing_artifact`. The run's own final outcome comes from the same verify code path, after writing. Outcome precedence: harness_failure > cancelled > missing_artifact > guest_failure > timeout > pass. `--verdict dsv1` passes only with a done block whose checks are all $50 (D-124); `--verdict none` is observe-only and
  prints `judged_by = "none"`. `--max-bytes` default 256 MiB is estimated before and counted during the run.
- **D-256 Input script `.dsin` and its parser (a deliberate, recorded exception to D-40/D-51; the runner must work with no sh/awk).** Format: first line `duospool-input 1`, then `AT PORT button...` (AT decimal u64; buttons i ii select run up right down left once each, or `none`), last line `end` (so truncation never reads as a smaller script). Caps: 64 KiB, at most
  1024 events, ASCII, LF only, line at most 160 chars. ONE parser at `src/runner/script.{c,h}`: `ds_script_parse(buf, len, ev, cap, &n, &err)` with a runner-local event struct, pure and total (no allocation, no I/O, no libc number parsing; hand-rolled overflow-checked digits), closed errors in `src/runner/script_refusals.def` (too_large, header, non_ascii, cr,
  line_too_long, syntax, number, port, button, duplicate_button, too_many, no_end, trailing). Semantic checks (port populated, UP+DOWN, order, late) stay with `ds_input_push`, so there is no second rule set. Committed `.dsin` twins of the five pad scripts are cross-checked against `conformance-flatten --inputs` rows. The fuzz harness does NOT replay
  `tests/conformance/inputs/*.toml` (they would be refused at the header and the replay would be vacuous).
- **D-257 Untrusted input and rights.** ROM read with a pre-checked cap (`DS_ROM_CAP + 513`) into one bounded buffer; script read with the 64 KiB cap; no path from input is used for output; DSV1 decode treats work RAM as data. Artifacts derived from content inherit its rights: public CI only runs authored fixtures.

### Install and the independent consumer (research area C, reconciled)

- **D-258 Install layout** (GNUInstallDirs, never hard-coded `lib`): `include/duospool/duospool.h` (installed by explicit path, never `file(GLOB)`), `lib/libduospool.a`, `lib/pkgconfig/duospool.pc`, `bin/duospool-run`, `share/doc/duospool/LICENSE-*`. Nothing else: no fixtures or ROMs, no `ds_runner`, `ds_canary` or toys, no internal header. The `.pc` is hand-written
  and relocatable (`prefix=${pcfiledir}/../..`, no baked prefix), carries the ABI in its version, and `Libs.private` as needed. A gate check compares `find $prefix -type f` with the committed allow-list `consumer/INSTALLED_FILES`. A new `release` preset (-O2, `-fwrapv`, same warning set, no allocation shim, no sanitizer, `DS_BUILD_ID` set, `-ffile-prefix-map` so no
  source path leaks) is used by the package and benchmark builds; there is no separate `package` or `bench` preset.
- **D-259 Independent consumer** in top-level `consumer/` (a copyable example): `main.c` (strict C11, includes only `<duospool/duospool.h>` and libc, re-implements DSV1 judging itself and shares nothing with `tests/conformance`), `build-cc.sh` (`cc -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror $(pkgconf --cflags duospool) main.c $(pkgconf --libs --static
  duospool)`), `run-cli.sh` (POSIX sh over the installed `bin/duospool-run`, checking artifact files and the outcome name; a secondary, cheap second-language check), `expect/*.txt`, `INSTALLED_FILES`. No CMake route and no Python. The consumer calls `duospool_abi_version()` first and compares with its source-pinned literal and the header macro; a mismatch is outcome
  `harness_failure` (exit 3) printing `reason=abi_mismatch`.
- **D-260 Fixture, verdict and proof procedure (`scripts/consumer-proof`, stages `consumer-proof` and `consumer-negatives`, in the FAST gate, shared install and build with the `headless` stage).** Fixture `ds_proto` (authored 0BSD, 8 DSV1 checks). The consumer prints one line: `outcome=pass fixture=ds_proto id=1 checks=8 pass=8 fail=0 stop=until
  evidence=E0-repeatability-only`. The expect file pins verdict fields only, not a digest or a machine time (they churn every phase); instead two separate processes give byte-identical output, the digest and machine time equal the in-tree runner's for the same ROM and profile computed live in the same gate run, and the -O2 package build equals the Debug gate build
  (E0). A `psg_tone` pass may assert only structure (PCM present, frame count follows the 192-mclk grid). Procedure: build fixtures; copy `git ls-files -co --exclude-standard` into a scratch `src`; configure and build the `release` preset there; `cmake --install --prefix <scratch>/prefix`; then `rm -rf` the scratch source and build trees and assert absent (deletion,
  not `chmod`, because the Linux repro runs as root); copy only `consumer/` and the ROMs to a fresh directory; build and run under `env -i` with PATH, HOME=<scratch>, PKG_CONFIG_LIBDIR (so system `.pc` files are ignored) and, on macOS, the `DEVELOPER_DIR`/`SDKROOT` the compiler shim needs; compile with `-MD` and assert every dependency path is under the prefix or a
  system root; `mv` the prefix and rebuild (relocation); run `run-cli.sh`; leak scan (`grep -c -a` for the repo root, its `pwd -P` spelling, the scratch source path and `$HOME` over the archive, `.pc`, `duospool-run` and the consumer binary must be 0). Read `CMAKE_INSTALL_LIBDIR` instead of assuming `lib`.
- **D-261 Negative controls (each turns the stage red or yields the named non-pass outcome):** header removed from the prefix; `pkgconf --exact-version` of a wrong version fails; header with a sed-edited ABI macro gives `abi_mismatch`; the four broken ROMs `ds_proto_badsum`, `ds_proto_nodone`, `ds_proto_predone`, `ds_proto_wrongid` never give `outcome=pass`;
  `run-cli.sh` with a suppressed artifact gives `missing_artifact`; a build without the prefix-map is caught by the leak scan; an extra file in the prefix fails the allow-list; a header edit without a re-pin fails `public-api`. `--selftest` mutations: dropping the `rm -rf`, the leak scan, the relocation step or the allow-list each turns the gate red.

### LibFuturo (research area F, reconciled)

- **D-262 Mismatch record, not an adapter.** `docs/integration/libfuturo/MISMATCHES.tsv` plus a short README in that directory (ASCII, lines under 400). It is deliberately NOT in `ledger/entries` (the ledger area list is closed, needs a profile id and describes machine behaviour). Columns: id (LFM-NN), area, ds_side, ds_ref (header symbol and/or conformance case id),
  lf_side, lf_source (REPORT|file#section|secondhand, undated), verdict (fits-r1 | candidate-mismatch | unknown), status (assumed | verified | refuted | deferred), contract_ref (empty unless verified), reproducer (case id or script path), revisit. The DuoSpool side of each row is derived from this repo and pinned to a header symbol or a case; the LibFuturo side is
  always `assumed` (the only source is the secondhand paragraph in `EMULATOR-DNA.md`, `PROJECT-SEED.md` and `PROJECT.md`; ARCHITECTURE.md records that no LibFuturo source was consulted). `status = verified` requires a non-empty `contract_ref` of the form `<repo-or-doc>@<commit or version>|<file>|<sha256>|<date read>`; without it the row is assumed. Every row says "fit
  is not accuracy, compatibility or qualification". Initial rows (area report F, LFM-01..LFM-11): input mask width, sample point (the strongest: `ds_input_push` refuses a late schedule and an immutable one, so per-frame live input cannot be fed), advance granularity, video geometry and palette (raw DSVR line records, 512-entry palette), audio cadence (192 mclk grid,
  1862.66 samples per frame, fractional remainder), content spans (one span, 1 MiB cap), instance ownership, failure atomicity, persistence, profile queries, trust. Each of the five mismatches named in INTG-01 (input mask width, sample point, palette/geometry, audio cadence, content spans) gets a row with a runnable DuoSpool-side reproducer (a conformance case id or a
  short script) or an explicit "no reproducer possible, reason".
- **D-263 No adapter and no `dsx_frame_shape.h`** in Phase 6 (cut by the adversarial pass: it needs a staged consumer job that does not exist and adds a LibFuturo-shaped surface). A check folded into `docs-check` verifies that every DuoSpool-side row resolves its pin (the header symbol exists in `api/duospool.api` or the case id exists in `REQUIRED`) and recomputes
  the stated arithmetic (357,630 / 192 and the like). No LibFuturo header, symbol or dependency enters the product tree. A mismatch may justify a DuoSpool API change only through the existing "reproducible case before interface change" rule.
- **D-264 INTG-01 reporting rule.** The phase verifier decides whether the requirement is ticked, by this rule: tick only if all five named mismatches have a row with a runnable DuoSpool-side reproducer, and then record in REQUIREMENTS and the VERIFICATION report the caveat "reproducible-case form; LibFuturo side assumed, contract access deferred (decision 7)". If any
  of the five lacks a reproducer, INTG-01 stays Pending and criterion 5 is reported partial. This plan is last so a late owner answer can still land.

### Fuzzing (research area D, reconciled)

- **D-265 Targets.** Required: `loader` and `script`, both written as plain functions `int ds_fuzz_<name>(const uint8_t *d, size_t n)` in `tests/fuzz/target_<name>.c` (test code, never `src/core`), with one shim `tests/fuzz/libfuzzer_main.c` mapping `LLVMFuzzerTestOneInput` to a target through `-DDS_FUZZ_ENTRY=`. The loader target goes through the PUBLIC header
  (`duospool_boot`, `duospool_run`), not `ds_boot`; its poison-memory checks work because the host owns the instance memory. The script target fuzzes `ds_script_parse` (D-256). The snapshot target and an `.aexp` target are CUT (not exported, not in criterion 3; the `.aexp` reader is covered by the Phase 5 limit controls).
- **D-266 Loader harness is structure-aware.** A 12-byte header selects the size class (the boundary lengths of `fixtures/manifest/len_*.toml`, each also with +512 copier bytes), mapper, byte_order and header declarations, power-up policy and seed, and picks profile_id and binding strings from a table; the tail is the code, placed at image offset 0x1000 so its last
  bytes land on the HuCard reset vector at 0x1FFE. Inputs are capped at 4096 bytes. Invariants on every exec: a refusal number has a name and a valid `field_index`; a refusal leaves the instance memory byte-identical against a 0xA5 poison pattern; on accept, boot into a 0xA5 buffer and a 0x5A buffer, run a bounded `duospool_run` (about 20,000 mclk), and require equal
  digests and no run refusal. The script harness checks: parse twice gives identical output; every accepted event passes `duospool_input_push` on a freshly booted zero-ROM machine, followed by a bounded run; on refusal the reported line is at most the line count. The 64 KiB and 1024-event boundaries are a deterministic in-memory case in the fast gate.
- **D-267 Engine and fast-gate replay.** Staged: libFuzzer with `-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all -O1 -g -fno-omit-frame-pointer` (no `-fwrapv`, no integer sanitizer, no MSan) in a new `fuzz` preset (`DS_FUZZ ON`, allocation shim OFF). Linux CI: clang with the libFuzzer runtime from apt `libclang-rt-<major>-dev` (unverified on
  ubuntu-24.04; verify on the first run with an apt fallback guarded like the cc65 install). macOS: best-effort via the Homebrew `llvm@21` archive by explicit path, overridable by `DS_LIBFUZZER_ARCHIVE`, and explicitly UNCLAIMED. Linux CI is the authority. The fast gate runs `ds_fuzz_replay TARGET FILE...` (`-` reads stdin, directories are walked; ~80 lines in
  `tests/fuzz/replay_main.c`) built in the existing sanitize preset with no fuzz engine, so Apple clang works. Exit 0, 1 (crash or invariant failure), 2 (harness error); it prints `REPLAY target file bytes outcome=<refusal|accepted|script-ok>` and also does `--hex`/`--unhex`.
- **D-268 Corpus and crash promotion.** All text. `tests/fuzz/seeds/<target>/*.hex` (hand-written, at most 24 files of 1 KiB) and `tests/fuzz/regress/<target>/<NNNN>-<sha12>.hex` (at most 64 files, 4096 decoded bytes) with `tests/fuzz/regress/MANIFEST` (TSV: file, sha256 of decoded bytes, bytes, origin run id or `local`, class; NO "fixed-in commit" column). Total at
  most 512 KiB enforced; each hex file has a 0BSD SPDX header, 64 hex digits per line, ASCII; fuzz seeds are never real ROMs. `sh scripts/fuzz promote TARGET CRASH_FILE` verifies the cap, writes the hex file and the MANIFEST row, and confirms the input crashes the pre-fix build. No new conformance case kind: the corpus is its own inventory, checked by
  `scripts/fuzz-check` (codes such as `FUZZ_TARGET_NO_SEEDS`, `FUZZ_MANIFEST_DRIFT`, `FUZZ_FILE_TOO_BIG`, `FUZZ_BAD_HEX`, `FUZZ_REPLAY_EMPTY`, `FUZZ_OUTCOME_VACUOUS`) with negatives under `tests/gate/fuzz-check/`. The stage `fuzz-replay` runs after `sanitizers`. A committed planted regression case proves the stage goes red on a crashing input and green on a fixed one.
  Both accepted and refused outcomes must occur per target (non-vacuous).
- **D-269 Liveness.** `sh scripts/fuzz liveness` (also run first by `scripts/fuzz ci`) proves the fuzzer actually finds bugs: a planted bug lives in TEST code, activated only by an explicit `--plant trap|heap|shift` flag on the replay driver and the harness (never an environment variable, never in `src/core`; Phase 1 had put `DS_PLANTED_BUG` in `core.c`, do not repeat
  that). Phase 1's G5 gate with liveness and ASan canary is the lineage to reuse.

### Staged workflow and benchmark (research areas D and E, reconciled)

- **D-270 One staged workflow `.github/workflows/staged.yml`.** Triggers `schedule` (weekly cron) and `workflow_dispatch`; no `pull_request`. Jobs `fuzz-loader`, `fuzz-script`, `bench`; ubuntu-24.04, `timeout-minutes` 20, `permissions: contents: read`, the same concurrency block, checkout pinned to the same SHA as `gate.yml`, no secrets, no matrix, no dispatch inputs,
  no artifact-upload action (reproducer hex of at most 4 KiB and the one-line `FUZZ_RESULT target= execs= cov= ft= seconds= seed= crashes=` go to the log and `$GITHUB_STEP_SUMMARY`; benchmark records likewise). Each fuzz job runs `sh scripts/fuzz ci TARGET` with a `FUZZ_SECONDS=300` constant, seed logged (the run number), liveness first. `workflow-check` gets exactly
  one change (the new file shape) with negatives. The staged jobs are never needed by the `gate` aggregator. Because the workflow cannot be dispatched until its file is on `main`, it is proved offline: `workflow-check`, `scripts/linux-repro` running `scripts/fuzz liveness`, and a local benchmark run; the first scheduled run is a recorded hand-off, not a blocker.
- **D-271 Benchmark harness.** `ds_bench` in `tests/bench/` (`bench.c`, `bench_clock.c`, `bench_stats.c`), a host tool like `ds_runner` (wall clock is legal there; `src/core` stays clock-free, enforced by `core-boundary-check`), never installed, no third-party benchmark dependency. The monotonic clock (`clock_gettime` under `_POSIX_C_SOURCE 200809L`) is isolated
  behind a function pointer so tests can inject a fake clock. It reuses `src/runner/dsv1.c` for the DSV1 check (a repeatability check, not an independent judge, and labelled so).
- **D-272 Workloads and timing protocol.** `tests/bench/workloads.toml`: `video-spr-limit` (authored spr-limit, until_mclk 7,500,000, video sink), `bare-spr-limit` (same ROM and bound, no sinks, so the difference is the observation cost) and `audio-psg-tone` (authored psg-tone, until_mclk 12,000,000, PSG and PCM sinks); profile r1, power-on policy zero, no input
  script, one `ds_run` call; sink configuration is part of the workload identity. A fresh `ds_boot` per iteration outside the timer; the timer covers only the single `ds_run`. Warm-up 3 unrecorded iterations, then 15 recorded samples; a sample under 5 ms wall is quality `too_short`, not a failure. Primary metric `mclk_per_s`, secondary `guest_steps_per_s` (never
  called "instructions retired"; no hardware counters); integer arithmetic rounded to 3 significant figures; no "times real time" figure.
- **D-273 Uncertainty and in-run assertions.** Report min, median, raw MAD, max and the raw samples; no mean, standard deviation, high percentile or confidence interval at n=15. Quality is `ok` or `noisy` (noisy when MAD*100/median > 5); noise is a flag, never a red build. Assertions run on EVERY iteration including warm-up and any failure sets the workload verdict to
  `fail`: reason == UNTIL; machine_time and steps equal their pins; the DSV1 block is done and all checks pass; sink `lost` == 0; the SHA-256 of the sink bytes and the final-state digest equal their pins. Pin ONLY machine_time, steps, the final digest and one sink digest per workload, with the golden "old and new" comment convention and the label "repeatability change
  detector; no hardware speed or accuracy claim", so the pins do not duplicate and churn with conformance goldens. `sh scripts/bench --print-pins NAME` prints and never rewrites. ROM bytes are checked against the `fixtures/manifest` sha256 (`BENCH_INPUT_MISMATCH`).
- **D-274 Record and placement.** One file per invocation, `build/bench/bench.toml`, in the repo's TOML subset (checked against the `scripts/record-lint` dialect): `[identity]`, `[build]` (commit, build id, preset, compiler, flags, optimized yes/no), `[host]` (written by the `scripts/bench` wrapper from uname, CPU model, nproc; ASCII-escaped, treated as untrusted),
  `[protocol]`, `[workload.ID]` with input, assert and result tables. A failed assertion still writes the file but with no rates. Exit 0 pass; 1 an assertion failed; 2 refused or harness error (missing ROM, `BENCH_UNOPTIMIZED` for a Debug build, a sanitizer or allocation-shim build, a non-monotonic or too-coarse clock). A missing artifact is 2, never pass. The fast
  gate gains `bench-check` (`ds_bench --check`, one iteration per workload with no timing output) plus the controls: benchmark fails when correctness fails (including one toy mutant of the core), unoptimized refused, noisy flag set by a fake clock, `too_short`, input mismatch. Timing runs only in the staged `bench` job and locally with `sh scripts/bench` on the
  `release` preset (gcc). Results are pasted by a human into `docs/bench.md` (optional, never required, never read by the gate). `scripts/bench-compare` is CUT.

### Gate staging and cost (adversarial pass, binding)

- **D-275 Stage grouping.** The fast gate grows by these stages only: `public-api` (with its negatives), `consumer-proof` (with `consumer-negatives`), `headless` (runner agreement, repeatability and negatives), `fuzz-replay`, `bench-check`. LibFuturo is folded into `docs-check`. Stage count 58 becomes about 63; the count and `docs/ci-timings.md` are updated ONCE, in
  06-09, so parallel plans never conflict on `scripts/check`. The new awk-heavy checkers run in both CI jobs (gawk and mawk coverage); the heavy binary stages (`consumer-proof`, `bench-check`) run in ONE gate job only. `consumer-proof` and `headless` share one install and one build. Estimated growth about 35 to 50 s on the 483 s critical path (about 520 to 530 s),
  under the 600 s trigger; the stop rule is 540 s, measured with `--timing` locally and on the first CI run.
- **D-276 Awk portability rules for every new awk stage** (mawk and gawk both): no interval expressions `{n}`, no `gensub`, `asort` or `strtonum`, no `printf %d` on a u64 above 2^53, digests kept as strings; every new awk checker gets a `--selftest` mutation case. Lines under 400 characters, ASCII, strict C11 (`gcc 13 -std=c11 -pedantic -Werror`, bounded `%.Ns`
  formats). Strict flags stay on `consumer/`; the package build is `-fwrapv`, the consumer is not.
- **D-277 Behaviour and format neutrality.** No machine behaviour changes in this phase: no `DS_BEHAVIOUR_EPOCH` or `DS_SERIAL_VERSION` change, no `ds_text` format version change, no golden change. The manifest printer lives in `src/runner`. If a plan finds it cannot stay neutral it stops and reports.

### Plan split (binding order; each plan is one executor session)

- **06-01 Public API.** The `duospool.h` header with the provisional comment (D-249), `src/api/duospool.c`, `api/duospool.api`, the `public-api` stage and negatives, `core-boundary-check` over `src/api`, the stale D-05 wording fixes, wrapper tests (reusing the `ref_mem` cases and checking `duospool_digest` equals `ds_digest`). Stop: the header compiles standalone,
  wrapper tests and negatives pass, at most nine functions. No install yet.
- **06-02 `.dsin` parser.** `script.{c,h}`, `script_refusals.def`, the table-driven refusal corpus, the twin comparison against the flattener. Stop: corpus green, no libc number parsing.
- **06-03 Headless runner.** `src/runner/*`, `outcomes.def` move (D-252), artifact directory, manifest and verify code, the `headless` stage. Depends on 06-02. Stop: outcomes match conformance for four fixtures (pad_2btn, a psg-tone, a video scene, a DSV1 fault fixture), every negative control gives its named outcome, runner artifact sha256 equals the `ds_runner
  --audio-out/--video-out` outputs, two chunk sizes (2^20 and 2^18) give identical artifacts. RUN-01 is completable here.
- **06-04 Install and package.** `release` preset, install rules, the `.pc`, `consumer/INSTALLED_FILES`, the pkgconf preflight and README prerequisite, relocation and leak scan helpers, licence-check and provenance learning the new directories, the decision-12 record (D-236). Depends on 06-01, 06-03. Stop: an install into a scratch prefix passes the allow-list, the
  relocation test and the leak scan.
- **06-05 Independent consumer.** `consumer/main.c`, `build-cc.sh`, `run-cli.sh`, `scripts/consumer-proof`, the negatives (D-261). Stop: the pass line and all negatives, `abi_mismatch`, and the selftest mutations green on gawk and mawk. PKG-01 is completable here.
- **06-06 Fuzz fast path.** The `loader` and `script` targets, `ds_fuzz_replay`, hex corpus and promote script, `fuzz-check`, the planted regression case. Depends on 06-01, 06-02. Stop: replay runs under ASan and UBSan, at least six negatives each give their code, both accepted and refused outcomes occur per target.
- **06-07 Benchmark.** `ds_bench`, `workloads.toml`, `bench-lint`, `bench-check` and the controls. Depends on 06-03. Stop: each control fails with its own code and a Debug measure run refuses with `BENCH_UNOPTIMIZED`. PERF-01 is completable here.
- **06-08 Staged workflow.** `staged.yml`, the `workflow-check` change, `scripts/fuzz ci` and liveness. Depends on 06-06, 06-07. Stop: workflow-check negatives green; liveness finds all three plants and the replay driver reproduces each, run in `linux-repro`. CI-02 is completable here.
- **06-09 LibFuturo record and close-out.** `MISMATCHES.tsv` with reproducers, the `docs-check` fold, the stage-count and timing docs, README, phase status. Depends on all earlier plans. Stop: every DuoSpool-side row resolves its pin and recomputes its arithmetic, negatives pass, INTG-01 handled by D-264.

### Errata (orchestrator, after the first planning pass)

- **D-278 (corrects D-275): no CI job-conditional skip of a gate stage.** D-275's "heavy binary stages in ONE gate job only" is dropped. The project gate fails closed when a required check is missing or skipped (ROADMAP Phase 2 goal, RUN-02), and a skip keyed on `GITHUB_JOB` is a skip mechanism the research itself discouraged, for about 4 s on the critical path. Every
  stage runs in both CI jobs. `scripts/ci-skip-heavy`, `CHECK SKIPPED`, and any workflow-check rule for it are not built. `consumer-proof` and `bench-check` share one install and one build with `headless` to keep their cost down, and the 540 s stop rule (D-275) still applies: if the measured critical path exceeds 540 s, the cut is chosen by the 06-09 executor from the
  measured costs (candidates: shorten the benchmark `--check` bound, share more build steps), and anything that would skip a stage needs an owner decision.


- **D-279 (corrects D-266, script harness invariant, ruling after plan check 1).** The literal "every accepted event passes `duospool_input_push`" cannot hold: r1 populates port 1 only, so a parsed event on ports 2 to 5 is refused by
  the core by design (D-256 keeps port, order and button-combination checks in the core). The script harness instead (a) requires that every push answers success or a typed refusal with a name, never a crash or a write on refusal, and (b) on an
  event set restricted to the populated port 1, with no opposite directions on one event and non-decreasing times, requires that `duospool_input_push` accepts it, so the parser is at least as strict as the core where the core's rules are decidable.
  Both are carried in the 06-06 harness (renumbered 06-07 by D-280) and a seed that satisfies (b).
- **D-280 (renumbering only, after plan check 1).** Plan 06-03 is split before execution: 06-03 keeps the runner core (outcomes.def move, CLI, chunking, artifacts, trace, manifest, flags, budget, signals) and a new 06-04 takes the verify path, the awk verifier,
  the `headless` stage and its matrix (RUN-01 is completed by 06-04). The later plans move up by one: install 06-05, consumer 06-06, fuzz fast path 06-07, benchmark 06-08, staged workflow 06-09, LibFuturo and close-out 06-10; stop-rule splits take 06-11 and 06-12.
  Dependencies, stops and decisions of each plan are unchanged. Every "06-NN" in the plan-split section above is the pre-split number.

- **D-281 (corrects D-279 (b)): strictly increasing times.** The core refuses two events at the same time on the same port unless the port is strictly greater (`ds_input_push` in `src/core/io.c`, refusal `input.order`). The D-279 (b) prediction therefore applies to port-1, valid-combination scripts whose event times are STRICTLY increasing, and the harness must agree
  with the core on exactly those. A script with equal times is outside the predictable set; it must still give success or a typed refusal, never a crash. Add a seed with two port-1 events at the same time to the (a) replay so the `input.order` refusal is exercised.
- **D-282 Undefined-symbol allow-list for the public archive.** The `public-api` undefined-symbol check allows the compiler's stack-protector runtime symbols (`__stack_chk_fail`, `__stack_chk_guard`, in the platform's underscore spelling) in addition to `core-boundary.allow`, as libc-provided hardening. The build keeps the stack protector (no `-fno-stack-protector`).
  Record the allowance next to the allow-list entries with this reason, and add a negative control that a different undefined libc symbol (for example `malloc`) still fails.

### Notes for planners and executors (binding as guidance)

- Verify every code-state claim in `06-FANOUT-REPORTS.md` against the tree; the reports flag the ones they did not check (for example the `DS_BUILD_ID` value in gate builds and whether `pkgconf` is already in `linux-repro`).
- `scripts/linux-repro` must learn `pkgconf` if it is not there; the CI `gate.yml` install step needs an apt fallback for it (a workflow change: only the install step, unverified until the first run).
- `ds_text`'s `DS_TEXT_FORMAT_VERSION` counts toward the ABI bump rule in D-246 only if the public API ever exposes a text record; Phase 6 exposes none.
- The consumer and runner never emit the words "works" or "accurate"; docs-check covers README claims. Everything printed carries the E0 label.
- A HARNESS_WALL watchdog on a loaded host is re-run unchanged. Never run two gates in one checkout concurrently.

### Claude's Discretion

- File and symbol names inside the stated directories where this file does not fix them, the exact `.pc` fields, the exact wording of the refusal-name table, the choice between moving `outcomes.def` and adding an include directory (D-252), and the numbering of the decision record in 06-04.
</decisions>

<canonical_refs>
## Canonical References

- `.planning/ROADMAP.md` (Phase 6 section, the five success criteria) and `.planning/REQUIREMENTS.md` (RUN-01, PKG-01, CI-02, PERF-01, INTG-01)
- `.planning/PROJECT.md`, `AGENTS.md` (standing process protocols, CI efficiency, authority gates)
- `.planning/phases/06-headless-runner-installed-consumer-proof-and-staged-verifica/06-FANOUT-REPORTS.md` (the six area reports and the reconciliation; input, this file wins)
- `docs/decisions/0003-api-abi.md` (no freeze, 0.x), `0004-licence-visibility.md`, `0005-fixture-rights.md`, `0007-copied-code-provenance.md`, `0008-evidence-tier-policy.md`, `0001-language-build.md` and `0001-language-build.protocol.md` (G4 leak scan and G5 fuzz precedent)
- `.planning/phases/05-psg-raw-audio/05-CONTEXT.md` (D-163/D-199 stream headers, D-93 absolute bound, D-124 DSV1 judge, D-42/D-69 rules) and `.planning/phases/05.1-psg-lfo/05.1-CONTEXT.md`
- `src/core/ds_core.h`, `ds_obs.h`, `ds_serial.h`, `run_refusals.def`, `input_refusals.def`, `refusals.def`; `tests/conformance` (`outcomes.def`, `audiokinds.c`, `guestkinds.c`, `videokinds.c`, `conformance-flatten`); `scripts/check`, `core-boundary-check` and `core-boundary.allow`, `workflow-check`, `linux-repro`, `docs/ci-timings.md`, `.github/workflows/gate.yml`
- `.planning/research/ARCHITECTURE.md` (3.8), `.planning/bootstrap/EMULATOR-DNA.md` ("LibFuturo integration assessment"), `.planning/bootstrap/PROJECT-SEED.md` (the only LibFuturo sources; secondhand)
- External (unverified, cited from memory by the reports): libFuzzer docs, OSS-Fuzz ideal integration, pkgconf `--exact-version` and `${pcfiledir}`, CMake GNUInstallDirs, MAME/SameBoy/Mesen headless modes
</canonical_refs>

<deferred>
## Deferred Ideas

- A CMake package config (`duospoolConfig.cmake`) and a CMake consumer route: offered to the owner and not chosen; revisit if a CMake consumer appears.
- A shared library, FFI consumers (Python ctypes), Windows and MSVC, wasm: need a symbol export list and a record superseding 0003's static posture first.
- A macOS CI job, a fuzz corpus cache, an OSS-Fuzz integration, `bench-compare`, committed machine-readable benchmark baselines.
- The snapshot fuzz target and any public snapshot or restore API (untrusted-input surface with no consumer yet).
- The LibFuturo prototype adapter and `dsx_frame_shape.h`: only if the owner provides contract access (decision 7).
- Per-frame live input (the `ds_input_push` late and immutable-schedule limits are recorded as LFM-02, not changed here).
- Release policy and publication (decision 18).
</deferred>

---

*Phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica*
*Context gathered: 2026-11-14*
