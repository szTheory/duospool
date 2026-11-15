---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 06
subsystem: package
tags: [pkg, consumer, installed-package, independent-consumer, env-i, relocation, leak-scan, negative-controls, abi-mismatch, selftest-mutations, d-249, d-259, d-260, d-261, d-276, d-278, t-06-19, t-06-20, t-06-21, t-06-22]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-01 (the provisional header, the archive target and the PCM first-index field), plan 06-04 (duospool-run, its verify path and the headless matrix) and plan 06-05 (the release preset, the install, scripts/pkg-install with its callable check-files, check-reloc and check-leak steps and the leaky control archive)
provides:
  - consumer/main.c, the independent consumer: strict C11 over <duospool/duospool.h> and libc alone, DSV1 judged by itself over duospool_peek_ram, a three-way ABI comparison first (exit 3, reason=abi_mismatch)
  - consumer/build-cc.sh (pkgconf then pkg-config, -MD dependency file) and consumer/run-cli.sh (a POSIX sh check over the installed duospool-run), consumer/expect/ds_proto.txt and psg_tone.txt (verdict fields only)
  - scripts/consumer-proof, the proof procedure: run (nine named steps with the source and build trees deleted) and negatives (thirteen controls)
  - pkg_build_once in scripts/check, the one scratch install per gate run, and the stages consumer-proof and consumer-negatives (the headless stage uses the same install)
  - HEADLESS_XOPT in scripts/run-check agree --installed-bin: the installed -O2 runner against the Debug gate build
  - the selftest mutations mutation-pkg-rmsrc, -leak, -reloc, -allowlist and -deps
affects: [06-07, 06-08, 06-09, 06-10]

requirements-advanced: [PKG-01]
requirements-completed: [PKG-01]

actuals:
  tokens: 19154
  tasks: 2
  commits: 2
plan_head_before: a5781355b886cdd7622f5b22ac5841a10b7e55d2
plan_head_after: 1b1d647cf4ad3e51430cdce54a53269fce3d5598

tech-stack:
  added: []
  patterns:
    - "An independent consumer is a separate program built from a copy of consumer/ and the ROMs only, under env -i with PATH, a scratch HOME and PKG_CONFIG_LIBDIR for the prefix, against an installed prefix whose source and build trees were deleted and asserted absent"
    - "The -MD dependency file is judged by lexical normalisation: a dot-dot path that stays under the prefix is accepted as text (pkgconf prints prefix/lib/pkgconfig/../../include), one that leaves it, the repository and the scratch source are refused"
    - "Evidence is compared, not pinned: two separate processes give identical bytes, and the consumer's machine time and digest equal the [machine] table of the in-tree runner computed in the same run; the expect files hold verdict fields only"
    - "A package selftest deletes the rule-tagged lines of one file of a copy of scripts/, points the copy back at the real repository with DUOSPOOL_PKG_ROOT, and requires the named control to turn from met to broken through the copy's own stage entry"

key-files:
  created:
    - consumer/main.c
    - consumer/build-cc.sh
    - consumer/run-cli.sh
    - consumer/expect/ds_proto.txt
    - consumer/expect/psg_tone.txt
    - scripts/consumer-proof
  modified:
    - scripts/check
    - scripts/pkg-install
    - scripts/run-check

key-decisions:
  - "06-06: the first proof forced no change of include/duospool/duospool.h or of api/duospool.api: the nine-function shape, the PCM first-index field and the exact-version pin were enough for a separate host"
  - "06-06: the consumer-negatives matrix has thirteen controls (the plan names ten and D-261 twelve): a dependency check that accepts every path is a control of its own (deps-outside-prefix) and has its own selftest mutation"
  - "06-06: the proof's evidence-equal step runs the in-tree duospool-run itself with the same request, so the comparison is computed live in the stage and never read from an earlier artifact"
  - "06-06: a package selftest copy runs against the real repository through DUOSPOOL_PKG_ROOT (a hook read only by pkg-install and consumer-proof), the same shape as CONFORMANCE_RUN_ROOT"

duration: about 1.75 hours (08:38 to 10:23; the Linux parts alone took 61 minutes of it, the host gates and the selftest about 30 more, at host load 10 to 21)
completed: 2026-11-15
---

# Phase 6 Plan 06: The independent consumer, the installed-package proof and its negative controls Summary

