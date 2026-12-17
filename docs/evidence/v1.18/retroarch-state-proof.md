# RetroArch save-state feasibility

An isolated DuoSpool module resumed the authored `consumer-io` HuCard from
a RetroArch slot in the same frontend process. Restoring returned the guest
to its saved neutral cue after the guest had already registered a press and
release. The guest then responded to the next scripted button. This supports
scoping a production save-state milestone. The production libretro module
reports a state size of zero and refuses both serialization operations.

## Frontend evidence

The Linux arm64 proof used RetroArch v1.22.2 with SDL dummy video and audio,
the test input drivers, and lossless FFV1 and PCM recording. The actual
frontend saved and loaded slot zero from an isolated state directory. The
module state was 95,377 bytes. The RetroArch slot container was 95,408
bytes before compression and 715 bytes on disk. The decoded recording
had 105 complete 256×240 frames and 196,326 stereo sample frames. The
same runner rejected the ordinary module when it observed no slot save.

| First frame | Center pixel | Authored guest outcome |
| ---: | --- | --- |
| 1 | `92b6db` | Neutral, saved in this interval |
| 26 | `ff0000` | Button I held |
| 37 | `00ff00` | Release after the button press |
| 62 | `92b6db` | Saved neutral outcome after reload |
| 76 | `0000ff` | New Button II input |
| 92 | `00ff00` | Release after the new input |

The two neutral and release cues occur with the same released pad level.
Their different guest outcomes distinguish restored progress from a new
input event. The expected colors and outcomes come from the
[authored fixture](../../../fixtures/src/consumer_io.s).

| Observed input | Identity |
| --- | --- |
| RetroArch source | `69a4f0ea1e8aaf442ae4858f2e7f2b31a1776576` |
| RetroArch executable SHA-256 | `9f09b1344254e90da0c043617fc2bd9fbc1318c12e42b2417d9db41087947b23` |
| Linux proof module | `duospool-build id=state-proof opt=1 test=0`, SHA-256 `ff64ffadbf9c70e8c2de5a77bd840d9ce72429d6c750fcd0688d69c7b49105a3` |
| [consumer-io manifest](../../../fixtures/manifest/consumer_io.toml) | SHA-256 `76abddfa1fef24c07df054c846b931eeccd2d71c65bb76f2e56e951c83fe69bb` |
| Effective binding | `pce-hucard-2btn` revision 1, TurboGrafx-16, I/O bit 6 at 0 and bit 7 at 1, 263 lines, PSG divisor 6, zero power-up policy, plain unheadered PCE-order image |

## Module evidence

The headless harness saved with Button I held and a 64-byte scanline
record pending. Restoring the checkpoint and releasing the button
matched the uninterrupted run for guest progress, machine time, all
pixels of the first resumed frame, and four frames of stereo PCM. Both
channels had nonzero, varying samples in the first resumed batch. Holding
the button after restoring made the same comparator fail as expected.

The harness refused short and overlong buffers, invalid structure,
unsupported version, unissued bytes, different content and the PC Engine
binding. Each following frame matched its no-load control. The content and
binding controls used genuine emitted states so the tests reached the
core's identity checks. The same bounded checks passed under ASan and UBSan.

## Proof boundary

A state combines the existing private machine snapshot with the adapter's
frame number, pending scanline and last accepted input. The adapter restores
its copied machine time from the core time. The experimental module keeps a
bounded catalogue of the eight most recently emitted state receipts during
one initialized session. It checks the buffer length, marker and version,
then admits only a matching receipt before invoking the transactional core
restore. The core validates the effective profile and content before
restoring either layer. Output buffers, callbacks and diagnostic counters
stay outside the state.

The experiment covers the same process and loaded profile, the tested module
build, and the exact authored content. A future product milestone would need
to define which builds can load a state and how to admit state files across
launches. There is no evidence here for arbitrary state-file parsing,
cross-version or cross-platform compatibility, rewind, run-ahead or other
content. The results are E0 software integration and repeatability evidence.
[Libretro serialization contract](https://docs.libretro.com/development/cores/developing-cores/#retro_serialize_size-retro_serialize-and-retro_unserialize)

## Reproduce

This recipe applies to commit `b54eb35`. Later revisions removed the
`DUOSPOOL_LIBRETRO_STATE_PROOF` option and its targets, and the shipped module
now has save states.

Build the pinned Linux frontend using the
[v1.13 headless recipe](../v1.13/retroarch-fixture.md#reproduce) through its
frontend build and network disconnect. Use this DuoSpool revision as
`/proof/duospool` in place of the old DuoSpool revision from that recipe.
Run the following in the same container. The test exits automatically and
writes its logs, slot and capture under a fresh scratch directory.

```sh
cd /proof/duospool
cmake --preset preview -B /proof/state-preview -DDUOSPOOL_LIBRETRO_STATE_PROOF=ON
cmake --build /proof/state-preview --target duospool_libretro_state_proof --parallel 4
sh scripts/fixture-build --out /proof/state-fixtures
sh scripts/fixture-check --partial --root . --used /proof/state-fixtures/fixtures-authored.used
python3 -B scripts/retroarch-state-proof.py \
  --retroarch /proof/retroarch/retroarch \
  --core /proof/state-preview/hosts/libretro/duospool_libretro_state_proof.so \
  --fixtures /proof/state-fixtures/fixtures --out /proof/state-observations
```

For the module-level checks, use a fresh writable directory `$proof` from
a checkout with the fixture builder and the gate toolchain. The example uses
the Linux module suffix. Use `.dylib` on macOS.

```sh
sh scripts/fixture-build --out "$proof/fixtures"
sh scripts/fixture-check --partial --root . --used "$proof/fixtures/fixtures-authored.used"
for preset in gate sanitize; do
  cmake --preset "$preset" -B "$proof/$preset" -DDUOSPOOL_LIBRETRO_STATE_PROOF=ON
  cmake --build "$proof/$preset" --target duospool_libretro_state_proof libretro_state_proof_harness
  "$proof/$preset/hosts/libretro/libretro_state_proof_harness" \
    "$proof/$preset/hosts/libretro/duospool_libretro_state_proof.so" \
    "$proof/fixtures/fixtures/consumer-io.pce" "$proof/fixtures/fixtures/io-probe.pce"
done
sh scripts/check --timing
```

Retain the printed receipts and allow the container recipe to stop the
container. Remove the scratch directory after inspecting the output.
