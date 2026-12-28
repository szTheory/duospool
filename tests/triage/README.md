# Triage classifier tests

Authored, public-safe fixtures for `scripts/lib/triage-rules.awk` (the pure closed-set classifier of
plan 61-01) and the `triage-classify` gate stages. No owner title, path, member size or hash is
present here: the ids are `t001`..`t007`, the paths are invented `fixtures/triage-*.zip::*.pce`
names, and the sizes are the declared fixture sizes.

The classifier places every private `SWEEP_REPORT` row into the closed set
(`content_refused`, `definitional_rung_miss`, `harness_watchdog`, `real_divergence`) or `pass`
before any count is taken. This directory proves the rules on seven authored rows:

| id | rung | member size | class |
|----|------|-------------|-------|
| `t001` | `refused(load.empty)` | 262144 | `harness_watchdog` (the content exists, so the loader received nothing) |
| `t002` | `refused(load.empty)` | 0 | `content_refused` (the content is empty) |
| `t003` | `none` | 262144 | `pass` (no gap; shares its unmodelled signature with `t004`) |
| `t004` | `vdc_programmed` | 262144 | `definitional_rung_miss` (a rung miss whose signature is shared) |
| `t005` | `refused(load.size_unsupported)` | 262144 | `content_refused` (a non-empty `load.*` refusal that is not `load.empty`) |
| `t006` | `error(core.fault)` | 262144 | `harness_watchdog` (a non-loader early exit) |
| `t007` | `bounded_deterministic` | 262144 | `definitional_rung_miss` with the one unique lead |

A lead is a full unmodelled signature that appears in exactly one report row and in no pass row.
`t003` and `t004` share a signature, so that signature is not a lead; `t007`'s signature appears
once and is not a pass signature, so it is the one lead. The class line reports `leads=1` and
`lead=probe@0x40`. `real_divergence` needs a probe artifact that names a row and its full
signature; without one no row is a real divergence.

## The one documented command

```sh
sh scripts/check --stage triage-classify
sh scripts/check --stage triage-classify-negatives
```

The first runs the classifier over `report.tsv` and `sizes.tsv`, asserts the exact counts and runs
the privacy linter. The second deletes one rule at a time (the `load.empty`-non-empty rule, the
zero-byte rule, the `pass` rule, the lead rule, the lead-uniqueness rule, the other-`load.*` rule,
the non-load rule, the `real_divergence` rule and the privacy rules) and requires the matching code
from `EXPECT`, so a deleted rule cannot leave a class unguarded. It also proves the probe gate (a
probe that names only a shared first token matches no row) and that a malformed input row exits 2
with nothing on stdout.

## Files

- `report.tsv` — the authored `SWEEP_REPORT` (header, column row, seven data rows).
- `sizes.tsv` — `id<TAB>member_size`, one row per report id.
- `EXPECT` — `rule<TAB>code`, the distinct red signal each control must produce.

The owner-local wrapper `scripts/triage-classify` reads the private report and manifest, checks the
manifest hash the report header names, builds the real size table with `scripts/lib/unzip-member.pl
--list`, and prints counts only; it is never run by the gate.
