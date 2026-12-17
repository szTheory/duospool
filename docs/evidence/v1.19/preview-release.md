# Preview release v1.19-preview.1

Evidence tier: E0, integration and repeatability only.

## Publication

- Tag: `v1.19-preview.1`
- URL: https://github.com/szTheory/duospool/releases/tag/v1.19-preview.1
- Kind: GitHub pre-release, not a draft, published by `scripts/release-preview` from an owner-authenticated machine under decision 0010.
- Source revision (full, from the downloaded REVISION asset): `7e348e366135afc84c48f55d21ad3b9a525e1f70`
- Date: 2026-12-17 (UTC)
- The annotated tag peels to that revision.
- Assets (seven): `PREVIEW.md`, `REVISION`, `SHA256SUMS`, the owned fixture asset, `duospool-v1.19-preview.1-linux-x86_64.tar.gz`, `duospool_libretro.info`, `duospool_libretro.so`.

## Hosted CI

- Workflow: gate, push run 49979368339, on the released revision.
- Conclusion: success. Run wall time 944 seconds (jobs gate-mawk 935, gate-gawk 611, gate 4), read with `sh scripts/ci-timings`.
- Before the tag was created, the logs of both work jobs were read: each recorded change class full and ended its gate with a passing full result, not the documentation fast path.

## Checked after publication

The seven assets were downloaded into an empty directory and checked as untrusted data:

- the downloaded assets matched `SHA256SUMS`;
- the tarball held exactly the expected regular files, with numeric owner and group 0 and no user name, and extracted into a second empty directory;
- the tarball's inner `SHA256SUMS` matched, and every member was byte-identical to its standalone asset;
- `REVISION` held the released revision, the preview build stamp and an `ok` console check;
- the module guard accepted the downloaded module;
- no downloaded or extracted file held a home, volume or private temporary path;
- the `.info` file was byte-identical to the one at the released revision.

Then the downloaded module ran in a linux/amd64 container without network, under emulation on an arm64 host, driven by the project harness built from the released revision. For each of the TurboGrafx-16 and PC Engine console values:

- one process saved a state and a second, fresh process loaded it; video and audio then matched the saver's uninterrupted run, also after later input;
- the same second process without the load did not match.

A state saved with the TurboGrafx-16 value was also refused when loaded with the PC Engine value.

The same check is part of the gate for the preview module, and it passed on a `--build-only` package of the same revision before anything was pushed.

## Order of events

The release was published from `main` before the milestone audit and archive. Decision 0010 lists both before the release. The archive touches only the private planning checkout, so the released public source revision is not changed by it. Decision 0010 is not edited.

## What this does not show

- It is E0 repeatability and integration only. It makes no accuracy, compatibility, support or region claim.
- The x86_64 module was not run in RetroArch.
- The `.info` file was compared by bytes; this check did not exercise it in a frontend.
- No Steam Deck run was made at publication.
- A state is not shown to load on another platform or in a later build.
- The weekly `fuzz-state` job had not run on a hosted runner at the time of writing, and no workflow was started by hand. A one-off local run in an emulated linux/amd64 container found no crash in 28349 executions; that is not a CI claim.
- No commercial content is among the assets. The only image is the owned fixture asset.

## Deck check

REL-06: pending owner

The steps are: install the published module and `.info` file on the Deck, run content, save a state, quit RetroArch, relaunch it, and load the state.
