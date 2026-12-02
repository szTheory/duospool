---
phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
plan: 05
subsystem: package
tags: [pkg, release-preset, install, pkg-config, relocatable, allow-list, relocation, leak-scan, pkgconf, release-gcc, adr-0009, decision-12, d-236, d-238, d-246, d-258, d-260, t-06-15, t-06-16, t-06-17, t-06-18]
status: complete

requires:
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    provides: plan 06-01 (the provisional header, the nine-function archive target duospool and its pin) and plan 06-04 (the headless runner duospool-run and its verify path)
provides:
  - the release preset of CMakePresets.json, the only package and benchmark build preset (D-258)
  - GNUInstallDirs install rules for exactly the archive, the header, bin/duospool-run, the pkg-config file and the three LICENSE files
  - packaging/duospool.pc.in, the hand-written relocatable pkg-config file (version 0.N.0 read from the header macro)
  - consumer/INSTALLED_FILES, the installed-file allow-list with a LIBDIR placeholder
  - scripts/pkg-install, the scratch install with the deletion of the sources and the check-files, check-reloc and check-leak steps
  - pkgconf or pkg-config as a named prerequisite in scripts/preflight, README.md, scripts/linux-repro and both install steps of gate.yml
  - the release-gcc Linux part (the first gcc -O2 -Werror build of the repository, plus the install checks on Linux)
  - the licence rule for include/, api/, consumer/ and packaging/ with negatives, and provenance controls for the new directories
  - docs/decisions/0009-host-package-format.md, decision 12 owner-recorded
affects: [06-06, 06-07, 06-08, 06-09, 06-10]

requirements-advanced: [PKG-01]
requirements-completed: []

actuals:
  tokens: 36036
  tasks: 2
  commits: 4
plan_head_before: d94b40a54f1a96598c48f3772483b20997974c3c
plan_head_after: b1b8834796e53a18a6f2f5df121e375816c4fb9a

tech-stack:
  added: []
  patterns:
    - "An installed prefix is judged by a committed allow-list read after the library directory is taken from where the archive actually sits, never assumed to be lib"
    - "Relocation is tested by moving the prefix to a sibling name and asking a pkg-config tool that sees only that prefix's pkgconfig directory: the flags must follow the move, reach the header and the archive, and the exact-version check must pass for the header's version and fail for another"
    - "A path leak is counted, not assumed: grep -c -a -F of the repository root, its physical spelling, the scratch source path, the install prefix and HOME over the three installed artifacts, with a deliberately leaky debug archive kept as the control"
    - "Every rule of pkg-install is one physical line with a rule-NAME tag, so a selftest can delete one and show the control turn red"

key-files:
  created:
    - scripts/pkg-install
    - packaging/duospool.pc.in
    - consumer/INSTALLED_FILES
    - docs/decisions/0009-host-package-format.md
    - tests/licence/ok-consumer, tests/licence/include-no-spdx, api-no-spdx, consumer-no-spdx, packaging-no-spdx
    - tests/provenance/unresolved-marker-consumer, tests/provenance/unresolved-marker-packaging
  modified:
    - CMakePresets.json, CMakeLists.txt, scripts/preflight, scripts/linux-repro, scripts/licence-check, scripts/check
    - README.md, .github/workflows/gate.yml, tests/workflow/ok-gate/.github/workflows/gate.yml, docs/decisions/README.md, tests/provenance/SELF-FIXTURES
    - tests/conformance/audiokinds.c, chunkkinds.c, digkinds.c, vdckinds.c (behaviour-neutral warning fixes, see the deviations)

key-decisions:
  - "06-05: the release preset sets the build type empty and carries -O2 -fwrapv and a prefix map in DS_EXTRA_FLAGS, so there is no NDEBUG and no CMake-chosen optimisation level; the build id is the constant word release"
  - "06-05: the pkg-config prefix is ${pcfiledir} plus the relative path computed from the install library directory, so pkgconf prints flags such as prefix/lib/pkgconfig/../../include: they are correct and follow a move, but they are not normalised"
  - "06-05: pkgconf is placed before ca65 and ld65 in the default preflight list so that the existing mutation-preflight-ca65 selftest keeps matching its sed"
  - "06-05: the leak scan also counts the install prefix path itself, a fifth pattern beyond the four the plan names"

