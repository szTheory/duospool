---
phase: 14-libretro-core
verified: 2026-12-10T20:10:36Z
status: passed
score: 16/16 must-haves verified
covered_files:
  - .planning/phases/14-libretro-core/14-01-PLAN.md
  - .planning/phases/14-libretro-core/14-01-SUMMARY.md
  - .planning/phases/14-libretro-core/14-02-PLAN.md
  - .planning/phases/14-libretro-core/14-02-SUMMARY.md
  - .planning/phases/14-libretro-core/14-03-PLAN.md
  - .planning/phases/14-libretro-core/14-03-SUMMARY.md
  - .planning/phases/14-libretro-core/14-04-PLAN.md
  - .planning/phases/14-libretro-core/14-04-SUMMARY.md
  - CMakeLists.txt
  - CMakePresets.json
  - PROVENANCE.md
  - hosts/libretro/CMakeLists.txt
  - hosts/libretro/README.md
  - hosts/libretro/ds_libretro_limits.h
  - hosts/libretro/duospool_libretro.info
  - hosts/libretro/libretro.c
  - hosts/libretro/libretro.h
  - hosts/libretro/libretro_harness.c
  - scripts/check
  - scripts/libretro-check
  - tests/gate/libretro/source-mutation.rule
covered_digest: "v4:sha256:200ef2836a0dc4ef0eb8b1b8b84d75e4d75e85c6ed281694b8be28e070d94e90"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 16/16
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 14: Libretro Core Verification Report

