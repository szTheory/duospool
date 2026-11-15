---
status: owner-recorded
owner-statement: Owner answered "Accept the default" to the decision 12 question (host and platform targets and package format) in the /gsd-discuss-phase 6 session, 2026-11-14 (CONTEXT.md D-236; the question and the answer are in 06-DISCUSSION-LOG.md)
owner-date: 2026-11-14
research-ref: decision 12
reopen-if: a consumer needs a shared library or an FFI binding, a Windows or wasm target is wanted, or a registry or release decision is made (decision 18)
---

# 0009: Host and platform targets and package format

## Context and gate

Phase 6 puts the core in front of a consumer that lives outside the source tree. That needs a decision on what is installed, for which hosts and compilers, and in what form,
before the install rules, the pkg-config file and the independent consumer are written.

Record 0003 fixes the posture: no freeze, 0.x, a hand-written header, an exact ABI version check and nothing published before a release decision. This record fixes only the
package shape and the host targets inside that posture. It does not freeze any API or ABI and it publishes nothing.

## Options considered

The question put to the owner in the Phase 6 discuss session, with its three options (06-DISCUSSION-LOG.md):

| Option | Reading | Evidence label |
|--------|---------|----------------|
| A. Accept the default | A static `libduospool.a`, one hand-written header `<duospool/duospool.h>`, a hand-written `duospool.pc` and `bin/duospool-run`; Linux and macOS, gcc and clang; no shared library, no Windows, no wasm, no CMake package config | Owner decision (the answer "Accept the default"), recorded in CONTEXT.md D-236 |
| B. Also add a CMake config | The default plus a `duospoolConfig.cmake` and a CMake consumer route | Offered and not chosen |
| C. Amend | Change a target or a format of the default | Not selected |

## Decision

The owner selected option A (see `owner-statement`).

- The installed package is a static archive `lib/libduospool.a`, the one hand-written header `include/duospool/duospool.h`, a hand-written and relocatable `lib/pkgconfig/duospool.pc`, the runner `bin/duospool-run` and the three existing LICENSE files under `share/doc/duospool/`. Nothing else is installed.
- The hosts are Linux and macOS, the compilers gcc and clang. There is no shared library, no Windows or MSVC target, no wasm target and no CMake package config.
- Nothing is published: no registry, no tarball and no CPack package. The install is proved against a scratch prefix.
- The package version is `0.N.0`, where N is the `DUOSPOOL_ABI_VERSION` of the header, so there is one source of the number.
- The new tool prerequisite is `pkgconf` (or `pkg-config`). It is named in the README, in `scripts/preflight` and in the CI install step, and `scripts/docs-check` keeps the README and the preflight list in step. On macOS it is `brew install pkgconf`.
- Record 0003 is unchanged: nothing here is frozen, the header stays provisional 0.x, and a consumer-proven shape change is allowed. Publication and a release stay outside this record (decision 18).

## Consequences and what is not decided here

- Not decided here: a shared library, an FFI binding, a Windows or wasm target, a CMake package config, a registry, a tarball or any release policy. Each of them needs its own owner decision and, for a shared library, a symbol export list and a record that supersedes the static posture.
- Not decided here: the exact fields of the pkg-config file, the file names inside the stated directories and the install proof procedure. Those are plan-level choices recorded in the Phase 6 plans.
- Every statement the installed package makes about its behaviour is tier E0, repeatability only (record 0008): an installed build that reproduces the same bytes shows packaging and repeatability, not accuracy.
