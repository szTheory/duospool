# Cross-Project Advice — Verified Transfer Notes

**Provenance:** owner-supplied cross-project advice, dated 2026-12-09. It came from
a read-only review of ~20 sibling emulator projects (planning records, docs, git
history; nothing built or run). This page records what was checked against
DuoSpool, what was adopted, adapted, or rejected, and what remains an owner gate.
**Checked at:** HEAD `d736e34`, branch `gsd/phase-05-psg-raw-audio`, 2026-12-09,
by five read-only lens agents (tests/oracles, process cost, visible result and
hygiene, libfuturo fit, performance). No sibling was built or run; no live
DuoSpool run was started for this page.
**Status:** advisory; it does not override AGENTS.md, a decision record, or an
owner-authority gate. Sibling lessons are hypotheses until reproduced locally.

---

## 1. What the advice got right (verified)

| Claim | Verdict | Evidence |
|-------|---------|----------|
| No human has played a game on this core; only authored 0BSD fixtures have run | confirmed | `README.md:176`, `PROJECT.md:170,233`, `STATE.md:211`; v1.4 host is fixture-bounded |
| ~2,349 test files, 413 conformance cases; most of the tree is gate fixtures | confirmed | `find tests -type f` = 2,349; `tests/conformance/cases` = 413; `tests/gate` = 923 |
| 75 ledger rows: 15 supported, 55 assumed, 3 open, 2 deferred | confirmed | `docs/claim-inventory/pce-hucard-2btn-r1.md:6`; `ledger/entries/*.toml` |
| E0–E4 tiers exist; E4 differential is triage only | confirmed | `ledger/SCHEMA.md:41,45`; `docs/decisions/0008-evidence-tier-policy.md` |
| Same-author correlation is the central epistemic limit | confirmed | `LED-IO-0002.toml:3,18`; `LED-CPU-0001.toml:18`; `LED-AUD-0011.toml:6` |
| Negative controls prove their cause, not just a nonzero exit | confirmed | 33 `tests/controls/*/RULE`+`EXPECT`; `control-mutate` refuses a non-unique anchor; 228 selftests |
| v1 took 114 plans; Phase 03 had 38 plans, Phase 02 had 22 | confirmed | `RETROSPECTIVE.md:6,14-15`; 114 `v1-phases/*-PLAN.md` |
| docs/planning commits are ~48% of history | confirmed | 427/884 commits touch `.planning`; with `docs/` 52.6% |
| STATE.md is 561 lines | confirmed | `wc -l .planning/STATE.md` |
| Verification fingerprints cover a declared set, so covered edits force a re-verify | confirmed | `12-VERIFICATION.md:6-15`; 28 covered paths (10 planning + 18 code/doc) |
| Test/gate code exceeds product code | confirmed | `scripts/` 21,213 lines, `tests/` 41,926, `src/` 11,835 |
| CI timeouts are recorded with run IDs | confirmed | `docs/ci-timings.md` run IDs; `gate.yml` 25/25/5 |
| No real-time target or throughput gate exists, though speed is measured | confirmed | `PROJECT.md:277` (open); `bench-check` takes no timing; `build/bench/bench.toml` ~18.6×–84× RT on this host |
| The PSG clock is the weakest seam (`psg_tick_divisor` open) | confirmed | `LED-AUD-0001` evidence empty; 12/14 AUD entries assumed; `profiles/pce-hucard-2btn/r1.toml:72-73` |
| Phase 15 has no technical dependency on the libretro core | confirmed | LF-01..LF-04 and Phase 15 criteria contain no libretro reference; `Depends on: Phase 14` is sequencing |
| The LibFuturo pin `f13f3a8` is still content-valid but non-durable | confirmed | local clone HEAD `c5d5304`; pin is an ancestor; no remotes; header/contract hashes match the pin |
| The branch is ~163 commits ahead of origin; README stops at Phase 6; handoff is stale; build/ is ~360 MB; no stale worktrees | confirmed / partly | `git rev-list --count` = 163; `README.md:13-49`; `HANDOFF.*.json` 2026-12-03; `du -sh build`; one worktree |

## 2. What was stale or overstated (flagged)

- **"67 stages / ~505 s" is stale.** That was v1.3. The current gate has 72
  `run_stage` lines and ~623 summed stage-seconds (`build/gate/results.tsv`,
  2026-12-09). Re-baseline before quoting a budget.
- **"Phase 6 stages never ran hosted" is stale.** Hosted run `46804764331`
  (2026-12-02) ran 65 stages including the Phase 6 stages and passed. The seven
  never-hosted stages are later: `profile-inventory`, `profile-inventory-negatives`,
  `native-host`, `native-host-negatives`, `native-production-build`, `libretro`,
  `libretro-negatives`.
