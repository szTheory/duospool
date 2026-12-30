<!-- SPDX-License-Identifier: 0BSD -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# DuoSpool browser provider hand-off (v1.25-handoff.1)

For the LibFuturo project. This describes one build of the DuoSpool browser provider. It approves nothing and changes no LibFuturo file. This build is not
published: no release, tag or download holds it. `pce-module.mjs`, `facade.mjs` and `candidate.mjs` are byte-identical to those in the published
`v1.24-preview.2` provider; its `candidate.wasm` differs.

Each fact is labelled **[run]** (observed in the run that proved these bytes), **[source]** (read in source, not observed) or **[not shown]**.

## Artifact

| File | Bytes | SHA-256 |
|------|-------|---------|
| `pce-module.mjs` | 252 | `1f166cc475255fde3665389751bc5e24dbd9de88117bcf2c3ea199032d440992` |
| `candidate.wasm` | 79680 | `6b4c34e3f72967d6115fd8018dcef3b1038da06760d2c2569dd05ef0c405e686` |
| `candidate.mjs` | 11814 | `7ef2d94082fafa51381e4a09c06959281f02a923597d470c0c4c2e9c27863339` |
| `facade.mjs` | 3646 | `2c64a7431b14aa9a95b13f604db1b160473613e2e5676b91484f4e238e9af6d5` |

- `buildId`: `duospool-libfuturo-v1.25-handoff.1+93601cd899c5` [run]
- Version: `v1.25-handoff.1`
- `sourceRevision`: `93601cd899c552c5a2fc1211c57a4fcf63f9b29e` [run]
- LibFuturo revision: `c4bf4345b3b0099f2d3da23cff1f46b856c0ac28` [run]
- Build image: `emscripten/emsdk:7.0.0@sha256:6bd7aef93408b10bf7b36642cb7c91119b302f720b9ec2d20439f73cf07fe894`, `linux/amd64`, run offline [run]
- State size: 95857 bytes in both console configurations [run]
- `saveStates`: `true`, as a probe of the built module found [run]. `saveMedia`: `false`.
- Two builds from this revision on one host gave the same bytes [run]. Other hosts [not shown].

To rebuild, check out `sourceRevision` with a clean tree and run:

```
sh hosts/libfuturo/web/build-provider.sh v1.25-handoff.1 LIBFUTURO_CHECKOUT NEW_OUTPUT
sh hosts/libfuturo/web/proof.sh NEW_OUTPUT LIBFUTURO_CHECKOUT
```

A build from any later commit has another `buildId` and another `candidate.wasm`. The other three files can stay the same, so tell builds apart by `buildId`.

The module needs a host with WebAssembly memory64 [source].

## A provider update orphans saved states

Any provider update orphans saved states. There is no migration.

- The built module refused a state from a second build of the same revision under another version, and that build refused a state from this one [run].
- The pinned player keys each state on `buildId` and reports reason `build` (`examples/browser-player/states.mjs`) [source]. Keep a refused slot and do not
  overwrite it. Its five manual slots are counted per game, not per build, so orphaned states still occupy them [source].

## Limits

- **Session counter.** A session stops after 1,000,000 advances, about 4 h 38 min at 59.826 fps.
  - The stop covers a whole play-through resumed from states, not one sitting: a state saved at the stop restores and cannot advance [source].
  - The count travels in a state. With the count set by hand to 999999 and restored, one advance succeeded and the next returned -1; with 999998, two
    succeeded and the third returned -1 [run].
  - A restore keeps the larger of the live and saved counts, so rewinding gives no advances back [source]. The proof restores those counts only into new
    sessions, so this was not observed on the built module [not shown].
  - The pinned in-process host treats a negative advance result as halted and discards the core [source]. A new load starts at 0 [source].
- **Seal.** A state ends in a SHA-256, which detects damage only. Anyone can edit and reseal a state: one with its build or target field rewritten and resealed
  was accepted [run].
- **Target.** States are bound to the target and do not move between native and wasm64. Only native to wasm64 was run: the module refused 8 states written by a
  native build on the macOS arm64 host that carried the same `buildId` [run]. The reverse direction, a native build refusing a wasm64 state, is [source].
- **Refusals.** Restore status 1 means refused and 3 means too large. In the default configuration, 16 damaged, cut, extended, wrong-console and wrong-content
  states were refused. The session's next capture was unchanged after each, and its next 30 frames matched a session that was offered nothing [run].
- A state is not an in-game save. A player who quits without taking a state loses progress.

## Host duties

- Flush queued audio after a restore; the module cannot reach the host's queue. The pinned player's `restoreState` does not flush by itself [source].
- The pad needs no extra step with the pinned `bridge.c`, which sends the current pad on every advance [source].

## Evidence

| Tier | What was run | Does not prove |
|------|--------------|----------------|
| E0 | Authored fixtures, one macOS arm64 host, Node v26.10.0, both console configurations. After a capture at frame 45, a new module and a second process gave the same 60 frames of picture, left, right and sample counts, and the same capture bytes at the end; in the new module, guest units and machine time matched too. Separately, the module's stereo over 60 frames from load matched a native build of the same adapter in the default configuration, and LibFuturo's `fp run` state check passed [run]. | Anything about a browser, a worker, another host, hardware behavior or any published game [not shown] |

**Capture cost, Node only** (Apple M5 Pro, load average 72.0, 77.8, 70.9, n=1000, 95857 bytes) [run]:

| Call | min | p50 |
|------|-----|-----|
| capture | 0.552 ms | 0.562 ms |
| restore | 0.524 ms | 0.616 ms |

Capture and restore alternated with no frame run between them. The tails vary: across runs of this and earlier builds on this host, p99 ranged from under 1 ms to
tens of ms, and the cause is not established. Do not take any figure here as a worst case. Browser or worker timing is [not shown]. For scale, the pinned page's
rewind takes a capture every 150 ms and keeps up to 80 points [source].

## Open for LibFuturo

The SDK limits ordinary snapshot validity to the same live instance, profile and effective configuration, core build, native state format and successful load
(`libfuturo.h`, the snapshot comment) [source]. Restoring into a later session of this core is therefore a qualification that only LibFuturo can record. We ask
for it, and DuoSpool claims none.
