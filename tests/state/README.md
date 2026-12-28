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
| `layout` | the state header (epoch, profile, content and carry length blanked), the total size, the carry, filter and core offsets, the region table | envelope, serial | `DS_STATE_ENVELOPE_VERSION` or `DS_SERIAL_VERSION` |
| `output` | video and PCM bytes, machine time and one guest byte over eight frames of a core instance the tool drives itself | identity, epoch | `DS_BEHAVIOUR_EPOCH` |
| `state` | the core snapshot of that instance | identity, epoch, serial | `DS_BEHAVIOUR_EPOCH` or `DS_SERIAL_VERSION` |
| `adapter` | the carried record, frame index, machine time, pad mask and the two-channel DC-blocker state after five `retro_run` calls | identity, envelope, serial, epoch | `DS_STATE_ENVELOPE_VERSION` |
| `fields` | the name, offset and width of every entry of the header, carry and filter field lists in `ds_state.h` | envelope | `DS_STATE_ENVELOPE_VERSION` |

In the `fields` row a renamed entry or a split range in any of the three lists counts as drift, even when no file byte moves.

The state file is a 96-byte header, 2,792 carry bytes, a 12-byte filter region at offset 2,888 (the two DC blockers: an `int32` Q16
accumulator and an `int16` previous input per channel), the core snapshot, then the SHA-256. The filter region is named in
`DS_STATE_FILTER_FIELDS`, so the `fields` row sees it and the codec's save comparison covers every field.

`output` and `state` run no adapter code, so an envelope bump never leaves them without a way to record.

A change to the adapter's frame-loop semantics requires an envelope bump.

## `rows=` and `judged=`

`scripts/state-golden` prints `GOLDEN_OK rows=<n> judged=<m>` (and `GOLDEN_RECORDED added=<k> rows=<n> judged=<m>` when recording).
`rows=` is the table's data-row count, where a comment or a blank line is not a data row; `judged=` is the number of rows the tool
printed. They differ because the table is append-only across envelope versions while the tool prints only the current envelope's
rows: after the envelope-2 bump the table holds 22 rows and the tool prints 15 of them, so the marker is `rows=22 judged=15`. The
seven appended rows are the four `adapter` rows, the two `layout` rows and the one `fields` row re-keyed on envelope 2; the `output`
and `state` rows do not change. The `state-golden` stage requires both numbers, and the `table-row-dropped` control shows the count
is table-derived (`rows=21 judged=15` on a scratch table with one old row removed).

## Floors

`floors.tsv` records, for every fixture, console and property, whether that property is required. The four properties are
`nonblank` (the video records hold at least one non-black colour), `video_varies` (one display record holds at least two distinct
colours), `nonzero` (at least one PCM frame holds a non-zero channel) and `audio_varies` (the PCM peak-to-peak is at least 2).

These are liveness/structural checks on DuoSpool's own video record format and PCM sink, following the `first_display` STRUCT
precedent. They are E0 like the rest of this directory: they say the recorded fixture painted and sounded in this build, not that
it is emulated accurately, and no accuracy or compatibility claim is made.

The table holds one explicit row per fixture times console times property, with no wildcard and no default. A flag of 1 makes the
property required: `state-golden` fails with its `GOLDEN_FLOOR_BLIND`, `GOLDEN_FLOOR_FLAT`, `GOLDEN_FLOOR_SILENT` or
`GOLDEN_FLOOR_CONSTANT` code when the observation misses it. A flag of 0 means "not required", never "must be false", so a fixture
that starts painting or sounding later still passes. A property with no row, or a row with no observation, is
`GOLDEN_FLOOR_UNDECLARED`.

The flags are set by hand from `docs/evidence/v1.20/floor-measurement.md`; the tool reports observations only and never records the
table. `video_varies` is judged per display record and `audio_varies` is peak-to-peak, so a constant DC offset does not count as
sound. The flag values are not pinned by a gate control: weakening a required flag to 0 is caught in review against the measured
table, not by the stages (accepted risk R-50-01). The `state-golden-negatives` stage exercises every code with a source mutant or a
scratch table.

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
