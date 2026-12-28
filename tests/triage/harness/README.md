# Triage harness extraction control

Authored, public-safe fixture for the `triage-harness` gate stage (plan 61-02). The stage
builds a fresh extraction directory at run time: the helper's success log, zero bytes, and a
non-empty ROM member. It then models the two selections:

| selection | command | result |
|-----------|---------|--------|
| report revision | `find "$dir" -type f \| head -n 1` | the zero-byte helper log (the report host's order) |
| current | the member path the manifest names | the non-empty ROM member |

POSIX leaves `find` order unspecified, so the stage does not assert a traversal order. It
models the report host's result instead. The report revision wrote the helper log inside the
extraction tree, so the first file was the log, not the ROM. A loader handed a zero-byte file
refuses `load.empty`; with the real member size from the manifest that row is
`harness_watchdog` (the content exists, so the loader received nothing), never a content
refusal or a title outcome. The stage requires that class and goes red if the zero-byte
selection is accepted as a title outcome. It also deletes the classifier's `load.empty`-non-empty
rule from a copy and requires the row to become unclassified, so the class it asserts is
guarded by a rule a control can remove.

Only `zero-not-title-outcome` is a red-capable control. The two selections above are values the
stage itself assigns, so asserting them would only fail if `head` or `printf` were broken; that
would be a tautology, not a control. The classifier outcome is the behavior that can regress, and
it is what the stage asserts.

No owner title, path, member size or hash is present here. The stage writes its own fixed
`ROM` bytes into `$tmp`; nothing tracked is created.

## The one documented command

```sh
sh scripts/check --stage triage-harness
```

## Files

- `EXPECT` — `control<TAB>code`, the distinct red signal the extraction control prints.
