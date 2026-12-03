# DuoSpool Rolling Roadmap

Updated: 2026-12-03  
Status: v1.1 is initialized with approved research, requirements, and Phase 7–9 roadmap.

This document tracks product direction across milestones. `.planning/ROADMAP.md`
tracks phases for the active GSD milestone. Horizon items are proposals unless
marked as an owner decision below.

## Current footing and evidence freshness

- **v1 First Vertical Slice is complete.** It delivers the owner-selected
  `pce-hucard-2btn@r1` HuCard profile, deterministic core, authored fixtures,
  headless runner, installed-consumer proof, and staged fuzz/benchmark workflow.
  The evidence supports repeatability and bounded documentary claims; it does
  not establish broad hardware accuracy or game compatibility. See
  [MILESTONES.md](MILESTONES.md), [the v1 roadmap](milestones/v1-ROADMAP.md),
  and [the v1 audit](milestones/v1-MILESTONE-AUDIT.md).
- **The Dec. 1 audit is historical.** The stage-inventory failure was fixed in
  [8018b84](https://github.com/szTheory/duospool/commit/8018b84) and documented
  in [18868e0](https://github.com/szTheory/duospool/commit/18868e0). PRs 5 and 6
  are merged. GitHub Actions run [46804764331](https://github.com/szTheory/duospool/actions/runs/46804764331)
  for head `1c02371` reports successful `gate`, `gate-gawk`, and `gate-mawk`
  jobs. The `staged.yml` fuzz/benchmark workflow has not yet had its first
  hosted run; it is optional follow-up, not a prerequisite to profile work.
- **The working checkout remains on a feature branch.** At the end of the v1.1
  research commit, `gsd/phase-05-psg-raw-audio` was three commits ahead of its
  remote head `1c02371`. The worktree still has local edits and untracked
  planning state. Preserve them; check current Git status before any external
  action, and do not switch or pull blindly.
- **Decision 0008 is settled.** The owner recorded E4 as triage only on
  2026-12-01. The current ledger has 15 `supported` entries; the project audit
  describes them as E1 documentary evidence. Neither count nor E1 support
  establishes general hardware accuracy. See
  [decision 0008](../docs/decisions/0008-evidence-tier-policy.md).
- **Project bookkeeping refreshed for v1.1.** `PROJECT.md` now reflects that
  Phase 5 delivered audio fixtures and that decision 0008 is owner-recorded
  (E4 triage only). The Dec. 1 audit remains a historical snapshot; it is not
  a current branch/CI status report.

## Immediate

1. **Optional staged CI evidence:** dispatch the already-merged `staged.yml` on
   `main` once, then review the fuzz/benchmark artifacts and compare actual
   hosted timing with the 540-second projection. This is an owner-controlled
   external CI action and is not a blocker for the next milestone. GitHub's
   [manual dispatch requirements](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow)
   and [workflow event rules](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows)
   describe the default-branch and permission constraints.
2. **Continue v1.1 GSD setup:** scope the requirements and approve the formal
   phase roadmap. Do not reopen settled decision 0008 or repeat the already-
   merged stage-inventory/fast-gate work.

## Near term — active milestone

### Base HuCard Profile Evidence and Qualification

**Status:** owner-approved GSD milestone; research, seven requirements, and the
formal Phase 7–9 roadmap are approved and recorded.

**Goal:** make a bounded set of behaviors in the existing `pce-hucard-2btn@r1`
profile more evidence-backed and independently judgeable, while keeping every
unresolved hardware behavior visibly open or assumed.

**Why this is next:** the owner selected this base profile before choosing any
expansion. Its record deliberately leaves fields open, including `$1000` input
bits, frame length, PSG divisor, content handling, and power-on policy. The
ledger also preserves disputed VBlank/IRQ, VCE timing, and PSG claims. The core,
observation sinks, and authored-fixture path now exist, so a small evidence
increment can strengthen the product's central support claim without widening
the machine model.

**Proposed scope for GSD to refine:**

- Reconcile a small, high-impact subset of existing profile claims against
  manufacturer documentation and independent behavior tests. Cite exact pages,
  distinguish manual facts from emulator reports and model choices, and record
  the evidence tier for each claim.
- Add original, rights-cleared diagnostics only where a separate expected
  result can judge a meaningful behavior. Prefer no new dependency; use a small
  project-owned checker when it is cheaper and clearer.
- Keep r1's open fields open unless evidence and an explicit owner choice
  justify a new profile revision. If a behavior requires hardware measurement,
  define the setup and uncertainty but do not capture hardware without the
  owner's authorization.
- End with an explicit supported/assumed/open inventory and narrow support
  language. A boot, title screen, shared hash, or emulator agreement is not a
  broad compatibility result.

**Not in this proposal:** SuperGrafx, CD-ROM²/Super CD-ROM², Arcade Card,
multitap, a frontend, an API/ABI freeze, firmware or commercial images, or
hardware qualification. These remain separate decisions with their own user
outcomes, rights boundaries, and evidence plans.

**Strongest alternative:** a player-facing host could deliver clearer visible
value, and multitap could enable a concrete multiplayer outcome. Neither has a
selected user workflow today. If the owner names such an outcome, compare it
against profile-evidence work before GSD requirement scoping. If primary sources
and lawful independent diagnostics cannot raise any selected claim beyond
repeatability or narrow documentary support, stop rather than accumulating
low-value evidence.

**GSD continuation:**

1. Clear context and run `$gsd-autonomous` to discuss, plan, and execute each
   incomplete phase, then audit and close the milestone. No `--from` value is
   needed; autonomous phase discovery uses the approved roadmap.
2. Research provenance and open questions are in [the v1.1 summary](research/SUMMARY.md).

## Mid term

- Choose a concrete user workflow for a host consumer, then build the smallest
  host that exercises it while keeping devices, wall-clock pacing, and UI out of
  deterministic core behavior. Keep the API provisional until that consumer
  proves a stable shape. See [decision 0003](../docs/decisions/0003-api-abi.md)
  and [decision 0009](../docs/decisions/0009-host-package-format.md).
- If a real five-player or controller outcome is selected, evaluate multitap as
  a separate input profile with a protocol oracle and rights-cleared diagnostic
  fixture. Do not silently extend r1's owner-selected two-button input scope.

## Long term

- Consider **SuperGrafx** as a separate graphics profile only after a named
  user outcome and test plan cover the second VDC, HuC6202 mixing, IRQ behavior,
  and raw-video composition. MAME is current implementation evidence, not a
  hardware oracle; MiSTer's SuperGrafx notes are reverse-engineering leads with
  stated uncertainty.
- Consider **CD-ROM²/Super CD-ROM² and Arcade Card** only after the media and
  track model, system-card/firmware strategy, CD-DA/ADPCM, memory/persistence,
  security boundary, and fixture rights each have a feasible plan. Treat each
  as a separate scope decision rather than a default extension of HuCard.
- Add regional or CPU-revision profiles only when a specific user outcome and
  evidence path justify them. A profile selection does not prove which retail
  console contains a given chip revision.

## Provenance and source limits

| Evidence | Use | Limit |
|---|---|---|
| [Decision 0002](../docs/decisions/0002-first-profile.md) and [r1 profile](../profiles/pce-hucard-2btn/r1.toml) | Owner-selected base HuCard scope and open fields | Scope choices are not hardware facts |
| [Decision 0008](../docs/decisions/0008-evidence-tier-policy.md) and [ledger](../ledger/SCHEMA.md) | Evidence-tier and claim rules | Structure checks do not prove source interpretation |
| [HuC6280, HuC6270, HuC6260 and PSG manuals](https://github.com/langel/pce-dev-kit/tree/main/documents/official) | Primary manufacturer documents mirrored by a community development kit | The mirror is not the manufacturer and grants no redistribution rights; recheck each page and its claim scope |
| [MAME PC Engine driver](https://github.com/mamedev/mame/blob/master/src/mame/nec/pce.cpp) | Current emulator wiring and implementation gaps | Emulator code is not a hardware specification |
| [MiSTer SuperGrafx notes](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/sgxtech.txt) | Reverse-engineering leads for SGX | The notes flag uncertain interpretations; corroborate before relying on them |
| Git branch and Actions state recorded above | Current integration state | Recheck before a later milestone; remote state changes |

## Milestone update rule

At each milestone boundary, refresh this roadmap before creating the next GSD
milestone. Reconcile new evidence and shipped work, update all four horizons,
mark the proposed next milestone and its owner gates, run the relevant fan-out
and adversarial pass, and leave GSD phase requirements/roadmaps to the approved
GSD workflow.
