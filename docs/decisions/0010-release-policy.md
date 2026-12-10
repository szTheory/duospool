---
status: owner-recorded
owner-statement: Owner said "I want us to have like a consistent cadence. We're releasing to GitHub ... at the end of every milestone, get everything nice and clean and then kind of release, you know?" in the /gsd-autonomous session, 2026-12-10
owner-date: 2026-12-10
research-ref: decision 18 (release policy), open since record 0004
reopen-if: a stable release, a different artifact set, a hosted release job, or a change to the CI least-privilege policy is wanted
---

# 0010: Release policy

## Context and gate

Record 0004 fixed the licence (`MIT OR Apache-2.0`, fixtures `0BSD`) and repository visibility (public) and left the release policy open (decision 18).
Record 0009 left package publication and any release outside its scope. The project now has a public repository, a public libretro adapter, and a repeatable
Linux preview build, so the owner has decided when and how releases happen.

## Options considered

| Option | Reading | Evidence label |
|--------|---------|----------------|
| A. End-of-milestone preview releases | Release after each milestone's audit and archive, from the merged `main` commit, as a GitHub pre-release | Owner decision, recorded in the owner statement |
| B. Continuous releases on every merge | Release on each push to `main` | Not selected |
| C. Stable releases only | Hold releases until a stable API/ABI and compatibility policy exist | Not selected |

## Decision

The owner selected option A (see `owner-statement`).

- A preview release is cut at the end of each milestone, after the milestone audit and archive, from the merged `main` commit.
- While the project is experimental, releases are GitHub pre-releases tagged `vX.Y-preview.N`, where `X.Y` is the milestone and `N` increments for each rebuild of that milestone. A stable release is a separate owner decision.
- The release is built and published by `scripts/release-preview` from an owner-authenticated machine. The build runs in `ubuntu:24.04`; the release attaches the Linux x86_64 `duospool_libretro.so`, the matching `.info`, the owned 0BSD `consumer-io.pce` fixture, `SHA256SUMS`, `REVISION`, `PREVIEW.md`, and a tarball of those assets.
- No GitHub Actions release job is added. The `workflow` gate forbids write permissions, secret references, and any action other than `actions/checkout`; the release path stays outside the least-privilege CI definition.
- Every release states E0 integration/repeatability evidence only. It makes no accuracy, compatibility, support, or adoption claim and includes no commercial ROM, firmware, system card, disc image, or save.
- The exact source revision (full commit SHA), build environment, scope, and evidence tier are recorded in `REVISION` and in the release notes.

## Consequences and what is not decided here

- The cadence is per milestone, not per phase or per merge. A milestone that fails its audit does not release.
- A preview number is not reused for different source. A rebuild of the same milestone gets a new `N`.
- Not decided here: a stable release, signing, notarization, distribution packaging, a hosted release job, or a compatibility/accuracy claim. Each needs its own owner decision.
- The LibFuturo adapter is not part of the preview release until a separate decision includes it.
