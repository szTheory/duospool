# Phase 6: Fan-out research reports and reconciliation

**Status:** research input to 06-CONTEXT.md. Where a report and 06-CONTEXT.md differ, 06-CONTEXT.md wins. The decision labels inside each report (D-A1, D-236..., C1..., D-D1...) are the reports' own and are not the project's D-numbers; 06-CONTEXT.md renumbers from D-236.
Every code-state claim below is the report author's reading at the time and must be re-verified by the planner. URLs cited from memory are unverified.

## Area A - public header and host boundary

AREA A REPORT - first public header and host boundary (read-only research; nothing in the repo was changed)

Findings from the code: ds_core.h exposes the 1.2 MiB struct ds_instance layout, .def X-macros that are not installable, static inline ds_streq and about 90 internal declarations. The core allocates nothing: the instance lives in caller memory (ds_instance_size/align). Core objects may hold no writable symbol (CB_WRITABLE). The last built libds_core.a defines 31 external
  functions, all ds_-prefixed (stale build; recount with nm). ds_boot_request carries 13 field pointers indexed by an internal enum.

(1) RECOMMENDATION (locked decisions)
D-A1 Wrapper, not promotion. New hand-written `include/duospool/duospool.h` (installed as `<duospool/duospool.h>`) plus `src/api/duospool.c`, which implements it over ds_core.h, ds_obs.h and ds_serial.h. The header includes only <stddef.h> and <stdint.h>. It never includes or mentions ds_*. It has no inline bodies, floats, bool, callbacks or .def includes. ds_core.h, ds_obs.h
  and ds_text.h stay private. Promoting ds_core.h would freeze the instance layout and the X-macro set, which ADR 0003 forbids.
D-A2 Naming. Public names are `duospool_*` (functions, types) and `DUOSPOOL_*` (macros, enumerators). `ds_`/`DS_` is reserved internal, unsupported, and not installed. Every function is marked `DUOSPOOL_API`, a macro for `extern` plus a default-visibility attribute. The marker makes the surface greppable and keeps a later shared build correct.
D-A3 Surface cap: at most 16 functions in Phase 6. Candidate set: abi_version, behaviour_epoch (DS_BEHAVIOUR_EPOCH), build_id, machine_size, machine_align, boot, model_set, input_push, run, peek_ram (read-only work RAM, 8 KiB, bounds-checked, no bus side effects; this is how a host reads guest-progress markers), digest (32 bytes, E0 repeatability), sink_info(kind), refusal_name.
D-A4 Not exported in 0.x: snapshot and restore (untrusted-input surface, no consumer yet), stop callbacks (reentrancy hazard; hosts use absolute until_mclk and loop), ds_cpu_step, bus, irq, profile tables, ds_text and the record printer, ds_sha256. Each export adds a fuzz target and a freeze debt, so a new one needs a consumer need on record. The input-script text parser is
  host code (src/host/), not the library: the core has no parser (D-40), and the CI-02 fuzz target is that host parser. The library takes binary events only.
D-A5 Handles and allocation. `typedef struct duospool_machine duospool_machine;` is opaque. The host supplies the memory: `duospool_machine_size()` and `duospool_machine_align()` give the requirements, and the instance is placed at the host's pointer. There is no create or destroy and no malloc anywhere in the library, so the D-42 invariant holds through the boundary. The
  consumer uses `aligned_alloc` or static `_Alignas` storage. Boot refuses short, misaligned or overlapping memory exactly as ds_boot does.
D-A6 Request shape. Every input struct starts with `uint32_t struct_size; uint32_t reserved;` (reserved must be 0), has fixed-width members, and has no padding (sizes asserted in duospool.c). Profile bindings are `{const char *name; const char *value;}` pairs with a count, mapped to field indexes by ds_field_name, so no field enum is public. Machine time is OSC1 master clocks,
  as an absolute u64 deadline. Run takes `until_mclk` and an array of `struct duospool_sink` (kind TRACE, DEVICE, VIDEO, PSG, PCM; data pointer, capacity in kind units; outputs count, lost, seq, bytes). The wrapper decodes the core's little-endian sink headers so the host never parses them. The record layouts (DSVR, DSPE, DSPA, insn) remain documented definitions outside the
  header.
D-A7 Refusals. All functions return `uint32_t`, 0 = DUOSPOOL_OK, otherwise `(domain << 16) | code`. Domains are LOAD, RUN, INPUT, MODEL and STIM; the SNAPSHOT domain stays reserved. `duospool_refusal_name()` returns the existing strings ("load.size_not_allowed", "run.memory_invalid") and NULL for an unknown code. Consumers compare names, never numbers. No public function calls
  abort, exit or assert, and a hostile argument always yields a refusal. A gate drift check asserts that every row of every core *.def refusal file has a public name and that none is extra.
D-A8 ABI version. `#define DUOSPOOL_ABI_VERSION 1u` and `duospool_abi_version()` start at 1 and are bumped by any change to the header text, a struct layout, or a semantic change visible through the API. The comparison is exact equality, never <=. The consumer must call `duospool_abi_version()` first and compare it to its own source-pinned literal and to the header macro, and
  exit 3 on a mismatch. CMake side: `duospoolConfigVersion.cmake` uses `ExactVersion`, the package version is 0.0.0, and `duospool.pc` carries the ABI number. `duospool_behaviour_epoch()` is reported separately: a behaviour change moves goldens but is not an ABI change.
D-A9 Linkage. Static `libduospool.a` only, built as one archive from the core objects plus duospool.c. Core sources compile once: make ds_core an OBJECT library and build ds_core and duospool from `$<TARGET_OBJECTS:>`. Everything compiles with `-fvisibility=hidden`. There is no shared library: soname and versioned-symbol machinery under a no-freeze policy is pure cost. ds_*
  symbols stay link-visible in the archive (a static archive cannot hide them portably); the header is the contract, and the API check forbids any other prefix. This and the package layout are a proposal under the open owner gate (decision 12); see (8).
D-A10 Thread statement (in the header comment). A machine is not internally synchronised, so one thread at a time per machine. Distinct machines on distinct threads are safe, because core and wrapper hold no writable global (the CB_WRITABLE rule, extended to src/api). Calls are not reentrant on one machine. The library never calls back, never reads the clock, files or
  environment, and never allocates.
