---
phase: 01-owner-decisions-claim-ledger-and-toolchain-spike
verified: 2026-12-01T00:00:00Z
status: passed
score: 6/6 truths verified (5 roadmap success criteria, 1 backstop plan truth)
covered_files:
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-01-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-01-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-02-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-02-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-03-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-03-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-04-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-04-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-05-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-05-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-06-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-06-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-07-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-07-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-08-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-08-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-09-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-09-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-10-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-10-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-11-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-11-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-12-PLAN.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-12-SUMMARY.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-LINUX-AWK-EVIDENCE.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-REVIEW-DISPOSITION.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-REVIEW-FIX.md"
  - ".planning/phases/01-owner-decisions-claim-ledger-and-toolchain-spike/01-REVIEW.md"
  - "docs/decisions/0001-language-build.md"
  - "docs/decisions/0002-first-profile.md"
  - "docs/decisions/0003-api-abi.md"
  - "docs/decisions/0004-licence-visibility.md"
  - "docs/decisions/0005-fixture-rights.md"
  - "docs/decisions/0006-ci-provider.md"
  - "docs/decisions/0007-copied-code-provenance.md"
  - "docs/decisions/0008-evidence-tier-policy.md"
  - "ledger/REQUIRED"
  - "ledger/entries/LED-AUD-0001.toml"
  - "ledger/entries/LED-AUD-0002.toml"
  - "ledger/entries/LED-IO-0001.toml"
  - "ledger/entries/LED-IRQ-0001.toml"
  - "ledger/entries/LED-LOAD-0001.toml"
  - "ledger/entries/LED-LOAD-0002.toml"
  - "ledger/entries/LED-PROF-0001.toml"
  - "ledger/entries/LED-VID-0001.toml"
  - "ledger/entries/LED-VID-0002.toml"
  - "ledger/entries/LED-VID-0003.toml"
  - "profiles/pce-hucard-2btn/r1.toml"
  - "scripts/audit-history"
  - "scripts/check"
  - "scripts/decision-check"
  - "scripts/ledger-check"
  - "scripts/lib/ledger-rules.awk"
  - "scripts/profile-check"
  - "scripts/protocol-order-check"
covered_digest: "v4:sha256:192445cfd01eb2515106aaad7f111a55e29eddfc4c3f626017d849150238a6d5"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: "6/6"
  gaps_closed: []
  gaps_remaining: []
  regressions:
    - "scripts/audit-history full-history mode no longer reports clean at HEAD: 3 TEXT-PATTERN home-path-mac hits, all the invented path <invented-home>/lab quoted in Phase 6 docs (Warning, outside the roadmap contract; see Anti-Patterns)."
---

# Phase 1: Owner Decisions, Claim Ledger and Toolchain Spike Verification Report

**Phase Goal:** The owner can confirm the decisions that gate the slice from recorded evidence. Before any code depends on a hardware fact the slice uses, that fact is in a claim ledger with its evidence tier and open/closed status.
**Verified:** 2026-12-01 (HEAD 6208a0d)
**Status:** passed
**Re-verification:** Yes. The previous report (2026-11-10, HEAD d7fd3a7) went stale because Phases 2 to 6 changed covered files (`scripts/check` grew from 19 to roughly 60 stages; the ledger grew from 10 seed entries to 79; decision record 0009 and many docs were added). This pass re-checks every roadmap truth against the current tree. The orchestrator ran the full `sh scripts/check` (exit 0, CHECK RESULT PASS) and `sh scripts/check --selftest` (exit 0, 228 PASS) at HEAD; I relied on that and spot-ran the narrow stages named below, one at a time.

## Goal Achievement

