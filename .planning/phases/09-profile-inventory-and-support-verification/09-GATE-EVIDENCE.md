# Phase 9 Gate Evidence

## Inputs and profile comparison

The Task 2 full gate tested commit `7ed132a6ddda2cc0d1abf2401635e49ad3115b25` plus the working changes to `scripts/check` and `scripts/docs-check`. Their tested checkout SHA-256 values match the workspace files. Ledger entries, fixtures, core sources, and the gate workflow were unchanged from Phase 9 start commit `d6e201c9dcd6738869464d6f37a52c5ce602fb86`.

The corrected comparison capture reports:

- `PROFILE_STARTING_BLOB_MATCH PASS`: `profiles/pce-hucard-2btn/r1.toml` is byte-identical to milestone-start commit `1025f76`.
- `FROZEN_INPUTS_MATCH PASS`: ledger entries, fixtures, `src`, and `.github/workflows/gate.yml` match the Phase 9 start commit.
- `LEDGER_INVENTORY_ROWS_MATCH total=75 supported=15 assumed=55 open=3 deferred=2 PASS`: sorted ID/status pairs match in both directions, with no duplicate IDs.
- `PROFILE_DECISION_FIELDS_MATCH selected=6 open=7 unresolved=LED-IRQ-0001,LED-VID-0002,LED-VID-0003 psg_tick_divisor=open PASS`: all selected values match decision 0002; the seven open fields have no value and preserve their proposal and ledger-reference state. `psg_tick_divisor` remains open.

The six selected values are `media_slot=hucard`, `expansion_port=absent`, `vdc_count=1`, `vpc=false`, `chip_revision=huc6280`, and `input_port1=pad2`. The seven open fields are `io_1000_d6_value`, `io_1000_d7_value`, `lines_per_frame`, `psg_tick_divisor`, `content_byte_order`, `content_copier_header`, and `powerup_policy`.

## Positive and negative controls

The direct control captures preserve the checker output and exit code:

| Control | Exit | Exact output |
| --- | ---: | --- |
| Inventory positive | 0 | `STATUS profile inventory ok` |
| Inventory omitted row | 1 | `PROFILE_INVENTORY_DRIFT` |
| Inventory stale status | 1 | `PROFILE_INVENTORY_DRIFT` |
| README support positive | 0 | `STATUS docs ok` |
| README link-only omission | 1 | Exactly one `DOCS_PROFILE_SUPPORT` violation |

The inventory probe also verified the assumed PSG row's E2 Phase 8 link and the deferred row's reason. The README omission control removes only the Markdown link. Existing supported-list and supported-meaning rules remain active.

The review follow-up adds controls for both URL reference fields, untracked and generated path exclusion, README comment visibility, and symlinked inventory targets. The `profile-inventory-negatives` and `docs-claims-negatives` stages passed after the final edits.

The link-only omission emitted this exact line (tab-separated):

```text
README.md	DOCS_PROFILE_SUPPORT	0	Status must name pce-hucard-2btn@r1, link the inventory target, and preserve its bounded support clauses
```

## Focused timing

Each sample ran sequentially with `/usr/bin/time -p sh scripts/check --stage NAME --timing`. The `real` column is the finer wall-clock measurement; gate `TIMING` rows report whole seconds.

| Stage | Baseline samples (s) | Baseline median (s) | Final samples (s) | Final median (s) |
| --- | --- | ---: | --- | ---: |
| `docs-claims` | 0.27, 0.26, 0.27 | 0.27 | 0.31, 0.32, 0.31 | 0.31 |
| `docs-claims-negatives` | 1.59, 1.58, 1.63 | 1.59 | 1.82, 1.88, 1.86 | 1.86 |
| `profile-inventory` | Not registered | — | 1.30, 1.35, 1.36 | 1.35 |
| `profile-inventory-negatives` | Not registered | — | 0.38, 0.38, 0.42 | 0.38 |

`profile-records` also passed independently: `CHECK profile-records PASS`, `TIMING profile-records 0` (0.06 seconds wall time).

The successful full run emitted these exact new-stage lines:

```text
CHECK profile-inventory PASS
TIMING profile-inventory 1
CHECK profile-inventory-negatives PASS
TIMING profile-inventory-negatives 1
CHECK docs-claims PASS
TIMING docs-claims 0
CHECK docs-claims-negatives PASS
TIMING docs-claims-negatives 2
CHECK RESULT PASS
```

Stage timing uses whole seconds and rounds short checks to 0 or 1. Focused wall-time samples resolve those differences, while one baseline/final full-gate pair is too noisy to support a speedup claim.

## Full gate and environment

Baseline and final both used `/usr/bin/time -p sh scripts/check --timing` with no stage or selftest selector, in a fresh checkout with build outputs absent. Their outcomes and measured details are recorded below; the raw task-local output was temporary.

Baseline input revision: `16429b32a523414c8dd6943f8e28c526f8df9f05`. Final tested input: commit `7ed132a6ddda2cc0d1abf2401635e49ad3115b25` plus only the two Task 2 script changes named above. Both ran on the same arm64 macOS host (macOS 26.6.2), with Apple clang 21.0.0 and `/usr/bin/awk` version 20200816. The exact baseline and final `PATH` values are in `baseline-meta.txt` and `final-meta.txt`; the session PATHs differed, while compiler and awk executable/version matched. Each resolved tool and cold-checkout policy is recorded in those files.

Baseline wall seconds: 451.81