**A separate C program, built from a copy of consumer/ and six ROMs against an installed prefix whose source and build trees were deleted, under env -i with the prefix as the only package source, prints the one pinned pass line for the authored fixture ds_proto twice
byte-identically, and its machine time and digest equal the in-tree runner's computed in the same run; the prefix is moved and the consumer rebuilt, the leak scan finds no build path in the archive, the pc file, the runner or either consumer binary, and thirteen controls
(including abi_mismatch with exit 3) and five selftest mutations show each part able to fail. This completes PKG-01. Every green here is E0: repeatability and packaging hygiene, not accuracy, hardware or game support, and nothing is frozen.**

## Performance

- 2 tasks and 2 commits in a578135..1b1d647 (9 files, 1,159 + 310 insertions; the plan's expected file set plus nothing else). `src/core`, `src/text`, `ledger`, `tests/conformance/golden` and the public header are untouched (D-277): no DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION, ds_text format, golden or ABI change.
- The stop rule did not fire: the pass line, all negatives, abi_mismatch and the selftest mutations are green on the host and in the container under gawk and mawk (gawk 5.2.1 with gcc 13.3: the gate
  passes 63 stages in 1275 s and the selftest passes with 220 lines; mawk 1.3.4 with clang 18.1.3: 63 stages in 1209 s and 220 lines). No sign of context pressure or repetition appeared, so the named
  split (06-11 taking Task 2) was not used.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | 1d1f002 | consumer/ (main.c, build-cc.sh, run-cli.sh, expect), scripts/consumer-proof run, scripts/pkg-install (src.path, check-leak --file, tagged exit cleanup, DUOSPOOL_PKG_ROOT), scripts/run-check agree --installed-bin (HEADLESS_XOPT), scripts/check (pkg_build_once, the headless extension, stage consumer-proof) |
| 2 | 1b1d647 | scripts/consumer-proof negatives (thirteen controls, --only), scripts/check (stage consumer-negatives, the package selftest helpers and five mutations) |

## The consumer (consumer/main.c, strict C11, 538 lines)

Built with `cc -std=c11 -pedantic -Wall -Wextra -Wconversion -Werror` and no -fwrapv (Apple clang 21 on the host; the gcc 13 and clang 18 build is the container's, below). It includes `<duospool/duospool.h>`, `<stdint.h>`, `<stdio.h>`, `<stdlib.h>` and `<string.h>` and nothing else, shares nothing with tests/conformance or src/, and re-implements the DSV1 judge from
the layout in its own head comment (the same documented layout as tests/conformance/guestkinds.c, written out again, not copied). The profile pce-hucard-2btn:1 with mapper plain, byte order pce, header none and the seven default bindings are literals of its source; the ROM comes from the command line,
is read with a bounded read (1 MiB plus 513 bytes, a longer file is refused as rom_too_large) and its path is never printed; machine memory comes from aligned_alloc rounded up to the alignment and is freed before exit; every duospool call is checked and a refusal prints reason=NAME from duospool_refusal_name and exits 3.

The ABI comparison is the first library call: the library number, the header macro and the source-pinned literal must be equal, else the line carries reason=abi_mismatch and the exit code is 3.

```
outcome=pass fixture=ds_proto id=1 checks=8 pass=8 fail=0 stop=until evidence=E0-repeatability-only
outcome=pass fixture=psg_tone id=27 checks=10 pass=10 fail=0 stop=until evidence=E0-repeatability-only      (with --pcm, then:)
pcm structure=ok grid_mclk=192 evidence=E0-repeatability-only
machine_time=4000020 digest=ea4eb771...98604a8 evidence=E0-repeatability-only                               (with --evidence, ds_proto)
```

The expect files pin the first two lines and the pcm line only (verdict fields and structure, never a digest or a machine time). Exit codes are the outcomes.def ordinals (0 pass, 1 guest_failure, 2 timeout, 3 harness_failure), the same numbers duospool-run uses.

## The proof (scripts/consumer-proof run; CONSUMER_PROOF lines of the gate, E0)

```
CONSUMER_PROOF sources-absent ok
CONSUMER_PROOF deps-under-prefix ok
CONSUMER_PROOF pass-line ok
CONSUMER_PROOF repeat ok
CONSUMER_PROOF evidence-equal ok
CONSUMER_PROOF pcm-structure ok
CONSUMER_PROOF relocation ok
CONSUMER_PROOF cli ok
CONSUMER_PROOF leak ok
CONSUMER_PROOF_RESULT ok steps=9 evidence=E0-repeatability-only (...)
```

| Step | What it requires | Seen red (throwaway mutation, not committed) |
|------|------------------|-----------------------------------------------|
| sources-absent | the scratch source path of src.path and its build/release are absent (deletion by pkg-install, never chmod) | mutation-pkg-rmsrc (committed) |
| deps-under-prefix | every path of the -MD file, after lexical normalisation, is the consumer's own main.c, under the prefix (either spelling), or under /usr, /Library/Developer, /Applications/Xcode*, /System, DEVELOPER_DIR or SDKROOT; none is under the repository or the scratch source; checked for both builds | mutation-pkg-deps (committed) |
| pass-line | stdout of the consumer equals the non-comment lines of consumer/expect/ds_proto.txt byte for byte, exit 0 | the pass verdict forced to guest_failure: `pass-line FAIL` |
| repeat | a second separate process gives identical bytes, with and without --evidence | CPU time added to the evidence line: `repeat FAIL a second process with --evidence gave other output` |
| evidence-equal | the machine time and digest of --evidence equal the [machine] table of the identity.record that the in-tree duospool-run writes for the same ROM and profile in this run | one hex digit of the digest flipped: `evidence-equal FAIL` naming both values |
| pcm-structure | psg_tone with --pcm prints the lines of consumer/expect/psg_tone.txt (first frame 0, frame count within one of machine time / 192, nothing lost) | the first-index test altered: `pcm-structure FAIL` |
| relocation | the prefix is moved (the old path is gone), the consumer is rebuilt and run, the prefix is moved back, also on failure (trap) | a copy of the prefix whose pc file bakes an absolute prefix: `relocation FAIL ... duospool.h file not found`, the prefix was restored |
| cli | run-cli.sh over the installed bin/duospool-run prints `outcome=pass artifacts=7`, and the installed runner's machine time and digest equal the consumer's | covered by cli-suppressed-artifact below |
| leak | pkg-install check-leak (five patterns: repository root, its physical spelling, the install prefix, the scratch source path, HOME) over the archive, the pc file, the runner and both consumer binaries | leak-planted and leak-no-prefix-map below; mutation-pkg-leak |

Environment of the build and the runs: `env -i` with PATH, HOME set to a scratch directory, PKG_CONFIG_LIBDIR naming the prefix's pkgconfig directory only and, on Darwin, DEVELOPER_DIR from `xcode-select -p` and SDKROOT from `xcrun --show-sdk-path`. The working directory is a fresh directory that holds only the copy of consumer/ and the six ROMs.

**What the macOS env -i build required (dry run first).** On this host (Apple clang 21, /usr/bin/cc shim, Xcode.app selected) the build under `env -i PATH HOME PKG_CONFIG_LIBDIR` alone succeeded: the
shim found the developer directory and the SDK by itself, so none of DEVELOPER_DIR, SDKROOT or TMPDIR was needed. The proof still passes DEVELOPER_DIR and SDKROOT on Darwin (a host with another
selected toolchain may need them), and the dependency roots therefore include /Applications/Xcode*, /Library/Developer, the two variables and /usr (the -MD file lists
the Xcode toolchain and SDK headers). pkgconf 3.0.9 prints `-I<prefix>/lib/pkgconfig/../../include`, so the dependency header path carries dot-dot components that stay under the prefix, which is the 06-05 hand-off the lexical check applies.

**Linux.** The library directory is read from the installed layout (check-files prints it, and the proof builds with that directory's pkgconfig only): `lib` on macOS and on Ubuntu 24.04, as printed by
the 06-05 release-gcc part (the gate stages read it without printing it, and passed under both awks with the allow-list filled in from the layout). The env -i build, the dependency check against the
/usr system roots, the relocation rebuild, the root-user deletion of the scratch source (deletion, never chmod) and the controls all passed in the container with gcc 13.3 (gawk part) and clang 18.1.3
(mawk part); a separate compile of main.c with gcc 13.3 under the strict flags was clean at -O0 and -O2. pkgconf in the container is 1.8.1.

## The controls (scripts/consumer-proof negatives; stage consumer-negatives, 13 CONSUMER_NEG lines, each on a scratch copy of the prefix)

| Control | What is done | Observed (host) |
|---------|--------------|-----------------|
| header-removed | the installed header deleted | `exit=1` (the compile names duospool.h) |
| wrong-exact-version | pkgconf --exact-version=0.999.0 against the prefix, after the right version was accepted | `exit=1` |
| abi-mismatch | the DUOSPOOL_ABI_VERSION number in a copy of the installed header sed-edited, the consumer rebuilt against it | `exit=3 reason=abi_mismatch` |
| ds_proto_badsum | the broken ROM through the consumer, never outcome=pass | `exit=1 reason=checksum` (guest_failure) |
| ds_proto_nodone | the same | `exit=2 reason=not_done` (timeout) |
| ds_proto_predone | the same | `exit=1 reason=checksum` (guest_failure) |
| ds_proto_wrongid | the same | `exit=3 reason=id_or_count_differs` (harness_failure) |
| cli-suppressed-artifact | run-cli.sh --suppress pcm | `exit=6`, `outcome=missing_artifact` |
| leak-planted | the repository root appended to a copy of bin/duospool-run | check-leak `exit=1` |
| leak-no-prefix-map | the debug archive built without the prefix map swapped in | check-leak `exit=1`, a scratch-source-path count above 0 |
| allowlist-extra-file | a stray file in the prefix copy | check-files `exit=1`, `PKG_ALLOWLIST extra stray.txt` |
| reloc-baked-prefix | the pc prefix rewritten to an absolute path | check-reloc `exit=1`, `PKG_RELOC` |
| deps-outside-prefix | an added control: a dot-dot path under the prefix must be accepted, a path under the repository and a dot-dot path that leaves the prefix refused | `exit=1` |

The exact line the plan pins is in build/gate/consumer-neg.out: `CONSUMER_NEG abi-mismatch ok exit=3 reason=abi_mismatch`. The tenth item of D-261, a header edit without a re-pin, is the control
`header-edit-no-repin` of the stage public-api-negatives (plan 06-01), named here and not duplicated; the stage was re-run green. The stage turns a matrix of fewer than twelve lines, or one without
the abi-mismatch line, into a harness error (exit 2).

## The selftest mutations (each seen PASS; E0)

Each takes the unmutated scratch install from pkg_build_once, makes a fresh copy of scripts/, deletes the lines of one file whose trailing `# rule-NAME` tag matches, and requires the control to be met before and broken (exit 1, CONTROL BROKEN) after, through the copy's own consumer-proof.

| Selftest | Tag deleted | Control that flips |
|----------|-------------|--------------------|
| mutation-pkg-rmsrc | rule-rmsrc and rule-rmsrc-exit in pkg-install | the copy's own install exits 1 with PKG_SRC_PRESENT and leaves the source tree; the copy's proof on that prefix fails `sources-absent` |
| mutation-pkg-leak | rule-leak-count | leak-planted and leak-no-prefix-map |
| mutation-pkg-reloc | every rule-reloc line but the library-directory reader | reloc-baked-prefix |
| mutation-pkg-allowlist | rule-allowlist-extra, -missing and -nonfile | allowlist-extra-file |
| mutation-pkg-deps (added) | the three rule-deps lines of consumer-proof | deps-outside-prefix |

`sh scripts/check --selftest`: SELFTEST RESULT PASS, 220 PASS lines (215 before plus five), 179 s at host load about 20. Each selftest takes its unmutated prefix from pkg_build_once, so scripts/check has exactly one non-comment `$here/pkg-install` line (the helper) and the copies use `$cp_dir/pkg-install`.

## The headless extension (HEADLESS_XOPT, E0 repeatability across optimisation levels)

`run-check agree --installed-bin PATH` runs ds_proto and psg_tone through the installed -O2 runner (release preset, build id the word release) with the request of the matrix rows. For both, every
artifact file (identity.record and run.manifest excluded) is byte identical by host sha256 to the Debug gate build's, the manifest with the `[artifact_identity]` table removed is identical, and the
`time` and `digest` lines of the `[machine]` table of identity.record are equal (the plan asked only for the first two); both verifiers agree on the outcome. The counts line now ends `xopt=2`, and the
stage treats fewer than two HEADLESS_XOPT rows as a dead matrix.

```
HEADLESS_XOPT ds_proto ok (E0 repeatability across optimisation levels: ...)
HEADLESS_XOPT psg_tone ok (...)
HEADLESS_COUNTS agree=11 repeat=3 xcheck=5 timeprog=4 flag=11 neg=26 verifiers=41 xopt=2
```

## Deviations from Plan

### Auto-fixed Issues

None: no bug or blocking fault of an earlier plan was found, no package or tool was installed, and nothing outside the plan's file set was edited.

### Interpretations and additions (recorded, no stop)

- **A 13th control and a 5th selftest.** The plan lists ten controls (D-261 twelve) and four mutations. The dependency-path check is new code that could otherwise accept every path, so it has its own control (deps-outside-prefix) and its own mutation (mutation-pkg-deps); the stage's dead-matrix floor is twelve lines, not ten.
- **DUOSPOOL_PKG_ROOT.** pkg-install and consumer-proof read the repository root from this variable when it is set, so that a mutated copy of scripts/ (which has no repository above it) runs against the real tree. It is set only by the selftests, the same shape as CONFORMANCE_RUN_ROOT.
- **mutation-pkg-rmsrc needed a second tag.** The plan's wording, "the positive run fails its sources-absent assertion", cannot be seen if pkg-install's exit-time cleanup still removes the source
  tree, so that cleanup (previously three lines, now one line) carries `rule-rmsrc-exit` and is deleted with `rule-rmsrc`; the mutation then shows both the copy's own PKG_SRC_PRESENT and the proof's
  sources-absent failure.
- **check-leak --file.** To leak-scan the consumer binaries with the same patterns as the install (the plan's step), pkg-install check-leak accepts extra files with --file PATH (shown as extra:NAME); existing behaviour and the default flow are unchanged.
- **--only NAME and --gate-bin.** consumer-proof negatives takes --only NAME (the selftests run one control) and run takes --gate-bin PATH (the live in-tree runner of evidence-equal).
- **Stronger comparisons than asked.** HEADLESS_XOPT also compares the [machine] time and digest; the cli step also compares the installed runner's machine state with the consumer's.
- **The task split inside two files.** scripts/check and scripts/consumer-proof carry both tasks' code, so the Task 1 commit was made from a trimmed copy (run only, no negatives, no package selftests) that was gated and verified on its own, then the full files were restored for Task 2.
- **Fixture parameters are typed in scripts/consumer-proof** (ds-proto.pce id 1, 8 checks, bound 4,000,000; psg-tone.pce id 27, 10 checks, bound 12,000,000): the consumer shares nothing with tests/conformance, so the proof states the request an outside user would write; the headless matrix reads the same values from the cases.

## Gates (final code tree 1b1d647; one at a time)

| Gate | Result |
|------|--------|
| Task 1 narrow verify as written (consumer-proof stage and its five lines, headless stage and HEADLESS_XOPT, the E0 label in the expect file, no claim word in consumer/) | PASS |
| full `sh scripts/check --timing`, Task 1 tree (1d1f002 content) | CHECK RESULT PASS, 62 stages, stage sum 558 s at load 10 to 15 |
| Task 2 narrow verify as written (consumer-negatives with at least ten lines, the four mutations, the abi-mismatch line, public-api-negatives) and mutation-pkg-deps | PASS |
| full `sh scripts/check --timing`, final code tree | CHECK RESULT PASS, 63 stages, stage sum 670 s at load 19 to 21 (sanitizers 313, conformance 104, determinism 91, headless 20, consumer-proof 4, consumer-negatives 3) |
| `sh scripts/check --selftest`, final code tree | SELFTEST RESULT PASS, 220 PASS lines, no FAIL, 179 s |
| `sh scripts/audit-history --range a5781355b886cdd7622f5b22ac5841a10b7e55d2..HEAD` | audit-history: clean (2 commits, 11 blobs) |
| `LINUX_REPRO_PARTS="gawk mawk" sh scripts/linux-repro` | LINUX_REPRO RESULT PASS, 3646 s: gawk PASS (Ubuntu 24.04, gcc 13.3 with the strict flags, gawk 5.2.1; gate exit 0, 63 stages PASS, 1275 s; selftest exit 0, 220 PASS lines, the five mutation-pkg lines among them); mawk PASS (clang 18.1.3, mawk 1.3.4; gate exit 0, 63 stages PASS, 1209 s; selftest exit 0, 220 PASS lines) |
| neutrality: `git diff --name-only a578135..HEAD -- src/core src/text ledger tests/conformance/golden include api` | empty |
| dash and shellcheck (warning level) over scripts/consumer-proof, consumer/*.sh, scripts/run-check, scripts/pkg-install | the proof and the negatives gave the same lines under dash; no finding on the new files (one note on a line of scripts/check that predates the plan, SC2100 on `tok=rc-broken-`) |

The Linux runs are local one-offs under emulation (linux/amd64 on this machine), not a CI claim.

## Stage cost (for the 06-10 projection; host load is high, so the numbers are noisy)

| Stage or item | Seconds | Load and note |
|---------------|---------|---------------|
| consumer-proof, in the gate | 4 | load 19 to 21; the scratch install is already made by headless, which runs first, so the stage pays the gate-preset ds_headless build (incremental), three consumer builds and the runs |
| consumer-negatives, in the gate | 3 | same: three consumer builds, the ROM runs and the prefix copies |
| headless, in the gate | 20 (17 in the Task 1 gate) | now also pays pkg_build_once (a copy of about 2,580 files, a 2 to 4 second release build of two targets, the install and the three checks, about 4 s) |
| consumer-proof alone | 9 | `--stage consumer-proof`, fixtures, build and the 4 s install included, load 10 |
| consumer-negatives alone | 8 | `--stage consumer-negatives`, the install included |
| the five package selftests, each alone | 4 to 7 | each pays the install; in the full selftest they share it |
| the whole gate | 670 | 63 stages, load 19 to 21 (558 s at load 10 to 15 for the Task 1 tree, 62 stages) |
| the same stages in the Linux container | headless 74 and 77, consumer-proof 8 and 10, consumer-negatives 9 and 11 | gawk and mawk parts, linux/amd64 under emulation: not comparable with the host figures |

The three new or extended parts add about 27 s to the gate on a loaded host (headless +3, consumer-proof 4, consumer-negatives 3, plus the single 4 s install), well inside the 540 s plan of D-275 once the sanitizers figure is re-measured on a quiet host; 06-10 does the projection.

## Requirements

PKG-01 is completed by this plan: an independent consumer is built in a separate directory and process against the installed artifact, with the source and build trees deleted (asserted absent), under
env -i with the prefix as the only package source, and it reproduces the fixture verdict through the public boundary at E0 repeatability; thirteen controls and five mutations show it able to fail; no
API or ABI is declared frozen (the header and its pin are unchanged). After all plan-end gates passed, `requirements.mark-complete PKG-01` ticked exactly the checkbox and the traceability row; RUN-01
was already ticked by 06-04, and CI-02, PERF-01 and INTG-01 stay unticked.

`git diff .planning/REQUIREMENTS.md` after the tick, the whole diff (two lines, only PKG-01):

```
-- [ ] **PKG-01**: An independent consumer builds against the installed core artifact, with source and build trees unavailable, and reproduces a fixture verdict through the public boundary.
+- [x] **PKG-01**: An independent consumer builds against the installed core artifact, with source and build trees unavailable, and reproduces a fixture verdict through the public boundary.
-| PKG-01 | Phase 6 | Pending |
+| PKG-01 | Phase 6 | Complete |
```

.planning/state.json stayed untracked and byte-identical to its saved copy (sha256 418f05b2e2fe) after every tooling call.

## Known Stubs

None. Nothing in the consumer, the proof or the controls prints placeholder data; the fixture bounds are typed values with a stated reason. The broken-windows ledger (.planning/WINDOWS.md) is unchanged.

## Owner items

None for this plan. Hand-offs for the later plans: 06-07 can build its loader harness on the same public boundary the consumer proved (the header is unchanged); 06-10 records the stage seconds above,
counts `$here/pkg-install` (one line) and `pkg_build_once` (the definition, the headless call and the two consumer stage calls, plus the selftests), and carries the objdump hand-off of 06-05. The
first CI run still decides the unverified pkgconf install line of gate.yml. Nothing was published, nothing was pushed, and nothing was installed outside scratch directories.

## Threat Flags

None beyond the plan's threat model. T-06-19 (an untrusted ROM into the consumer) is covered by the bounded read, every call checked and named, exit 3 instead of an abort, and the four broken-ROM
controls; T-06-20 (a false independence claim) by env -i, the deletion and absence assertion, the -MD dependency check, the relocation rebuild, the leak scan of every artifact and the selftests that
show each of those able to fail; T-06-21 (a pass line without the library) by the broken ROMs never passing, the digest and machine time equal to the live in-tree runner and the PCM structure read
from the sink; T-06-22 (an ABI mismatch going unnoticed) by the three-way comparison, the abi-mismatch control and the exact-version control.

## Self-Check: PASSED

Files found: consumer/main.c, consumer/build-cc.sh, consumer/run-cli.sh, consumer/expect/ds_proto.txt, consumer/expect/psg_tone.txt, scripts/consumer-proof and this SUMMARY. Commits found as ancestors
of HEAD: 1d1f002, 1b1d647. build/gate/consumer-neg.out holds 13 CONSUMER_NEG lines and the closing result line; include/duospool/duospool.h and api/duospool.api are not in the diff of the plan.