### Observable Truths (ROADMAP success criteria are the contract)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| SC1 | Language/build decision record with measured results from both skeletons on one manifest; owner's choice recorded with a date | VERIFIED | `docs/decisions/0001-language-build.md`: `status: owner-recorded`, `owner-date: 2026-11-09`, C11 + CMake + Ninja. The M01-M15 results block is intact; `results` and `results-negatives` stages PASS at HEAD. Evidence tag `spike-tool-01-evidence` resolves (`b605e93`). The Phase 2 to 6 work built the C11/CMake core, so the record's "Phase 2 is unblocked" held in fact. The historical scorer subsection (Rust 80.20 vs C 79.00, `proposed-default`, `margin-below-10`) is still labelled historical and does not contradict the owner decision. Honest scope: the scorer did not pick C; the owner did, deliberately. |
| SC2 | Versioned first-profile record naming every field, each owner-selected or open | VERIFIED | `profiles/pce-hucard-2btn/r1.toml` (rev 1) unchanged by later phases (last commits are Phase 1). Owner-selected: `media_slot`, `expansion_port`, `vdc_count`, `vpc`, `chip_revision`, `input_port1`. Open with a labelled `proposal` and no value: `io_1000_d6_value`, `io_1000_d7_value`, `lines_per_frame`, `psg_tick_divisor`, `content_byte_order`, `content_copier_header`, `powerup_policy`. `profile-records` and `profile-negatives` PASS. The mapping of the roadmap's "console model/region" to the record's fields remains the D-28/D-32 choice documented in record 0002. |
| SC3 | Claim ledger with the required fields; a ledger check rejects a mislabelled "supported" entry on E0/E4 evidence only | VERIFIED | `ledger-entries`, `ledger-negatives`, `ledger-samples`, `filename-controls`, `empty-expect-controls` PASS at HEAD. The ledger now has 79 entries and the checker (`scripts/lib/ledger-rules.awk`) is the same gate that later phases promoted entries through (for example LED-AUD-0005 supported under ER-2); promotions are accepted only with qualifying evidence, so the rejection rule is exercised continuously, not only by the Phase 1 sample. Not re-run independently this pass: the out-of-repo E0/E4-only `supported` variant from the previous report. |
| SC4 | Each dependent conflict is an open ledger entry with a chosen modelling assumption | VERIFIED | The ten Phase 1 seed entries are still present and still `status = "assumed"` at HEAD: LED-AUD-0001 (PSG clock), LED-VID-0001 (262/263), LED-IRQ-0001 (VBlank/RCR IRQ), LED-VID-0002 (dot-clock), LED-VID-0003 (7 MHz width), LED-IO-0001 (`$1000` bit 6), LED-LOAD-0001 (byte order), LED-LOAD-0002 (copier header), LED-AUD-0002 (PSG numbering), LED-PROF-0001. None was promoted. Later phases amended some (LED-AUD-0001 rewrote its statement and sources in plan 05-01, status held by ER-14; LED-IO-0001 gained an E0 repeatability item that the entry itself labels as not establishing what bit 6 means). `ledger/REQUIRED` lists all of them with origins; the required-set controls PASS inside `ledger-negatives`. |
| SC5 | Decision records for licence/visibility, fixture rights, API/ABI, CI provider, copied-code provenance, each owner-recorded or explicitly open; fixture-rights states no GPL/unclear-licence material admitted | VERIFIED | Records 0003 to 0007 are `owner-recorded` (2026-11-09); 0005 line 33: "No GPL or unclear-licence material is admitted without a further owner decision." 0008 is honestly `proposed-default`. Record 0009 (host/package format, owner-recorded 2026-11-14) was added later and is outside Phase 1's list. `decision-records` and `decision-negatives` PASS (README index drift check included). |
| P1 | (Plan 01-01, `verification: backstop`) Checkers give the same results under gawk and mawk on Linux as under macOS BWK awk | VERIFIED (carried; direct observation at the earlier commit) | The directly observed Linux run (debian:stable-slim, dash, mawk 1.3.4 and gawk 5.2.1, 19/19 stages PASS at d7fd3a7) is carried forward from the previous report; I did not re-run it at HEAD, so for the current ~60-stage gate it is not re-observed locally. It is reinforced, not weakened, by a later change: commit ba1a4b8 added a second-awk gate job as a parallel CI job (`.github/workflows/gate.yml`). Whether that job passes on the hosted runner is an owner/CI first-run hand-off, not something I can observe from this machine. |

**Score:** 6/6 truths verified (0 behavior-unverified, 0 failed, 0 abstained).

### Changes by later phases that touch Phase 1 claims (reported, not hidden)

1. **Gate size.** The previous report's "19 of 19 stage lines" is obsolete: the gate now has about 60 stages. The Phase 1 stages named above are all still present and PASS.
2. **Ledger size.** "Ten seed entries" is now the Phase 1 subset of a 79-entry ledger. SC4 is about the ten; they are unchanged in status.
3. **Record 0001 wording nits** from the previous report are unchanged: line 19 still reads generically "Phase 2 is blocked" in a description of the pre-registered rule, and the Evidence section still says the tag is "local until plan 01-12 publishes it". Info only; neither contradicts the Decision section or front matter.
4. **Full-history audit** is no longer clean (see Anti-Patterns).

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `scripts/check` | Gate entry with stage lines and `CHECK RESULT` | VERIFIED | Full run green at HEAD (orchestrator); the 17 Phase 1-owned stages I spot-ran PASS: ledger-entries, ledger-negatives, ledger-samples, profile-records, profile-negatives, decision-records, decision-negatives, results, results-negatives, protocol-order, protocol-negatives, filename-controls, empty-expect-controls, audit-synthetic, score-controls, rights-tree, record-lint. |
| `scripts/audit-history` | History/secret audit | VERIFIED as a tool (WARNING on its full-history verdict) | Synthetic controls PASS (`audit-synthetic`). The PR `--range` mode, which is what CI runs, behaves as designed. Full-history mode at HEAD exits 1 with 3 hits, see below. |
| `scripts/protocol-order-check` | Pre-registration order check | VERIFIED | `protocol-order`, `protocol-negatives` PASS. |
| `scripts/ledger-check`, `decision-check`, `profile-check`, `scripts/lib/ledger-rules.awk` | Checkers | VERIFIED | Wired from `scripts/check`; stages PASS. |
| `ledger/`, `profiles/`, `docs/decisions/0001`-`0008` | Records | VERIFIED | As in SC1 to SC5. |
| Tag `spike-tool-01-evidence` | Spike evidence | VERIFIED | Resolves to `b605e93`; `spikes/` remains absent from the tree by design (D-16). |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `scripts/check` | all Phase 1 checkers | named stages | WIRED | Stage names present in `scripts/check` and executed. |
| profile open fields | ledger entries | `ledger = [...]` | WIRED | `profile-records` PASS; r1 references LED-IO-0001, LED-VID-0001, LED-AUD-0001, LED-LOAD-0001/2, LED-PROF-0001. |
| record 0001 results block | evidence tag | `check-results --record` | WIRED | `results` PASS. |
| README index | record front matter | `INDEX_DRIFT` | WIRED | Covered by `decision-records`. |