**Phase Goal:** A libretro frontend (e.g. RetroArch) can load DuoSpool, run the owned fixture one frame at a time, and observe bounded, deterministic video, audio, and input with save states explicitly unsupported
**Verified:** 2026-12-10T20:10:36Z
**Status:** passed
**Re-verification:** Yes — final frozen-tree refresh before milestone close. The previous report (`2026-12-10T19:15:52Z`, passed 16/16) was regenerated because `scripts/check` gained a Phase 16 refused-feature control after it was written (`libretro_readme_ok` now requires the `rewind`/`run-ahead`/`core options` strings and `stage_libretro_negatives` now reports `controls=12`), and the final timing measurement (`3/3/3/4 = 13 of 599 s` at `bdd28f9`) is now recorded in `docs/ci-timings.md` and `docs/integration/v1.5-integration-report.md`. All Phase 14 deliverables are unchanged since `bdd28f9`; only `scripts/check` (strengthened) moved. Both focused stages and the harness were re-run on the current tree.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | The built module dlopens and exposes all 25 `retro_*` symbols by exact name; `retro_api_version` returns 1 | ✓ VERIFIED | `nm -gU build/gate/hosts/libretro/duospool_libretro.dylib` lists exactly 25 `_retro_*` exports; the harness `dlsym`s all 25 by exact name and fails on any NULL; `LIBRETRO_API ok version=1` |
| 2 | `retro_load_game` boots the owned `consumer_io` fixture from a bounded in-memory copy and refuses NULL, zero-length, and content above 1,048,576 bytes | ✓ VERIFIED | `libretro.c:592` checks game/data/size before allocating and copies the bytes; `LIBRETRO_REFUSAL ok null_game=refused null_data=refused zero_size=refused oversize=refused` |
| 3 | One `retro_run` presents exactly one 256x240 XRGB8888 frame with 61,440 non-black pixels and no lost video records | ✓ VERIFIED | `LIBRETRO_FRAMES ok runs=60 refreshes=60 width=256 height=240 pitch=1024`; all 60 `LIBRETRO_FRAME` lines are `nonblack=61440`; `video_ok` requires `sinks[0].lost == 0` (`libretro.c:499`) |
| 4 | The vendored `libretro.h` carries a `Provenance: PROV-0001` first line, preserves its MIT notice, and `scripts/provenance-check` passes | ✓ VERIFIED | First line `/* Provenance: PROV-0001 */`; `tail -n +2` body hash `469b0fbe…` matches PROV-0001; MIT grant at `libretro.h:15`; `sh scripts/provenance-check` exits 0 (`RECORDS 2`, PROV-0002 from Phase 15 also present) |
| 5 | Each `retro_run` emits exactly one complete 263-line frame; the next frame line 0 is carried, never dropped or duplicated | ✓ VERIFIED (behavioral) | 60 runs → 60 refreshes, every one `nonblack=61440` (240 rows × 256 px). A dropped carried line 0 would leave 256 black pixels; a frame-length mismatch would drop rows. The boot-frame skip plus carry (`libretro.c:236-281, 507-532`) is exercised by the run |
| 6 | Frame 0 is 256x240 with pitch 1024 and 61,440 non-black pixels | ✓ VERIFIED | `LIBRETRO_FRAME frame=0 nonblack=61440`; `LIBRETRO_FRAMES … width=256 height=240 pitch=1024` |
| 7 | Two load, run, unload cycles produce identical frame digests and identical audio digests | ✓ VERIFIED | `LIBRETRO_CYCLE index=1` and `index=2` both `frame_digest=cbc3e2a3…` and `audio_digest=80747e9f…` |
| 8 | Each run delivers exactly one s16 interleaved stereo batch with 1,862 to 1,872 frames, and no run blocks or loops on the callback | ✓ VERIFIED | `LIBRETRO_AUDIO ok batches=60 frames=112186 min=1869 max=1870 digest=56971c92…`; `retro_run` calls `ds_audio_batch` once and discards a short return with no retry loop (`libretro.c:540-550`) |
| 9 | Input is polled once per `retro_run`; B maps to I, A to II, SELECT, START to RUN, and the D-pad maps to the exact r1 bits; releasing all buttons pushes a zero mask | ✓ VERIFIED | `LIBRETRO_INPUT ok polls=31 runs=31 outcome_color=0038 released_color=01C0`; eight exact lines `UP=10 DOWN=40 LEFT=80 RIGHT=20 II=02 I=01 RUN=08 SELECT=04`; `run_frames` asserts `h.poll_count == frames` (60/60) at `libretro_harness.c:584` |
| 10 | The fixture active colour changes to 0038 while I is held and to 01C0 after release, proving the input path drives the guest | ✓ VERIFIED | `outcome_color=0038 released_color=01C0`; the fixture defines `$0166` neutral, `$0038` I-only, `$01C0` released |
| 11 | `retro_reset` re-boots from the saved content copy and the first post-reset frame digest equals the first post-load frame digest | ✓ VERIFIED (behavioral) | `LIBRETRO_RESET ok digest_match=1` from the separate load/run/reset/run/unload probe (`libretro_harness.c:494-523`), which compares two SHA-256 digests with `memcmp` rather than printing a fixed marker |
| 12 | `retro_unload_game` and `retro_deinit` free all state; a second cycle succeeds with equal digests; `retro_serialize_size` returns 0 | ✓ VERIFIED (behavioral) | `LIBRETRO_UNLOAD ok` after a double unload and double deinit; second cycle digests equal; `LIBRETRO_SERIALIZE ok size=0`; the sanitize build runs the same lifecycle under ASan/UBSan and exits 0 (re-run directly: run exit 0, contract exit 0) |
| 13 | `sh scripts/check --stage libretro` builds the module and harness, runs the owned fixture for 60 frames, validates the full marker inventory, and passes | ✓ VERIFIED | Re-ran on the current tree: exit 0, `CHECK libretro PASS`, `LIBRETRO_STAGE ok frames=60 evidence=E0-repeatability-only` |
| 14 | `sh scripts/check --stage libretro-negatives` fails closed on seven log mutations and one source mutation | ✓ VERIFIED | Re-ran on the current tree: exit 0, `CHECK libretro-negatives PASS`, `LIBRETRO_NEG_RESULT ok controls=12 evidence=E0-repeatability-only`. The seven log mutations, the one source mutation, and the Phase 16-added notice/README/refused-feature controls all fail closed |
| 15 | Both stages are registered, so a full gate prints no `CHECK_STAGE_NOT_RUN` line for `stage_libretro` or `stage_libretro_negatives` | ✓ VERIFIED | `scripts/check:6438-6439` holds both `run_stage` lines; both focused runs print `CHECK … PASS`; the orchestrator reports the full gate ended `CHECK RESULT PASS` (74 stages) with both stage lines green |
| 16 | The libretro stage cost is recorded in `build/gate/results.tsv` and the plan summary | ✓ VERIFIED | Re-ran `--stage libretro --timing`: `build/gate/results.tsv` holds `libretro<TAB>PASS<TAB>3`; `14-04-SUMMARY.md` records `TIMING libretro 2` and `TIMING libretro-negatives 4`; the final `3/3/3/4 = 13 of 599 s` measurement at `bdd28f9` is recorded in `docs/ci-timings.md` and `docs/integration/v1.5-integration-report.md` |

