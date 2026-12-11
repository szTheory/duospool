---
phase: 19-synthetic-fixtures-and-conformance
plan: 01
subsystem: testing
tags: [conformance, fixtures, mapper, banksig, oracle, controls, ledger]

# Dependency graph
requires:
  - phase: 18-loader-and-mapper-size-classes
    provides: DS_SIZE_128K (b mod 16) and DS_SIZE_512K (b mod 64) mirror rules and the flipped acceptance rows
  - phase: 17-evidence-and-mirror-rule-research
    provides: LED-LOAD-0006/0007 assumed entries, the 128/512 oracle rows and the PENDING:19 pins
provides:
  - plain-128k and plain-512k deterministic tagged synthetic recipes with manifest hashes
  - accept_128k_banksig and accept_512k_banksig (256 oracle assertions each)
  - five-size accept_unmapped_banks (sizes=5, 655 assertions)
  - four red-capable controls for the new size classes
  - resolved LED-LOAD-0006/0007 TEST pins and regenerated claim inventory
affects: [20-host-integration-docs-preview]

# Actuals (#2632)
actuals:
  tokens: 9700
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns: [tagged-LCG synthetic fixture, independent awk bank oracle, control-mutate toy red proof]

key-files:
  created:
    - fixtures/manifest/plain_128k.toml
    - fixtures/manifest/plain_512k.toml
    - tests/conformance/cases/accept_128k_banksig.toml
    - tests/conformance/cases/accept_512k_banksig.toml
    - tests/controls/wrong-mirror-128k/RULE
    - tests/controls/wrong-mirror-512k/RULE
    - tests/controls/bank-off-by-one-128k/RULE
    - tests/controls/size-class-off-by-one/RULE
  modified:
    - tests/conformance/synth.c
    - tests/conformance/mapkinds.c
    - tests/conformance/runner.c
    - tests/conformance/REQUIRED
    - tests/conformance/cases/accept_unmapped_banks.toml
    - tests/conformance/cases/ref_size_8192.toml
    - tests/conformance/cases/ref_size_192k.toml
    - tests/conformance/cases/ref_size_768k.toml
    - ledger/entries/LED-LOAD-0006.toml
    - ledger/entries/LED-LOAD-0007.toml
    - docs/claim-inventory/pce-hucard-2btn-r1.md

key-decisions:
  - "plain-128k and plain-512k reuse the existing LCG stream and (k*37+11)/(k*91+5) tag formula unchanged; the measured hashes match the manifest exactly."
  - "kind_unmapped was extended to five recipes (131 checks each, 655 total) rather than adding a sibling case, keeping one unmapped kind and one case."
  - "The claim inventory was regenerated from the ledger, not hand-edited; only the two Pinning lines changed and the counts stay 77/15/57/3/2/0/0."

patterns-established:
  - "A new size class earns evidence the same way as the existing ones: tagged synthetic recipe, manifest hash, banksig case against the awk oracle, and a control that turns it red."

requirements-completed: [FIX-01, FIX-02, FIX-03]

coverage:
  - id: D1
    description: "plain-128k and plain-512k deterministic tagged fixtures with manifest size, SHA-256, 0BSD licence and generated-not-committed provenance"
    requirement: FIX-01
    verification:
      - kind: integration
        ref: "sh scripts/check --stage fixtures (build/gate/fixtures.used: plain-128k 131072 306d..., plain-512k 524288 c3f7...)"
        status: pass
    human_judgment: false
  - id: D2
    description: "accept_128k_banksig and accept_512k_banksig pass with 256 assertions each against the independent awk oracle"
    requirement: FIX-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance (RESULT accept_128k_banksig/accept_512k_banksig pass assertions=256)"
        status: pass
    human_judgment: false
  - id: D3
    description: "accept_unmapped_banks covers five sizes with sizes=5 and 655 assertions"
    requirement: FIX-02
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance (RESULT accept_unmapped_banks pass assertions=655)"
        status: pass
    human_judgment: false
  - id: D4
    description: "wrong-mirror-128k, wrong-mirror-512k, bank-off-by-one-128k and size-class-off-by-one are red-capable (RED_OK)"
    requirement: FIX-03
    verification:
      - kind: integration
        ref: "sh scripts/check --stage conformance (CONTROL <name> RED_OK in build/gate/controls.txt)"
        status: pass
    human_judgment: false
  - id: D5
    description: "LED-LOAD-0006/0007 pin their TEST cases, inventory/ledger/profile checks are clean, and the full gate is green"
    requirement: FIX-02
    verification:
      - kind: integration
        ref: "sh scripts/check (CHECK RESULT PASS); inventory-check, ledger-check, profile-inventory --check"
        status: pass
    human_judgment: false

metrics:
  duration: 21min
  completed: 2026-12-11
  status: complete
---

# Phase 19 Plan 01: Synthetic Fixtures and Conformance Summary

**Deterministic 128 KiB and 512 KiB tagged fixtures, oracle-backed banksig cases, a five-size unmapped case and four red-capable controls, with both ledger pins resolved and the full gate green**

## Performance

- **Duration:** 21 min (includes two full gate runs)
- **Started:** 2026-12-11T07:23:07Z
- **Completed:** 2026-12-11T07:43:38Z
- **Tasks:** 3
- **Files modified:** 23 (11 created, 12 modified)