- **"Every doc edit forces a re-verify" is overstated.** Only the 28 declared
  `covered_files` invalidate the digest; unrelated docs do not.
- **"11 LibFuturo mismatches" overstates.** `MISMATCHES.tsv` is 6
  candidate-mismatch, 3 unknown, 2 fits-r1.
- **"Unmerged phase branches" is wrong for this repo.** Older phase branches are
  merged; only the current unpushed line is outstanding.
- **"Do the fit-check before the libretro core" is technically true but low
  value now.** Phase 14 is 4/4 executed and at verification; the recorded
  rationale puts libretro first because its API is stable. A formal reorder would
  cost bookkeeping for no time gain. Prefer starting Phase 15 right after Phase 14
  verifies (the normal flow), not a roadmap reorder.

## 3. Adopted

| Item | Why | Where it lands |
|------|-----|----------------|
| **Real-time floor in the staged bench job** (derive `mclk/s ÷ 21,477,235`; assert a low floor such as 2×; never add wall-clock thresholds to `bench-check` or the libretro gate) | Measured speed exists but is not a guard; a real-time regression is currently invisible | Staged bench job / `scripts/bench` output; recorded in the rolling roadmap |
| **Cap phase plan count at ~12 and split earlier** | Phase 03 reached 38 plans; the split mechanism works but fires too late | Process guidance in the roadmap/STATE; apply at Phase 15 planning |
| **Re-baseline the gate budget** (72 stages, ~623 summed s) and keep focused-stage iteration | The quoted budget is stale and the gate is the largest maintenance surface | `docs/ci-timings.md` note + STATE |
| **Run the full gate on a hosted runner at least once per milestone** | Seven stages have zero hosted evidence | Owner-gated CI action; recommend at milestone close |
| **Owner-local diagnostic lane** (`evidence: none`, uncommitted, never cited as support; a rights-clean twin proves any claim) | Rights-clean witnesses are slow for diagnosis; a sanctioned local lane speeds localization without touching claims | A short policy note in AGENTS.md/README; no new authority |
| **Refresh README and handoff** | README is ~8 phases behind; handoff predates v1.1–v1.5 | Routine, reversible; do at Phase 14 close |
| **libfuturo: re-verify the pin, prototype a thin adapter early, report contract gaps as extension requests** | The pin is non-durable and the fit document must not go stale | Phase 15 plan (already required); reinforce |
| **Diagnostics carry first-fault PC/opcode/stage; keep the last N events** | Fault localization is the real cost driver | Future diagnostic task; add to the rolling roadmap |

## 4. Adapted

- **Claim ladder with an over-claim column.** E0–E4 tiers and the claim inventory
  already exist; add an explicit "what this cannot prove" line to new ledger rows
  rather than a new schema.
- **Oracles frozen before the code.** True only for the opcode TSV; the mapper and
  bank-class oracles are co-created with drift guards. Keep the drift-guard
  pattern and label those oracles honestly.
- **libfuturo before libretro.** Do not reorder the roadmap; start Phase 15 after
  Phase 14 verification. If the owner wants parallelism, Phase 15 discuss/plan can
  start once Phase 14 is verified, but execution stays sequential.
- **Performance gate.** Add the floor to the staged job, not the fast gate; use a
  low floor because the 18.6×–84× figures are one fast host.

## 5. Rejected / not applicable

- **N64/GBA throughput anecdotes** are not evidence about DuoSpool; only the
  lesson (set a real-time target) transfers.
- **"11 mismatches" framing** — use the actual 6/3/2 split.
- **A formal Phase 14/15 reorder** — low value, contradicts the recorded rationale.
- **Rights-cleared game or hardware-verified test ROM** — the gap is real, but
  content rights and physical-hardware qualification are owner-authority gates;
  no autonomous action.
- **Push/merge of the 163 unpushed commits** — publication decision reserved to the
  owner. README/handoff refresh and branch naming are routine.

## 6. Adversarial pass on what was adopted

- **Real-time floor:** a noisy CI runner could fail a healthy build. Mitigate with
  a low floor (2×), staged-only, and a recorded host note; never in the PR fast path.
- **Plan cap:** a hard cap can split coherent work. Make it a checkpoint trigger,
  not a gate: split when a phase's plan list passes ~12.
- **Hosted CI per milestone:** costs time/secrets and is an owner decision; keep it
  one full run per milestone, not per commit.
- **Owner-local diagnostic lane:** risks contaminating claims or rights. Require
  `evidence: none`, keep it uncommitted, never cite it, and prove any claim with a
  rights-clean twin.
- **README/handoff refresh:** low risk; keep claims unchanged (E0 only).

## 7. What this page does not establish

It does not establish that any game plays, that the PSG clock is correct, that the
libretro core meets real-time on a slow host, or that LibFuturo is compatible. It
records verified process and evidence observations only.
