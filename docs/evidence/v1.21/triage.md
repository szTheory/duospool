# Owner-library triage: counts only

This note classifies the owner's private HuCard library run into a closed set before any
count or ranking. All evidence is tier E0: repeatability of one build on one private input.
The property proved is that every row of one private sweep report is placed into exactly one
class by a pure classifier, and that the counts below follow from that placement. It describes
what this checkout did, not hardware behaviour. No hardware oracle is used, and no claim about
any title's behaviour is made. A green classification is not a statement that any behaviour
matches hardware.

## Identity

| Input or artifact | Identity |
| --- | --- |
| DuoSpool source revision | `52640f15f7d24e55de3e90e388fb6bf9b215f401` |
| Host | Darwin arm64 |
| Date | 2026-12-20 |
| Classifier | `scripts/lib/triage-rules.awk` at `05cc56aa` (the revision that added the uniqueness rule) |
| Aggregate minimum group | 3 |

The machine sources (core and runner) are this revision. This phase changes the private run
scripts, the documentation and the gate fixtures; no core or runner C source changes.

## Method

The denominator is the private owner-local sweep report of 81 rows, one row per content file
in the private library. The report is never committed. Each row carries a rung, a reason, the
flags the ladder observed, an unmodelled signature, a neutral id and the member size the
private manifest declares. The pure classifier `scripts/lib/triage-rules.awk` places each row
into exactly one of `content_refused`, `definitional_rung_miss`, `harness_watchdog`,
`real_divergence`, or `pass`, before any count is taken. A row with no gap is `pass`. A refused
row whose reason is `load.empty` is `harness_watchdog` when the manifest member is non-empty
(the content exists, so the loader received nothing) and `content_refused` when the member is
zero bytes. A row that stops short of a rung is `definitional_rung_miss`. `real_divergence`
requires a probe artifact that names the row and its full unmodelled signature; with no probe
no row is a real divergence.

The counts output carries no id, path, member size or hash. A privacy linter refuses each on
the counts stream, and the gate proves the linter can go red.

## Counts

| Class | Titles |
| --- | --- |
| `harness_watchdog` | 42 |
| `definitional_rung_miss` | 18 |
| `content_refused` | 0 |
| `real_divergence` | 0 |
| `pass` | 21 |

The failure classes and `pass` partition every row: 60 rows carry a gap and 21 have none, so
the completion line is `classes=2 titles=60 suppressed=21`. `content_refused` and
`real_divergence` are empty. No class is ranked by size and no share is stated.

## The harness finding

The largest group is not a content refusal and not a core failure. At the report revision the
extraction block selected the ROM with `find <dir> -type f | head -n 1` and wrote the helper's
success log inside the same temporary directory. The helper prints nothing on success, so that
log is zero bytes. On a fresh extraction the first file was the zero-byte log, the loader
received an empty file, and the row was refused `load.empty`. The manifest member is
non-empty, so the classifier places the 42 refused rows in `harness_watchdog`: the content
exists and the loader received nothing. The fix replaced the first-file selection with the
known member path and moved the helper log outside the extraction tree. The fault was in the
harness extraction, not in the content and not in the core.

## Suppressed leads

The classifier counts a lead as an unmodelled signature that appears in exactly one report row
and in no passing row. Five signatures meet that rule. Each is a candidate for a future probe,
not a class, and none is identified here; a group below the minimum of 3 is suppressed.

## Limits

The owner library is private: it is not redistributed and cannot be reproduced by others. The
note reports classification counts only, and a group below the minimum is suppressed, so the
published counts do not identify any title. It says nothing about whether any title's
behaviour matches hardware; it is a repeatability record for one build on one private input,
not a claim about any title.

## The prior record

The prior placement counts in [the owner-library baseline placement note](library-aggregate.md)
are preserved. This note adds a classification; it does not replace or re-baseline that record.

## Vocabulary stability

The baseline vocabulary is one closed set, and it extends rather than forks. The
SuperGrafx and Super CD-ROM² work is a direction, not an approved milestone; it
would add observations and descriptors to that one set — the existing six
observations keep their meaning — and would never define a second vocabulary. A later milestone that introduced its
own observation names would contradict both this note and the rule the planning
notes record, so the same six observations and the same descriptor discipline are
expected to carry forward.

## Related

- `docs/evidence/v1.21/reference-diff.md` — the differential disposition the leads come from.
- `docs/compatibility-baseline.md` — the maintainer guide.