duration: about 1.5 hours of work spread over a night and a morning (gate and container waits, one network interruption between the plan-end selftest and the next steps)
completed: 2026-11-15
---

# Phase 6 Plan 05: The release preset, the install rules, the relocatable pc file and the scratch install checks Summary

**A release preset (-O2, -fwrapv, the gate warning set, a prefix map, no shim, no sanitizer) installs exactly seven files into a scratch prefix; a hand-written relocatable duospool.pc follows a moved prefix and carries the
header's version; scripts/pkg-install proves the allow-list, the relocation and the absence of build paths with the scratch sources deleted, and shows each check able to fail. pkgconf is a named prerequisite everywhere it is
needed, the release build is warning-free under gcc 13 at -O2 on Linux, and decision 12 is owner-recorded as ADR 0009. Nothing is published. Every green here is E0 packaging hygiene: it shows what is installed and where, not that
the emulator is right.**

## Performance

- 2 tasks and 2 fix commits (4 commits in d94b40a..b1b8834, 64 files, 1760 insertions, 44 deletions; 40 of the files are licence and provenance mini-root files). `src/core`, `src/text`, `ledger` and `tests/conformance/golden` are untouched (D-277): no DS_BEHAVIOUR_EPOCH, DS_SERIAL_VERSION, ds_text format or golden change.
- The stop rule did not fire: an install into a scratch prefix passes the allow-list, the relocation test and the leak scan, and neither Task 1 nor Task 2 needed the named split (06-11). No sign of context pressure or repetition appeared.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | 7d485e9 | release preset, install rules, packaging/duospool.pc.in, consumer/INSTALLED_FILES, scripts/pkg-install with check-files, check-reloc and check-leak |
| 2 | 846f037 | pkgconf in preflight, README, linux-repro and both gate.yml install steps (ok-gate re-copied), the release-gcc part, licence-check for the four new directories with negatives, provenance controls, ADR 0009 and its index row |
| fix | 7358438 | the 14 gcc -O2 warning sites of the release build, all in tests/conformance (Rule 3, see Deviations) |
| fix | b1b8834 | the three selftest scratch trees copy packaging/ (Rule 3, see Deviations) |

## The release preset (flags as configured)

| Variable | Value |
|----------|-------|
| inherits | gate-base: DS_WARNING_FLAGS = -std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror |
| binaryDir | ${sourceDir}/build/release |
| CMAKE_BUILD_TYPE | empty (the gate-base value Debug is overridden: no -g, no CMake optimisation level, no NDEBUG) |
| DS_EXTRA_FLAGS | -O2 -fwrapv -ffile-prefix-map=${sourceDir}=. |
| DS_ALLOC_SHIM, DS_SANITIZE | OFF, OFF |
| DS_BUILD_ID | release |

There is a build preset of the same name and no package or bench preset (D-258). Under Apple clang 21 the full default build (86 steps, every default target) gives no warning; under gcc 13.3 it first stopped on warnings that the Debug builds never showed (Deviation 1).

## The installed file list (exactly these seven; libdir observed: lib on macOS and on Ubuntu 24.04)

| Path under the prefix | From |
|-----------------------|------|
| bin/duospool-run | target ds_headless (OUTPUT_NAME duospool-run) |
| include/duospool/duospool.h | the header, by explicit path (no glob) |
| lib/libduospool.a | target duospool, the static archive |
| lib/pkgconfig/duospool.pc | packaging/duospool.pc.in configured in the build tree |
| share/doc/duospool/LICENSE-0BSD, LICENSE-APACHE, LICENSE-MIT | the three existing LICENSE files |

