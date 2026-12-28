# Partial audio batch: one call per run

This note records the measurement behind the `--audio-batch` harness mode and its retry control (BATCH-01, BATCH-02). All
evidence is tier E0: repeatability of one build on one authored fixture. The property proved is the libretro adapter's own call
policy: it sends one audio batch per run, ignores a short return, and never retries or buffers a partial accept. It is not a
statement about audio fidelity, and not that any frontend consumes the batches correctly. No hardware oracle is used, no title
is named, and no claim about a game or a frontend is made.

## Identity

| Input or artifact | Identity |
| --- | --- |
| Revision | 668274cec2b40430834919a66d4c7d584ffa46a9 |
| Host | Darwin arm64, macOS 26.6.2 |
| Date | 2026-12-18 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| ca65 / ld65 | V2.18 |

## The run

From a checkout at the revision above, after `sh scripts/check --stage libretro` has built the gate tree:

```sh
build/gate/hosts/libretro/libretro_harness --core build/gate/hosts/libretro/duospool_libretro.dylib \
    --rom build/gate/fixtures/consumer-io.pce --frames 60 --audio-batch
```

One invocation loads the same `consumer-io` image twice in one process. Pass 1 returns every batch's frame count. Pass 2 returns
0 on the first call, half the frame count on the second, and the full count after that. Each call is recorded and hashed as the
adapter delivered it, before the return value is applied. The two passes agree on everything the mode checks:

```
LIBRETRO_AUDIO_BATCH ok calls=60 runs=60 frames=112186 baseline_calls=60 baseline_frames=112186 calls_match=1 map_match=1 frame_match=1 time_match=1 digest_match=1 singles=0 marks=2 first_frame=2 first_time=717993 frame60=61 time60=21898701 audio_digest=3f2a6739121be09bc1a29ed76bd4944c11f8dabbb46fa971f2f6004b9c5351a8 baseline_audio_digest=3f2a6739121be09bc1a29ed76bd4944c11f8dabbb46fa971f2f6004b9c5351a8 evidence=E0-repeatability-only
```

`first_frame=2` and `frame60=61` are the adapter's own counters after its first completed run and after its 60th run in one
load; `first_time` and `time60` are its machine time at those runs. `singles=0` means the single-sample callback was never
called in either pass.

## Per-call mapping

Both passes in call order. The second pass accepts less but the adapter still sends the identical batch at every index:

