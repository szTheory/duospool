# Guest-visible SATB word and byte trigger

Two authored base HuCards start from fresh zero-policy state and draw the
same pre-write frame. After one DVSSR byte access, the high-byte case
shows two sprites. The low-byte case preserves the pre-write scene.
Both cases disable repeat. The generated HuCards differ at one opcode,
`ST2 #$10` versus `ST1 #$10`. [Fixture source](../../../fixtures/src/satb_visible.s) ·
[High-byte pin](../../../fixtures/manifest/satb_visible.toml) ·
[Low-byte pin](../../../fixtures/manifest/satb_visible_low.toml)

## Reproduce

Run `sh scripts/check --stage conformance` from the repository root. See
`video_satb_visible_high`, `video_satb_visible_low` and the corresponding
fault sweeps in `build/gate/results.txt`. The `vid-satb-` entries in
`build/gate/controls.txt` record the build-only control verdicts.
Per-case group diagnostics are under `build/gate/evidence/` and
`build/gate/controls/vid-satb-*/evidence/`.

To export a case's raw video records and pixel runs, use
`build/gate/ds_runner --cases build/gate/cases.tsv --video-out video_satb_visible_high`.
Substitute `video_satb_visible_low` for the companion run.

## Derivation and controls

H7-12(b) gives the 256-word count and names high-byte access as the
trigger. H7-20 places sprite 63's attributes at word `4 × 63 + 3 = 255`.
A solid SG0 plane gives sprite pixel 1. H7-24 encodes it as
`256 + 16 × palette + 1`, so the authored palette 3 yields 305 and
the zero palette yields 257. The origin `(32, 64)` places sprite 63
at active line 80 and window-relative dot 40. The earlier entry
provides index 289 at dot 72. The 256-dot window and SM=0 allow all 64
entries to be searched under H7-19. Two background markers give
nonzero indexes 15 and 31 in both observation windows. The fixture
assigns distinct colors to the markers and sprite indexes. [Manual H7-12](https://raw.githubusercontent.com/MiSTer-devel/TurboGrafx16_MiSTer/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf#page=15) ·
[Manual H7-19](https://raw.githubusercontent.com/MiSTer-devel/TurboGrafx16_MiSTer/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf#page=22) ·
[Manual H7-20](https://raw.githubusercontent.com/MiSTer-devel/TurboGrafx16_MiSTer/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf#page=23) ·
[Manual H7-24](https://raw.githubusercontent.com/MiSTer-devel/TurboGrafx16_MiSTer/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf#page=27) ·
[Raw index assertions](../../../fixtures/src/satb_visible.vexp)

| Build-only control | High-byte path | Low-byte path |
| --- | --- | --- |
| Skip the copy | Both sprite locations retain index 0 and fail | Pass |
| Copy 255 words | Sprite 0 passes at 289 and sprite 63 fails at 257 | Pass |
| Arm on either byte | Pass | Unexpected sprite at index 305 fails the preserved-scene check |

The fixture puts equivalent tables at both possible source addresses so
an erroneous copy triggered by either byte is visible. The retained
internal checks use different data at the two addresses and cover zero
and two seeded policies. [Phase 36 evidence](../v1.11/satb-count-and-trigger.md)

## Claim dispositions

- **Count** is supported for the authored cases. Sprite 63's palette
  establishes that the copy reaches the last documented word, with the
  full internal comparison as complementary evidence. The legal table
  size comes from H7-12(b). [Ledger claim](../../../ledger/entries/LED-VID-0020.toml) ·
  [High-byte test](../../../tests/conformance/cases/video_satb_visible_high.toml)
- **Trigger** is supported for the matched authored cases with repeat
  disabled. The high-byte image changes the raw indexes and the
  low-byte image preserves them. [Ledger claim](../../../ledger/entries/LED-VID-0021.toml) ·
  [Low-byte test](../../../tests/conformance/cases/video_satb_visible_low.toml)

The witness samples settled output. Physical behavior, transfer start,
duration, completion status, repeat and game compatibility remain open.