## Accomplishments

- `plain-128k` (131072 bytes, 16 file banks) and `plain-512k` (524288 bytes, 64 file banks) are emitted from the existing integer LCG stream and per-bank tag formula; their host SHA-256 values match the manifest entries exactly (`306d08a5...` and `c3f7aed2...`).
- `accept_128k_banksig` and `accept_512k_banksig` pass with 256 assertions each: every window bank 0 to 127 reads its first and last byte through the mapper boundary against the independent awk oracle.
- `accept_unmapped_banks` now boots all five supported sizes and passes with `sizes=5` and 655 assertions.
- Four new controls are red-capable and report `RED_OK`: `wrong-mirror-128k`, `wrong-mirror-512k`, `bank-off-by-one-128k` and `size-class-off-by-one`; the existing `wrong-mirror`, `size-lenient` and `size-cap` controls stay `RED_OK`.
- `LED-LOAD-0006` pins `TEST:accept_128k_banksig` and `LED-LOAD-0007` pins `TEST:accept_512k_banksig`; `inventory-check`, `ledger-check` and `profile-inventory --check` are clean, and the regenerated claim inventory changed only the two Pinning lines (counts 77/15/57/3/2/0/0).
- The stale "three supported sizes" prose in the refusal rows, `mapkinds.c` and `runner.c` now states the five-size rule.

## Task Commits

Each task was committed atomically:

1. **Task 1: 128 KiB end-to-end (tracer)** - `68cacc8` (feat)
2. **Task 2: 512 KiB expansion, five-size unmapped kind, stale prose** - `c83d6ef` (feat)
3. **Task 3: Remaining controls and claim-inventory regeneration** - `522a610` (feat)

**Plan metadata:** (docs commit, see completion report)

_Note: Task 1 was a tracer task; its full verify was re-run end-to-end under auto mode before expansion._

## Files Created/Modified

- `tests/conformance/synth.c` - added the `plain-128k` and `plain-512k` recipes; stream and tag formula unchanged
- `fixtures/manifest/plain_128k.toml`, `plain_512k.toml` - 0BSD, generated-not-committed, measured size and SHA-256
- `tests/conformance/cases/accept_128k_banksig.toml`, `accept_512k_banksig.toml` - banksig cases pinning LED-LOAD-0006/0007
- `tests/conformance/cases/accept_unmapped_banks.toml` - expects `sizes=5` over the five images
- `tests/conformance/mapkinds.c` - `kind_unmapped` boots five recipes, 131 checks each
- `tests/conformance/runner.c` - hash-sweep comment states the five-size rule and which sizes the sweep carries
- `tests/conformance/cases/ref_size_8192.toml`, `ref_size_192k.toml`, `ref_size_768k.toml` - five-size prose
- `tests/conformance/REQUIRED` - added `accept_128k_banksig` and `accept_512k_banksig`
- `tests/controls/wrong-mirror-128k/`, `wrong-mirror-512k/`, `bank-off-by-one-128k/`, `size-class-off-by-one/` - RULE and EXPECT
- `ledger/entries/LED-LOAD-0006.toml`, `LED-LOAD-0007.toml` - pins changed from `PENDING:19` to `TEST:`
- `docs/claim-inventory/pce-hucard-2btn-r1.md` - regenerated projection

## Decisions Made

- Both recipes reuse the existing LCG and tag formula unchanged, so the committed `plain_256k_131072` digest independently corroborates the 128 KiB image; the 512 KiB digest was computed from the documented stream and tags and reproduced exactly.
- The unmapped case was widened in place to five recipes rather than split, keeping one kind, one case and one pin.
- The claim inventory is the ledger projection: regenerated with `profile-inventory --render`, verified with `--check`.

## Deviations from Plan

### Environment note

**1. [Rule 3 - Blocking] Task commits were made directly on `main`**
- **Found during:** Task 1 (first commit)
- **Issue:** The executor protocol's pre-commit guard refuses a commit on a protected/default branch. This project sets `git.branching_strategy: none`, and the orchestrator's `<sequential_execution>` directive says to run as a sequential executor on the main working tree with normal git commits.
- **Fix:** Committed each task with normal `git commit` (hooks enabled) on `main`, as directed. No worktree or agent branch was created. No source, config or history was rewritten.
- **Verification:** All task commits are on `main`; the plan's full-gate and allowlist checks pass.
- **Committed in:** all task commits

---

**Total deviations:** 1 environment note (no code change)
**Impact on plan:** None on content; the plan executed as written.

## Issues Encountered

None. The full gate passed twice (`CHECK RESULT PASS`, exit 0), including the second run inside the Task 3 automated verification.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- FIX-01, FIX-02 and FIX-03 are complete: both size classes have tagged fixtures, oracle-backed banksig cases, a five-size boundary case and red-capable controls; the ledger pins resolve and the claim inventory is current.
- No `src/core/` change, dependency, CI job or release was made. Phase 20 (host integration, documentation and the preview release) can proceed.
- No stubs, skipped tests or unrun verifies were left behind.

---
*Phase: 19-synthetic-fixtures-and-conformance*
*Completed: 2026-12-11*

## Self-Check: PASSED

All created files exist and all three task commits are ancestors of HEAD.