### Data-Flow Trace (Level 4)

Not applicable: records and shell/awk checkers only, no rendered dynamic data.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Phase 1 stages (17 listed above), one at a time | `sh scripts/check --stage <name>` | each `CHECK <name> PASS` | PASS |
| Full gate and selftest at HEAD | `sh scripts/check`; `sh scripts/check --selftest` | orchestrator-reported exit 0, PASS; 228 PASS | PASS (relied on, not re-run) |
| Full-history audit at HEAD | `sh scripts/audit-history .` | exit 1, `audit-history: 3 hit(s)`, all TEXT-PATTERN home-path-mac | WARNING |
| Tag resolves | `git rev-parse spike-tool-01-evidence` | `b605e93364abeb35d7615d7255f90e1e59b06a90` | PASS |

Probe execution: SKIPPED, the phase declares no `scripts/*/tests/probe-*.sh` probes.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| TOOL-01 | 01-03..01-12 (10 plans) | Language/build record from measured spike; owner-confirmed choice | SATISFIED | SC1. REQUIREMENTS.md `[x]`, traceability "Phase 1 / Complete": consistent with the evidence. |
| PROF-01 | 01-02 | Named, versioned first-profile record | SATISFIED | SC2. `[x]` consistent. |
| PROF-04 | 01-01 | Claim ledger with profile, tier, source, test link; E0/E4-only not "supported" | SATISFIED | SC3. `[x]` consistent. |
| PROF-05 | 01-02 | Conflicts recorded open with a chosen modelling assumption | SATISFIED | SC4. `[x]` consistent. |

Every requirement ID in the PLAN frontmatter (TOOL-01 x10, PROF-01 and PROF-05 in 01-02, PROF-04 in 01-01) is present in REQUIREMENTS.md and accounted for. No orphaned requirements: REQUIREMENTS.md maps exactly these four IDs to Phase 1. No tick state contradicted by a verified fact; none changed.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| scripts, docs, ledger, profile | - | TBD/FIXME/XXX | None found | No unreferenced debt markers in Phase 1 files. |
| `.planning/phases/06-.../06-10-SUMMARY.md` (and Phase 6 review-fix history blobs) | 95 | `home-path-mac` hits for the invented path `<invented-home>/lab` | Warning | `sh scripts/audit-history .` (full history) now exits 1 with 3 hits; the Phase 1 report said clean. The string is the invented path of the bench-lint path-leak negative control, not a real home directory or credential, and `scripts/audit-history.allow` already allowlists the control file itself (`tests/gate/bench-lint/path-leak/bench.toml`). The prose that quotes it in Phase 6 docs is not allowlisted. The fast PR gate runs `--range`, not full history, so CI is not red. Not a Phase 1 roadmap truth and no secret exposed. Suggested fix (automatable, Phase 6 owner): add narrow `TEXT-PATTERN:home-path-mac` allow lines for those paths, or reword the Phase 6 docs; the one-time Phase 1 full-history audit (plan 01-12) was clean when run. |
| `docs/decisions/0001-language-build.md` | 19, 115 | Present-tense phrasing that predates the owner decision; tag described as "local" | Info | Does not contradict the Decision section or front matter. |
| Phase 1 review (`01-REVIEW*.md`) | - | CR-01..03, WR-05, WR-06 fixed; other advisories open | Info | Dispositioned in writing in Phase 1; WR-07 (a deleted negative control is invisible to the gate) was the weakest point of the "gate is not vacuous" claim then. Later phases added the named-controls and inventory stages (`named-controls`, `inventory`, `inventory-negatives`), which address that class. |

### Human Verification Required

None. No automatable gap remains open for Phase 1. Owner-only hand-offs, not blockers: first hosted-CI run of the second-awk gate job (push and CI authority), and any licence/publication decisions.

### Gaps Summary

No gaps against the Phase 1 goal or its five roadmap success criteria. The decisions are recorded with owner dates, the first-profile record names every field with owner-selected versus open, the ten seed conflicts are still open `assumed` ledger entries with modelling assumptions, the E0/E4 mislabel rejection is live in the gate, and the Phase 1 stages pass at HEAD. One honest regression is recorded as a Warning: full-history `audit-history` now reports 3 hits for an invented path quoted in Phase 6 documents. It does not invalidate any Phase 1 truth but should be closed by an allowlist or wording fix. The Linux mawk/gawk backstop observation is from the earlier commit and was not repeated here.

---

_Verified: 2026-12-01_
_Verifier: Claude (gsd-verifier)_
