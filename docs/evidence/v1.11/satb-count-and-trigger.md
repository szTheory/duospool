# HuC6270 SATB count and DVSSR trigger

The base HuCard profile's two matched guest paths reproduced the manual's
256-word transfer count and high-byte trigger. The high-byte write replaced
all 256 destination words with the authored source pattern. The low-byte-only
write left all 256 words at their own boot-time values. The checks cover the
zero policy and seeded-prng-v4 seeds 1 and 2.

## Manual and implementation evidence

The HuC6270 manual H7-12(b), PDF page 15, states that a VRAM-to-SATB transfer
moves **256 words**. It separately names **high-byte access to DVSSR** as
the trigger. The page also describes the following vertical blanking period
as the start when DVSSR is set. The fixture samples after a blanking
opportunity and provides no verdict about the start boundary, duration,
completion flag, or repeat behavior. The page image was re-read on
2026-12-15 from the PDF whose byte count and digest are in the source register.
[Manual image](https://raw.githubusercontent.com/MiSTer-devel/TurboGrafx16_MiSTer/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf#page=15) ·
[Source register](../../../fixtures/lib/TOOLS.md) ·
[Page citation](../../../fixtures/lib/cites.txt#L143)

MAME's 8-bit path forwards both data-port writes to the register handler
with their respective byte masks. The DVSSR handler sets the pending flag
for either mask. That implementation disagrees with the low-byte observation
here. Physical byte-trigger behavior remains unresolved.
[MAME write path](https://github.com/mamedev/mame/blob/812dce4c9ad2c0e16b2a24aee01933739f5a47e6/src/devices/video/huc6270.cpp#L736-L752) ·
[MAME DVSSR handler](https://github.com/mamedev/mame/blob/812dce4c9ad2c0e16b2a24aee01933739f5a47e6/src/devices/video/huc6270.cpp#L872-L875)

## Reproduce

Run `sh scripts/check --stage conformance` from the repository root. Look
for `vdc_satb_write_high` and `vdc_satb_write_low` in
`build/gate/results.txt` and the `vid-satb-` controls in
`build/gate/controls.txt`. The generated HuCards come from a single
[0BSD fixture source](../../../fixtures/src/vdc_satb_write.s) with
[high-byte](../../../fixtures/manifest/vdc_satb_write.toml) and
[low-byte](../../../fixtures/manifest/vdc_satb_write_low.toml) recipes and pins.
The two images differ at one opcode, `ST2 #$10` or `ST1 #$10`.

Each guest uploads distinct patterns at VRAM word addresses `$1000` and
`$0010`, then writes one byte to the freshly reset DVSSR with DCR clear.
The runner checks the relevant VRAM upload against the standalone pattern
literal and verifies that the final source word differs from the last
boot-time SATB word. The high-byte case compares all destination words,
through index 255, with the pattern beginning at `$1234` with step `$00F7`
modulo 65536. The low-byte case compares the full destination with the
initial bytes saved from that run. The guest's VD flag check verifies
progress through vertical blanking. The transfer verdict uses the data.

| Build-only control | High-byte path | Low-byte path |
| --- | --- | --- |
| Copy body skipped | Data mismatch | Pass |
| Copy stops after 255 words | Data mismatch at word 255 | Pass |
| Either byte arms a copy | Pass | Data mismatch |

## Claim dispositions

| Claim | Result and ledger status |
| --- | --- |
| [256-word count](../../../ledger/entries/LED-VID-0020.toml) | All 256 words matched, including word 255. [The pinned test](../../../tests/conformance/cases/vdc_satb_write_high.toml) reads internal SATB bytes, so the ledger retains the qualified status pending a manual-tagged guest-fixture assertion that exposes the count boundary. |
| [High-byte trigger](../../../ledger/entries/LED-VID-0021.toml) | The high-byte path copied its source and [the pinned low-byte path](../../../tests/conformance/cases/vdc_satb_write_low.toml) preserved the initial data. The ledger retains the qualified status pending a manual-tagged guest-fixture assertion that exposes the byte-trigger effect. |

Phase 36 recorded the dispositions above. The later raw-video witness
updates both claims for the authored cases. [Phase 43 evidence](../v1.15/satb-visible.md)

The guest's manual-tagged row covers VD progress. The H7-12(b) verdicts use
test-only observation of internal data. Physical behavior and compatibility
remain open.