Final wall seconds: 423.35

Full gate delta seconds: -28.46

Both full gates exited 0 and ended in `CHECK RESULT PASS`. The 28.46-second difference is one pair of cold runs and is within full-run noise; it is not evidence of a reliable speedup. The final run's largest measured stages were sanitizers (173 seconds), conformance (77 seconds), and determinism (64 seconds).

An initial isolated attempt used a `git archive` directory without `.git` metadata. The full gate reached the headless and consumer stages, where three checks failed with `HARNESS_ERROR git ls-files failed` and exit 2. No source change was made for that setup issue. I reran from a fresh shared local clone detached at the same Task 1 commit; the corrected clone had the repository metadata those stages require, and its full run passed. The setup failure and correction are recorded here; the raw failed capture was temporary.

## CI coverage and efficiency

The new recurring drift failures are an inventory snapshot mismatch (`PROFILE_INVENTORY_DRIFT`) and a missing or altered README support boundary (`DOCS_PROFILE_SUPPORT`). Both are local stages inside `sh scripts/check`. The existing `gate-gawk` and `gate-mawk` jobs run that full gate under both awk dialects and the required `gate` job requires both results. Those jobs cover the new checks and their awk portability without adding a separate CI job. No hosted CI run occurred.

The new focused checks take under two seconds each by finer wall timing. The full local gate remains dominated by existing conformance, sanitizer, and determinism work; these results do not justify changing CI jobs, adding a cache, or weakening distinct checks.

## Code review follow-up

The initial code review found five robustness defects (see [09-REVIEW.md](09-REVIEW.md)). After correcting them, the repository inventory still matches its generated snapshot, `sh scripts/profile-inventory --check` and `sh scripts/docs-check` both pass, and these focused stages pass:

```text
CHECK profile-inventory-negatives PASS
CHECK docs-claims-negatives PASS
```

A complete local `sh scripts/check --timing` run on the review-fix working tree exited 0 and ended with `CHECK RESULT PASS`. The sum of the stage timing rows was 451 seconds; the slowest stages were sanitizers (187 seconds), conformance (81 seconds), and determinism (67 seconds). After adding the per-finding fix record, a second complete run also exited 0 and ended with `CHECK RESULT PASS`; its stage sum was 469 seconds, led by sanitizers (199 seconds), conformance (82 seconds), and determinism (65 seconds). Both runs were local workspace checks, not hosted CI. The second run is the latest pre-disposition gate. Their durable outcomes and timings are recorded here; the raw logs were temporary.

The added checks distinguish recurring failure classes without adding CI jobs: local path-only references cannot drift through untracked/generated files, external references remain inert, comments cannot satisfy visible support policy, and symlink targets cannot escape the project root. Their contribution is confined to the existing profile inventory and docs negative-control stages; no separate timing baseline or CI change is warranted. The review fixes and per-finding record are in [09-REVIEW.md](09-REVIEW.md), [09-REVIEW-FIX.md](09-REVIEW-FIX.md), and [09-REVIEW-DISPOSITION.md](09-REVIEW-DISPOSITION.md).

## Plan prohibition dispositions

The support-claim prohibition is test-verified: `profile-inventory` preserves the ledger's original status and evidence fields, while `docs-check` requires the bounded support wording and its negative-control stage verifies the omission failure. E0/E4 limits and the hardware-accuracy and broad-compatibility disclaimers are checked in the existing gate.

The rights prohibition is judgment-verified under the project policy in `AGENTS.md`: a link or digest is a reference, not redistribution permission. The inventory and verification record contain references and descriptions, not source or fixture payloads; the Phase 8 record leaves manual publisher, edition, scan origin, and redistribution rights unknown and states that no manual scan, page image, or copied manual text was added. No redistribution authority is claimed or exercised.

## Final pre-commit gate

After the plan dispositions, Phase 8 verification refresh, and milestone status updates, `sh scripts/check --timing` exited 0 and ended in `CHECK RESULT PASS`. All 67 timing stages passed with a summed stage time of 414 seconds; the conformance and sanitizer stages passed in 75 and 172 seconds. This was a full local gate, not hosted CI. No implementation source changed after the earlier review-fix gate runs.

After the milestone audit, rolling-roadmap refresh, and milestone index/state updates, an additional full `sh scripts/check --timing` run exited 0 and ended in `CHECK RESULT PASS`. All 67 timing stages passed with a summed stage time of 479 seconds; conformance took 79 seconds, sanitizers 215 seconds, and determinism 64 seconds. This is a local closeout confirmation, not hosted CI.

## Phase verification gates

- Nyquist validation found no uncovered requirement: both plan tasks have automated checks, all required stages pass, and no human UAT or new test file is needed. [09-VALIDATION.md](09-VALIDATION.md) marks both tasks covered and records zero gaps.
- The security register has five threats: four mitigated and one low-severity toolchain risk accepted in the phase plan and recorded in [09-SECURITY.md](09-SECURITY.md). All are closed for this audit; `threats_open: 0`, ASVS level 1.
- Prior Phase 7 verification declares no requirement-linked executable tests. Phase 8 verification references the PSG raw-PCM judge and positive/divisor-3 cases. The latest full gate's `conformance` stage passed in 82 seconds after the review fixes, covering the Phase 8 audio cases; no separate duplicate regression run was needed.
- The configured UI-review hook was not applicable: Phase 9 has no UI specification, frontend source file, or user-facing interface change. No UI surface was modified.
