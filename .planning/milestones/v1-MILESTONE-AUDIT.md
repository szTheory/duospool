---
milestone: v1
audited: 2026-12-01
status: tech_debt
scores:
  requirements: 48/48
  phases: 8/8
  integration: 14/14
  flows: 6/8
gaps:
  requirements: []
  integration: []
  flows: []
tech_debt:
  - phase: milestone
    items:
      - "Stage inventory is not fail-closed: deleting a run_stage line in scripts/check still prints CHECK RESULT PASS; the 65-stage floor lives only in docs/ci-timings-final.tsv for ci-projection; --selftest (228 mutations) is not run in .github/workflows"
      - "CI evidence predates Phase 6: last hosted run 43608553480 (58 stages); HEAD has 65; the 7 new stages, the pkgconf install and the release preset have never run on a hosted runner; branch is unpushed; staged.yml cannot run until on the default branch; the 540 s projection has zero margin"
      - "Linux proof is an emulated one-off container run, README says it runs on Linux and macOS"
      - "Public-boundary digest equality is pinned in the gate for ds_proto only; psg_tone has only a PCM structure check; duospool_input_push is not used by consumer/main.c"
      - "Shipped -O2 build is cross-checked against the Debug gate build for only 2 fixtures (ds_proto, psg_tone)"
      - "No video or trace sink in the public header (by design, 06-CONTEXT); VID-06 and CORE-06 are reachable only through the installed duospool-run binary; semantic judges run in-tree only"
      - "Runner host code (main.c, artifact.c, verify.c, dsv1.c) is never under ASan/UBSan or fuzzed"
      - "Outcome names duplicated in consumer/run-cli.sh, scripts/run-check and scripts/outcome-sync; outcome-sync --names checks only ds_runner"
      - "Evidence-tier policy docs/decisions/0008 is still proposed-default while 15 ledger entries are supported at E1 under it"
      - "SUMMARY frontmatter requirements-completed lists only 22 of the 48 requirement IDs; every requirement is passed in its phase VERIFICATION.md and ticked in REQUIREMENTS.md"
      - "Default profile bindings are literals in six places (consumer, run-cli.sh, api_test.c, fuzz target, run-check, consumer-proof); a new open profile field fails them loudly"
      - "tests/fuzz/regress/MANIFEST is header-only; the crash-to-regression path is proved with planted inputs only"
      - "CORE-05 snapshot/restore has no host-facing path (core and conformance only); the public boundary emits no run record"
      - "Full-history scripts/audit-history . exits 1 on 3 TEXT-PATTERN home-path-mac hits (invented path <invented-home>/lab quoted in Phase 6 docs); scripts/audit-history.allow gained one allowance in 2b094dd that needs owner review"
      - "Info review items open: Phase 2 IN-01..IN-03, Phase 3 core IN-01 (constants duplicated across four core files), Phase 6 review info items (dsr_dsv1_done magic check, pkg-install viol counter, fixed 4096-record PSG sink, linux-repro mutable ubuntu tag)"
      - "Phase 6 WR-02 closure is partial: identity table is not required to be expected=yes"
  - phase: 06-headless-runner-installed-consumer-proof-and-staged-verifica
    items:
      - "INTG-01 is reproducible-case form: LibFuturo side assumed, contract access deferred (decision 7); LFM-04 pins a conformance case, not a header function"
      - "First CI run and first staged.yml run are owner hand-offs"
---

# v1 Milestone Audit

**Status: tech_debt.** No blockers. All 48 requirements are satisfied, all eight phases are verified `passed` at HEAD, and the integration check found 14 of 14 expected cross-phase connections wired. The evidence tier throughout is E0 (repeatability and negative controls) with E1 documentary entries for the 15 supported ledger entries; no accuracy, speed or compatibility claim is made.

Phases 1 to 5.1 were re-verified on 2026-12-01 because Phase 6 changed files they cover (their reports had gone stale). All re-verifications passed.

## Requirements (3-source cross-reference)

| Source | Result |
|---|---|
| REQUIREMENTS.md traceability | 48/48 `[x]`, all mapped to a phase, all Complete |
| Phase VERIFICATION.md tables | all 48 IDs reported satisfied in their owning phase |
| SUMMARY frontmatter `requirements-completed` | lists 22 of 48 (bookkeeping gap, recorded as tech debt; not a coverage gap) |

No orphaned and no unsatisfied requirement.

## Phases

| Phase | Verification | Notes |
|---|---|---|
| 1 | passed (6/6) | re-verified |
| 2 | passed (5/5) | re-verified |
| 3 | passed (5/5) | re-verified |
| 4 | passed (5/5) | re-verified; sprites in 4.1 |
| 4.1 | passed (22/22) | re-verified |
| 5 | passed (79/79) | re-verified; LFO in 5.1 |
| 5.1 | passed (33/33) | re-verified |
| 6 | passed (5/5) | INTG-01 ticked by the verifier per D-264 |

## Integration

Six end-to-end flows complete (fixture to ledger to README; content to boot to verdict to manifest to `--verify`; `.dsin` to input push to pad verdicts; video and audio to artifacts and sinks; source to install prefix to relocated consumer; fuzz crash to promote to replay as a mechanism). Two flows are partial for missing evidence, not breakage: gate to CI at HEAD (never run on a hosted runner since Phase 5.1) and snapshot/restore to a host (no host path by design). Full gate (413 results pass, 33 controls RED_OK) and full selftest (228 PASS) were green at HEAD before the audit.

## Tech debt

See the YAML list above. The items most worth acting on first: push and observe the first hosted CI run (including the 540 s critical path), make the stage inventory fail closed, and settle decision 0008 and the `audit-history.allow` review.