Nothing else: no fixture or ROM, no ds_runner, ds_canary or toy, no internal header, no shared library, no CMake package config, no tarball. The directories come from GNUInstallDirs, and a CMAKE_INSTALL_LIBDIR or INCLUDEDIR that
is absolute is a configure error (the pc file is relocatable). The package version is 0.N.0 with N read from `#define DUOSPOOL_ABI_VERSION Nu` by file(STRINGS) and a regex; more or fewer than one such line is a configure error.
The version is 0.1.0 today.

pkgconf output on a scratch prefix (both pkgconf 3.0.9 on macOS and 1.8.1 on Ubuntu accept the file): `-I<prefix>/lib/pkgconfig/../../include -L<prefix>/lib/pkgconfig/../../lib -lduospool`. The paths are not normalised, so the consumer plan's dependency-path check (-MD) must accept dot-dot components that stay under the prefix as text.

## scripts/pkg-install and its three checks (scratch install, E0 packaging hygiene)

The default flow copies `git ls-files -co --exclude-standard` into DIR/src (2533 files, tracked files deleted from the work tree skipped), runs cmake --preset release and cmake --build --preset release for duospool and ds_headless
there, installs with --prefix DIR/prefix, deletes DIR/src with rm -rf (guarded to a directory strictly inside the scratch, never chmod) and asserts it absent, then runs the checks. Result on the final tree, macOS (about 2 s warm,
load 9; also under dash and without --out, where the mktemp scratch is removed):

```
PKG_STEP source-copy files=2533
PKG_STEP build ok preset=release
PKG_STEP install ok
PKG_STEP sources-deleted
PKG_CHECK files ok libdir=lib files=7
PKG_CHECK reloc ok version=0.1.0
PKG_CHECK leak ok files=3 patterns=15
PKG_INSTALL ok libdir=lib
```

The same flow in the Ubuntu 24.04 container (gcc 13.3, pkgconf 1.8.1, HOME=/root is shorter than six characters so 12 patterns): `PKG_CHECK files ok libdir=lib files=7`, `PKG_CHECK reloc ok version=0.1.0`, `PKG_CHECK leak ok files=3 patterns=12`, `PKG_INSTALL ok libdir=lib`.