**Score:** 16/16 truths verified (0 present, behavior-unverified)

### Deferred Items

None — all six requirements and all sixteen must-have truths are in scope for this phase and verified here.

### Advisory (New Scope, Unevidenced)

None. Re-verification found no new-scope blockers. The residual risks carried from the iteration-2 review are recorded below and are non-blocking (no failing test or reproducible defect accompanies them).

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `hosts/libretro/libretro.h` | Vendored MIT ABI header with PROV-0001 marker | ✓ EXISTS + SUBSTANTIVE | 10,165 lines; marker first line; body hash `469b0fbe…` matches PROV-0001; MIT block preserved |
| `hosts/libretro/libretro.c` | 25 entry points, singleton, bounded load, frame slicing, PCM | ✓ EXISTS + SUBSTANTIVE + WIRED | 664 lines; compiled into the module; 25 `_retro_*` exports; no private `src/core` include; no file I/O, threads, or floats in machine behavior |
| `hosts/libretro/libretro_harness.c` | `dlopen`/`dlsym` harness with typed markers | ✓ EXISTS + SUBSTANTIVE + WIRED | 762 lines; built only in the test build; run by both gate stages; links only `${CMAKE_DL_LIBS}` and `sha256.c` |
| `hosts/libretro/CMakeLists.txt` | `MODULE` + harness targets | ✓ EXISTS + SUBSTANTIVE + WIRED | `PREFIX ""`, `.dylib` on Apple, `C_VISIBILITY_PRESET hidden`; harness built under `DUOSPOOL_LIBRETRO_TEST` |
| `hosts/libretro/duospool_libretro.info` | Core info with no save states/options/fullpath | ✓ EXISTS + SUBSTANTIVE + WIRED | `savestate=false`, `libretro_saves=false`, `memory_descriptors=false`, `core_options=false`, `needs_fullpath=false`, `input_descriptors=true`; asserted by `stage_libretro` |
| `hosts/libretro/ds_libretro_limits.h` | Shared content cap | ✓ EXISTS + SUBSTANTIVE + WIRED | `DS_LIBRETRO_MAX_CONTENT 1048576u`; harness `_Static_assert` against `DS_ROM_CAP` (`libretro_harness.c:32`) |
| `PROVENANCE.md` | `PROV-0001` entry | ✓ EXISTS + SUBSTANTIVE | All keys present; upstream + local SHA-256 recorded; `provenance-check` green |
| `CMakeLists.txt` | `DUOSPOOL_BUILD_LIBRETRO` option | ✓ EXISTS + SUBSTANTIVE + WIRED | Lines 273-279; `add_subdirectory(hosts/libretro)` guarded by the option |
| `CMakePresets.json` | Gate/sanitize presets turn the targets on | ✓ EXISTS + SUBSTANTIVE + WIRED | Lines 24-25 and 38-39 set `DUOSPOOL_BUILD_LIBRETRO=ON` and `DUOSPOOL_LIBRETRO_TEST=ON` |
| `scripts/libretro-check` | Marker validator with canonical sample | ✓ EXISTS + SUBSTANTIVE + WIRED | 167 lines; geometry first; exact-once markers; digest/counter cross-checks; `--sample`; exit 0/1/2 |
| `scripts/check` | `libretro` and `libretro-negatives` stages | ✓ EXISTS + SUBSTANTIVE + WIRED | `stage_libretro` and `stage_libretro_negatives` defined and registered; `libretro_sanitize_smoke` inside `stage_sanitizers`; Phase 16 added `libretro_readme_ok` (now with refused-feature strings) + `libretro_notice_ok` calls and the refused-feature control (`controls=12`) — strengthening |
| `tests/gate/libretro/source-mutation.rule` | One-line `control-mutate` rule | ✓ EXISTS + SUBSTANTIVE + WIRED | Anchor `#define DS_LIBRETRO_WIDTH 256u` occurs exactly once |
| `hosts/libretro/README.md` | Fixed contract + E0-only limit | ✓ EXISTS + SUBSTANTIVE + WIRED | SPDX header; harness command; optional RetroArch smoke; 256x240/59.826/111,862; no save states/rewind/run-ahead/options; passes the Phase 16 `libretro_readme_ok` contract |

