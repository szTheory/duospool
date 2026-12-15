# Preview release v1.8-preview.1

Evidence tier: E0, integration and repeatability only.

## Publication

- Tag: `v1.8-preview.1`
- URL: https://github.com/szTheory/duospool/releases/tag/v1.8-preview.1
- Kind: GitHub pre-release, not a draft, published by `scripts/release-preview` from an owner-authenticated machine under decision 0010.
- Source revision (full, from the downloaded REVISION asset): `bf5ba779270a4c8907fb68771dbc0e15be5010ed`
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
- The module was not run on a Steam Deck or on x86_64 by this process, and no frontend loaded it.
- The speed note was not re-measured after the Console option was added, as that note's status section says.
- The TurboGrafx-16 bit 6 value is an assumed ledger entry, not a statement about hardware.
- No commercial content is among the assets. The only image is the owned fixture asset.

## Deck retest

REL-03: pending owner

The retest needs the published build and an owner's hands, so it is not done here. Phase 30 stays incomplete and the milestone is not archived until the owner reports.

Steps:

1. Download the assets from the release page, or the tarball, and verify them with `SHA256SUMS`.
2. Copy `duospool_libretro.so` into RetroArch's cores directory and `duospool_libretro.info` into its info directory, with the paths in `PREVIEW.md`.
3. Load the owned fixture asset first as a sanity check: the colour changes with input and a steady low tone plays.
4. With content from your own library, in this order:
   1. Speed and audio first, on one title in the default Console setting. Note whether it runs at full speed, whether audio is present, and its character in plain words.
   2. The black-screen titles.
   3. One Japanese title.
5. For each title run both Console values, TurboGrafx-16 (the default) and PC Engine. Restart or reload the content after changing the option, because the choice applies when content loads or resets.
6. For every run read the RetroArch log and note the `duospool-build` line (`id=preview opt=1 test=0`) and the `duospool: console=` line with its console, `io_1000_d6_value` and `source` fields.
7. Report per run: title label, Console value, the log line text, whether a picture appears or the screen stays black, whether audio is present, and speed. Report to the agent in the session.

This note will carry neutral labels only (title A, title B, J1). The names of the titles actually run go only in the private planning checkout. The report is an integration observation and gives no compatibility, accuracy or region claim.
