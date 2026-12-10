---
phase: 15-libfuturo-adapter-fit
verified: 2026-12-10T07:37:32Z
status: passed
score: 16/16 must-haves verified
covered_files:
  - .planning/phases/15-libfuturo-adapter-fit/15-01-PLAN.md
  - .planning/phases/15-libfuturo-adapter-fit/15-01-SUMMARY.md
  - .planning/phases/15-libfuturo-adapter-fit/15-02-PLAN.md
  - .planning/phases/15-libfuturo-adapter-fit/15-02-SUMMARY.md
  - .planning/phases/15-libfuturo-adapter-fit/15-03-PLAN.md
  - .planning/phases/15-libfuturo-adapter-fit/15-03-SUMMARY.md
  - CMakeLists.txt
  - CMakePresets.json
  - PROVENANCE.md
  - docs/integration/libfuturo/README.md
  - hosts/libfuturo/CMakeLists.txt
  - hosts/libfuturo/README.md
  - hosts/libfuturo/ds_libfuturo_limits.h
  - hosts/libfuturo/fitcheck.c
  - hosts/libfuturo/libfuturo.h
  - hosts/libfuturo/libfuturo_adapter.c
  - scripts/check
  - scripts/libfuturo-check
  - tests/gate/libfuturo/source-mutation.rule
covered_digest: "v4:sha256:76f07e8084eb3f7293fada62f0c271003bbf0ec842ef6612345a7d1ba7c6ffd2"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 15: LibFuturo Adapter Fit Verification Report

