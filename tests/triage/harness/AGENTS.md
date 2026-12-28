# Agent notes for tests/triage/harness

This directory documents the `triage-harness` stage. It holds no run-time fixture: the stage
builds its extraction tree in `$tmp` on every run, with the zero-byte helper log created
first and a fixed non-empty `game.pce` second. Never paste an owner title, path, member size,
digest or id from `.local/` or `.planning/` into this directory.

`EXPECT` names the three controls and the code each prints when it goes red. The stage reads
it, so adding a control without an `EXPECT` row fails the stage.

Run the focused stage, not the full gate, while editing here:

```sh
sh scripts/check --stage triage-harness
```
