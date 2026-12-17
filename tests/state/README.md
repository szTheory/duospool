# Save-state tests

All evidence here is tier E0: repeatability of the same build on the same input. It is no statement about accuracy or compatibility, and no
claim is made that a state file written on one platform loads on another.

## The golden rows

`golden.tsv` holds reference digests. `state_golden.c` computes them and `scripts/state-golden` compares them, in the gate stages
`state-golden` and `state-golden-negatives`. A change to emulation behaviour or state layout that reaches these rows turns the gate red until
the matching version is bumped and new rows are recorded.

A row is `kind fixture console identity envelope serial epoch digest`, tab separated, with `-` in a column that is not part of its key.
The key is every column except the digest. `identity` is the SHA-256 of the content id followed by the profile hash.

| Kind | Digest of | Keyed on | If it drifts, bump |
|------|-----------|----------|--------------------|
| `layout` | the state header (epoch, profile, content and carry length blanked), the total size, the carry and core offsets, the region table | envelope, serial | `DS_STATE_ENVELOPE_VERSION` or `DS_SERIAL_VERSION` |
| `output` | video and PCM bytes, machine time and one guest byte over eight frames of a core instance the tool drives itself | identity, epoch | `DS_BEHAVIOUR_EPOCH` |
| `state` | the core snapshot of that instance | identity, epoch, serial | `DS_BEHAVIOUR_EPOCH` or `DS_SERIAL_VERSION` |
| `adapter` | the carried record, frame index, machine time and pad mask after five `retro_run` calls | identity, envelope, serial, epoch | `DS_STATE_ENVELOPE_VERSION` |
| `fields` | the name, offset and width of every entry of the header and carry field lists in `ds_state.h` | envelope | `DS_STATE_ENVELOPE_VERSION` |

In the `fields` row a renamed entry or a split range in either list counts as drift, even when no file byte moves.

`output` and `state` run no adapter code, so an envelope bump never leaves them without a way to record.

A change to the adapter's frame-loop semantics requires an envelope bump.

## The limit

Only what `consumer-io` and `spr-basic` reach, in the TurboGrafx-16 and PC Engine console modes, is covered. In particular, the pending
line record that both fixtures carry holds no pixels. A change to a pixel-bearing carry, or to any behaviour the two fixtures do not reach,
passes these stages: the developer has to notice it and bump deliberately.

The rows also miss these:

- The carry list describes the record for the field test. The codec, the adapter and the core do not read their offsets from it, so a record
  layout change is seen only through the `output` and `adapter` rows, where the fixtures write values that differ.
- The widths in the header list are literals; the offsets are the macros the codec reads and writes with.
- No row covers how the trailing SHA-256 is computed or which values admission accepts. A change there can refuse older states with every
  stage green: bump the envelope version deliberately.
- A change to how the profile hash is computed shows up as missing rows that can be recorded with no bump: bump deliberately.

A row's identity changes when a fixture or a binding changes. A behaviour change made in the same commit as a fixture or binding edit is
therefore not caught. Commit the two apart.

## Recording

1. Make the change and bump the version named in the table above.
2. `sh scripts/check --stage state-golden` builds the tool and reports `GOLDEN_ROW_MISSING` for the new keys.
3. Record them:

   ```sh
   sh scripts/state-golden record --tool build/gate/hosts/libretro/state_golden \
     --rom build/gate/fixtures/consumer-io.pce --rom build/gate/fixtures/spr-basic.pce
   ```

Rows are append-only. `record` adds missing keys, refuses a changed digest under an existing key and never rewrites a line. `check` compares
every row of every committed copy of `golden.tsv` with the working file, so a row that was ever committed cannot be changed or removed. It
needs the full git history; a shallow clone is an error.