D-A11 Boundary check extension. core-boundary-check also scans src/api/*.c under identical rules (same allowlist, no allocator, no float, no writable symbol), with one include exception for `duospool/duospool.h`. A new tests/gate/core-boundary case shows a malloc in src/api failing.
D-A12 `scripts/api-surface-check` (new stage `api-surface`, plus `api-surface-negatives` over tests/gate/api-surface/<case>/ with EXPECT codes, reusing the run_controls machinery):
- It strips comments, extracts every public identifier (function, struct, enum, enumerator, macro, typedef) and diffs the list with the reviewed manifest `api/duospool.api` (one "kind name" per line, sorted). Codes: API_UNREVIEWED and API_STALE.
- Pin line `abi N sha256 H`: a header edit without a re-pin gives API_HEADER_CHANGED, and the macro must equal N.
- Lint codes: API_PREFIX, API_INCLUDE (only stddef/stdint), API_INTERNAL_TOKEN (any ds_/DS_), API_INLINE, API_FLOAT, API_CALLBACK, API_STRUCT_HEAD (first member must be struct_size).
- The header must compile alone with `-std=c11 -pedantic -Werror`, and as C++ when c++ exists.
- On the installed archive: defined globals matching `^duospool_` must equal the manifest functions exactly (API_ARCHIVE_EXTRA, API_ARCHIVE_MISSING); any other global must match `^ds_` (API_NAMESPACE); no writable symbol; undefined symbols must be a subset of core-boundary.allow.
- When the git worktree allows, if the manifest sha differs from HEAD's version, the ABI number must differ too (API_NO_BUMP; skipped with a printed note outside git).

(2) ALTERNATIVES REJECTED
- Promote ds_core.h: freezes the instance layout and X-macros.
- cbindgen-style generated header: banned by ADR 0003.
- malloc-based create/destroy: puts an allocator in the library and weakens D-42.
- Shared library or DLL: no stable-ABI payoff, and platform export plumbing.
- Stop callbacks and a public snapshot now: reentrancy, a larger attack surface and a freeze debt.
- `ld -r` plus symbol localisation: not portable across macOS and Linux.
- ABI as an automatic hash of the header: it cannot hash itself. The pinned-sha plus bump rule replaces it.
- One public enum per refusal number: it duplicates the .def files, so drift is checked mechanically instead.

(3) FOOTGUNS TO GUARD WITH TESTS
- Header leaking a core type or macro.
- A struct that gained a member without a struct_size bump or a layout assert.
- `-fwrapv`: the gate presets compile the library with it but the consumer will not. The header must not rely on signed wrap, and the consumer builds with the strict flags `-std=c11 -pedantic -Wall -Wextra -Wconversion -Werror` and no -fwrapv.
- A stale ABI number after a header edit.
- A silent refusal-name drift.
- An unaligned or overlapping host buffer (reuse the ref_mem_* cases through the wrapper).
- peek_ram out of range or on a NULL out pointer.
- A sink kind given twice, or a capacity above the maximum, must be a typed refusal.
- A wrapper that copies pointers into the machine (a memory-ownership leak): add a test that frees and reuses the host's sink memory between runs.
- Output buffers must be written as a whole or not at all on a refusal. The wrapper must not widen the core's "nothing written on refusal" guarantee.

(4) PRIOR ART
- libretro: exact-match `retro_api_version`, RETRO_API_VERSION (https://github.com/libretro/libretro-common/blob/master/include/libretro.h).
- SQLite `sqlite3_libversion_number` against SQLITE_VERSION_NUMBER, and libpng `png_check_version` (compile-time versus run-time version pairs).
- SameBoy `GB_init` on caller-supplied struct memory, which exposes its layout in gb.h: a cautionary example for D-A5 (https://github.com/LIJI32/SameBoy).
- CMake `write_basic_package_version_file(... COMPATIBILITY ExactVersion)` (https://cmake.org/cmake/help/latest/module/CMakePackageConfigHelpers.html).
- GCC visibility guidance (https://gcc.gnu.org/wiki/Visibility).
- Vulkan and Win32 `struct_size`/`sType` convention (matches the existing ds_boot_request).
- OSS-Fuzz: the harness is a plain function over bytes (https://google.github.io/oss-fuzz/).
- Mednafen and MAME have no stable C ABI (they expose libretro wrappers); ares and bsnes have no C boundary. They are evidence that hosts own the wrapper.

(5) PROOF AND TEST PLAN (no human UAT)
- The consumer is `tests/consumer/consumer.c`. It is copied to a scratch dir and built by `cc` (not CMake) against `cmake --install build/gate --prefix $tmp/prefix`. It gets only `-I$prefix/include -L$prefix/lib -lduospool`. Mechanical independence: `cc -MM` must list no header outside the scratch dir, the prefix and system dirs, and the linker trace (`-Wl,-t`) must name only
  the prefix archive. A path-free check (`strings` for the repo path) is a second assertion. A true source-unavailable run is reproducible in the existing Docker path (linux-repro) with the repo unmounted; label it as a one-off, not a CI claim.
- The consumer takes the fixture ROM path (generated by the gate, never committed), boots it, runs to a bound, uses peek_ram to read the DSV1 verdict block, and decodes it host-side. It prints a verdict line and an E0 digest. Expected outputs are not computed by the consumer: they are compared with the in-tree conformance runner's result for the same fixture. Digest equality
  shows the wrapper changes nothing and is labelled E0 repeatability.
- Negative controls:
  - ds_proto_badsum, ds_proto_nodone, ds_proto_wrongid and ds_proto_predone must each yield the matching non-pass verdict (missing artifact, not pass, for an absent marker).
  - A consumer copy with its pinned ABI literal sed-changed must exit 3.
  - A truncated ROM must give a typed refusal and exit non-zero with no abort.
  - A corrupted `.api` manifest must be caught by the api-surface-negatives cases.
- A second proof, `find_package(duospool 0.0.0 EXACT CONFIG)` with a CMake consumer, runs in the existing gcc step only.
- The staged fuzz harness and bench are other areas. This area only requires that the loader fuzz entry call duospool_boot through the public header, so the harness exercises the real boundary.

(6) CI COST
Adds three stages to scripts/check: api-surface (about 1 s), api-surface-negatives (about 10 cases, 2 to 3 s) and consumer-proof (install, cc build, 5 runs, about 2 s). That is roughly 6 s on each of the gate-gawk and gate-mawk jobs, which run in parallel, so the critical path of about 483 s grows by about 1%. Core objects compile once via the OBJECT library, so there is no
  extra compile of the core. The CMake-config consumer is limited to the gcc step. Nothing is staged to a nightly job except fuzzing and the bench.

(7) EXISTING-CODE IMPACTS AND ERRATA RISKS
- The "no public header, no install rule (D-05)" wording must be updated in CMakeLists.txt, ds_core.h, ds_obs.h, ds_snapshot.h, ds_text.h, README.md, and wherever scripts/docs-check asserts it.
- Ordering tension with ADR 0003 ("header only after a consumer proves the shape"). Resolve by sequencing: the first plan writes the consumer's needs list and the consumer against an internal shim; the header is then fixed from it. Record this in a new ADR 0009 "first public header, 0.x, unfrozen" that cross-references 0003 and does not supersede it.
- The toy-control machinery and `DS_CORE_SOURCES` glob assume src/core only. Moving to an OBJECT library must not change the mutated-toy builds.
- ds_text stays internal, so the headless runner's accept record stays an in-tree concern. If the runner is to be a pure public consumer it must write its own artifacts from sinks. This is a boundary question for the runner area.
- The install is built from a Debug gate preset (-O0, -fwrapv), which is fine for the proof; a release preset is a later decision.
- The existing `-fwrapv` hint in the sanitize preset shows the core is clean without it; verify with the consumer and the sanitize preset.

(8) OWNER-GATE ITEMS
- Decision 12 (host/package format). Proposed default: a static archive, one header, a hand-written `.pc`, and an exact-version CMake config under an install prefix; Linux x86_64 as the CI host, macOS aarch64 as the dev host. Open: shared libraries, Windows MSVC, wasm, registry packaging, and any release or publication.
- Decision 6 (ABI posture) stays no-freeze. The ABI number in D-A8 is a pin, not a stability promise.
- No licence, rights or visibility gate is crossed. The LibFuturo adapter is a separate area.

## Area B - headless runner

AREA B REPORT - headless runner (RUN-01). D numbers start at D-236 (last used D-235).

(1) RECOMMENDATION
D-236 New user binary, not a conformance mode. Target `ds_headless`, OUTPUT_NAME `duospool-run`, sources `src/runner/` (main.c, script.c/.h, artifact.c, dsv1.c, verify.c). Links ds_core + ds_text (+ ds_sha256 from the core) only; no new dependency. `ds_runner` stays uninstalled and untouched (404 case TSV, awk-fed, rights-gated). Install rule: `install(TARGETS ds_headless
  RUNTIME COMPONENT runtime)` is a proposal; the package format itself stays decision 12 (owner). The binary says "0.x, no stability promise" in `--version`, which also prints the core abi_version (exact match, record 0003).
D-237 Share nothing with runner code except formats. Reuse byte layouts: DSPE 24-byte records, DSPA 8-byte frames, DSVR records, insn/dev 24-byte records, with the canonical stream headers of D-163/D-199 ("duospool-psg" NUL u32 1 ..., "duospool-pcm", "duospool-video"). The runner writes them from its own ~60-line writer, so the conformance `--audio-out`/`--video-out` writers
  become an independent cross-check (gate stage compares sha256 of runner `.dspa/.dspe/.dsvr` against `ds_runner --audio-out/--video-out` for the same authored case).
D-238 CLI, flags only (no config file, so only ONE new C parser): `duospool-run --rom FILE --profile ID:REV [--bind FIELD=VAL]... [--model N=V]... [--mapper M] [--byte-order pce|tg16] [--header none|copier_512] [--seed N] [--input FILE] --until-mclk N --verdict dsv1:ID:CHECKS|none --expect LIST --out DIR [--stop-on-verdict] [--chunk-mclk N, test only, must divide 2^20]`.
  `--expect` is a comma list from {progress,time,video,psg,pcm,trace}; default is all except trace (trace is opt-in, 24 B per instruction). Bound is absolute master clocks (core D-93), max 2^40; no frame/ms units (lines_per_frame is open).
D-239 Exit code = ordinal in outcomes.def (single source): 0 pass, 1 guest_failure, 2 timeout, 3 harness_failure, 4 skip, 5 cancelled, 6 missing_artifact. Usage errors exit 3 with no manifest. SIGINT/SIGTERM set a sig_atomic_t flag checked between chunks, giving `cancelled` plus a partial but valid manifest. `skip` only via explicit `--skip-if-rom-absent` (owner's private-ROM lane).
D-240 Artifact dir `OUT/` (must not exist or be empty; ASCII fixed names, never derived from input): `progress.tsv`, `time.txt`, `video.dsvr`, `psg.dspe`, `pcm.dspa`, `trace.insn`, `trace.dev`, `identity.record` (ds_text_record with run=NULL, so no misleading [run] table), and `run.manifest` written LAST. No manifest = incomplete, never pass.
D-241 Chunked execution bounds memory and is proven safe: a fixed constant DS_RUN_CHUNK_MCLK = 2^20 (about 3 frames); sinks are chunk-sized (insn about C/6+2 records, pcm C/192+maxstep frames, vid 4 MiB), drained to files and hashed incrementally with ds_sha256 after every ds_run call. Any `lost>0` is harness_failure (conformance precedent), never silent truncation. chunk_equiv
  already proves run(N)+run(M)==run(M) including video and audio streams. Footgun fixed here: the core's `overshoot` is per call, so a previous chunk may already pass the bound; the runner computes overshoot = max(0, machine_time - until) and sums steps itself.
D-242 `time.txt` is `[time]` table in ds_text style: until_mclk, machine_time, stop ("until" or "callback"), overshoot, steps. `progress.tsv`: one row per 2^20 grid point and at the end: machine_time, DSV1 state, progress byte, pass, fail, notrun, read from work RAM $1F00 by the same layout as judge_dsv1 (D-124). Grid is a format constant recorded in the manifest, so chunk size
  cannot change the file.
D-243 Input script `.dsin` (new, 64 KiB max, <=1024 events, ASCII, LF only, line <=160): first line `duospool-input 1`, then `AT PORT button...` (AT decimal u64; buttons i ii select run up right down left once each, or `none`), last line `end` (truncation can never read as a smaller script, as the INPUT/END TSV precedent). Parser `ds_script_parse(buf,len,ev,cap,&n,&err)`: pure,
  total, no alloc, no I/O, no libc number parsing (hand-rolled overflow-checked), closed errors in `src/runner/script_refusals.def` (too_large, header, non_ascii, cr, line_too_long, syntax, number, port, button, duplicate_button, too_many, no_end, trailing). Semantic checks (port populated, UP+DOWN, order, late) stay with ds_input_push, so no second rule set.
D-244 `run.manifest` (canonical `[table]`/`key = value`, no path, pid, time; D-69 string rule): [manifest] format=1, tool, core abi_version, build_id; [request] profile, rev, bindings in field order, until_mclk, verdict, expect; [inputs] content_sha256, content_len, input_sha256, input_events; per-artifact [artifact_psg] etc.: file, expected, present, bytes, records, lost,
  sha256; [outcome] outcome, reason, judged_by; [claims] tier = "E0 repeatability only", statement = "no accuracy or hardware claim". Content path is never recorded.
D-245 Expected-artifact detection: the manifest lists every `--expect` artifact. A separate verifier (`duospool-run --verify DIR`, plus `scripts/run-check` in sh/awk recomputing with the host sha tool) re-reads the directory: absent file, short file, or digest mismatch => `missing_artifact`. The run's own final outcome is taken from this same verify code path, after writing.
D-246 Outcome precedence: harness_failure (refusal, lost>0, budget, I/O) > cancelled > missing_artifact > guest_failure > timeout > pass. `--verdict dsv1` pass needs a done block with all checks $50 (D-124); `--verdict none` is observe-only: it may pass only if time stop and all artifacts verified, with `judged_by = "none"` printed; an omitted `--verdict` is refused. Budget:
  `--max-bytes` default 256 MiB, estimated before the run and counted during it.
D-247 Untrusted input: ROM read with a pre-checked cap (DS_ROM_CAP + 513) and one bounded buffer; script read with a 64 KiB cap; artifact files created exclusively (`wx` not in C11; use fopen "wb" only after the directory-empty check), no path from input; DSV1 decode treats RAM as data. Artifacts derived from content inherit its rights: public CI only runs authored fixtures.

(2) ALTERNATIVES REJECTED
- Extend ds_runner (kind-based, TSV-fed, test code, would have to be installed with its private headers): couples users to the gate and its awk front end.
- Config file or the conformance `request` k=v grammar: a second hand parser, or test-code dependence; 13 fields fit repeatable flags.
- TOML-subset input scripts in C: the awk parser exists for hand-edited data (D-51); a C TOML reader is a larger fuzz surface. `.dsin` is 12 grammar lines.
- Unjudged "pass" by default (honesty hazard), single combined stream file (breaks "separate artifacts"), wall-clock-sized chunks (nondeterministic), truncating on a full sink (incomplete evidence).

(3) FOOTGUNS TO GUARD WITH TESTS
Chunk-size-dependent output (progress grid, overshoot); manifest-before-artifacts ordering; empty-but-present file read as complete; lost>0 hidden; a verifier trusting its own writer; script with CR, NUL, huge numbers, 1025 events, no `end`; seed with zero policy; ROM path leaking into manifest; zero-step final call; DSV1 block read before first step (poison-t0 precedent);
  outcome ordinal drifting from outcomes.def; rights-gated output (public CI never writes video of non-authored images).

(4) PRIOR ART
MAME `-video none -seconds_to_run -wavwrite -aviwrite` (https://docs.mamedev.org/commandline/commandline-index.html); SameBoy tester, length-bounded headless (https://github.com/LIJI32/SameBoy/tree/master/Tester); Mesen `--testrunner` with exit codes (https://www.mesen.ca/docs/); blargg-style memory-status protocol (https://github.com/christopherpow/nes-test-roms) which DSV1
  mirrors; libFuzzer and OSS-Fuzz ideal integration, a plain `LLVMFuzzerTestOneInput(const uint8_t*,size_t)` (https://llvm.org/docs/LibFuzzer.html, https://google.github.io/oss-fuzz/advanced-topics/ideal-integration/); CMake install components and GNUInstallDirs (https://cmake.org/cmake/help/latest/command/install.html). Libretro has no headless contract, so nothing copied. I
  did not fetch these pages this session; URLs are from memory, so a planner should confirm them.

(5) PROOF AND TEST PLAN (no human UAT)
Stage `headless` in scripts/check: (a) run 4 authored fixtures (pad_2btn correct, a psg-tone, a video scene, a DSV1 fault fixture) -> outcome equals the conformance RESULT outcome for each (agreement test with judge_dsv1); (b) run twice and in two chunk sizes (2^20 and 2^18): all artifact sha256 identical, labelled E0; (c) runner `.dspa/.dspe/.dsvr` sha equals
  `--audio-out/--video-out` sha; (d) script cross-check: C parser events equal `conformance-flatten --inputs` rows for committed `.dsin` twins of the 5 pad scripts. Negative controls (each must exit with the named outcome): delete `pcm.dspa` after a run then `--verify` -> 6; truncate it; flip one byte; run with `--expect pcm` but a build that never emits pcm (toy mutant of the
  artifact writer, `tests/controls/`) -> 6; no-input and wrong-input scripts -> 1; bound too small -> 2; bad profile/script/over-cap ROM -> 3; SIGTERM mid-run -> 5; `lost>0` forced by a tiny test sink -> 3; omitted `--verdict` -> 3. Script parser: table-driven refusal corpus + corpus-replay from the fuzz crashes (CI-02 reuse).

(6) CI COST
Compile adds about 3 s; stage `headless` about 4 s and controls about 3 s, run once per job (gawk and mawk, so the verifier's awk is covered on both), about +7 s on the 483 s critical path (under 2 percent). Fuzz of `ds_script_parse` stays in the staged job; the fast gate only replays saved crash inputs. Video runs are kept short (2-3 frames) so the 22 MB per machine second
  never enters the PR path.

(7) EXISTING-CODE IMPACTS / ERRATA RISK
- Runner reaches `inst->ram8k` (no peek API, D-108) and private ds_core.h/ds_obs.h: acceptable for this in-tree consumer, but it is a shape issue for Area A's public header. Isolate it in `dsv1.c`; the one proposed public addition would be a read-only RAM accessor, to settle with Area A.
- `outcomes.def` lives in tests/conformance and is read by outcome-sync and ds_runner: product code should not include test paths. Proposed move to `src/runner/outcomes.def` with updates to outcome-sync, CMake include and conformance-ingest. Alternative: add an include dir (smaller diff).
- D-40/D-51 say no parser in C: D-243 is a deliberate, recorded exception (the runner must work with no sh/awk). ds_text format version 8 and the goldens stay untouched because the manifest printer lives in src/runner.
- Stream-header writers exist only in test code (audiokinds.c, videokinds.c); duplicating is intentional (D-237).
- `ds_input_push` refuses late schedules; scripts are whole-run and declared before the first step (per-frame feeding stays out).
- conformance-run's `--audio-out`/`--video-out` rights rule (authored fixtures only) does not apply to the user binary; the manifest instead carries no path and the rights note in D-247.

(8) OWNER GATES
None crossed by D-236..D-247 except package format/install (decision 12): proposed default is to add the install rule and component but ship no archive or package format. Open: whether `duospool-run` is a name the owner wants (working-name caveat in PROJECT.md), and Area A's public-header decision for the RAM accessor.

## Area C - installed package and independent consumer

AREA C REPORT: installed package and independent consumer (PKG-01; decision 12 stays OPEN)

(1) RECOMMENDATION (locked decisions)
C1. Installed library is ONE static archive `lib/libduospool.a`, built from a new explicit `add_library(duospool STATIC ...)` (never BUILD_SHARED_LIBS) with alias `duospool::duospool` and POSITION_INDEPENDENT_CODE ON (a libretro-style wrapper is a .so/.dylib and must link the archive). It compiles the same globbed src/core/*.c and src/text/*.c plus the new facade source.
  Measured: those 21 files compile at -O2 in 0.73 s wall (4 jobs), so double-compiling is cheaper than refactoring ds_core/ds_text into OBJECT libraries; do not touch the toy-control machinery. Static avoids soname, visibility, rpath and install_name promises that ADR 0003 forbids. Shared is deferred until a consumer needs FFI (Python ctypes cannot load a .a), which is ADR
  0003's reopen condition.
C2. Ship BOTH a hand-written `duospool.pc` (the primary contract: any build system) and a minimal CMake package (`install(TARGETS duospool duospool-run EXPORT duospoolTargets)`, `install(EXPORT ... NAMESPACE duospool:: DESTINATION lib/cmake/duospool)`, a 3-line `duospoolConfig.cmake.in`, `write_basic_package_version_file`). About 40 lines in total; the .pc alone is enough for a
  non-CMake consumer. Both are exercised by the gate (an untested .pc or config rots). Flip: drop the CMake config if it ever costs more than it proves.
C3. Layout via GNUInstallDirs: `include/duospool/duospool.h` (include as `<duospool/duospool.h>`; internal src/core and src/text headers are never installed), `lib/libduospool.a`, `lib/pkgconfig/duospool.pc`, `lib/cmake/duospool/*`, `bin/duospool-run` (the RUN-01 headless runner; its name belongs to Area A), `share/doc/duospool/LICENSE-*` (record 0004). `share/duospool` holds
  nothing: the core reads no data files (profiles are built in). Fixtures and ROMs are never installed. The conformance `ds_runner`, `ds_canary` and toys are never installed. A gate check compares `find $prefix -type f` with the committed allow-list `consumer/INSTALLED_FILES`, so an accidental install fails.
C4. Version and pin. `project(duospool VERSION 0.A.0)`, where A is the integer `duospool_abi_version()` (one source file, name set by Area B, read by CMake). Pins: `find_package(duospool 0.A.0 EXACT CONFIG REQUIRED)` with COMPATIBILITY **SameFullVersion** (ExactVersion is deprecated since CMake 4.4, checked at cmake.org; SameFullVersion exists since 3.11 and Ubuntu 24.04 ships
  3.28), `pkgconf --exact-version=0.A.0 duospool`, and at run time `duospool_abi_version() == DUOSPOOL_ABI_VERSION` (header against library). A version string alone is a weak tripwire under 0.x, so add a static gate check `abi-stamp`: `src/api/ABI_STAMP` stores sha256(public header) for the current A. A header edit with the same A fails, and a bump in the same commit passes.
  The mismatch outcome is its own consumer exit code, never pass.
C5. The .pc is relocatable: `prefix=${pcfiledir}/../..`, with no configure_file baking of the install prefix (that would break `cmake --install --prefix`). I verified this with pkgconf 3.0.9: after `mv` of the prefix, --cflags/--libs follow, and `--exact-version` passes and fails correctly. Use PKG_CONFIG_LIBDIR (not PATH) in the proof so system .pc files are ignored. The CMake
  export is relocatable by default.
C6. Consumer lives in top-level `consumer/`: `main.c` (strict C11, includes only `<duospool/duospool.h>` and libc, re-implements DSV1 judging itself and shares nothing with tests/conformance), `build-cc.sh` (`cc -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror $(pkgconf --cflags duospool) main.c $(pkgconf --libs --static duospool)`), `CMakeLists.txt` (the find_package
  route), `run-cli.sh` (the cheap second-language consumer: POSIX sh over the installed `bin/duospool-run`, checking the artifact files and the exit and outcome name), `expect/*.txt`. No Python (not a gate prerequisite). Licence: 0BSD if `licence-check` admits it for the directory (copyable example), else the repo default.
C7. Fixture and verdict: `ds_proto` (authored 0BSD, 8 DSV1 checks, reaches done in under 2 frames). The consumer drives boot, run, progress marker and the public sinks, and prints one line: `outcome=pass fixture=ds_proto id=1 checks=8 pass=8 fail=0 stop=until evidence=E0-repeatability-only`. The expect file pins verdict fields only, NOT digest or machine time: the digest covers
  whole state and would churn every phase. Instead (a) two separate processes give byte-identical output, (b) the machine time and digest equal the in-tree runner's for the same ROM and profile, computed live in the same gate run, and (c) the -O2 package build equals the Debug gate build (a free cross-optimisation determinism check, E0). The consumer may add a psg_tone pass
  that asserts only structure (the PCM artifact exists and its frame count follows the 192-mclk grid).
C8. Proof procedure, new stages `consumer-proof` and `consumer-negatives` in scripts/check, driven by `scripts/consumer-proof`:
 1. `fixture_build_run`.
 2. Copy `git ls-files -co --exclude-standard` into `$S/src` (`-o` so a new untracked file is not a false red).
 3. Configure a new preset `package` (Release, same warning set, -fwrapv, `-ffile-prefix-map=$S/src=.`), build only duospool and duospool-run, and `cmake --install --prefix $S/prefix`.
 4. **`rm -rf $S/src $S/build`**, then assert `[ ! -e ]`. This is deletion, not the spike's `chmod -R a-rwx`: chmod is ineffective for root, and scripts/linux-repro runs the gate as root in a container.
 5. Copy only `consumer/` and the ROMs to `$S/c`. Build and run under `env -i` with PATH, HOME=$S/home and PKG_CONFIG_LIBDIR only, cwd `$S/c`. Compile with `-MD` and assert every dependency path is under the prefix or a system root.
 6. Build by route A (cc and pkgconf) and route B (cmake and find_package). Their outputs must be identical.
 7. `mv` the prefix, rebuild route A (relocation).
 8. Run `run-cli.sh`.
 9. Leak scan: `grep -c -a` for the repo root, its `pwd -P` spelling, `$S/src` and $HOME over the .a, .pc, cmake files, duospool-run and the consumer binary must be 0. This is the spike's G4 scan, reused.
C9. Placement: both stages in the FAST gate. No separate job and no macOS CI job in Phase 6. The owner's local gate is macOS and CI is Linux, so both platforms already run it. Platforms: Linux and macOS, gcc and clang, static. Windows and MSVC are unsupported, untested and unclaimed. Gate tool addition: `pkgconf` or `pkg-config` (README, preflight, docs-check).
C10. Nothing is published: no CPack, no registry, no tarball, no CI artifact upload. The gate always installs with `--prefix <scratch>` and never to /usr/local. Decision 18 and publication are untouched.

(2) ALTERNATIVES REJECTED
- CMake-only: it locks out Make, Meson and shell consumers, the independence the criterion asks for.
- .pc-only: no CMake consumer proof, and weak on Windows. Both together cost about 15 lines more.
- Shared library: it creates the ABI surface ADR 0003 refuses. If it is added later it needs a symbol export list.
- Two installed archives (ds_core and ds_text): this leaks internal target names into the export set.
- Merging libs with `$<TARGET_OBJECTS>`: it forces an OBJECT refactor that risks the toy controls.
- chmod hiding of the trees: root-fragile and leaves the tree unreadable on a crash.
- Hiding by `mv` of the live repo: it breaks the running gate.
- Committing a digest or machine-time literal: it churns every phase.
- A macOS CI job: 10x minute cost on private runners for no distinct failure class today.
- An `abi_version` that only appears in the version string: not a tripwire.

(3) FOOTGUNS TO GUARD
- Baked .pc prefix.
- `lib64` versus `lib`: the proof must read CMAKE_INSTALL_LIBDIR, not hardcode it.
- A pin without a header hash.
- `DW_AT_comp_dir` and `__FILE__` leaks: the `-ffile-prefix-map` is needed, with a leaky-build control.
- A consumer that prints the expected line without calling the library: guarded by the broken-ROM controls.
- `file(GLOB)` picking up a new internal header.
- Installing the giant `struct ds_instance`: the public header must be opaque, with caller memory sized by a `duospool_instance_size()` call, so no layout is exported.
- The header must be C11-pedantic clean and compile standalone, with `extern "C"`. A C++ syntax check stays staged and optional, since g++ is absent on some images.
- Missing `-fPIC`.
- Environment leakage (CPATH, LIBRARY_PATH, CMAKE_PREFIX_PATH): scrubbed by `env -i`.
- Root-user chmod illusions.
- A consumer verdict worded "works" or "accurate": the consumer prints the E0 label, and docs-check covers README claims.

(4) PRIOR ART
- libretro: `retro_api_version()` exact match, cores are shared libraries (https://docs.libretro.com/development/cores/developing-cores/).
- SameBoy: `make lib` produces a static and shared library with no stable ABI (https://github.com/LIJI32/SameBoy).
- CMake `write_basic_package_version_file` and `COMPATIBILITY` values (https://cmake.org/cmake/help/latest/module/CMakePackageConfigHelpers.html); cmake-packages(7).
- pkgconf `--exact-version` and `${pcfiledir}` (https://github.com/pkgconf/pkgconf).
- zlib and libpng ship both .pc and a CMake config.
- The repo's own G4 precedent: docs/decisions/0001-language-build.protocol.md line 93.

(5) PROOF AND TEST PLAN (no human UAT)
Positive: steps 1 to 9 above. Negative controls, each of which must turn the stage red or give the named non-pass outcome:
- header removed from the prefix (build fails);
- `pkgconf --exact-version` and `find_package(duospool 0.999.0 EXACT)` both fail;
- header with a sed-edited abi macro (consumer exits `abi_mismatch`);
- ROMs `ds_proto_badsum`, `ds_proto_nodone`, `ds_proto_predone` and `ds_proto_wrongid` (already built by fixture-build): never `outcome=pass`;
- `run-cli.sh` with a requested artifact suppressed gives `missing_artifact`;
- a build without prefix-map is caught by the leak scan;
- an extra file in the prefix fails against INSTALLED_FILES;
- a header edit without a bump fails abi-stamp.
Add `--selftest` mutations: dropping the `rm -rf`, the leak scan, the relocation step or the allow-list each turns the gate red.

(6) CI COST
Local estimate: configure about 1 s, library and runner build under 3 s, consumer route A under 1 s, route B about 2 s, negatives about 5 s. That is 10 to 15 s per job, in both parallel jobs. It adds about 15 s to the 483 s critical path (about 3%) and no new job. This is an estimate, not a measurement, so re-measure on the first CI run. There is no staged job. A later optional
  `workflow_dispatch` macOS or shared-library matrix is added only if decision 12 claims it.

(7) EXISTING-CODE IMPACTS
- CMakeLists.txt and CMakePresets.json: add the `package` preset and install rules. `add_compile_options` is global, so the package preset needs its own binary dir.
- `core-boundary-check` and its allow-list must learn `src/api`.
- README prerequisites, `scripts/preflight` and docs-check need pkgconf. It is already in linux-repro, and the ubuntu-24.04 runner image should carry it (verify on the first CI run, with an apt fallback).
- `licence-check` and `provenance` need the new directories.
- ADR 0003 tension: "header only after a consumer proves the shape". Execute it as the first header introduced in the same plan as its first consumer, marked 0.x, with the TOOL-01 header kept throwaway. A short note in the phase CONTEXT or a new record suffices; the posture does not change.
- DS_BUILD_ID is "unset" in gate builds, so the package preset should set it.
- ds_text's `DS_TEXT_FORMAT_VERSION` should count toward the ABI bump rule.

(8) OWNER GATES
Decision 12 stays OPEN. Proposed default: static `libduospool.a`, plus `.pc` and a CMake config, on Linux and macOS, with gcc and clang, no Windows and no shared library, with no macOS CI claim beyond the owner's local gate. The new gate prerequisite pkgconf (a tool, not a product dependency) is routine and not an owner gate. Release policy (decision 18), publication and
  registries stay out of scope.

## Area D - staged fuzzing and fast-gate crash replay

AREA D REPORT - staged fuzzing and fast-gate crash replay (CI-02). Decisions are labelled D-D1.. for the orchestrator to renumber (Phase 5.1 ended at D-235).

(1) RECOMMENDATION
D-D1 Targets. Required: `loader` and `script`. Bonus, shipped second: `snapshot`. All are plain functions `int ds_fuzz_<name>(const uint8_t *d, size_t n)` in `tests/fuzz/target_<name>.c` (test code, never src/core). One shim `tests/fuzz/libfuzzer_main.c` maps `LLVMFuzzerTestOneInput` to a target through `-DDS_FUZZ_ENTRY=`. The same function serves libFuzzer, the replay driver
  and any later OSS-Fuzz-style engine.
D-D2 `loader` is structure-aware, because ROMs are 256 KiB to 1 MiB. A 12-byte header selects the size class (the boundary lengths of fixtures/manifest/len_*.toml, each also with +512 copier bytes), the mapper, byte_order and header declarations, the power-up policy and seed, and picks profile_id and bindings strings from a table plus one NUL-split tail string. The tail is the
  code, placed at image offset 0x1000 up to 0x1FFF. Its last two bytes are therefore the HuCard reset vector at 0x1FFE (reachability footgun: a plain prefix never reaches the vector). The rest of the image is a fixed fill. Inputs are capped at 4096 bytes, so crash files stay tiny.
 Invariants checked on every exec:
 - the refusal number has a name in refusals.def and field_index is valid;
 - a refusal leaves the instance memory byte-identical, checked against a 0xA5 poison pattern (the ds_boot contract);
 - on accept, boot into a 0xA5 buffer and a 0x5A buffer, run a bounded ds_run of about 20000 mclk with all sinks attached, and require equal digests and no run refusal.
D-D3 `script` fuzzes the Phase 6 C parser: `ds_script_parse(const char *text, size_t len, struct ds_input_event *ev, size_t cap, struct ds_script_result *res)`.
 - It lives in a host-side library, not src/core, and is pure: no allocation, stdio, locale or strtoull; a hand-written digit loop with overflow checks.
 - Embedded NUL and non-ASCII are refused; the length is explicit.
 - Caps follow the existing awk limits: 64 KiB script, 400-character lines, DS_INPUT_MAX events.
 - Refusals are a closed `script_refusals.def` ("script.NAME") carrying a 1-based line.
 Harness invariants: parse twice gives identical output; on OK, every event passes ds_input_push on a freshly booted zero-ROM instance (parser at least as strict as the core), followed by a bounded run; on refusal, line is at most the line count. libFuzzer max_len is 16384. The 64 KiB and 1024-event boundaries go to a deterministic in-memory case in the fast gate. A dictionary
   `tests/fuzz/dict/script.dict` holds format-1 tokens.
D-D4 `snapshot` is delta-encoded: the input is (u32 offset, u8 value) patches plus a truncation length over one pristine snapshot of a booted zero-ROM instance. It runs ds_restore. A refusal leaves the instance unchanged. On accept the re-snapshot equals the input and a bounded run is defined. Seeds and the pristine stream are generated by the harness (`ds_fuzz_replay
  --emit-seed`), never committed, because the stream is 92553 bytes and its layout changes with the serial version. Worth including: untrusted saves are a named boundary, and coverage guidance beats the splitmix64 flips of snapshot_hostile. Not required for CI-02.
D-D5 The `.aexp` reader (awk, reads only committed files, caps already tested) gets no fuzz target. Parsing is covered by the Phase 5 limits controls.
D-D6 Engine. Staged: libFuzzer, `-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all -O1 -g -fno-omit-frame-pointer`, no -fwrapv, no `integer` sanitizer (unsigned wrap is defined C and noisy), no MSan. A new CMake preset `fuzz` (DS_FUZZ ON, DS_ALLOC_SHIM OFF, build/fuzz) builds ds_fuzz_<target>. Linux CI: clang, linking the libFuzzer runtime from apt
  `libclang-rt-<clang major>-dev`, guarded like the cc65 install (verify on the first run [U]). macOS dev: /usr/bin/clang plus the llvm@21 archive `libclang_rt.fuzzer_osx.a` by explicit path and `-lc++`, overridable by `DS_LIBFUZZER_ARCHIVE`. This is D-17 from record 0001; conformance-run records that Homebrew clang hangs as the compiler. On arm64 export
  `ASAN_OPTIONS=handle_sigtrap=1`; use `detect_leaks=1` on Linux only; `UBSAN_OPTIONS=print_stacktrace=1`. Flags: `-timeout=10 -rss_limit_mb=2048 -max_len=<per target> -dict=... -use_value_profile=1 -seed=<run number>` (logged; a fixed seed would repeat exploration), plus `-print_final_stats=1`.
D-D7 Replay in the fast gate. One binary, `ds_fuzz_replay TARGET FILE...` (`-` reads stdin, directories are walked), from `tests/fuzz/replay_main.c` (about 80 lines). It is built in the existing sanitize preset (ASan and UBSan, so the gate catches memory bugs) with no fuzz engine, so Apple clang works. Exit codes: 0, 1 crash or invariant failure, 2 harness error. It prints
  `REPLAY target file bytes outcome=<refusal|accepted|script-ok>`. It also does hex conversion (`--hex`, `--unhex`) and `--emit-seed`. A new stage `fuzz-replay` (59 stages) runs after `sanitizers` through `scripts/fuzz-check`, with its negative controls in tests/gate/fuzz-check/ following the existing mini-root pattern.
D-D8 Corpus layout, all text. `tests/fuzz/seeds/<target>/*.hex` (hand-written, at most 24 files and 1 KiB each) and `tests/fuzz/regress/<target>/<NNNN>-<sha12>.hex` (at most 64 files, 4096 decoded bytes) with `tests/fuzz/regress/MANIFEST` (TSV: file, sha256 of decoded bytes, bytes, origin run id or `local`, class, fixed-in commit). Total at most 512 KiB, enforced. Each hex file
  has a 0BSD SPDX header, 64 hex digits per line, ASCII. The script target also replays tests/conformance/inputs/*.toml raw, by extension. The staged job also seeds from the same directories, so every seed is 0BSD-authored. Rule: fuzz seeds are never real ROMs. Committed binary files are impossible anyway (item 7).
D-D9 Crash to regression. `sh scripts/fuzz promote TARGET CRASH_FILE` verifies the size cap, writes the hex file and a MANIFEST row, and confirms the input crashes the pre-fix build. The fix commit then adds the file, so the stage goes red before the fix and green after. No new case kind: the corpus is its own inventory, with a REQUIRED-style check (`FUZZ_TARGET_NO_SEEDS`,
  `FUZZ_MANIFEST_DRIFT`, `FUZZ_FILE_TOO_BIG`, `FUZZ_BAD_HEX`, `FUZZ_REPLAY_EMPTY`, `FUZZ_OUTCOME_VACUOUS`). A conformance kind was rejected (item 2).
D-D10 Staged workflow `.github/workflows/fuzz.yml`. Triggers: `schedule` (weekly cron) and `workflow_dispatch`; no pull_request. Three jobs (loader, script, snapshot) on ubuntu-24.04, timeout-minutes 20, `permissions: contents: read`, the exact concurrency block, checkout pinned to the same SHA as gate.yml, no secrets. Each job runs `sh scripts/fuzz ci TARGET` with the time
  constant `FUZZ_SECONDS=300` inside the script. No dispatch inputs and no matrix, so no allowlist change is needed. The crash reproducer goes to the log and `$GITHUB_STEP_SUMMARY` as hex (at most 4 KiB), plus a one-line `FUZZ_RESULT target= execs= cov= ft= seconds= seed= crashes=`; no artifact action in v1. No corpus cache in v1; add one only if the summary shows `cov` still
  rising at the end of the run (measured-value staging).
D-D11 Liveness (Phase 1 G5 lineage), run first in every `scripts/fuzz ci` and also locally via `sh scripts/fuzz liveness`. A planted bug lives in test code, activated by `DS_FUZZ_PLANT=trap|heap|shift` (also accepted as `--plant` by the replay driver). It is never in src/core: Phase 1 put DS_PLANTED_BUG in core.c, and the plant stays out of the core to keep that boundary clean.
 - The trigger is a 4-byte magic compared as one uint32 plus a core-derived condition (boot accepted at one size class), so the engine must reach it through instrumented core code.
 - Each plant must be found within 30 s by libFuzzer (heap expects `AddressSanitizer: heap-buffer-overflow`, shift expects `runtime error: left shift`, trap expects libFuzzer's death report).
 - The crash file is then replayed through `ds_fuzz_replay --plant`, which must crash too. This closes the loop crash artifact to replay driver.
 - Static check: `nm` on the core objects of build/fuzz must reference `__sanitizer_cov_*`.
 - A hard alarm per run uses perl, as in Phase 1, because macOS has no `timeout`.
 - The clean run must exit 0 with no plant set.
D-D12 Honesty. Results are E0: "N execs over seed set S found no crash", never "fuzz-clean" or "secure". No ledger entry is promoted. The docs-claims wording stays "fuzzed for N execs on commit X".

(2) ALTERNATIVES REJECTED
- A conformance case kind `fuzz_replay`: the runner never reads files (D-51; scripts flatten to TSV) and would drag the harness into the 400-case inventory. A dedicated stage is cheaper and self-describing.
- Raw 256 KiB to 1 MiB libFuzzer inputs: slow execs, 1 MiB crash files, binary files rejected by rights-check.
- Committing libFuzzer `crash-<sha>` binaries: fails rights-check on the NUL rule.
- actions/upload-artifact or actions/cache now: workflow-check only allows actions/checkout (WF_UNEXPECTED_ACTION). Summary hex is enough for 4 KiB inputs.
- OSS-Fuzz and ClusterFuzzLite: an external service or action, plus a visibility and publication gate. The harness stays compatible with adopting them later.
- AFL++ (AGPL), honggfuzz, MSan, and an in-gate random mutator (snapshot_hostile already covers that style).
- Fuzzing on every PR: it would break the fast path. Replay already gives deterministic regression coverage.
- Fixture-derived loader seeds: fixtures are generated and uncommitted, and cc65 is not needed in the fuzz job.

(3) FOOTGUNS TO GUARD WITH TESTS
- A harness that refuses everything: require both accepted and refused outcomes per target in seeds (FUZZ_OUTCOME_VACUOUS).
- A dead fuzzer (no -fsanitize on the core objects): the nm check and the plants cover it.
- arm64 SIGTRAP is ignored without `handle_sigtrap=1`.
- Reset-vector reachability: seeds must include an accepted image that runs code.
- Serial version bump: snapshot seeds are generated, never committed; regress MANIFEST records the class so a stale file shows as FUZZ_OUTCOME drift.
- Scheduled workflows run only from the default branch and are disabled after 60 days of repo inactivity; dispatch needs the file on main. Failure mail goes to the last cron editor. Document this in the file header.
- Two parsers: the awk flattener and the C parser must agree. A fast-gate check parses every tests/conformance/inputs/*.toml and the gate/flatten* negative fixtures with both and compares rows and codes.
- Parser accepts what ds_input_push refuses: covered by the D-D3 invariant.
- libFuzzer NULL data pointer at size 0: the harness substitutes a valid pointer.
- Replay of an empty directory counts as a pass: FUZZ_REPLAY_EMPTY is exit 2.
- Hex driver itself is untrusted-input code: give it negative cases (odd digit count, bad character, oversize).

(4) PRIOR ART
- libFuzzer: https://llvm.org/docs/LibFuzzer.html (`-runs=0` replay; `-artifact_prefix`, `-dict`, `-error_exitcode=77`).
- Standalone driver: https://github.com/llvm/llvm-project/blob/main/compiler-rt/lib/fuzzer/standalone/StandaloneFuzzTargetMain.c
- OSS-Fuzz ideal integration (seed corpus, regression runs in CI): https://google.github.io/oss-fuzz/advanced-topics/ideal-integration/
- Good fuzz target and structure-aware guides: https://github.com/google/fuzzing/blob/master/docs/good-fuzz-target.md
- Go `testdata/fuzz` failing inputs replayed by plain `go test` (the closest analogue): https://go.dev/doc/security/fuzz/
- curl-fuzzer, seed corpora plus standalone replay in CI: https://github.com/curl/curl-fuzzer
- ClusterFuzzLite: https://google.github.io/clusterfuzzlite/
- Emulator fuzz harness prior art (libretro, Mednafen, MAME, higan, SameBoy): I did not verify any, so none is cited. These URLs are cited from memory and not fetched this session.
- Internal: git tag `spike-tool-01-evidence` (commit 1db3100), `spikes/tool-01/c/fuzz/fuzz_loader.c` and `hooks.sh opt_fuzz60`, and the record 0001 fuzz lines (D-35, D-17).

(5) PROOF AND TEST PLAN (zero human UAT)
- Fast gate: replay of all seeds and regress files under ASan and UBSan.
- Negative controls in tests/gate/fuzz-check:
 - a plant-enabled replay of tests/fuzz/plant/*.hex must fail with the sanitizer's own text, and pass without the plant;
 - an empty corpus dir, an oversized file, bad hex, a MANIFEST hash mismatch, a duplicate row, a target with no seeds, and a seeds-only-refused set each give exactly their code.
- `rule-NAME` tags plus a mutation selftest on scripts/fuzz-check, as in the other checkers.
- Staged: liveness (D-D11) first, then the clean run, with a `FUZZ_RESULT` line.
- Local: `sh scripts/fuzz run TARGET [SECONDS]` and `sh scripts/fuzz liveness`.

(6) CI COST
- Fast path: the sanitize build adds about 4 small TUs (2 to 4 s). Replay of about 40 to 100 files is about 1 s. Six negative controls are about 2 s. Total about +4 to 8 s per job, run in parallel in both gate jobs, so the critical path of 483 s grows by about 1 to 2 percent. No other fast-path change.
- Staged: per job about 30 s setup plus build (about 15 s), liveness (about 10 s, cap 90 s), then 300 s of fuzzing, which is about 7 min. Three jobs in parallel is about 8 min of wall time and about 24 runner-minutes per week, within a 20-minute timeout. Public-repo minutes are free.

(7) EXISTING-CODE IMPACTS
- `scripts/rights-check` flags any file with a NUL byte (ROMLIKE_BINARY) and only allows entries from fixtures/manifest/*.toml. Binary corpus files cannot be committed, so the corpus is hex text.
- `scripts/lib/workflow-rules.awk` (every workflow file): actions limited to checkout; the `${{ }}` allowlist excludes inputs and matrix; the exact concurrency block is required; timeout 1 to 30 minutes; ubuntu-24.04 only; 16 KiB file cap. fuzz.yml must pass these unchanged (D-D10 is designed to). It also needs a tests/workflow ok-case or a mini-root check that fuzz.yml is
  scanned. The gate.yml-only rules do not apply. `.github/dependabot.yml` already covers the actions ecosystem.
- Record 0006 proposed scheduled macOS and Windows jobs. WF_RUNNER forbids them, so macOS fuzzing stays local.
- `scripts/check` comments cite "58 stages". Update them, the docs/ci-timings.md stage counts and the timing row after the first run.
- `.gitignore` carries stale `fuzz/artifacts/` and `fuzz/corpus/` lines from Phase 1. The real location is build/fuzz, which is already ignored.
- scripts/core-boundary-check scans only src/core: the harness and plants stay outside it.
- The script parser location and format come from the RUN-01 area. This report assumes a pure `ds_script_parse` as above.
- The CLAUDE.md GSD enforcement note applies to later execution only; I wrote nothing.

(8) OWNER-GATE ITEMS
None blocks this area. Defaults and what stays open:
- A weekly public scheduled workflow is routine and reversible. Once the repo is public (decision 8), crash text appears in public logs. Default: summary hex only, and fix a crash before publishing.
- OSS-Fuzz and ClusterFuzzLite adoption is an external service, left open.
- Allowing actions/upload-artifact or actions/cache in workflow-check: deferred, because the default design does not need it.
- Fuzzing real or commercial content: forbidden by the rights constraint, with no exception proposed.

## Area E - named-workload benchmark

AREA E REPORT - named-workload benchmark (PERF-01)

Facts read first. ds_run_result already returns an exact `steps` count and `machine_time`. ds_sha256 and ds_digest live in the core. Gate presets are Debug (CMakePresets.json), so they cannot be used for timing. workflow-check allows only actions/checkout (WF_UNEXPECTED_ACTION) and has a WF_TEMPLATE rule. The fixture ROMs are assembled by ca65 in the gate, pinned in
  fixtures/manifest/*.toml, never committed. Relevant bounds: spr_limit runs to 7,500,000 mclk, psg_tone to 12,000,000 mclk. I did not time any run. All speed estimates below are unmeasured.

(1) RECOMMENDATION (locked decisions)
D-E1 Harness. New target `ds_bench` in tests/bench/ (bench.c, bench_clock.c, bench_stats.c), linking ds_core only. It is never installed and is not the Phase 6 product runner. It is a host tool like ds_runner, so wall-clock use is legal there; src/core stays clock-free (core-boundary-check already enforces this). The monotonic clock (clock_gettime, with `#define _POSIX_C_SOURCE
  200809L` under -std=c11) is isolated in bench_clock.c behind a function pointer, so tests can inject a fake clock. No third-party benchmark dependency.
D-E2 Workloads. Manifest tests/bench/workloads.toml, three entries:
 - `video-spr-limit`: authored:spr-limit, until_mclk 7500000, vid sink.
 - `bare-spr-limit`: the same ROM and bound, no sinks. The difference between the two is the observation cost.
 - `audio-psg-tone`: authored:psg-tone, until_mclk 12000000, psg and pcm sinks.
 Common settings: profile r1, power-on policy zero, no input script, one `ds_run` call, stop=NULL. Sink configuration is part of workload identity.
D-E3 Timed region. A fresh `ds_boot` per iteration, outside the timer. The timer covers only the single `ds_run` call. Sink buffers are allocated once, before warm-up. Digests, verdict checks and printing are outside the timer.
D-E4 Metrics. The primary metric is `mclk_per_s` (machine time advanced per wall second). The secondary is `guest_steps_per_s`. Name it that and never "instructions retired": steps is a deterministic guest count, not a host counter. Do not use perf_event or any hardware counters. Rates are integer arithmetic, rounded to 3 significant figures. Record no "times real time" figure;
  the profile master clock is an assumption.
D-E5 Protocol. 3 unrecorded warm-up iterations, then 15 recorded samples, one iteration per sample (`inner` in the manifest, default 1). A sample under 5 ms wall gets quality `too_short`, not failure. The raw `samples_ns` list is always in the record.
D-E6 Uncertainty. Report min, median, MAD (raw, unscaled), max and the raw samples. No mean, standard deviation, percentile above the median, or confidence interval at n=15. Quality is `ok` or `noisy` (noisy when MAD*100/median > 5). Noise is a flag in the record, never a red build.
D-E7 In-run assertions, checked on EVERY iteration including warm-up, in this order, and any failure sets that workload's verdict to `fail`:
 (a) reason == UNTIL.
 (b) machine_time and steps equal the manifest pins.
 (c) the guest DSV1 block is structurally done (state $A5, complement, fixture id, check count, all check bytes pass). Read the layout from guestkinds.c lines 58-170. Prefer extracting a shared judge only if the move is mechanical.
 (d) sink `lost` == 0.
 (e) SHA-256 of the sink bytes equals the pinned digests, and `ds_digest` of the final state equals its pin.
 Only (b) and (e) are pins that change when core behaviour changes. They are labelled `evidence_tier = "E0"`, `claim = "repeatability change detector; no hardware speed or accuracy claim"`. Regenerate pins with `sh scripts/bench --print-pins NAME`, which prints and never rewrites. A human pastes them with the old and new values in a comment (the golden convention). ROM bytes
   are checked against the fixtures/manifest sha256 (BENCH_INPUT_MISMATCH).
D-E8 Record. One file per invocation, build/bench/bench.toml, in the repo's TOML subset (check it against the scripts/record-lint dialect). Tables: `[identity]` (schema "duospool-bench", version 1, mode measure|check, evidence tier, claim). `[build]` (git commit, DS_BUILD_ID, preset, compiler string from `__VERSION__`, full flags, optimized yes/no, sanitizer none, pointer
  width, endianness). `[host]` (written by the sh wrapper scripts/bench from uname, the CPU model, nproc and ImageVersion; ASCII-escaped, treated as untrusted). `[protocol]` (warmup, samples, inner, clock name, clock resolution, timed-region text). `[workload.ID]`, `[workload.ID.input]` (ROM id, size, sha256, profile, policy, until_mclk, sinks), `[workload.ID.assert]` (each
  check with got and want, verdict), `[workload.ID.result]` (samples, stats, rates, quality). A failed assertion still writes the file but with no `result` rates. Exit codes: 0 pass; 1 an assertion failed; 2 refused or harness error (missing ROM, `BENCH_UNOPTIMIZED`, a sanitizer or alloc-shim build, clock not monotonic, resolution too coarse). A missing artifact is 2, never
  pass.
D-E9 Placement. `sh scripts/bench` runs the `bench` preset: Release -O2 -fwrapv, the same warning set, no shim, no sanitizer, gcc. It runs in a staged workflow on workflow_dispatch plus a weekly schedule, never needed by the `gate` aggregator. The gate gains one stage, `bench-check`, which runs `ds_bench --check` (1 iteration per workload, no timing output) plus the controls in
  section 5. Because the correctness assertion runs in the fast gate, the staged job cannot first-fail on a correctness drift.
D-E10 Storage. Records are printed into the job log and `$GITHUB_STEP_SUMMARY`; no upload-artifact action (WF_UNEXPECTED_ACTION and the D-63 precedent). A human pastes a row into docs/bench.md (run id, commit, host CPU, compiler, median and MAD per workload), as with docs/ci-timings.md. No committed machine-readable baseline is ever read by the gate. An optional
  `scripts/bench-compare A B` (awk) refuses with NOT COMPARABLE unless workload id, ROM sha, pins, compiler, flags and CPU model all match. It otherwise reports only "candidate change" when the median difference exceeds max(5%, 3 x larger MAD), and says to confirm with an interleaved re-run.

(2) ALTERNATIVES REJECTED
 - Google Benchmark or Criterion: a C++/Rust dependency, hides the record format, no same-run correctness hook.
 - hyperfine on ds_runner: it times the process including boot, file I/O and the printing; it is useful only for gate-timing spikes (as the 0001 protocol used it).
 - Mean ? standard deviation: assumes normality; hosted-runner noise is skewed.
 - Percentage-threshold gating in PRs: shared-runner noise would make it flaky.
 - Committed baselines: they mix machines and invite "update until green".
 - benchmark-action/gh-pages: a dependency and a bot commit (violates D-63).
 - Cachegrind or Valgrind instruction counts: deterministic and CI-friendly (SQLite, rustc-perf), but a new tool, 50x slower, compiler-dependent. Defer; revisit only if a measured regression slipped through.
 - A `--bench` mode in the product runner: it widens the installed surface.
 - Reusing the audio_tone_golden digest file format: it couples the bench to audiokinds.c.

(3) FOOTGUNS TO GUARD WITH TESTS
 - A fast-but-wrong core (timing passes while output is skipped).
 - A -O0, sanitizer or alloc-shim build measured.
 - Digest, I/O or printing inside the timer.
 - Instance or sink reuse leaking state between iterations (hence a fresh boot and assertions during warm-up).
 - Compiler dead-code elimination (consume the results).
 - First-touch page faults (buffers pre-touched).
 - Clock backwards, or ns == 0 (divide by zero).
 - u64 overflow in mclk*1e9 (check the bounds).
 - Environment and link-order bias (Mytkowicz).
 - Comparing records across hosts or compilers.
 - Blindly regenerating pins.
 - A ROM path from outside the build tree (the ROM is untrusted: size cap, sha pin).
 - Host strings injected into TOML.
 - Claim words ("accurate", "faster than hardware") in docs/bench.md (the docs-claims stage).

(4) PRIOR ART
 - Google Benchmark user guide (repetitions, mean/median/stddev/cv aggregates): https://github.com/google/benchmark/blob/main/docs/user_guide.md
 - hyperfine (warmup, min/max, outlier warnings): https://github.com/sharkdp/hyperfine
 - Criterion.rs analysis: https://bheisler.github.io/criterion.rs/book/analysis.html
 - Chen and Revels, min estimator for noisy environments: https://arxiv.org/abs/1608.04295
 - Mytkowicz et al., measurement bias (ASPLOS 2009): https://dl.acm.org/doi/10.1145/1508244.1508275
 - Kalibera and Jones, rigorous benchmarking in reasonable time: https://dl.acm.org/doi/10.1145/2464157.2464160
 - SQLite using cachegrind: https://sqlite.org/testing.html
 - rustc-perf (instruction counts): https://github.com/rust-lang/rustc-perf
 - MAME `-bench` (fixed emulated seconds): https://docs.mamedev.org/commandline/commandline-all.html
 - libretro perf interface (the host owns the timer): https://docs.libretro.com/development/cores/developing-cores/
 - GitHub-hosted runners are shared: https://docs.github.com/en/actions/using-github-hosted-runners/about-github-hosted-runners
 - Scheduled workflows are disabled after 60 days of repository inactivity: https://docs.github.com/en/actions/managing-workflow-runs-and-deployments/managing-workflow-runs/disabling-and-enabling-a-workflow
 I did not fetch these pages; the descriptions are from memory.

(5) PROOF AND TEST PLAN (no human UAT)
 - bench-stats unit test with the injected fake clock. A byte-equal golden bench.toml for fixed samples. Edge cases: n=1, MAD=0, ns=0 (refused), a backwards clock (refused), overflow bounds, rounding to 3 significant figures.
 - `scripts/bench-lint` (awk): schema, required keys, ASCII, lines under 400 characters, no rates when the verdict is fail, no claim words. Negative corpus under tests/gate/bench-lint/ (the existing negative-corpus pattern).
 - NEGATIVE CONTROL "benchmark fails when correctness fails". Each case must exit 1 with its own code and a record that has no rates:
   - a wrong sink digest pin (BENCH_OUTPUT_MISMATCH);
   - a wrong steps or machine_time pin;
   - the ds_proto_badsum ROM (a bad guest verdict);
   - a wrong ROM sha (BENCH_INPUT_MISMATCH);
   - one toy `ds_bench` linked from a mutated core via the existing control-mutate machinery (a PSG mutation, for example psg-atten-max): the benchmark must fail. This is the fast-but-wrong control.
 - The gate-built Debug `ds_bench` in measure mode must refuse (exit 2, BENCH_UNOPTIMIZED). The refusal itself is a control.
 - Extend workflow-check with a negative: the bench job reachable from the `gate` aggregator, or the bench workflow triggered by pull_request, must fail.
 - Determinism: `--check` run twice gives byte-identical `[assert]` tables. Timing fields are excluded from determinism claims; the record says so.
 - The same-run assertion also covers the staged job: a red staged job means correctness failed (exit 1) or a harness refusal (exit 2), never noise.

(6) CI COST AND STAGING
 - Gate: one extra stage. ds_bench compiles with the default build (about 1 to 2 s). `--check` runs 3 workloads once each at Debug speed (guess 0.1 to 0.5 s each) plus about 6 control runs. Budget: at most 5 s added per gate job, under 1.5% of the roughly 483 s critical path. Check it with `--timing` and review it as the standing rule requires; if it exceeds 5 s, shrink the
   controls to the smallest workload (bare-spr-limit).
 - Staged job: about 30 s of setup and build, plus about 3 workloads x 18 iterations x an estimated 20 to 100 ms at -O2, so under 2 minutes of one runner, weekly or on dispatch. Zero PR cost.
 - Rows pasted into docs/bench.md are informational only; hosted runners are shared, so only same-job comparisons mean anything.

(7) EXISTING-CODE IMPACTS AND ERRATA RISKS
 - CMakePresets.json needs a `bench` preset (Release, -O2). The comment in CMakeLists.txt saying only ds_core, ds_text and ds_runner exist, and the "never installed" rule, must be updated.
 - scripts/check: the stage count rises from 58 to 59. The selftest, the inventory of stages and the README stage list must change.
 - workflow-check: allow a bench workflow (WF_TEMPLATE, schedule) without loosening the aggregator rules. Keep upload-artifact forbidden.
 - Pins change with core behaviour (Phase 5 and 5.1 showed how often streams move). Document one regeneration command and one "old and new digest" comment convention so the pins do not rot.
 - The DSV1 judge is static in guestkinds.c; a shared extraction touches gate-critical code. Prefer the minimal structural check unless the extraction is mechanical.
 - ds_digest and ds_sha256 are internal headers. The bench uses them the way ds_runner does, which is acceptable under D-05 (no public header). If Phase 6 adds a public header, the bench must not become the consumer that freezes the API (decision 0003).
 - Warm-up and sink pre-touching assume the sinks stay caller memory (true per ds_obs.h).

(8) OWNER GATES
 None are needed for this area. Proposed defaults:
 - Release -O2 gcc.
 - Weekly schedule plus workflow_dispatch.
 - No artifact upload.
 - Three workloads.
 Open and deferred, not blocking: whether to add a cachegrind or valgrind deterministic stage (value rule: only after a measured missed regression), and whether to add a clang row to the staged job. Anything that would make benchmark numbers a published performance claim (README, release notes) falls under the publication authority gate and must wait for the owner.

## Area F - LibFuturo fit evaluation

AREA F REPORT - LibFuturo fit (INTG-01). Read-only; nothing in the repo changed; the sibling repo was NOT read (AGENTS.md: no other private workspace).

KEY FACT: every LibFuturo statement in the repo is one secondhand paragraph. EMULATOR-DNA.md "LibFuturo integration assessment", PROJECT-SEED.md and PROJECT.md section "LibFuturo" are the only sources; ARCHITECTURE.md 3.8, SUMMARY and FEATURES copy them. ARCHITECTURE.md states "no LibFuturo source was available or consulted". Nothing is dated, versioned or file-cited. Recorded
  shape: opaque instance; content plus a config id (single span); one 32-bit logical-button mask; bounded frame/tick advance with input sampled at advance start; caller-owned gray8/RGB24/index8 video; native-endian interleaved S16 audio; capability/profile queries; optional persistent media; in-process; experimental. Unknown: exact names, whether the mask is per port, who
  allocates the instance, frame length, audio buffer sizing.

(1) RECOMMENDATION (locked decisions)
D-F1. Split every mismatch into two sides. DuoSpool side: derived from this repo (CODE, pinned to a header symbol or conformance case). LibFuturo side: always REPORT|EMULATOR-DNA.md, status assumed. A row is never "verified" from the repo alone.
D-F2. Artifact: docs/integration/libfuturo/MISMATCHES.tsv (ASCII, lines under 400 chars), plus README.md in that directory. It is deliberately NOT in ledger/entries: the ledger AREA list is closed (PROF CPU VID AUD IRQ LOAD IO TOOL), requires a profile id, and describes machine behaviour, and widening it touches ledger-check. Columns: id (LFM-NN), area, ds_side, ds_ref
  (header:symbol and/or conformance case id), lf_side, lf_source (REPORT|file#section|secondhand, undated), verdict (fits-r1 | candidate-mismatch | unknown), status (assumed | verified | refuted | deferred), contract_ref (empty unless verified), reproducer (case id or script path), revisit.
D-F3. Rule mirroring SUPPORTED: status=verified requires a nonempty contract_ref of the form "<repo-or-doc>@<commit or version>|<file>|<sha256>|<date read>". Without it the row is assumed. Evidence tier is E0 at best and every row says "fit is not accuracy, compatibility or qualification".
D-F4. Initial rows (DuoSpool side verified from code; LibFuturo side assumed):
 LFM-01 input mask width: ds_input_event.mask is a u32 in the CD BIOS layout, bits 0-7 only (the 2-button pad refuses higher bits: input.bits); DS_PORT_COUNT=5 ports, r1 populates port 1. One 32-bit mask fits r1; 5 ports x 12 buttons = 60 bits (FEATURES, derived) does not. Whether LF's mask is per port is UNKNOWN. Button-bit mapping table is adapter-owned.
 LFM-02 sample point (the strongest concrete mismatch): the core takes timestamped absolute-level events in master clocks, declared once. ds_input_push refuses a machine that has taken a step (input.late) and an instance already holding a schedule (input.state), and the schedule is immutable. An adapter that samples a mask at each advance start therefore cannot feed live
   per-frame input through the current API. A scripted whole-run schedule works.
 LFM-03 granularity: ds_run takes an absolute until_mclk, stops only on instruction boundaries (overshoot below ds_max_step_mclk(), possibly inside a block transfer: stop_point BLOCK_BYTE). Frame = 262 or 263 x 1365 = 357,630 or 358,995 mclk (LED-VID-0001, assumed). Adapter must keep its own frame-boundary clock.
 LFM-04 video: output is raw DSVR v1 per-line records (64-byte header plus 4*active_w, up to 682 dots, width variable per line), a 9-bit 512-entry palette, no framebuffer. gray8/RGB24/index8 need adapter-side conversion (new, host-owned policy); index8 cannot hold 512 entries; geometry needs a per-frame query.
 LFM-05 audio cadence: PCM is u32 unsigned L/R point samples every 192 mclk (LED-AUD-0014, a project definition); S16 needs a host-owned scaling and clipping policy; samples per frame = 357,630/192 = 1862.66 (not an integer; 358,995/192 = 1869.77), so the adapter carries a fractional remainder. The PSG event log has no slot (not a mismatch, a host sink).
 LFM-06 content spans: ds_boot takes one span (content, len, cap DS_ROM_CAP = 1 MiB) plus separate profile id/rev, bindings (open fields), mapper, byte_order, header, powerup seed. A config id would have to enumerate profile+bindings+declared order; the seed and the 1 MiB cap are unmapped. HuCard-only r1 fits; system card plus disc plus BRAM does not.
 LFM-07 instance ownership: the core takes caller memory (ds_instance_size/align, no allocator); LF allocation model UNKNOWN.
 LFM-08 failure atomicity: a refused ds_boot writes only result; a refused ds_run leaves the instance unchanged; this fits "refused loads preserve prior state" if the adapter boots into fresh memory then swaps.
 LFM-09 persistence: r1 has no persistent store (nothing in ds_core.h); multiple stores later. LFM-10 profile queries: DuoSpool vocabulary and open-field bindings are DuoSpool's. LFM-11 trust: in-process, content untrusted (fuzz boundary stays DuoSpool's).
D-F5. Candidate adapter: integration/libfuturo/ (outside src/ and tests/conformance; never installed; no CMake add_subdirectory from the product build). Header "dsx_frame_shape.h" with DuoSpool-invented neutral names and a banner: "shape inferred from a secondhand description; names are NOT LibFuturo's". A shape-experiment .c boots a fixture, advances N frames by absolute
  deadlines, converts DSVR to RGB24 and PCM to S16 with a fractional carry, and runs twice comparing digests (E0). It builds only against the installed prefix from PKG-01 and its public header, in the staged consumer job. It lands after PKG-01 proves the header (D-F7).
D-F6. Reporting: INTG-01 and criterion 5 are reported BLOCKED/PARTIAL until contract access exists: "DuoSpool-side mismatches reproduced; LibFuturo side unverified". Do not tick INTG-01 on the shape experiment alone.
D-F7. Plan order: the INTG plan is the last Phase 6 plan so a late owner answer can still land; everything else proceeds.
D-F8. 0.x interaction: the adapter pins the exact core version and abi_version, may break at any commit, is not a contract, and no LibFuturo header or symbol enters the product tree or any dependency list. A mismatch may justify a DuoSpool API change only through the existing "reproducible case before interface change" rule.

(2) ALTERNATIVES REJECTED: guessing LibFuturo's real symbols in an "adapter" (fabricated contract, looks authoritative); extending the ledger with an INTG area (schema churn, wrong subject); putting adapter code in tests/conformance (couples to the gate, breaks the never-installed runner boundary); copying the sibling's headers into the repo (licence provisional, rights gate);
  building the adapter in the fast gate.

(3) FOOTGUNS TO GUARD: LF-side row marked verified without contract_ref; DuoSpool-side number drifting (192, 1365, DS_PORT_COUNT, DS_INPUT_MAX, DS_VID_MAX_DOTS, DS_ROM_CAP) since ds_side prose copies them; adapter names reused as if real; "adapter builds" or "hash matches" stated as fit evidence; adapter reaching src/core/*.h private headers instead of the installed header;
  adapter silently dropping the PSG log or palette; per-frame input faked by pushing before the first step only.

(4) PRIOR ART: libretro API (libretro.h: retro_run, retro_input_poll, fixed audio batch/AV info, per-frame input poll) https://github.com/libretro/libretro-common/blob/master/include/libretro.h and docs https://docs.libretro.com/development/cores/developing-cores/ - same advance-start/poll-per-frame mismatch class; Mednafen's frame-level driver interface
  https://mednafen.github.io/documentation/ ; Ares/higan keep a timestamped scheduler beneath frame-level frontends https://github.com/ares-emulator/ares ; OSS-Fuzz and libFuzzer for the untrusted-content boundary https://google.github.io/oss-fuzz/ . None examined in depth this pass; cite only as shape precedents.

(5) PROOF PLAN: DS-side rows pin to existing conformance case ids or header symbols; a consistency check resolves each pin and recomputes the arithmetic (357630 mod 192, 358995 mod 192, 5x12=60) from constants.def and ds_core.h. Add a conformance case only where none covers a row: confirm one pins input.late and input.state after a first step (grep found no case named for them;
  planner must verify, add if absent). Negative controls (tests/docs-style dirs): verified row with empty contract_ref; unknown status word; ds_ref that resolves to nothing; DS constant changed in a scratch copy so the drift check turns red; a row claiming "compatible" or "accurate".

(6) CI COST: fast gate +1 stage (or fold into docs-check), awk/sh only, under 1 s, no build; 58 to 59 stages; critical path +~1 s of ~483 s. Adapter compile and run: staged job with PKG-01, not the PR path.

(7) EXISTING-CODE IMPACTS: no public header and no install rule today; the adapter depends on PKG-01 and a header, which Phase 6 itself must create. ds_input_push late/state refusals make LFM-02 a real design finding for RUN-01 too (a runner needs a whole-schedule model); STATE.md and ROADMAP already state the BLOCKED rule; decisions README needs no row unless an INTG decision
  record is written (optional 0009, proposed-default). docs-check "claim-word" lists may need "fit" added to its vocabulary.

(8) OWNER GATE (one question, non-blocking): "Phase 6 can finish everything except verifying LibFuturo-side facts. Pick one: (a) provide the current contract (headers plus doc) at a path outside the repo, git-ignored; (b) authorize read-only reading of the sibling repo at <path>, specific files, at a named commit; (c) defer." Proposed default: (c). If (a) or (b): record only
  commit/version, file names, SHA-256, date, and short cited facts; copy no text (licence provisional); rows flip to verified individually. Stays open under (c): all LF-side rows assumed, INTG-01 BLOCKED, adoption undecided (decision 7).

## Adversarial pass and reconciliation

RECONCILED REVIEW, PHASE 6 DISCUSS

I read the ROADMAP Phase 6 section and the area reports. I did not re-read AGENTS.md or the code, so every code-state claim below is the reports' own, as stated, and the planner must verify it.

**1. Contradictions between areas**

- **Archive build (A vs C).** A wants an OBJECT library so the core compiles once. C wants an explicit STATIC target that compiles twice, measured at 0.73 s, and leaves the toy-control machinery alone. Take C. The archive is core plus `src/api` only. `ds_text` stays out of it, because A keeps it private. The runner links `ds_core` and `ds_text` itself.
- **Instance-size function (A vs C).** A calls it `duospool_machine_size()`. C calls it `duospool_instance_size()`. C also says Area B names `abi_version`, but A owns the header. Take A's names.
- **Version pin (A vs C).** A has a manifest, a sha pin and a git-HEAD "API_NO_BUMP" check. C has `ABI_STAMP` plus a `0.A.0` package version. Keep one mechanism: A's `api/duospool.api` pin line (sha256 of the header plus N, with N required to equal the macro). Drop C's `ABI_STAMP`. Drop API_NO_BUMP. It depends on git history, shallow CI clones and a "skipped outside git" path,
  so it cannot be verified fail-closed. A pin edit without a bump is a human review item, and the plan should say so. Derive the pkg version from the header macro with `file(STRINGS)` so there is one source.
- **Consumer location and build route (A vs C).** A uses `tests/consumer` with plain `cc` flags. C uses top-level `consumer/` with pkgconf. Take `consumer/` (a copyable example).
- **Consumer exit codes (A vs C).** A says exit 3 on an ABI mismatch. C wants a separate consumer exit code. Resolve by using the outcomes.def ordinals everywhere. An ABI mismatch is `harness_failure` (3) with `reason=abi_mismatch` printed.
- **Loader fuzz boundary (A vs D).** A requires the loader entry to go through `duospool_boot`. D's harness calls `ds_boot`, `ds_run` and `ds_input_push` directly. Make D go through the public header. Its poison-memory checks work because the host owns the instance memory. This also keeps the harness from widening the surface.
- **Script parser (A, B, D disagree).**
  - Location: A says `src/host/`, B says `src/runner/script.c`, D leaves it unspecified.
  - Signature: B returns `(buf,len,ev,cap,&n,&err)`, D returns a `ds_script_result`.
  - Line cap: B says 160, D says 400.
  - Format: D also wants to replay `tests/conformance/inputs/*.toml` raw, but B's format is `.dsin`, so those files would be refused at the header and the replay would be vacuous.
  - Resolution: one parser at `src/runner/script.{c,h}` with B's signature and a runner-local event struct. Drop D's raw `.toml` replay. Keep B's `.dsin` twins as the cross-check against the awk flattener.
- **Workflow files (D vs E).** D says `fuzz.yml` needs no workflow-check change. E says the bench workflow does. D also claims "public-repo minutes are free", but visibility is undecided and C assumes private. Use one `staged.yml` (schedule plus dispatch, jobs `fuzz-loader`, `fuzz-script`, `bench`, no matrix). Make one workflow-check change.
- **Stage count.** Each report says 58 to 59. Together they add roughly 8 stages. Group them as `public-api`, `package`, `headless`, `fuzz-replay` and `bench-check`, and fold the LibFuturo check into `docs-check`. The count and timing docs are updated once, in the last plan, so parallel edits to `scripts/check` do not conflict.
- **Presets (C vs E).** C adds a `package` preset and E adds a `bench` preset. Use one `release` preset (-O2, -fwrapv, same warnings, no shim, no sanitizer).
- **Judge copies.** The DSV1 judge would exist in four places: conformance, runner, bench and consumer. The conformance and consumer copies stay independent on purpose. The bench reuses `src/runner/dsv1.c` instead of writing a fifth. That is a repeatability check, not independence, and should be labelled so.
- **Consumer "independence".** The runner uses private core and is not a public consumer, which is fine. Criterion 2 is carried by `consumer/`. `run-cli.sh` is a secondary check only.
- **LibFuturo adapter vs staging (F vs C).** F's adapter wants a "staged consumer job" that does not exist, and C puts the consumer in the fast gate.

**2. Evidence, determinism, surface, dependency and gate-time problems**

- **Public surface exceeds what the consumer proves.** A's 13 functions include `behaviour_epoch`, `build_id`, `model_set`, `sink_info`, and sink kinds VIDEO, TRACE and DEVICE. Cap Phase 6 at the functions the consumer calls: `abi_version`, `machine_size`, `machine_align`, `boot`, `input_push`, `run`, `peek_ram`, `digest`, `refusal_name`. Public sinks are PSG and PCM only,
  because the consumer's `psg_tone` pass asserts only the PCM grid structure. Anything else needs a recorded consumer need.
- **A's api-surface lint.** Extracting identifiers by awk from stripped C comments is brittle, especially on mawk and BWK awk. Replace it with:
  - the sha pin;
  - a grep for forbidden tokens (`ds_`, `DS_`, inline, float);
  - a standalone `-std=c11 -pedantic -Werror` compile;
  - an `nm` check that the export set equals the manifest functions, with only `^ds_` other globals and no writable symbol.
- **Gate time.** Each report claims 1 to 3 percent growth. Summed they add about 35 to 50 s, roughly 8 percent: 483 s grows to about 520 to 530 s. That is under the 600 s trigger but uses most of the headroom. Rules for the plans:
  - one shared install and build for `package` and `headless`;
  - heavy binary stages (`package`, `bench-check`) in one gate job only;
  - the awk-heavy checkers run in both jobs, so the gawk and mawk paths are both covered;
  - re-measure with `--timing` on the first CI run, with a stop rule at 540 s.
- **Cut for bloat or a new tool.** The CMake config and route B (decision 12 package-format creep, a CMake 4.4 ExactVersion deprecation claim that is unverified, 15 s cost). Also cut `bench-compare`, the snapshot fuzz target (A does not export it and it is outside criterion 3), the LibFuturo adapter and `dsx_frame_shape.h`, and `--skip-if-rom-absent`.
- **Dependency.** The only addition is the `pkgconf` tool, which is routine. It becomes a fail-closed preflight item, in linux-repro and on the CI image with an apt fallback. On the owner's macOS it needs `brew install pkgconf`. Say so in the README.

**3. Steps that cannot be verified without a human**

- The staged workflows cannot be dispatched until the file is on `main`. Prove them offline instead with workflow-check, `scripts/linux-repro` running `scripts/fuzz liveness`, and a local `bench` run. The first scheduled run is a recorded hand-off, not a blocker.
- apt `libclang-rt-*-dev` on ubuntu-24.04 is unverified. So is linking Homebrew's `libclang_rt.fuzzer_osx.a` against Apple clang's ASan, which risks a version mismatch. Linux CI is the authority. macOS fuzzing is best-effort and unclaimed.
- Pasting rows into `docs/bench.md` is human work. Mark it optional and do not require it.
- LibFuturo access needs an owner.

**4. Scope creep**

Items to cut beyond the five criteria: the CMake config, the snapshot fuzz target, the adapter, `bench-compare`, `--skip-if-rom-absent`, the macOS CI job, the `$GITHUB_STEP_SUMMARY` corpus cache, a `duospool_build_id` export, and the optional ADR on INTG. Keep the `--chunk-mclk` test hook but label it "unsupported" in 0.x.

**5. Footguns missed**

- B says `wx` is not C11. It is: C11 `fopen` accepts `"wbx"`. Use it.
- `sigaction` under `-std=c11` needs a POSIX macro. Use `signal()`. A SIGTERM-mid-run control is racy. Trigger it with a deterministic test hook (a self-raise after N chunks).
- `env -i` on macOS can break the `cc` shim, which needs `DEVELOPER_DIR` or `SDKROOT` and a writable `HOME` cache. Pass those through and run a macOS dry run.
- mawk rules for new awk stages (verifier, lint, check): no interval expressions `{n}`, no `gensub`, `asort` or `strtonum`, no `printf %d` on u64 above 2^53, and keep digests as strings. Add a mutation-selftest case for each.
- D's MANIFEST column "fixed-in commit" cannot name the commit that contains it. Drop it and keep the origin run id.
- Keep `DS_FUZZ_PLANT` as an explicit `--plant` flag only, not an environment variable that could reach the gate's replay binary.
- Bench pins would duplicate conformance goldens and churn each phase. Pin only machine_time, steps, final digest and one sink digest, with the "old and new" comment convention.
- Lines under 400 characters apply to every new file. `.dsin` lines are capped at 160 inside the parser.
- `file(GLOB)` must not pick up internal headers. Install the header by explicit path, and check the prefix against `consumer/INSTALLED_FILES`.
- The `package` build is `-fwrapv` but the consumer is not. Keep strict flags on the consumer and add the sanitize preset check A proposed.
- D-number labels collide (A, D and B all start fresh). The orchestrator renumbers from D-236. ADR 0009 is claimed by both A and F, so use the next free numbers.

**6. Owner-gate labels**

- **Mislabelled as needing a decision.** `duospool-run` as a name (B) is a routine reversible derivative of the working name, so no ask. A weekly cron workflow is routine. OSS-Fuzz and upload-artifact are deferred and not an ask.
- **Missed gate.** C's "0BSD for `consumer/`" and the licence text installed under `share/doc` grant rights. Licence is decision 8 and is still open. Do not add a new SPDX or licence statement to the public header, the consumer or the installed docs beyond what record 0004 already prescribes. Fixtures keep their existing 0BSD precedent. Flag it for the owner.
- **Real gate.** Decision 12 (package format and platforms) is required before the install plan, because the criterion says the package follows the recorded decision. One question covers it.
- **LibFuturo (decision 7).** The roadmap makes this a gate. It is non-blocking, with a default of "defer", so the phase reports criterion 5 as the reproducible-cases form and INTG-01 as partial.

**7. Plan split**

The order is P1 -> P2 -> P3 -> P4 -> P5 -> P6 -> P7 -> P8 -> P9, with dependencies given per plan below.

1. **P1, public API.**
   - Scope: the ADR (consumer needs list first), `duospool.h`, `src/api/duospool.c`, the `public-api` stage, the core-boundary scan extended to `src/api`, and the D-05 wording fixes.
   - Stop: the header compiles standalone, wrapper tests (reusing the ref_mem cases and the digest-equals-`ds_digest` check) pass, negatives pass, and there are at most 10 functions. No install yet.
2. **P2, `.dsin` parser.**
   - Scope: `script.{c,h}`, `script_refusals.def`, the table-driven refusal corpus, and the twin comparison against the flattener.
   - Stop: the corpus is green and no libc number parsing.
3. **P3, headless runner.**
   - Scope: `src/runner/*`, `outcomes.def` moved to `src/runner/`, and the artifact directory, manifest and verify code.
   - Stop: the `headless` stage matches conformance outcomes for 4 fixtures, every negative control gives its named outcome, and runner sha256 matches `ds_runner`'s audio and video outputs.
   - Depends on P2.
4. **P4, install and package.**
   - Scope: the `release` preset, install rules, `.pc`, `INSTALLED_FILES`, the pkgconf preflight, the relocation and leak scan, and the licence-text-per-0004 step.
   - Stop: an install into a scratch prefix passes the allow-list, the relocation test and the leak scan.
   - Depends on P1, P3 and the decision-12 answer.
5. **P5, independent consumer.**
   - Scope: `consumer/main.c`, `build-cc.sh`, `run-cli.sh`, `consumer-proof` with the source tree deleted, and the negatives.
   - Stop: the pass line plus all 6 or more negatives, the abi_mismatch case and the selftest mutations are green on gawk and mawk. Digest and time equality with the in-tree runner is labelled E0.
6. **P6, fuzz fast path.**
   - Scope: the `loader` and `script` targets through the public API, `ds_fuzz_replay`, the hex corpus and `fuzz-check`, with a committed planted regression case.
   - Stop: replay runs under ASan and UBSan, the six or more negatives each give their code, and both accepted and refused outcomes occur per target.
   - Depends on P1 and P2.
7. **P7, bench.**
   - Scope: `ds_bench`, `workloads.toml`, `bench-lint`, `bench-check`, and the "benchmark fails when correctness fails" controls (including one toy mutant).
   - Stop: each control fails with its own code and a Debug measure run refuses (BENCH_UNOPTIMIZED).
   - Depends on P3.
8. **P8, staged workflow.**
   - Scope: `staged.yml` (fuzz loader, fuzz script, bench), the workflow-check change, and `scripts/fuzz ci` plus liveness.
   - Stop: workflow-check negatives are green, liveness finds all 3 plants and the replay driver reproduces each, run in linux-repro.
   - Depends on P6 and P7.
9. **P9, LibFuturo fit and closeout.**
   - Scope: `MISMATCHES.tsv` with reproducers for the five criterion items, the docs-check fold, the stage-count and timing docs, and the phase status.
   - Stop: every DS-side row resolves its pin and recomputes its arithmetic, negatives pass, and INTG-01 is reported partial.
   - Depends on all earlier plans.

**8. Owner questions (minimal)**

1. Decision 12: accept the default of a static `libduospool.a`, one header, a hand-written `.pc`, `bin/duospool-run`, on Linux and macOS with gcc and clang, with no shared library, Windows, wasm or CMake config? Yes or amend. This is needed before P4.
2. Licence wording: may the new public header, `consumer/` and the installed docs carry only the existing provisional project licence text, with no new SPDX grant? This is a decision 8 interaction.
3. Decision 7 (non-blocking): (a) provide the LibFuturo contract at a git-ignored path outside the repo, (b) authorize read-only reading of named sibling-repo files at a commit, or (c) defer. Default is (c).

