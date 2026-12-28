# On-screen failure path: a black screen and a failed run

This note records the measurement behind the adapter's player message (SESSION-03). All evidence is tier E0: repeatability of one
build on one authored, no-paint probe. The property proved is the adapter's own message policy: a screen that stays black for about
five seconds, or a failed run, asks the host to show one fixed message, once, through the interface the host offers. It is not a
statement about audio or video fidelity, and not that any host renders the message. No hardware oracle is used, no title is named,
and no claim about a game or a host is made.

## Identity

| Input or artifact | Identity |
| --- | --- |
| Revision | 71b4c03c9694f885d7a11c8a74a0fb09c9349605 |
| Host | Darwin arm64, macOS 26.6.2 |
| Date | 2026-12-18 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| ca65 / ld65 | V2.18 |

## The run

From a checkout at the revision above:

```sh
sh scripts/check --stage libretro-message
```

The stage assembles `tests/sweep/probe.s` with no defines (the probe paints nothing and makes no sound), compiles
`tests/libretro/black_message.c` with the gate warning flags, and runs it in the live and forced modes. It also boots the painting
`consumer-io.pce` fixture. It ends green:

```
CHECK libretro-message PASS
LIBRETRO_MESSAGE_STAGE ok modes=5 controls=4 digest=equal
```

`modes=5` counts the two live black runs (`black-ext`, `black-basic`), the painted run, the forced run-failure run (`run-fail`) and
the forced long run (`run-fail-long`). `controls=4` counts the three source mutations and the long-run check, all judged.
`digest=equal` is the no-paint digest comparison below.

## The message and its threshold

The test drives the real `retro_run` path through the fake host in `tests/state/state_host.h`, which records each message call. On
the no-paint probe it sees zero messages after 299 completed runs and exactly one after two more (301). The message is a one-shot at
300 completed runs, about five seconds at 59.826 fps, so a slow boot is not called a failure. The 60-run ERROR log line is a
separate one-shot and is unchanged; the two are different audiences and different thresholds.

Two fixed texts are used, one per fact. Neither carries a path, a state value or a cause:

- Black screen: `DuoSpool: no picture after five seconds. The game may not be starting. See the log.`
- Failed run: `DuoSpool: the emulator stopped this run. See the log.`

The adapter prefers `RETRO_ENVIRONMENT_SET_MESSAGE_EXT` and falls back to `RETRO_ENVIRONMENT_SET_MESSAGE`, the two-call order the
state refusals already used. When the host offers message interface version 1, the recorded extended message carries `duration=4000`,
`priority=2`, `level=RETRO_LOG_WARN`, `target=RETRO_MESSAGE_TARGET_ALL`, `type=RETRO_MESSAGE_TYPE_NOTIFICATION` and `progress=-1`.
When it does not (`black-basic` sets the version to 0), the recorded basic message carries `frames=240`. Both modes judge the whole
string, not a substring.

## The painted case

`consumer-io.pce` paints a solid screen, so `g.max_nonblack` is nonzero. The painted mode runs 301 frames (past the 300-run
threshold) and requires zero messages, so the `g.max_nonblack == 0u` half of the notice condition is exercised in both directions.
`tests/libretro/notice-any-frame.rule` deletes that condition; the painted mode must then exit 1 with
`BLACK_MESSAGE FAIL reason=unexpected-message`, proving a working game is not nagged.

## The controls

All mutations are applied to scratch copies of `hosts/libretro/libretro.c` and `hosts/libretro/state.inc`; a mutant that does not
compile, or that leaves the file unchanged, is a broken control.

- `tests/libretro/no-black-message.rule` deletes the one black call. The same test then exits 1 with
  `BLACK_MESSAGE FAIL reason=no-message`, so the test cannot pass by doing nothing.
- `tests/libretro/force-run-fail.rule` anchors the unique post-run fallback comment (the run call itself occurs twice, so it is not
  the anchor) and replaces its opening with `status = 1u; /*`, forcing the failure branch on the first run. The test then exits 0
  with `BLACK_MESSAGE ok mode=run-fail`, so the run-failure message is proven without manufacturing a real run failure.
- `tests/libretro/notice-any-frame.rule` deletes `g.max_nonblack == 0u`; the painted mode then exits 1 with
  `BLACK_MESSAGE FAIL reason=unexpected-message`.
- The forced-failure mutant also runs 301 frames in `run-fail-long` mode: it must still show exactly the run-failure text, so the
  black notice is proven suppressed once a run failure has been reported.

## Digest identity

The message is a host call, not a draw. The live module and the `no-black-message` module are compiled from the same line
(`cc -std=c11 -pedantic -Wall -Wextra -Wconversion -Wshadow -Werror -fwrapv -fPIC -shared -DDS_LIBRETRO_TEST`, the four include
paths, the adapter source, `hosts/libretro/ds_state.c`, `build/gate/libduospool.a`) and each is run over 400 frames, so the notice
fires at 300 inside the measured window:

```sh
build/gate/hosts/libretro/libretro_harness --digest --core build/evidence/on-screen-failure/live.module \
    --rom build/evidence/on-screen-failure/probe.pce --frames 400
build/gate/hosts/libretro/libretro_harness --digest --core build/evidence/on-screen-failure/nomessage.module \
    --rom build/evidence/on-screen-failure/probe.pce --frames 400
```

Both runs print the same values:

```
frame_digest=1ddb62dca82feef250dc763ac731427b7c3677a2e7d318c338207ce2b7394211 audio_digest=182b1be4695c4d83741820dbe744b0cd259bcc58f2fd7e4703cb28b50d5c9200
```

The probe makes no sound, so `nonzero_samples=0` and the audio digest is over silence; the equality still proves the message call
moves no delivered byte. The committed `tests/platform/digests.tsv` did not move (`git diff --exit-code -- tests/platform/digests.tsv`
is clean), and no state format or envelope changed: the change is one helper extraction and two one-shot calls.

## Note on the docs check

This note is not in the `scripts/docs-check` scanned list, like the other v1.20 notes. That is why it records a 64-hex digest and a
`build/` command block without the allowances those rules would need.