| Check | What it requires | Control seen red (throwaway, not committed unless stated) |
|-------|------------------|------------------------------------------------------------|
| check-files | find PREFIX -type f equals consumer/INSTALLED_FILES after LIBDIR is replaced by the directory of the one libduospool.a found; no entry that is not a file | an extra stray.txt: `PKG_ALLOWLIST extra stray.txt`, exit 1 (the plan's verify); a missing header, a missing archive and a symlink each give PKG_ALLOWLIST |
| check-reloc | the prefix moved to a sibling name, only its pkgconfig directory searched: flags follow the move, reach the header and the archive; --exact-version passes for 0.N.0 and fails for another; no absolute path in the pc | prefix=/opt/duospool in the pc: five PKG_RELOC lines, exit 1; Version 0.7.0 or a removed header: PKG_RELOC; the prefix is back each time |
| check-leak | grep -c -a -F counts 0 for the repository root, its pwd -P spelling, the scratch source path, the install prefix and HOME over libduospool.a, the pc and bin/duospool-run | the repository path appended to the runner: `PKG_LEAK bin/duospool-run holds 1 line(s) with the repository-root` (the plan's verify) |
| deletion | the source and build trees are absent after the rm -rf | a copy of the script without the line tagged rule-rmsrc: `PKG_SRC_PRESENT`, exit 1; a copy without rule-allowlist-extra accepts the stray file |
| leaky control | --leaky-archive keeps DIR/leaky/libduospool.a built with debug info and no prefix map | swapped into a copy of the prefix and scanned with --src: 42 lines hold the scratch source path, `PKG_LEAK`, exit 1; the release archive holds 0 (for 06-06) |

Exit codes: 0 clean, 1 a violation (a red build included), 2 a harness error (a missing tool, an --out that exists, a usage error): `--out` on an existing directory gives exit 2. T-06-15: --prefix is always DIR/prefix of the
script's own scratch directory, every rm -rf goes through a function that refuses an empty base, a path outside the base, a dot-dot or a link, and the mktemp scratch is removed only when its marker file exists.

## pkgconf, the gate.yml edit and the container

- scripts/preflight: `pkgconf|pkg-config` is in the default tools list (before ca65 and ld65); README.md names pkgconf with `brew install pkgconf` locally and `apt-get install pkgconf` in CI and the container, and docs-check keeps them in step (DOCS_TOOL_MISSING stays green).
- scripts/linux-repro installs pkgconf beside pkg-config.
- .github/workflows/gate.yml: both install steps now read `sudo apt-get install -y -qq cc65 pkgconf` and are named "Install cc65 and pkgconf"; cc65 stays named on the line (WF_NO_CC65_STEP holds), no other step or case changed,
  and tests/workflow/ok-gate is a byte copy (cmp). **This is a local file edit proved by workflow-check only; it is unverified until the first CI run** (there is no apt fallback because the install is the guard; whether pkgconf is
  already on the hosted image is a first-run review item, now also written into the workflow's own header comment).

## Decision 12 (ADR 0009)

docs/decisions/0009-host-package-format.md is owner-recorded with the verbatim answer "Accept the default" to the decision 12 question, dated 2026-11-14, referencing 06-DISCUSSION-LOG.md and CONTEXT D-236. It records the static
libduospool.a, the one header, the hand-written duospool.pc and bin/duospool-run, Linux and macOS with gcc and clang, no shared library, no Windows, no wasm, no CMake package config (offered and not chosen), the pkgconf
prerequisite, nothing published (no registry, no tarball, no CPack), record 0003 unchanged and publication outside the record. reopen-if: a consumer needs a shared library or an FFI, a Windows or wasm target is wanted, or a
registry or release decision is made (decision 18). It is indexed in docs/decisions/README.md (decision-records and decision-negatives green).

## Licence and provenance for the new directories

scripts/licence-check requires the MIT OR Apache-2.0 line and the holder line in the first five lines of every regular file under include/, api/, consumer/ and packaging/ (a root without the directory is unaffected; no new grant,
no new identifier). Mini-roots: ok-consumer (clean) and the negatives include-no-spdx, consumer-no-spdx, plus api-no-spdx and packaging-no-spdx (each EXPECT SPDX_HEADER_MISSING). A throwaway copy of licence-check without the
rule-new-dirs line turned all four negatives red. provenance-check already scanned every directory; the controls unresolved-marker-consumer and unresolved-marker-packaging (a `.pc.in` file) show PROV_UNRESOLVED_MARKER fires there,
and a throwaway copy that pruned those two directories turned both red. The two fixtures are listed in tests/provenance/SELF-FIXTURES so the real-root scan skips exactly them. The new mini-roots carry byte copies of the three
LICENSE files like every earlier mini-root (the 0BSD sentence is one 485-character line by licence text).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The first gcc -O2 -Werror build stopped on warnings in test code**
- **Found during:** Task 2, the release-gcc part run in the container (gcc 13.3 with glibc fortify)
- **Issue:** the release preset builds every default target at -O2 with the gate warning set and -Werror. gcc 13 reported -Wformat-truncation (13 sites) and -Wmaybe-uninitialized (1 site) in four test-runner files that the Debug
  builds never flagged. A scan of all 58 release sources with `-Wno-error` found 14 sites and none in src/core, src/api, src/text or src/runner, so no src/core edit was needed.
- **Fix:** digkinds.c: %s of the 4-character frame tag became %.4s (2 sites); vdckinds.c: %s of the 48-byte rom and 8-byte kind became %.47s and %.7s (9 sites); chunkkinds.c: two failure-message buffers grew from 200 to 384 and
  320 bytes; audiokinds.c: the ev_value array is zero-initialised (an empty value list could otherwise be perturbed unset). Only failure-message text and one dead read change; the conformance, determinism and golden stages are
  unchanged and green. After the fix a gcc -O2 scan of all 58 sources gives no warning and the container part passes.
- **Files modified:** tests/conformance/audiokinds.c, chunkkinds.c, digkinds.c, vdckinds.c (outside files_modified)
- **Commit:** 7358438 (the message was amended once, before anything else was built on it, to say 14 sites)

**2. [Rule 3 - Blocking] Three selftest mutations could not build their unmutated scratch tree**
- **Found during:** the plan-end `sh scripts/check --selftest` (three FAIL lines: mutation-drop-precedence, mutation-pad-order-assert, mutation-restore-skip-field, all "the unmutated scratch tree does not build")
- **Issue:** the install rules read packaging/duospool.pc.in at configure time, and those three mutations build a scratch copy of CMakeLists.txt, src, include and tests/conformance that lacked packaging/ (the same shape as the include/ fix of plan 06-01).
- **Fix:** each of the three scratch trees also copies packaging/. No mutation, control or check was changed or weakened. The full selftest was re-run on the final tree: SELFTEST RESULT PASS, 215 PASS lines, no FAIL.
- **Files modified:** scripts/check (outside files_modified)
- **Commit:** b1b8834

### Interpretations and additions (recorded, no stop)

- The release-gcc part does more than the plan's "build every default target": it also runs the stage preflight and sh scripts/pkg-install in the container. The plan said the container's pkgconf install and in-container preflight
  would be first exercised by the gawk part of 06-06; they are exercised here already (pkgconf 1.8.1, the preflight stage green, the install, allow-list, relocation and leak checks green on Linux). 06-06's gawk part still adds the
  awk dimension. Later plans that list release-gcc carry the extra install run.
- Two more licence negatives (api-no-spdx, packaging-no-spdx) and two provenance controls than the plan names, so that dropping one of the four directories from the loop turns a control red; the SELF-FIXTURES entries are needed to keep the real-root provenance scan green.
- The leak scan counts the install prefix path as a fifth pattern (a baked prefix would show there); PKG_ALLOWLIST also covers an entry that is not a regular file (a symlink); the pc check also requires that the include and library flags reach the header and the archive.
- Steps print PKG_STEP lines and the violation codes are PKG_ALLOWLIST, PKG_RELOC, PKG_LEAK, PKG_SRC_PRESENT and PKG_BUILD; success lines are PKG_CHECK files|reloc|leak ok and PKG_INSTALL ok libdir=NAME.
- objdump (binutils) stays a Linux prerequisite of the public-api stage that preflight and README do not name (the 06-01 hand-off said 06-05 could add it): it is not on macOS by default and the plan does not list it, so it is left for 06-10's README pass.
- Three selftest scratch builds print `cp: tests/conformance/*.def: No such file or directory`; this predates the plan (outcomes.def moved to src/runner in 06-03), the copy of the other files continues and the mutations pass. It is noise for a later plan, not changed here.
- The session was interrupted by a network error after the plan-end selftest had shown the three red lines; on resume the plan-end sequence was redone from the fix onward (gate, selftest, audit-history, container) so every gate below ran on the final tree.

## Gates (final tree b1b8834 for the scripts and code; one at a time)

| Gate | Result |
|------|--------|
| Task 1 narrow verify as written (pkg-install, the extra-file and planted-path negatives, check-reloc, `--stage build`) | PASS |
| full `sh scripts/check --timing` before the Task 1 commit (it edits CMakeLists.txt and CMakePresets.json) | CHECK RESULT PASS, 61 stages, stage sum 463 s at load 9 to 12 |
| Task 2 narrow verify as written (preflight, docs-claims, workflow, workflow-negatives, licences, licence-negatives, provenance, provenance-negatives, decision-records, decision-negatives, the greps and the cmp) | PASS |
| full gate on the tree with the Deviation 1 fixes | CHECK RESULT PASS, 61 stages, stage sum 461 s |
| full `sh scripts/check --timing`, plan end, the scripts/check edit of b1b8834 in the tree | CHECK RESULT PASS, 61 stages, stage sum 532 s at load 14 to 15 (conformance 91, sanitizers 235, determinism 84, headless 20; the 70 s over the earlier runs is host load, no stage was added) |
| `sh scripts/check --selftest`, final tree | SELFTEST RESULT PASS, 215 PASS lines, no FAIL (an earlier run before b1b8834 had three FAIL lines, Deviation 2) |
| `sh scripts/audit-history --range d94b40a54f1a96598c48f3772483b20997974c3c..HEAD` | audit-history: clean (4 commits, 29 blobs) |
| `LINUX_REPRO_PARTS="gate-gcc release-gcc" sh scripts/linux-repro` | LINUX_REPRO RESULT PASS, 90 s: gate-gcc PASS (gcc 13.3, strict flags); release-gcc PASS (every default target at -O2 -Werror, the preflight stage, pkg-install with libdir=lib, version 0.1.0, 12 leak patterns). Before the fix release-gcc failed on the warnings (Deviation 1) |
| neutrality: `git diff --name-only d94b40a..HEAD -- src/core src/text ledger tests/conformance/golden` | empty |

The Linux runs are local one-offs under emulation (linux/amd64 on this machine), not a CI claim. The gawk part and the second-awk run of the new directories are plan 06-06's.

## Stage cost (for the 06-10 projection; host load is high, so the numbers are noisy)

No gate stage was added: the stage count stays 61 and the existing stages changed only by their new controls.

| Item | Seconds | Load and note |
|------|---------|---------------|
| sh scripts/pkg-install --out DIR (not yet in the gate) | about 2 (1.9 measured) | macOS, load 9, warm; copy 2533 files, a 2 to 4 second release build of two targets, install, three checks; the consumer-proof stage of 06-06 will share it |
| preflight, docs-claims, workflow, workflow-negatives | 0, 0, 0, 2 | plan-end gate, load 14 |
| licences, licence-negatives, provenance, provenance-negatives | 2, 1, 1, 1 | the new mini-roots add about 1 s in all |
| decision-records, decision-negatives | 0, 1 | |
| the whole plan-end gate | 532 | conformance 91, sanitizers 235, determinism 84, headless 20 |
| LINUX_REPRO gate-gcc and release-gcc | 90 | emulated amd64, package archive warm |

## Requirements

PKG-01 is advanced by this plan and not completed (06-06 completes it with the independent consumer): requirements-completed is empty, `requirements.mark-complete` was not called, and `git diff .planning/REQUIREMENTS.md` after the
plan-complete tooling is empty (RUN-01 stays ticked from 06-04). `.planning/state.json` stayed untracked and byte-identical to its saved copy (sha256 418f05b2e2fe) after every tooling call.

## Known Stubs

None. Nothing in the package files, the checks or the decision record prints placeholder data. The broken-windows ledger (.planning/WINDOWS.md) is unchanged.

## Owner items

None for this plan. Hand-offs for later plans: 06-06 reuses the separately callable steps check-files, check-reloc and check-leak, the libdir logic and the OUT/leaky/libduospool.a control archive (and adds OUT/src.path), must
accept the un-normalised dot-dot flags of pkgconf, and carries the gawk part as the first awk evidence of the new directories; 06-10 records the stage figures above and the objdump hand-off. The first CI run decides the unverified
pkgconf install line of gate.yml. Nothing was published and nothing was installed outside scratch directories.

## Threat Flags

None beyond the plan's threat model. T-06-15 (installs and deletions outside a scratch prefix) is covered by the scratch-only prefix, the guarded removal function and the marker file; T-06-16 (paths in the artifacts) by the prefix
map, the five-pattern leak scan and the leaky-archive control; T-06-17 (the apt install of pkgconf) by the same archive channel as cc65 on one install line, unverified until the first CI run; T-06-18 (a baked prefix, a wrong
version, an extra file) by the relocation test with exact-version pass and fail, the allow-list with its negatives and the version read from the header macro.

## Self-Check: PASSED

Files found: scripts/pkg-install, packaging/duospool.pc.in, consumer/INSTALLED_FILES, docs/decisions/0009-host-package-format.md, the release preset in CMakePresets.json, the licence and provenance mini-roots, and this SUMMARY. Commits found as ancestors of HEAD: 7d485e9, 846f037, 7358438, b1b8834.
