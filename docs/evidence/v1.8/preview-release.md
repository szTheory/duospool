# Preview release v1.8-preview.1

Evidence tier: E0, integration and repeatability only.

## Publication

- Tag: `v1.8-preview.1`
- URL: https://github.com/szTheory/duospool/releases/tag/v1.8-preview.1
- Kind: GitHub pre-release, not a draft, published by `scripts/release-preview` from an owner-authenticated machine under decision 0010.
- Source revision (full, from the downloaded REVISION asset): `95572933fbcf1118dc37b6cefc0bc36c623cdd26`
- Date: 2026-12-15
- The annotated tag peels to that revision.
- Assets (seven): `PREVIEW.md`, `REVISION`, `SHA256SUMS`, the owned fixture asset, `duospool-v1.8-preview.1-linux-x86_64.tar.gz`, `duospool_libretro.info`, `duospool_libretro.so`.

## Hosted CI

- Workflow: gate, run 49609287446, on the released revision.
- Conclusion: success. Run wall time 693 seconds (jobs gate-mawk 680, gate-gawk 684, gate 3), read with `sh scripts/ci-timings`.
- The run was read with `gh` and its head revision compared with the released revision before the tag was created.

## Checked after publication

The seven assets were downloaded into an empty directory and checked as untrusted data:

- the downloaded assets matched `SHA256SUMS`;
- the tarball member list held no absolute path and no parent reference, and the tarball extracted into a second empty directory;
- the tarball's inner `SHA256SUMS` matched, and its module was byte-identical to the standalone module;
- `REVISION` held the released revision, the preview build stamp and an `ok` console check;
- the module guard accepted the downloaded module;
- no downloaded file held an owner path.

An earlier `--build-only` run on the same revision produced the same seven assets before anything was tagged.

## Order of events

The milestone audit was done before the release. The release was published from the merged `main` revision. The milestone archive follows the release. Decision 0010 lists the archive before the release. The archive touches only the private planning checkout, so the released public source revision is the same in either order. Decision 0010 is not edited.

## What this does not show

- It is E0 repeatability and integration only. It makes no accuracy, compatibility, support or region claim.
- At publication this process did not run the module on a Steam Deck or on x86_64 and no frontend loaded it. The owner's later Deck session is recorded in the Deck retest section below and is the only run of the published core in a frontend.
- The speed note was not re-measured after the Console option was added, as that note's status section says.
- The TurboGrafx-16 bit 6 value is an assumed ledger entry, not a statement about hardware.
- No commercial content is among the assets. The only image is the owned fixture asset.

## Deck retest

REL-03: recorded by the owner (Deck session, 2026-12-15). E0 integration observation only.

Build under test: the published `v1.8-preview.1` core, installed behind the existing frontend entries on the Deck. Labels follow the v1.7 neutral scheme.

Live Deck observation (title D, TurboGrafx-16 value, the one live session):

- Audio sounded fine. The garbling the owner reported on `v1.6-preview.1` was not heard.
- Input may feel slightly delayed. The owner could not tell confidently, so this is a lead to measure and not a finding.
- Full-speed pacing was not independently confirmed.
- The log confirmed a clean unload and carried `duospool-build id=preview opt=1 test=0` and `duospool: console=turbografx16 io_1000_d6_value=0 source=frontend`.

Automated runs of the published core on the Deck (frontend-supplied option, fresh loads):

- TurboGrafx-16 selected bit 6 = 0 and PC Engine selected bit 6 = 1, both from the frontend option.
- The owned fixture asset and title D produced a picture and nonzero audio samples in both modes.
- Titles A and B produced a changing picture and nonzero audio within 360 calls in the TurboGrafx-16 mode. Title B first reported black at call 61 and then produced output.
- In the PC Engine mode titles A and B stayed black and silent through the same bound.

Not measured or not observed: speed on the Deck (no pacing figure), live play in the PC Engine mode, live play of titles A and B, and input latency. Nothing here is a compatibility, accuracy, support or region claim, and the observation says nothing about which value real hardware reads.