**Artifacts:** 13/13 verified

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|----|--------|---------|
| `CMakeLists.txt` | `hosts/libretro/CMakeLists.txt` | `DUOSPOOL_BUILD_LIBRETRO` option and `add_subdirectory` | ✓ WIRED | `CMakeLists.txt:278` inside the guarded block |
| `hosts/libretro/libretro.c` | `include/duospool/duospool.h` | `duospool_boot`, `duospool_run`, `duospool_machine_size`, `duospool_machine_align` | ✓ WIRED | All four called at `libretro.c:156-255`; no private header included |
| `hosts/libretro/libretro_harness.c` | `hosts/libretro/libretro.c` | `dlopen` + `dlsym` of the 25 `retro_*` symbols | ✓ WIRED | Harness resolves all 25 by exact name via `DS_SYM` (`libretro_harness.c:296-334`); both stages pass `--core build/gate/hosts/libretro/duospool_libretro.dylib` |
| `PROVENANCE.md` | `hosts/libretro/libretro.h` | `PROV-0001` `local-paths` marker | ✓ WIRED | `local-paths: hosts/libretro/libretro.h`; `provenance-check` green |
| `hosts/libretro/libretro.c` | `src/core/vid.c` | DSVR v1 record offsets 8, 12, 16, 24, 28, 35, 56 | ✓ WIRED | Offsets read match `src/core/vid.c:4-7` (`frame` 8, `line` 12, `rec_bytes` 16, `active_w` 24, `active_k` 28, `version` 35, `reserved` 56); adapter validates before any payload read. (The plan's key-link text also lists offset 14 `frame_lines`, which the adapter does not consume — documentation-only, no functional effect.) |
| `hosts/libretro/libretro.c` | `src/core/ds_psg.h` | 192 master clocks per PCM frame and the 6,094,848 unsigned maximum | ✓ WIRED | `DUOSPOOL_PCM_MCLK_PER_FRAME`/`DUOSPOOL_PCM_FRAME_BYTES` drive the sink; `DS_LIBRETRO_PCM_MAX_AMPLITUDE UINT64_C(6094848)` matches the documented core maximum (IN-02 residual: no compile-time tie) |
| `hosts/libretro/libretro_harness.c` | `src/core/sha256.c` | `ds_sha256` over each frame and each s16 audio stream | ✓ WIRED | Compiled into the harness (`hosts/libretro/CMakeLists.txt:23`) |
| `hosts/libretro/libretro.c` | `include/duospool/duospool.h` | `duospool_input_push` at the last returned `machine_time` | ✓ WIRED | `ds_poll_input` pushes at `g.machine_time` only on a mask change (`libretro.c:328-339`) |
| `hosts/libretro/libretro.c` | `include/duospool/duospool.h` | `duospool_boot` from the saved content copy on reset | ✓ WIRED | `retro_reset` calls `ds_boot_machine()`/`ds_skip_boot_frame()` from `g.content` (`libretro.c:444-460`) |
| `hosts/libretro/libretro_harness.c` | `fixtures/src/consumer_io.s` | Palette outcome colours 0166, 0038, 0007, 01C0 | ✓ WIRED | `colour_code` table matches the fixture source |
| `scripts/check` | `scripts/libretro-check` | `stage_libretro` and `stage_libretro_negatives` | ✓ WIRED | Both stages invoke the checker; exit 1/2 mapped to stage failure/harness error |
| `scripts/check` | `build/gate/hosts/libretro/libretro_harness` | `stage_build` and the `env -i` harness run | ✓ WIRED | Both stages run the harness under `env -i` with scratch `HOME`/`TMPDIR` |
| `tests/gate/libretro/source-mutation.rule` | `hosts/libretro/libretro.c` | `control-mutate` anchor `DS_LIBRETRO_WIDTH 256u` | ✓ WIRED | Anchor occurs exactly once; the mutated module is compiled and the harness observes the wrong geometry |

**Wiring:** 13/13 connections verified

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `hosts/libretro/libretro.c` | `g.frame` (XRGB8888 surface) | `duospool_run` VIDEO sink DSVR records | Yes — 60 frames, every one `nonblack=61440`, stable digests across cycles | ✓ FLOWING |
| `hosts/libretro/libretro.c` | `g.pcm_buf` (s16 interleaved) | `duospool_run` PCM sink u32 frames | Yes — 60 batches, 112,186 frames, min 1869/max 1870, stable digests | ✓ FLOWING |
| `hosts/libretro/libretro.c` | input mask | harness `input_state_cb` key table → `duospool_input_push` | Yes — fixture palette changes 0166→0038→01C0; exact per-button masks | ✓ FLOWING |
| `hosts/libretro/duospool_libretro.info` | static config fields | Static file | N/A — asserted by `stage_libretro`, not a runtime flow | ✓ N/A |
| `hosts/libretro/libretro.c` | `library_version` | Hardcoded `"0.3.0"` | Matches `DUOSPOOL_ABI_VERSION 3` today; no compile-time tie (review IN-08) | ✓ FLOWING (drift risk noted) |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Module load + 25 symbols + API 1 + 60 frames | `libretro_harness --core … --rom … --frames 60 --cycles 2` | exit 0; all markers; 60 frames all 61,440 non-black | ✓ PASS |
| Deterministic frame/audio digests | Same run, compare `LIBRETRO_CYCLE index=1/2` | frame `cbc3e2a3…` and audio `80747e9f…` equal | ✓ PASS |
| Input mapping and guest drive | Same run, `LIBRETRO_INPUT` lines | `polls=31 runs=31`, 8 exact masks, `outcome_color=0038 released_color=01C0` | ✓ PASS |
| Reset re-boot digest | Same run, `LIBRETRO_RESET` | `digest_match=1` (two digests compared with `memcmp`) | ✓ PASS |
| Save-state refusal | Same run, `LIBRETRO_SERIALIZE` | `size=0` | ✓ PASS |
| Contract refusals + region | `libretro_harness … --check-contract` | `LIBRETRO_REFUSAL ok …`; `LIBRETRO_REGION ok region=ntsc` | ✓ PASS |
| `libretro` gate stage | `sh scripts/check --stage libretro` | exit 0; `CHECK libretro PASS`; `LIBRETRO_STAGE ok frames=60` | ✓ PASS |
| `libretro-negatives` gate stage | `sh scripts/check --stage libretro-negatives` | exit 0; `CHECK libretro-negatives PASS`; `LIBRETRO_NEG_RESULT ok controls=12` | ✓ PASS |
| Sanitizer coverage | `build/sanitize/hosts/libretro/libretro_harness --frames 10 --cycles 1` (ASan/UBSan) | exit 0; 10 frames all 61,440 non-black; contract mode exit 0 | ✓ PASS |
| Checker exit codes | `--sample`, missing, empty, marker violation | 0, 2, 2, 1 respectively | ✓ PASS |

### Probe Execution

N/A — no `scripts/*/tests/probe-*.sh` files are declared or present for this phase. The `dlopen` harness plus the two registered gate stages are the executable evidence.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| LR-01 | 14-01 | Loadable shared library, vendored MIT header, `.info`, all required `retro_*`, `retro_api_version` 1 | ✓ SATISFIED | 25 exports; `LIBRETRO_API ok version=1`; header hash + `provenance-check`; `.info` present |
| LR-02 | 14-01, 14-02 | Boots the owned 0BSD fixture from memory; one complete XRGB8888 frame per call at fixed geometry/frame rate | ✓ SATISFIED | `LIBRETRO_REFUSAL`/boot from memory; 60 frames 256x240 pitch 1024, 61,440 non-black; fps 59.826 in AV info + README |
| LR-03 | 14-02 | DSVR→XRGB8888 and PCM→s16 interleaved stereo at a declared rate; batch callback; never blocks | ✓ SATISFIED | `LIBRETRO_AUDIO ok batches=60 … sample_rate=111862`; integer conversion; one batch call, no retry loop; no float/double in machine behavior |
| LR-04 | 14-03 | Poll once per run; D-pad, I/II, RUN, SELECT map to the r1 pad; release zero mask; no multitap/turbo/options | ✓ SATISFIED | `polls=31 runs=31`; 8 exact masks; release colour 01C0; `.info` `core_options=false`; no multitap/turbo code |
| LR-05 | 14-03 | Reset re-boots; unload/deinit release all state; `serialize_size` 0 so save states/rewind/run-ahead unsupported | ✓ SATISFIED | `LIBRETRO_RESET ok digest_match=1`; `LIBRETRO_UNLOAD ok`; `LIBRETRO_SERIALIZE ok size=0`; README documents unsupported |
| LR-06 | 14-04 | Headless harness checks non-black pixels, deterministic digests, reset, unload; fast-gate stage; RetroArch optional | ✓ SATISFIED | Both stages pass; 60 frames; digests; reset/unload markers; negatives 12 controls; README marks RetroArch optional |

**Coverage:** 6/6 requirements satisfied. No orphaned requirements: `REQUIREMENTS.md` maps only LR-01..LR-06 to Phase 14, all marked Complete. (LR-07 and LR-08 are deferred v2 requirements outside this phase.)

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `scripts/libretro-check` | LR-06 | 1 | 0 | No — expected marker lines are plan-declared constants, not values generated by the system under test | Value/behavioral (exact-once lines, exact counts, digest equality) | PASS |
| `hosts/libretro/libretro_harness.c` | LR-01..LR-06 | 1 binary | 0 | No — frame/audio digest equality is labelled E0 repeatability, not correctness; input colours come from the fixture definition | Behavioral (60-frame run, 8-button probe, reset digest, contract refusals) | PASS |
| `scripts/check` (`stage_libretro`, `stage_libretro_negatives`) | LR-06 | 2 | 0 | No — the source mutation recompiles the live source and requires a typed `reason=geometry` | Behavioral (fail-closed controls) | PASS |

**Disabled tests on requirements:** 0.
**Circular patterns detected:** 0 blockers (digest equality is explicitly E0 repeatability, not an accuracy oracle).
**Insufficient assertions:** 0.

### Decision Coverage

**Not evaluated** — `gsd_run query check.decision-coverage-verify` returned `reason: could-not-parse` (the CONTEXT `<decisions>` block uses `###` headings and bullets rather than the `- **D-NN:**` form the gate parses). Non-blocking. Manual mapping of the CONTEXT decisions to the shipped code shows each is honored:

| CONTEXT decision | Evidence |
|------------------|----------|
| Fixed 256x240, XRGB8888 | `DS_LIBRETRO_WIDTH/HEIGHT`; README |
| Declared 59.826 fps | `retro_get_system_av_info`; `LIBRETRO_AV_INFO`; README |
| DSVR active window at left edge, rest black | `ds_present_record` (`libretro.c:213-231`) |
| Declared 111,862 Hz native, s16 interleaved batch | `retro_get_system_av_info`; `ds_pcm_s16`; batch callback |
| One `retro_run` = one complete frame | carry-over slicing + boot-frame skip |
| dlopen harness; CMake option; vendored header; `.info` | harness; CMake option; PROV-0001; `.info` |
| Input mapping; poll once; release zero | `ds_poll_input`; harness masks/colours |
| `serialize_size` 0; save states unsupported | `retro_serialize_size`; README |
| RetroArch optional; harness is the gate | README; both gate stages |

### Prohibitions

| Prohibition | Status | Evidence |
|-------------|--------|----------|
| No support, compatibility, or accuracy claim in code, `.info`, or README | ✓ SATISFIED | Only explicit E0 disclaimers; `.info` description and README state no accuracy/compatibility/support claim; Phase 16 `libretro_readme_ok` enforces the README claim rule |
| Vendored `libretro.h` MIT notice preserved verbatim; no project SPDX header added | ✓ SATISFIED | Header body byte-identical to upstream (SHA-256 `469b0fbe…`); MIT block at line 15; Phase 16 `libretro_notice_ok` enforces marker + body hash + grant |
| No GPL or AGPL code copied; RetroArch not linked | ✓ SATISFIED | Only third-party file is the MIT header (PROV-0001); CMake links no RetroArch |
| No third-party dependency added to core, adapter, or harness | ✓ SATISFIED | Module links `duospool`; harness links `${CMAKE_DL_LIBS}` + project `sha256.c` |
| Core public API/ABI unchanged | ✓ SATISFIED | Phase diff touches no `include/` or `src/core/` file |
| No save state, rewind, or run-ahead implementation | ✓ SATISFIED | `serialize_size` 0, serialize/unserialize false; README documents unsupported |
| Core never blocks, performs file I/O, or spawns threads | ✓ SATISFIED | `libretro.c` has no `fopen`/`fread`/`pthread`/`time`/`rand`; one batch call, no retry loop; harness file read is host-side |

### Human Verification Required

N/A — infrastructure/host-adapter phase. The headless `dlopen` harness is the gate, and the optional RetroArch smoke is explicitly not a gate result. All acceptance criteria are verified programmatically; no ⚠️ PRESENT_BEHAVIOR_UNVERIFIED or abstained truth exists.

### Shared-Gate Refresh (final frozen-tree pass)

The previous report was regenerated because `scripts/check` changed after it was written. The change is additive and was re-examined:

- **`scripts/check` — strengthened.** `libretro_readme_ok` now also requires the `rewind`, `run-ahead`, and `core options` strings in the adapter README (so the "not provided" list is load-bearing), and `stage_libretro_negatives` gained a refused-feature control (`sed '/Not provided: save states/d'` must make the helper fail), raising its marker to `LIBRETRO_NEG_RESULT ok controls=12`. The diff `bdd28f9..HEAD` shows exactly these 11 insertions and 1 deletion, all within `stage_libretro_negatives` and `libretro_readme_ok`. Both focused stages pass on the current tree.
- **No Phase 14 deliverable changed.** `git diff bdd28f9..HEAD` over `hosts/libretro`, `scripts/libretro-check`, `tests/gate/libretro`, `CMakeLists.txt`, `CMakePresets.json`, `PROVENANCE.md` is empty; the working tree has no changes to them. The only moved input is `scripts/check` itself.
- **Timing record.** `docs/ci-timings.md:1717-1725` and `docs/integration/v1.5-integration-report.md:165-171` both record the final `libretro 3 / libretro-negatives 3 / libfuturo 3 / libfuturo-negatives 4 = 13 of 599 summed stage seconds` measurement at tree `bdd28f9`, warm, `CHECK RESULT PASS` (74 stages).
- **No regression found.** The 60-frame/2-cycle contract, the contract refusals, the reset digest, the unload lifecycle, and the sanitizer smoke all pass unchanged.

### Full Gate Observation

The orchestrator reports the full `sh scripts/check` on the final tree ends `CHECK RESULT PASS` (74 stages), with `CHECK libretro PASS` and `CHECK libretro-negatives PASS` and no `CHECK_STAGE_NOT_RUN` line. This verifier independently re-ran both focused phase-14 stages (including `--timing`) and the sanitizer harness; all passed.

### Residual Risks (non-blocking, from the iteration-2 review `14-REVIEW.md`)

| Finding | Risk |
|---------|------|
| IN-01: the LEFT+RIGHT sanitization branch (`mask &= ~0xA0u`) has no regression probe; only UP+DOWN is exercised | A typo or removal of the LEFT+RIGHT branch would pass the gate |
| IN-02: private core limits (frame mclk, max record, `active_w` cap, PCM amplitude) are restated in the adapter with a compile-time check only for `DS_ROM_CAP` | A core constant change could silently break timing/records/audio |
| IN-03 / IN-05: the sanitizer smoke is not a registered stage and maps any nonzero harness exit to a stage error; it can be deleted without failing the stage inventory | Sanitizer coverage could regress silently |
| IN-04: the WR-02 fail-closed reset path (`ds_release()` on a boot/skip failure) is correct by inspection but no automated control induces the failure | A regression to a stale-state return would pass the gate |
| IN-06: the plan's A1 acceptance criterion records a 4:3 aspect that the code (and the withheld-aspect ledger) does not claim; code sets `aspect_ratio = 0.0f` | Planning-artifact inconsistency only; code is consistent with LED-VID-0018 |
| IN-07: the checker's canonical `--sample` log still prints `polls=25 runs=25` while the real probe prints `polls=31 runs=31` | The checker accepts any positive equal pair, so no functional failure |
| IN-08: `library_version = "0.3.0"` is a hardcoded literal not tied to `DUOSPOOL_ABI_VERSION` | A future ABI bump leaves the frontend-visible version stale |
| IN-09: two dead harness env handlers (`GET_LOG_INTERFACE`, `GET_CAN_DUPE`) are retained | Dead test-frontend code only |

None of these affects a must-have truth or the phase goal. All nine review findings are Info-tier; the review status is `clean` (0 critical, 0 warning).

### Gaps Summary

**No gaps found.** All 16 must-have truths and all 6 requirements are verified against the current code and the re-run gate. The phase goal is achieved: the module dlopens with all 25 `retro_*` entry points, boots the owned 0BSD `consumer_io` fixture from memory, presents one complete 256x240 XRGB8888 frame per `retro_run`, delivers one deterministic s16 stereo batch per run, maps the 2-button pad, re-boots on reset, frees on unload/deinit, and explicitly refuses save states. The final Phase 16 shared-gate edit (refused-feature control, `controls=12`) strengthens the phase's README enforcement without regressing any deliverable, and the final timing measurement is recorded in both `docs/ci-timings.md` and the integration report.

---

_Verified: 2026-12-10T20:10:36Z_
_Verifier: Claude (gsd-verifier)_
