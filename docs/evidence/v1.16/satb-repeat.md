# Guest-visible SATB repeat after a source rewrite

This note records the settled raw sprite-index result of DCR bit 4 in two
authored base HuCards under the explicit zero power-on policy. The observation
matches the manual-derived expectations for these cases; it does not establish
physical hardware behavior, transfer timing, completion status, or game
compatibility. The [shared fixture source](../../../fixtures/src/satb_repeat.s),
[readback checks](../../../fixtures/src/satb_repeat.checks), [repeat-on image
pin](../../../fixtures/manifest/satb_repeat.toml), [repeat-off image
pin](../../../fixtures/manifest/satb_repeat_off.toml), and [raw literal
expectations](../../../fixtures/src/satb_repeat.vexp) define the reproduction.
The [repeat-on final case](../../../tests/conformance/cases/video_satb_repeat_on_final.toml)
and [repeat-off final case](../../../tests/conformance/cases/video_satb_repeat_off_final.toml)
pin the post-rewrite result; the two reference cases and four record-fault
sweeps are linked from the same case directory.

## Reproduce

From the repository root, run `sh scripts/check --stage conformance` for the
focused fixture, literal, record-fault, and build-only control checks. The
timed full gate is `sh scripts/check --timing`. The four literal cases are
`video_satb_repeat_on_reference`, `video_satb_repeat_off_reference`,
`video_satb_repeat_on_final`, and `video_satb_repeat_off_final`; each has a
required `video_fault_sweep_...` companion. All eight bind
`powerup_policy=zero` explicitly.

To inspect the guest instruction and device-write paths, run:

```sh
build/gate/ds_runner --cases build/gate/cases.tsv --trace-out video_satb_repeat_on_final
build/gate/ds_runner --cases build/gate/cases.tsv --trace-out video_satb_repeat_off_final
```

These commands write `.insn` and `.dev` under `build/gate/traces/`. They show
the common DVSSR high-byte arm and the single post-arm attribute rewrite at
word `$10ff`.

The normal gate exports case results under `build/gate/evidence/` and the
control evidence under `build/gate/controls/`. For two fresh exports per case,
preserve each first result before the runner writes over its fixed output path,
then compare both record and pixel-run files:

```sh
set -eu
scratch=$(mktemp -d "${TMPDIR:-/tmp}/duospool-satb-repeat.XXXXXX")
trap 'rm -rf "$scratch"' EXIT HUP INT TERM
for case in video_satb_repeat_on_reference video_satb_repeat_off_reference video_satb_repeat_on_final video_satb_repeat_off_final; do
  build/gate/ds_runner --cases build/gate/cases.tsv --video-out "$case"
  mkdir -p "$scratch/$case"
  cp "build/gate/video/$case.dsvr" "$scratch/$case/first.dsvr"
  cp "build/gate/video/$case.tsv" "$scratch/$case/first.tsv"
  build/gate/ds_runner --cases build/gate/cases.tsv --video-out "$case"
  cmp "$scratch/$case/first.dsvr" "build/gate/video/$case.dsvr"
  cmp "$scratch/$case/first.tsv" "build/gate/video/$case.tsv"
done
```

Each command starts a fresh runner instance. The first `.dsvr` and `.tsv` are
preserved under the temporary `scratch/<case>/` paths; the second files remain
under `build/gate/video/`. The `cmp` results establish same-policy
repeatability, while the expected pixel indexes below are independently
derived from the manual.

## Fixture and index derivation

The authored source clears DCR, writes one table at VRAM word `$1000`, and arms
the copy once with `SPR_SATB_GO`, the single high-byte DVSSR write. Both images
then hold the initial scene, read back palette byte 3 from attribute word
`$10ff`, write DCR through the same instruction path, rewrite only that
attribute to palette 4, and read byte 4 back. The settled scene is held before
the DSV1 result is sealed. The check IDs and expected guest readbacks are in
[`satb_repeat.checks`](../../../fixtures/src/satb_repeat.checks).

The two 262,144-byte HuCards are assembled from this one source. A byte-for-byte
comparison finds exactly one difference: the DCR immediate is `$10` for
repeat-on and `$00` for repeat-off. The instruction trace shows one DVSSR
high-byte trigger, no later DVSSR writes, and one post-trigger VWR write to
word `$10ff`. The device log has no lost records and no post-arm changes to the
palette, sprite pattern, or display setup.

The expected values follow the pinned [HuC6270 manual](https://raw.githubusercontent.com/MiSTer-devel/TurboGrafx16_MiSTer/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf#page=14):
H7-11 names DCR bit 4 as the SATB repeat flag; H7-12(b) names a DVSSR high-byte
write as the trigger and specifies 256 words; H7-20 places sprite 63's
attribute at `4 × 63 + 3 = 255`; and H7-24 gives a solid SG0 pixel the raw
index `256 + 16 × palette + 1`. Thus the target at palette 3 is 305, the
rewritten palette 4 target is 321, and the sprite 0 reference at palette 2 is
289. The literal rows also include the existing background markers, which
make each record-fault group sensitive to a changed run of pixels.

## Observations

The exports show the initial copy in frames 2 and 3 and the settled scene in
frames 6 and 7, at raster line 97 (active line 80). Both variants start with
the target at index 305 and the reference at 289. After the rewrite, the
repeat-on image shows 321 at the target and 289 at the reference in both
frames; repeat-off keeps 305 and 289. The source attribute reads are 3 before
the rewrite and 4 after it. Two fresh exports per authored variant produced
byte-identical DSVR records and pixel-run TSV files.

The build-only controls isolate the expected branch:

| Control | Repeat-on final | Repeat-off final | Both reference cases |
| --- | --- | --- | --- |
| `vid-satb-repeat-suppressed` | Fails at observed target index 305 | Passes at 305 | Pass |
| `vid-satb-repeat-forced` | Passes at 321 | Fails at observed target index 321 | Pass |
| Existing `vid-satb-no-copy` | — | — | Fails both initial-copy reference cases |

The repeat controls preserve the pending first copy and change only the repeat
branch. In each red case, the initial target and reference groups pass, the
only failed group is `settled_target`, and both DSV1 readbacks pass. The no-copy
control continues to retain its prior high/low trigger cases and now also
requires both baseline/reference cases to fail.

## Claim disposition

The manual-tagged raw literals support a narrowly scoped **E1 documentary
claim**: in these authored zero-policy cases, the settled output after the
rewrite matches H7-11's repeat behavior and H7-20/H7-24's word and index
derivation. The build-only controls and repeated exports provide E0 evidence
that the observed effect is sensitive to the repeat branch and reproducible.
This does not verify a physical PC Engine or TurboGrafx-16. The combined
timing and status disposition in
[LED-VID-0013](../../../ledger/entries/LED-VID-0013.toml) remains assumed.
Transfer timing, completion status, physical behavior, compatibility, and
broader sprite accuracy remain outside this observation. See the separate
[repeat disposition](../../../ledger/entries/LED-VID-0022.toml).