| call | pass 1 frames | pass 1 bytes | pass 2 frames | pass 2 bytes |
| --- | --- | --- | --- | --- |
| 1 | 1870 | 7480 | 1870 | 7480 |
| 2 | 1870 | 7480 | 1870 | 7480 |
| 3 | 1870 | 7480 | 1870 | 7480 |
| 4 | 1869 | 7476 | 1869 | 7476 |
| 5 | 1870 | 7480 | 1870 | 7480 |
| 6 | 1870 | 7480 | 1870 | 7480 |
| 7 | 1870 | 7480 | 1870 | 7480 |
| 8 | 1869 | 7476 | 1869 | 7476 |
| 9 | 1870 | 7480 | 1870 | 7480 |
| 10 | 1870 | 7480 | 1870 | 7480 |
| 11 | 1870 | 7480 | 1870 | 7480 |
| 12 | 1869 | 7476 | 1869 | 7476 |
| 13 | 1870 | 7480 | 1870 | 7480 |
| 14 | 1870 | 7480 | 1870 | 7480 |
| 15 | 1870 | 7480 | 1870 | 7480 |
| 16 | 1870 | 7480 | 1870 | 7480 |
| 17 | 1869 | 7476 | 1869 | 7476 |
| 18 | 1870 | 7480 | 1870 | 7480 |
| 19 | 1870 | 7480 | 1870 | 7480 |
| 20 | 1870 | 7480 | 1870 | 7480 |
| 21 | 1869 | 7476 | 1869 | 7476 |
| 22 | 1870 | 7480 | 1870 | 7480 |
| 23 | 1870 | 7480 | 1870 | 7480 |
| 24 | 1870 | 7480 | 1870 | 7480 |
| 25 | 1869 | 7476 | 1869 | 7476 |
| 26 | 1870 | 7480 | 1870 | 7480 |
| 27 | 1870 | 7480 | 1870 | 7480 |
| 28 | 1870 | 7480 | 1870 | 7480 |
| 29 | 1869 | 7476 | 1869 | 7476 |
| 30 | 1870 | 7480 | 1870 | 7480 |
| 31 | 1870 | 7480 | 1870 | 7480 |
| 32 | 1870 | 7480 | 1870 | 7480 |
| 33 | 1870 | 7480 | 1870 | 7480 |
| 34 | 1869 | 7476 | 1869 | 7476 |
| 35 | 1870 | 7480 | 1870 | 7480 |
| 36 | 1870 | 7480 | 1870 | 7480 |
| 37 | 1870 | 7480 | 1870 | 7480 |
| 38 | 1869 | 7476 | 1869 | 7476 |
| 39 | 1870 | 7480 | 1870 | 7480 |
| 40 | 1870 | 7480 | 1870 | 7480 |
| 41 | 1870 | 7480 | 1870 | 7480 |
| 42 | 1869 | 7476 | 1869 | 7476 |
| 43 | 1870 | 7480 | 1870 | 7480 |
| 44 | 1870 | 7480 | 1870 | 7480 |
| 45 | 1870 | 7480 | 1870 | 7480 |
| 46 | 1870 | 7480 | 1870 | 7480 |
| 47 | 1869 | 7476 | 1869 | 7476 |
| 48 | 1870 | 7480 | 1870 | 7480 |
| 49 | 1870 | 7480 | 1870 | 7480 |
| 50 | 1870 | 7480 | 1870 | 7480 |
| 51 | 1869 | 7476 | 1869 | 7476 |
| 52 | 1870 | 7480 | 1870 | 7480 |
| 53 | 1870 | 7480 | 1870 | 7480 |
| 54 | 1870 | 7480 | 1870 | 7480 |
| 55 | 1869 | 7476 | 1869 | 7476 |
| 56 | 1870 | 7480 | 1870 | 7480 |
| 57 | 1870 | 7480 | 1870 | 7480 |
| 58 | 1870 | 7480 | 1870 | 7480 |
| 59 | 1869 | 7476 | 1869 | 7476 |
| 60 | 1870 | 7480 | 1870 | 7480 |

The 60 calls deliver 112186 frames in both passes. The batch size alternates between 1869 and 1870 frames because a frame's
sample count depends on how many PSG cycles fall inside that machine frame; the pattern is deterministic for this fixture.

## The retry mutant

`tests/gate/libretro/retry-batch.rule` replaces the adapter's single `ds_audio_batch` call in a scratch copy of
`hosts/libretro/libretro.c` with a loop that calls again until the callback accepts the whole batch. The loop breaks on a zero
return, so it terminates by over-counting across runs instead of spinning inside `retro_run`. The scratch module is compiled
with the gate flags and run with the same command. Measured result:

- Pass 1 is unchanged: 60 calls, 112186 frames.
- Pass 2 makes 61 calls. The first call returns 0 and the loop stops on that zero, so nothing is retried there; the second call
  returns half of 1870 and the loop resends the remaining 935 frames as one more delivered batch. Pass 2 therefore delivers
  113121 frames, 935 more than pass 1, and the hashed stream differs because that tail segment is delivered twice.
- The mode exits 1 with `LIBRETRO_AUDIO_BATCH FAIL reason=calls`, and the unmutated module above stays green. The control is
  red-capable rather than merely present, and `sh scripts/check --stage libretro-negatives` requires both facts.

## Digest

The whole-run audio digest of both passes is
`3f2a6739121be09bc1a29ed76bd4944c11f8dabbb46fa971f2f6004b9c5351a8`, which equals field 4 of the `consumer-io` row in
`tests/platform/digests.tsv`. No row of that table changed. The gate's `stage_libretro` assertion reads the committed value and
requires both pass digests to equal it, so a moved audio stream fails the stage rather than being re-pinned.

## Note on the docs check

This note is not in the `scripts/docs-check` scanned list today (the `for note_rel in ...` loop), so its evidence rules do not
apply here. That is the same reason `audio-triage.md` is not checked: neither file is listed, so there is no exception mechanism
to copy. If v1.20 is ever added to that list, two rules would fire: `DOCS_EVIDENCE_HASH` on the 64-hex audio digest above, and
`DOCS_EVIDENCE_PATH` on `build/gate/fixtures/consumer-io.pce` in the command block, which matches the rule's `.pce` pattern.
Adding it would need allowances for both, or a command block that omits the `.pce` suffix.