**Phase Goal:** A DuoSpool LibFuturo adapter builds against the pinned local contract (`f13f3a8`, re-verified before use) and a fit-check demonstrates the basic profile with media and snapshot refusals, recorded as E0 integration evidence without adoption
**Verified:** 2026-12-10T07:37:32Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | The pin `f13f3a8` exists in the local LibFuturo clone, is an ancestor of HEAD, the clone has no remotes, and the pinned header (`f02dfea3…`) and `docs/contract.md` (`dab24634…`) SHA-256 values match the CONTEXT values | ✓ VERIFIED | Re-ran `git remote -v` (empty), `git cat-file -t f13f3a8` (`commit`), `git merge-base --is-ancestor f13f3a8 HEAD` (YES), `git show f13f3a8:include/libfuturo/libfuturo.h \| shasum -a 256` = `f02dfea3…`, `git show f13f3a8:docs/contract.md \| shasum -a 256` = `dab24634…` |
| 2 | `hosts/libfuturo/libfuturo.h` is the pinned header body after a fixed three-line notice; the body after line 3 hashes to `f02dfea3…` and PROV-0002 is registered | ✓ VERIFIED | `tail -n +4 hosts/libfuturo/libfuturo.h \| shasum -a 256` = `f02dfea3…`; `diff` against `git show f13f3a8:include/libfuturo/libfuturo.h` is IDENTICAL; line 1 is `/* Provenance: PROV-0002 */`; `PROVENANCE.md` carries the full PROV-0002 block |
| 3 | The adapter builds as `libduospool_libfuturo.a` and `libfuturo_fitcheck` against the vendored header under the gate warning set with `-Werror` | ✓ VERIFIED | `sh scripts/check --stage libfuturo` → `CHECK libfuturo PASS`; both artifacts exist in `build/gate/hosts/libfuturo/`; `CMakeLists.txt:285-290` gates the target on `DUOSPOOL_BUILD_LIBFUTURO` |
| 4 | The adapter exports exactly the 12 `lf_*` functions, keeps mutable state in the `lf_instance`, and has no writable data symbol | ✓ VERIFIED | `nm -g` on the archive: exactly 12 `T _lf_*` (`advance`, `capture_snapshot`, `copy_media`, `create`, `destroy`, `get_capability`, `get_profile`, `get_snapshot_size`, `import_media`, `load`, `restore_snapshot`, `set_input`); no `[BbDd]` writable symbol; header declares the same 12 |
| 5 | Every `lf_profile`, `lf_load_result`, and `lf_run_result` field is populated and printed, with geometry derived from `DS_LF_WIDTH`/`DS_LF_HEIGHT` | ✓ VERIFIED | `LF_PROFILE`, `LF_LOAD`, and `LF_RUN` lines carry every header field (profile/core/build/api/behavior/config, geometry 256x240, rgb24, rate 111862/1, fps 59826/1000, max-audio 3742, max-content 1048576, etc.) |
| 6 | `lf_load` boots the owned `consumer_io` fixture from a bounded copy, skips the boot frame, and carries frame 1 line 0; `lf_advance` presents one 256x240 RGB24 frame and one S16 interleaved stereo batch | ✓ VERIFIED | 60-frame fit-check run: `LF_LOAD ok loaded=1 bytes=262144`, `LF_RUN ... video=rgb24 256x240 stride=768 extent=184320 ... samples=3740`; `lf_load` bounds `content_size_bytes` by `DS_LIBFUTURO_MAX_CONTENT`, boots, and `ds_lf_skip_boot_frame` sets `frame_index=1`; behavior exercised by the gate |
| 7 | The fit-check runs adapter and independent direct `duospool_*` paths on the same fixture and machine time; every per-frame digest and the whole audio digest match | ✓ VERIFIED | `LF_COMPARE ok frames=60 frame_digest_match=1 audio_digest_match=1`; 60 `LF_FRAME` and 60 `LF_DIRECT_FRAME` lines, each pair equal; `scripts/libfuturo-check` enforces the pairing |
| 8 | The fit-check observes the fixture colours `0166` neutral, `0038` held I, and `01C0` released through the adapter RGB24 surface | ✓ VERIFIED | `LF_INPUT ok neutral_color=0166 held_color=0038 released_color=01C0`; three distinct frame digests across the 30/10/20 schedule |
| 9 | Media and snapshot capabilities return `LF_UNSUPPORTED` with `supported=0`; the five media/snapshot operations return `LF_UNSUPPORTED` on a loaded instance; snapshot operations return `LF_INVALID_ARGUMENT` on an unloaded instance | ✓ VERIFIED | `LF_CAPABILITY ... media=0 snapshot=0`; `LF_REFUSAL ok copy_media=unsupported import_media=unsupported snapshot_size=unsupported capture=unsupported restore=unsupported`; `LF_UNLOADED ok snapshot_size=invalid_argument capture=invalid_argument restore=invalid_argument` |
| 10 | `sh scripts/check --stage libfuturo` builds, re-verifies the vendored body hash and PROV-0002 marker, runs under `env -i` with scratch HOME/TMPDIR, rejects a path leak, validates the log, and prints `LIBFUTURO_STAGE ok` | ✓ VERIFIED | Ran it: `CHECK libfuturo PASS` / `LIBFUTURO_STAGE ok frames=60 evidence=E0-repeatability-only`; code at `scripts/check:3034-3090` performs each step |
| 11 | `hosts/libfuturo/README.md` states the frame-boundary input limit, the HuCard-only content limit, the no-stable-ABI local/unpushed pin, and the E0 limit, and holds no withheld claim word | ✓ VERIFIED | README has `frame-boundary`, `HuCard`, `f13f3a8`, `local/unpushed`, `no stable ABI`, `not adoption`, `LF_UNSUPPORTED`, both SHA-256 values, and the E0 paragraph; `libfuturo_readme_ok` passes in the stage |
| 12 | `sh scripts/check --stage libfuturo` enforces the README statements and the withheld-claim-word rule through `libfuturo_readme_ok`, and still passes | ✓ VERIFIED | `libfuturo_readme_ok hosts/libfuturo/README.md` is called at `scripts/check:3087`; the stage passes; a README with an appended claim word is rejected by the negatives control |
| 13 | `sh scripts/check --stage libfuturo-negatives` fails closed on seven log mutations, one source mutation, and one README claim-word mutation | ✓ VERIFIED | Ran it: `CHECK libfuturo-negatives PASS` / `LIBFUTURO_NEG_RESULT ok controls=10 evidence=E0-repeatability-only`. Actual controls=10 (a superset of the plan's 9; the IN-04 fix added the `libfuturo-audio-nonzero` control). All mutations fail with a typed reason |
| 14 | The source mutation changes `DS_LF_WIDTH` in a scratch copy of the adapter, rebuilds the fit-check against the built archive, and the checker fails with `reason=geometry` | ✓ VERIFIED | `tests/gate/libfuturo/source-mutation.rule` anchors `#define DS_LF_WIDTH 256u` (occurs exactly once); `scripts/check:3173-3199` compiles the mutated adapter against `build/gate/libduospool.a` and requires `LIBFUTURO_RESULTS FAIL reason=geometry` |
| 15 | `docs/integration/libfuturo/README.md` no longer says no adapter exists, points at `hosts/libfuturo/README.md`, and still passes docs-check | ✓ VERIFIED | The sentence now says "a fit-check adapter lives at `hosts/libfuturo/` and is not adoption (see `hosts/libfuturo/README.md`)"; `sh scripts/docs-check` → `INTG rows=11 five_with_reproducer=5` / `STATUS docs ok` |
| 16 | Both new stages are registered and a full gate prints no `CHECK_STAGE_NOT_RUN` line for either | ✓ VERIFIED | `run_stage libfuturo stage_libfuturo` and `run_stage libfuturo-negatives stage_libfuturo_negatives` at `scripts/check:6235-6236`; full `sh scripts/check` exit 0 with `CHECK RESULT PASS`, both stages PASS, and no `CHECK_STAGE_NOT_RUN` line |

**Score:** 16/16 truths verified (0 present, behavior-unverified)

### Deferred Items

None. No item is deferred to a later phase; the phase's out-of-scope items (adoption, contract change, snapshot/media support, other video formats) are explicitly out of scope by decision, not deferred work.

### Advisory (New Scope, Unevidenced)

None. Initial verification, no new-scope unevidenced findings.

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `hosts/libfuturo/libfuturo.h` | Pinned header + 3-line notice + Apache-2.0 | ✓ VERIFIED | Body byte-identical to upstream; hash `f02dfea3…`; PROV-0002 |
| `hosts/libfuturo/ds_libfuturo_limits.h` | 1 MiB content cap | ✓ VERIFIED | `DS_LIBFUTURO_MAX_CONTENT 1048576u`; static-asserted in fitcheck |
| `hosts/libfuturo/CMakeLists.txt` | Static adapter + fitcheck targets | ✓ VERIFIED | `duospool_libfuturo` STATIC; `libfuturo_fitcheck` behind `DUOSPOOL_LIBFUTURO_TEST` |
| `hosts/libfuturo/libfuturo_adapter.c` | The 12 `lf_*` functions | ✓ VERIFIED | 861 lines; 12 exported; no writable data; public API only |
| `hosts/libfuturo/fitcheck.c` | Adapter vs direct comparison | ✓ VERIFIED | 60-frame paired digests, audio digest, colours, refusals |
| `CMakeLists.txt` | Option + subdirectory | ✓ VERIFIED | `DUOSPOOL_BUILD_LIBFUTURO` / `DUOSPOOL_LIBFUTURO_TEST`, `add_subdirectory(hosts/libfuturo)` |
| `CMakePresets.json` | Gate and sanitize presets on | ✓ VERIFIED | Both options ON in `gate` and `sanitize` |
| `PROVENANCE.md` | PROV-0002 entry | ✓ VERIFIED | Full 15-key block with both hashes; `provenance-check` → `RECORDS 2` |
| `scripts/libfuturo-check` | Marker validator | ✓ VERIFIED | Geometry-first, exactly-once markers, 60 pairs, audio window, `--sample`; rejects empty (exit 2) |
| `scripts/check` | `stage_libfuturo` + `stage_libfuturo_negatives` + registration | ✓ VERIFIED | Functions present; both `run_stage` lines; full gate PASS |
| `hosts/libfuturo/README.md` | Limits + E0 + pin warning | ✓ VERIFIED | All required literals present; helper-enforced |
| `docs/integration/libfuturo/README.md` | Corrected adapter pointer | ✓ VERIFIED | Points at `hosts/libfuturo/README.md`; rows and verdicts unchanged |
| `tests/gate/libfuturo/source-mutation.rule` | One source mutation | ✓ VERIFIED | `DS_LF_WIDTH` anchor, exactly once |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `CMakeLists.txt` | `hosts/libfuturo/CMakeLists.txt` | `DUOSPOOL_BUILD_LIBFUTURO` option + `add_subdirectory` | ✓ WIRED | Lines 285-290 |
| `hosts/libfuturo/libfuturo_adapter.c` | `include/duospool/duospool.h` | `duospool_boot`, `duospool_run`, `duospool_input_push`, `duospool_machine_size`, `duospool_machine_align` | ✓ WIRED | Public header only; no private `src/` include |
| `hosts/libfuturo/fitcheck.c` | `hosts/libfuturo/libfuturo.h` | The 12 `lf_*` calls | ✓ WIRED | All 12 functions are called (including the 5 refusal operations) |
| `PROVENANCE.md` | `hosts/libfuturo/libfuturo.h` | PROV-0002 marker + pinned body SHA-256 | ✓ WIRED | Marker on line 1; hash matches |
| `scripts/check` | `scripts/libfuturo-check` | `stage_libfuturo` | ✓ WIRED | `sh "$here/libfuturo-check" build/gate/libfuturo.out` |
| `scripts/check` | `build/gate/hosts/libfuturo/libfuturo_fitcheck` | `stage_build` + `env -i` run | ✓ WIRED | Lines 3064-3065 |
| `scripts/libfuturo-check` | `build/gate/libfuturo.out` | Marker inventory and cross-checks | ✓ WIRED | 60 paired digests, exactly-once markers |
| `scripts/check` | `hosts/libfuturo/README.md` | `libfuturo_readme_ok` | ✓ WIRED | Called at line 3087 |
| `tests/gate/libfuturo/source-mutation.rule` | `hosts/libfuturo/libfuturo_adapter.c` | `control-mutate` anchor `DS_LF_WIDTH 256u` | ✓ WIRED | Anchor count = 1 |
| `docs/integration/libfuturo/README.md` | `hosts/libfuturo/README.md` | Adapter pointer replacing the no-adapter sentence | ✓ WIRED | Sentence and link present |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `hosts/libfuturo/fitcheck.c` | frame digest | Core DSVR sink records from the owned fixture | Yes — 3 distinct digests across the 30/10/20 input schedule | ✓ FLOWING |
| `hosts/libfuturo/fitcheck.c` | audio digest | Core PCM sink records | Yes — `LF_AUDIO ... nonzero=1`, 112,186 frames, digest non-zero | ✓ FLOWING |
| `hosts/libfuturo/libfuturo_adapter.c` | profile/load/run fields | Returned core structs and declared constants | Yes — every printed field is populated from the returned struct | ✓ FLOWING |
| `hosts/libfuturo/README.md` | static text | Hand-written documentation | N/A (static contract text, helper-enforced) | N/A |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Adapter build + 60-frame fit-check + log validation | `sh scripts/check --stage libfuturo` | `CHECK libfuturo PASS`; `LIBFUTURO_STAGE ok frames=60` | ✓ PASS |
| Fail-closed negatives (8 log + 1 source + 1 README) | `sh scripts/check --stage libfuturo-negatives` | `CHECK libfuturo-negatives PASS`; `LIBFUTURO_NEG_RESULT ok controls=10` | ✓ PASS |
| Contract-mode refusal checks | `build/gate/hosts/libfuturo/libfuturo_fitcheck --rom build/gate/fixtures/consumer-io.pce --check-contract` | `LF_CONTRACT ok ... valid_advance=1 evidence=E0-repeatability-only`, exit 0 | ✓ PASS |
| Checker accepts its canonical sample | `sh scripts/libfuturo-check --sample` | exit 0 | ✓ PASS |
| Checker rejects an empty log | `sh scripts/libfuturo-check /tmp/lf_empty.out` | `LIBFUTURO_RESULTS FAIL reason=empty_file`, exit 2 | ✓ PASS |
| Docs consistency | `sh scripts/docs-check` | `STATUS docs ok` | ✓ PASS |
| Provenance register | `sh scripts/provenance-check` | `RECORDS 2` | ✓ PASS |
| Full fast gate | `sh scripts/check` | `CHECK RESULT PASS`, exit 0, no `CHECK_STAGE_NOT_RUN` | ✓ PASS |
| Pin re-verification | `git` + `shasum` in `<libfuturo-clone>` | commit, ancestor, no remotes, both hashes match | ✓ PASS |
| Adapter symbol surface | `nm -g build/gate/hosts/libfuturo/libduospool_libfuturo.a` | 12 `T _lf_*`, 0 writable data | ✓ PASS |

### Probe Execution

N/A — the phase declares no `probe-*.sh` artifacts. Its runnable harness is `libfuturo_fitcheck`, exercised above through the gate stage and directly.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
| --------- | ---------- | ------ | ------- | -------- | --------------- | ------- |
| `hosts/libfuturo/fitcheck.c` + `scripts/libfuturo-check` | LF-01, LF-02, LF-03 | Yes | 0 | No (adapter vs independent direct path; both same core, labelled E0) | Value (SHA-256 equality, exact colours) | PASS |
| `scripts/check` negatives stage | LF-03, LF-04 | Yes | 0 | No | Behavioral (each control must fail with a typed reason) | PASS |

**Disabled tests on requirements:** 0
**Circular patterns detected:** 0 — the fit-check compares the adapter's observations with an independent direct `duospool_*` path and labels every result E0 repeatability/integration, not accuracy; the negative controls are built from the real log or a real compile.
**Insufficient assertions:** 0 — value-level digest/colour equality and typed fail-closed reasons.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| LF-01 | 15-01, 15-03 | Adapter implements the basic profile against pinned `f13f3a8` and builds against the matching header | ✓ SATISFIED | Pin re-verified; 12 functions export; gate builds and passes |
| LF-02 | 15-02, 15-03 | Media/snapshot capabilities `LF_UNSUPPORTED`, refusals exercised | ✓ SATISFIED | `LF_CAPABILITY`, `LF_REFUSAL`, `LF_UNLOADED` observed |
| LF-03 | 15-01, 15-02, 15-03 | Fit-check compares frame/audio with direct DuoSpool runs, E0 evidence | ✓ SATISFIED | 60 paired digests equal, audio digest equal, `evidence=E0-repeatability-only` |
| LF-04 | 15-03 | Documents frame-boundary input, HuCard-only content, no-stable-ABI pin; no adoption/compatibility claim | ✓ SATISFIED | README literals + `libfuturo_readme_ok`; docs-check and withheld-claim rule pass |

No orphaned requirements: `REQUIREMENTS.md` maps only LF-01..LF-04 to Phase 15, and all four appear in the plans' `requirements` fields.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` markers in phase files | ℹ️ Info | None |
| — | — | No stub/empty implementations; no absolute local paths in shipped files | ℹ️ Info | None |

**Info findings carried from code review iteration 3 (non-blocking, out of the phase's fix scope):**

- **IN-01 (necessity):** `lf_create` preallocates a 1 MiB `st->content` and `lf_load` retains a copy that is never read after `duospool_boot` (the core copies the bytes). Up to ~1 MiB of dead instance memory. Not a correctness defect; the review classified it Info.
- **IN-02:** The declared 111,862/1 Hz audio and 59,826/1,000 fps rates are not mutually derivable from 358,995 mclk/frame and 192 mclk/sample (~12.5 ppm drift). A contract-precision note; the README states the master-clock Hz is not a repository constant.
- **IN-03:** On a skipped video presentation, `st->carry_len` is not cleared, leaving a stale carry record. The path is unreachable with the current core and the 1 MiB sink (a 263-line frame is at most 737,088 bytes), so this is a latent defensive-fallback defect, not an observed failure.
- **IN-04:** `lf_create`'s `machine_size` local is written through an out-pointer but never read. Compiles clean; no behavioral effect.

None of these is a must-have failure, missing/stub artifact, or unwired link; the phase goal is unaffected.

### Human Verification Required

N/A — infrastructure/foundation phase (a host adapter, a fit-check harness, and gate stages) with no user-facing elements. All acceptance criteria are programmatically verified, and every behavior-dependent truth is exercised by the gate-run fit-check. No `PRESENT_BEHAVIOR_UNVERIFIED` or `insufficient_spec` truth remains.

### Decision Coverage

No trackable decisions in `CONTEXT.md` (gate skipped: `total=0`, `honored=0`, `not_honored=[]`).

### Gaps Summary

None. All 16 merged must-haves are verified against the codebase. The pin re-verifies at `f13f3a8` (commit, ancestor of HEAD, no remotes, both SHA-256 values match), the vendored body is byte-identical to upstream, the 12-function adapter builds and exports with no writable data, the 60-frame fit-check matches an independent direct `duospool_*` path on every frame and on the whole audio stream, media and snapshot refusals are observed on loaded and unloaded instances, the README limits are documented and gate-enforced, and both new stages are registered and pass in a full `CHECK RESULT PASS` gate with no `CHECK_STAGE_NOT_RUN`.

---

_Verified: 2026-12-10T07:37:32Z_
_Verifier: Claude (gsd-verifier)_
