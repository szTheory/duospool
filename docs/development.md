<!-- SPDX-License-Identifier: Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->

# Development

This page explains how to check a change before you send it: the local gate, its tools and what CI runs.

## The local gate

```
sh scripts/check
```

This is the one documented local command. It runs every gate stage and ends with `CHECK RESULT PASS` or
`CHECK RESULT FAIL`; run it before every commit that changes anything outside the documentation allowlist (below).

CI runs the same command: sh scripts/check.

## Output and flags

The gate prints one line per stage (`CHECK <stage> PASS|FAIL|ERROR`) and writes the same verdicts to `build/gate/results.tsv`.

Flags (usage: `sh scripts/check [--selftest [NAME] | --stage NAME | --docs-only [--base REV]] [--timing]`):

- `--selftest [NAME]` mutates a temporary copy of `scripts/` and proves that a removed rule turns the gate red; with `NAME`
  it runs only the mutation printed as `SELFTEST NAME`.
- `--stage NAME` runs only the stage `NAME` and exits with that stage's verdict.
- `--timing` prints the seconds each stage took, and a warning for a stage over 20 s. Time is a record, never a failure.
- `--docs-only [--base REV]` is the documentation fast path. It first runs `scripts/change-class` (the working tree against `HEAD`, or `REV..HEAD`
  with `--base`) and refuses with `CHECK RESULT FAIL (docs-only fast path refused)` unless every changed path is on the documentation allowlist
  (`README.md`, `AGENTS.md`, `PLANNING.md`, `PROVENANCE.md` and `docs/**/*.md`; a deletion, a rename, any other path, an empty diff or a classifier
  failure is a full run). It then runs only the static stages a documentation edit can change, lists the stages it skipped, and ends with
  `CHECK RESULT PASS (docs-only fast path)`, never the bare line of the full gate. Its verdicts go to `build/gate/results-docs-only.tsv`.
  CI runs the same classifier first and takes this path only for such a change. A documentation-only commit runs this; every other commit runs the full gate.

Exit codes: 0 every stage passed, 1 a stage failed or a control was broken, 2 a harness error (an unknown stage or
mutation name, a dead checker, a missing tool).

## Tools

You need a POSIX `sh`, cmake, ninja, a C11 compiler reachable as `cc` (clang or gcc), `nm`, perl, iconv, awk,
git, a sha256 tool (`sha256sum` or `shasum`), `pkgconf` or `pkg-config` (`brew install pkgconf` locally, `apt-get install pkgconf` in CI and in the Linux container;
it reads the `duospool.pc` file of the installed package), `python3` 3.11 or later (the reference-diff controls read
TOML with `tomllib`), and the cc65 assembler tools `ca65` and `ld65` (`brew install cc65` locally,
`apt-get install cc65` in CI; they build the authored fixtures, which are never committed as binaries). The stage `preflight` reports a missing one by name, `pkgconf` or `pkg-config` included. The `sanitizers` stage
also links the compiler's AddressSanitizer and UndefinedBehaviorSanitizer runtimes: gcc ships them with its libraries, while
Ubuntu's clang needs the separate package `libclang-rt-18-dev` (a link error naming `libclang_rt.asan` means it is missing).

## CI and releases

Pull requests and pushes to `main` run Linux jobs only. macOS and Windows run in `.github/workflows/platforms.yml`, weekly (the work is skipped when
`main` has no commit from the last eight days) and by manual dispatch, and are not required checks. The macOS job runs the full gate and the deprecated
player's production build. The Windows job (MinGW gcc, `scripts/platform-windows`) does not run the full gate and does not build the headless runner;
`tests/platform/windows.tsv` names what it runs and leaves out. Both compare the frame and audio digests of three fixtures with
`tests/platform/digests.tsv`, which is repeatability only (E0).

`scripts/release-preview` publishes only a commit that is on `origin/main` and for which the newest platform run passed both jobs. For a commit without
one, run `gh workflow run platforms.yml --ref` with a branch or tag at that commit. `--build-only` needs no platform run. A release made by hand with
`gh` does not pass through this check.

See [Preview releases](releases.md) for how a download is built.

## Fixture licences

Fixture manifests under `fixtures/manifest/` declare 0BSD per entry; no ROM-like binary is committed, and each
later fixture directory declares 0BSD in its own directory.

## Where things are

- `docs/decisions/` holds the decision records and their index.
- `include/duospool/` holds the provisional public header and `api/` its reviewed function list and pin; `src/api/` is the wrapper over the private core and `src/runner/` the headless runner.
- `consumer/` and `packaging/` hold the independent installed-package consumer and the pkg-config template; `tests/api/`, `tests/fuzz/` and `tests/bench/` hold the wrapper tests, the fuzz targets with their seeds and the benchmark.
- `hosts/` holds the two host adapters, libretro and LibFuturo, each with its own gate-enforced README; `docs/integration/v1.5-integration-report.md` and `docs/integration/v1.6-integration-report.md` record the v1.5 and v1.6 integration evidence.
- `docs/integration/` holds the mismatch record of the outside C interface and the v1.5 and v1.6 integration reports; `docs/ci-timings.md` records the gate timings.
- `ledger/` holds the claim ledger and its schema.
- `PROVENANCE.md` is the register of any code copied from another project.
