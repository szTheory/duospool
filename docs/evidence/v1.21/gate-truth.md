# Gate truth: the configured command, its timeout, and a red/green control

This note records the configuration and the red/green control behind the GSD phase regression gate (GATE-01, GATE-02). All evidence is tier E0: repeatability of one build on one input. The property proved is the gate's own configuration and behaviour across the two revisions this note records (the phase-55 control and the phase-57 measurement): the configured command is the full local gate, it exits 1 on a deliberately broken tree, it exits 0 once the break is reverted, and its configured timeout sits above a measured full run. It describes what this checkout did, not hardware behaviour. No hardware oracle is used, no title is named, and no accuracy or compatibility statement is made. A green result is repeatability, not accuracy: this note records one green run of the tree, which is a single observation rather than a repeated one, and it is not a statement about hardware.

## Identity

| Input or artifact | Identity |
| --- | --- |
| Revision | cb3efdf7c0adf1eb0aeeed7de496b225b355a31c |
| Host | Darwin arm64, macOS 26.6.2 |
| Date | 2026-12-18 |
| C compiler | Apple clang 21.0.0 (clang-2100.1.1.101) |
| cmake | 4.4.3 |
| ninja | 1.13.2 |
| ca65 / ld65 | V2.18 |

Both the red run and the green run were made from the revision above. The break was applied only in the working tree and reverted before the green run; it was never committed.

## Configured command and timeout

The GSD gate reads two values from the private planning config:

- `workflow.test_command` is `sh scripts/check`, the full 93-stage local gate.
- `workflow.test_gate_timeout` is 2100 seconds.

The GSD gate normalizes the command (`normalize-test-command`, a no-op for this string) and runs it as `run-with-timeout "$workflow.test_gate_timeout" -- bash -c "$workflow.test_command"`. The red run below used the same command string through `bash -c`; the green run ran `sh scripts/check` directly. Neither run exercised the timeout wrapper, so this note is evidence about the command, not about the wrapper.

## Parity with CI

The configured command and the `Gate` step of `.github/workflows/gate.yml` are the identical string. The `Gate` step of `.github/workflows/gate.yml`, at line 120, runs:

```yaml
      - name: Gate
        if: env.GATE_DOCS_ONLY != 'true'
        run: sh scripts/check
```

CI therefore enforces the same baseline independently of the GSD workflow. The commit that introduced that line is:

Commit: 8a9b79c49c6a84d9d766b0b06f6652386ff2620d

## Measurement

A full run at revision `9af9058bee9daa84aff5703cccdaf434c4b77f82` (the phase-57 tree, 93 stages), on a warm tree (incremental, not a cold-tree measurement), produced:

| Measure | Value |
| --- | --- |
| Measured wall clock | 1023.54 s |
| User seconds | 806.59 s |
| System seconds | 239.15 s |
| Doubled | 2047.08 s |
| Rounded | 2100 |
| Floor | 900 |
| Configured timeout | 2100 |
| Stage count | 93 |
| Date | 2026-12-19 |
| Host | Darwin arm64 |
| Load average | not captured for this run |

This is the run recorded in `build/gate/phase57-green2.time`; the transcript is `build/gate/phase57-green2.log`. The red/green control below is the phase-55 control at the revision in the identity table.

The configured timeout is `max(900, ceil(2 x measured / 60) x 60)`: the measured wall clock is doubled, rounded up to the next whole minute, and floored at 900 seconds. The doubling is policy, not a measured fact: it is margin for a slower host or a cold build tree, neither of which this note measures. Load averages were not captured for this run; the host was in use, so 1023.54 s is not a quiet-host baseline.

## Red run

From the revision above, with one SPDX header line removed from a tracked source file, the configured command string was run through `bash -c`:

```sh
bash -c "$(gsd_run query config-get workflow.test_command --raw)"
```

The `licences` stage fails, but the gate does not stop there: `run_stage` records the failure and continues, so every later stage still runs and the gate exits 1 at the end. This partial excerpt from `build/gate/phase55-red.log` shows the first failure and the end of the run:

```
CHECK licences FAIL
    include/duospool/duospool.h	SPDX_HEADER_MISSING	0	include/duospool/duospool.h
...
CHECK pcm-diff PASS
CHECK RESULT FAIL
```

The `public-api` stage, much later in the gate, also failed (`API_HEADER_CHANGED`) as a direct consequence of editing the header; both failures disappeared once the file was reverted.

Exit status: 1, saved in `build/gate/phase55-red.exit`; the full transcript is `build/gate/phase55-red.log`.

## Green run

From the same revision, after the break was reverted:

```sh
sh scripts/check
```

The full 91-stage gate at that revision ends green:

```
CHECK RESULT PASS
```

The measured wall clock of this green control was 780.69 s, recorded in `build/gate/phase55-green.time`; the transcript is `build/gate/phase55-green.log`. Exit status: 0, derived from the `CHECK RESULT PASS` last line and the gate's exit path.

## Note on the docs check

`scripts/docs-check` scans nine evidence notes (v1.7 bounded-sweep, v1.8 preview-speed, v1.8 preview-release, v1.19 preview-release, v1.21 baseline, v1.21 homebrew, v1.21 library-aggregate, v1.21 reference-diff, v1.21 triage). This note is outside that list, so its own assertions below are unenforced by the gate. It records no owner path, names no title, and records no owner-content hash.
