---
phase: 04-vce-vdc-raw-video
verified: 2026-12-01T00:00:00Z
status: passed
score: 5/5 must-haves verified
covered_files:
  - ".planning/phases/04-vce-vdc-raw-video/04-01-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-01-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-02-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-02-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-03-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-03-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-04-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-04-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-05-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-05-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-06-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-06-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-07-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-07-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-08-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-08-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-09-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-09-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-10-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-10-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-11-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-11-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-12-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-12-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-13-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-13-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-17-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-17-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-18-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-18-SUMMARY.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-19-PLAN.md"
  - ".planning/phases/04-vce-vdc-raw-video/04-19-SUMMARY.md"
  - "README.md"
  - "docs/ci-timings.md"
  - "fixtures/lib/bg.inc"
  - "fixtures/lib/cites.txt"
  - "fixtures/lib/spin.inc"
  - "fixtures/lib/vce.inc"
  - "fixtures/lib/vdc.inc"
  - "fixtures/lib/vdma.inc"
  - "fixtures/src/bg_basic.checks"
  - "fixtures/src/bg_basic.s"
  - "fixtures/src/bg_basic.vexp"
  - "fixtures/src/bg_enab.checks"
  - "fixtures/src/bg_enab.s"
  - "fixtures/src/bg_enab.vexp"
  - "fixtures/src/bg_scroll.checks"
  - "fixtures/src/bg_scroll.s"
  - "fixtures/src/bg_scroll.vexp"
  - "fixtures/src/vce_dot.checks"
  - "fixtures/src/vce_dot.s"
  - "fixtures/src/vce_dot.vexp"
  - "fixtures/src/vce_pal.checks"
  - "fixtures/src/vce_pal.s"
  - "fixtures/src/vce_pal.vexp"
  - "fixtures/src/vdc_dma.checks"
  - "fixtures/src/vdc_dma.s"
  - "fixtures/src/vdc_irq.checks"
  - "fixtures/src/vdc_irq.s"
  - "fixtures/src/vdc_reg.checks"
  - "fixtures/src/vdc_reg.s"
  - "fixtures/src/vdc_satb.checks"
  - "fixtures/src/vdc_satb.s"
  - "fixtures/src/vdc_stat.checks"
  - "fixtures/src/vdc_stat.s"
  - "ledger/entries/LED-IRQ-0001.toml"
  - "ledger/entries/LED-IRQ-0010.toml"
  - "ledger/entries/LED-VID-0001.toml"
  - "ledger/entries/LED-VID-0004.toml"
  - "ledger/entries/LED-VID-0006.toml"
  - "ledger/entries/LED-VID-0008.toml"
  - "ledger/entries/LED-VID-0009.toml"
  - "ledger/entries/LED-VID-0013.toml"
  - "ledger/entries/LED-VID-0014.toml"
  - "ledger/entries/LED-VID-0015.toml"
  - "ledger/entries/LED-VID-0016.toml"
  - "ledger/entries/LED-VID-0017.toml"
  - "scripts/check"
  - "scripts/lib/vexp-lex.awk"
  - "scripts/lib/vexp-rules.awk"
  - "scripts/video-check"
  - "src/core/beam.c"
  - "src/core/constants.def"
  - "src/core/ds_vdc.h"
  - "src/core/model_params.def"
  - "src/core/snapshot.c"
  - "src/core/vce.c"
  - "src/core/vdc.c"
  - "src/core/vid.c"
  - "tests/conformance/REQUIRED"
  - "tests/conformance/cases/vdc_irq_agree.toml"
  - "tests/conformance/cases/vdc_irq_agree_263.toml"
  - "tests/conformance/cases/vdc_satb_data.toml"
  - "tests/conformance/cases/video_hash_not_verdict.toml"
  - "tests/conformance/vdckinds.c"
  - "tests/conformance/videokinds.c"
  - "tests/controls/vid-bit-order/RULE"
  - "tests/controls/vid-dot-div/RULE"
  - "tests/controls/vid-emit-mutates/RULE"
  - "tests/controls/vid-palette-mask/RULE"
  - "tests/controls/vid-rcr-base/RULE"
  - "tests/controls/vid-scroll-latch/RULE"
covered_digest: "v4:sha256:6f478a0425e1e0d64e28d62a9c4f9fafe155254df88cda4d3b8fcfc71b94544b"
behavior_unverified: 0
overrides_applied: 0
deferred:
  - truth: "Sprite half of criterion 2: sprite fixtures write the per-line limit and the overflow and collision flags into guest RAM"
    addressed_in: "Phase 04.1"
    evidence: "Phase 04.1 success criterion 1 (the sprite half of Phase 4 criterion 2); plans 04.1-01 and 04.1-02"
  - truth: "Sprite half of criterion 5 and the 'sprite' word of the goal: a sprite hash paired with a literal shown to fail under a broken sprite renderer"
    addressed_in: "Phase 04.1"
    evidence: "Phase 04.1 success criterion 2 (the sprite half of Phase 4 criterion 5)"
  - truth: "VID-02 (sprites from the SAT, per-line limit, overflow and collision) and the sprite share of VID-06"
    addressed_in: "Phase 04.1"
    evidence: "ROADMAP Phase 04.1 Requirements: VID-02, VID-06; REQUIREMENTS.md traceability VID-02 and VID-06 -> Phase 4.1"
---

# Phase 4: VCE/VDC Raw Video Verification Report

**Phase Goal (after the D-180 cut):** Authored display fixtures produce per-scanline raw video and record interrupt timing in guest RAM. Background, DMA, palette, and dot-clock behaviour are checked against literal expectations, never against a frame hash alone. Sprites are Phase 04.1.
**Scope verified:** plans 04-01 to 04-13, 04-17, 04-18, 04-19 at HEAD `7b4a81f`; ROADMAP criteria 1 to 5 as reworded after the cut (criterion 2 covers the VRAM register, DMA and status half only).
**Verified:** 2026-12-01 (re-verified at HEAD `9a9ae0c`; original run 2026-11-12 at `7b4a81f`; local macOS machine, Apple clang 21, BWK awk; load average 7 to 10 during the runs)
**Status:** passed
**Re-verification:** Yes, after later-phase changes (Phases 04.1 and 5 touched covered files). Prior status passed, score 5/5; this run: passed, 5/5. No regressions.
**Evidence tier of everything below:** E0 repeatability, E2 self-consistency, and E1 documentary for the six Phase 4 `supported` entries only. Nothing here claims hardware accuracy, compatibility, or that any game runs.

## Verdict in one paragraph

All five reworded criteria hold against the tree. I ran the real commands myself: `sh scripts/check --timing` is CHECK RESULT PASS (57 stages, exit 0); the run saw 318 RESULT lines, all `pass`, equal one for one to the 318 ids in `tests/conformance/REQUIRED`; and all 25 toy controls were `RED_OK`. `sh scripts/check --selftest` is SELFTEST RESULT PASS (160
lines, all PASS). `sh scripts/rights-check` exits 0 (1910 records). `sh scripts/audit-history --range 925662a..HEAD` is clean (71 commits, 758 blobs). No ROM, PDF or image-like file is tracked. The README supported list equals the ledger `supported` set (13 entries; LED-VID-0013 is `assumed`). `.planning/state.json` is untracked and has the same sha256
before and after this verification. The sprite scope is deferred to Phase 04.1 (frontmatter `deferred`). The warnings below are bookkeeping items and recorded limits. None of them blocks a criterion.

## Observable Truths (ROADMAP Phase 4 success criteria, reworded at the cut)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Background fixtures draw known tiles through the BAT with scroll writes; the per-scanline record holds VCE colour values, divisor, active window, master-clock origin, frame line count, matching literals from the fixture's own data; BXR/BYR take effect on the next line | VERIFIED | detail 1 |
| 2 | VRAM register read/write, VRAM-to-SATB and VRAM-to-VRAM DMA fixtures verify the data moved; status reads acknowledge flags in guest RAM; each claim states its VDC level; unsourced DMA/slot timing is labelled in the ledger | VERIFIED | detail 2 |
| 3 | A fixture writes the scanline and phase of raster-compare and VBlank interrupts into guest RAM; values agree with the modelled position for the profile's line count; labelled a modelling assumption | VERIFIED | detail 3 |
| 4 | All 512 9-bit palette entries round-trip in guest RAM; a dot-clock change, including mid-frame, shows as changed per-line geometry and is never normalised to a fixed width | VERIFIED | detail 4 |
| 5 | A raw-video hash is a verdict only beside a semantic literal assertion, and that assertion is shown to fail when the renderer is deliberately broken | VERIFIED (recorded limit, warning 3) | detail 5 |

**Score:** 5/5 truths verified (0 present-but-behavior-unverified). Every behaviour-dependent truth (the latch timing, the interrupt position, the mid-frame change, the hash rule) has a passing named case and a control that I saw red in this run. None rests on code presence alone.

**Detail 1.** `src/core/vid.c` `ds_vid_render` writes a 64-byte DSVR v1 header with these fields: origin u64, frame, line, frame_lines, line_mclk, div, vce_cr, active_x, active_w, border, and the latched BXR/BYR, HSR, HDR, VPR, VDW, VCR, MWR and CR. After the header come u16 index[active_w] and u16 colour[active_w], the colour being the 9-bit palette value.
The renderer reads a const instance and owns no line buffer.
The fixtures are `bg_basic`, `bg_enab` and `bg_scroll`. Each `.s` file has hand-packed tiles and a BAT. In each `.vexp` file the literals are derived in comments from the fixture's own BAT, tile and palette formula. No literal comes from a run or a hash.
`video_bg_scroll` passes 4/4: struct ASSUMED, latch MAN H7-7 (rows `bxr1+1`, `bxr2+1`), latch_rel MAN, byr_next MAN H7-7 (`byr1+1` shows BAT row 8, i.e. BYR+1), byr_own and byr_rel ASSUMED. I re-read the H7-7 page image from a local scratch copy. The page says BXR "will become valid with the next scanning line" and BYR does the same "(BYR+1)", which matches LED-VID-0009.
`video_bg_basic_solid` holds solid MAN H7-18 and solidval/border GUEST. `video_bg_enab` holds bb_on and toggle_own MAN H7-6. `video_bg_scroll_asym` (the 64x64 wrap) is ASSUMED LED-VID-0010.
The frame line count is a literal: 262 in vce_pal/vce_dot, and 263 in `vid_frame_lines` under `bind.lines_per_frame=263`. The origins are checked by the `step=1365` STRUCT rows. Chunk and restore invariance on a scroll scene: `chunk_equiv_video_bg_scroll`, `snapshot_restore_video_bg` pass.

**Detail 2.** `vdc_reg` has 37 checks. The MAN H7-3/5/7/25 rows cover the VRR read-ahead, AR masking and the IW steps. The GUEST vram-sum rows check TIA uploads. `vdc_vram`, `vdc_vram_sweep` and `vdc_regmask` pass.
`vdc_dma` (24 checks) verifies the moved words with GUEST sums of the destination and with MAN H7-11/H7-12 rows: LENR+1 words, the SI/D and DI/D first/last words, DV set and read-clear (H7-4).
`vdc_satb_data` compares all 256 SATB words with the pattern the guest wrote, under three power-on policies (768 assertions). It is a host-side kind because SATB is not guest-readable.
`vdc_stat` (21 checks) reads the status in guest handlers. Rows 5, 6, 9, 10, 17, 18 and 21 are MAN H7-4 rows for VD, RR, DV and DS set and clear-on-read.
Level tags: LED-VID-0006/0007/0008 and LED-IRQ-0009 start with VL0, LED-VID-0013/0014 with VL1, and LED-VID-0015 (VL2 slot access, BSY, CPU waits) is `deferred`. Unsourced timing is in assumption text: the SATB duration and DS instant (LED-VID-0013, assumed), 4 dots per word, bus wait and the display-start cancel (LED-VID-0014). Also passing:
`vdc_snapshot_mid_dma`, `vdc_dma_lenr_live` (review H-01 regression), `vdc_advance_pure` and `vdc_random_regs` (32 programs, gate and sanitizer presets).

**Detail 3.** `fixtures/src/vdc_irq.s` and its 263-line variant record the guest's spin-counter iterations between interrupt handlers into DSV1 RAM (checks 13 to 16, `observe`). The guest also records the status byte read in each handler. Rows 7 to 9 (MAN H7-4) require RR $04 for the RCR event and VD $20 for VBlank.
`vdc_irq_agree` compares those guest gaps with hand-derived model positions; the derivation is in the case comment:
- gap 245 = 1365 - (2+31+2)*8*4;
- hit 31150 = 22*1365 + 1120 at 262 lines, and 32515 at 263 lines.

Observed at 263 lines: `g2=1807` iterations x 18 = 32526, within tol 27 of 32515. The alternative model rows `_hdw` (341) and `_lb` (1610) pass with disjoint windows. The ratio rows 1 and 2 assume no constant (GUEST).
Labels: LED-IRQ-0001, LED-IRQ-0010 and LED-VID-0001 are `assumed`, `withheld` includes "any RCR line claim", and the README says "a labelled modelling assumption". Toy `vid-rcr-base` turns six interrupt cases red while `vdc_irq_ratio` stays pass.

**Detail 4.** `vce_pal` (32 checks) writes P(i) = (91i+17) & 511 to all 512 entries. Checks 12 and 13 (GUEST pal-bijection) compare all 512 low bytes and all 512 bit-8 values with an additive running sum, a computation independent of the writer. Rows 8 to 11 and 14 to 17 are MAN H6-3/H6-5. I re-read the H6-3 page image: division ratio 4 for CR 00h, 3 for
01h, and the CTA steps after the high byte, which matches LED-VID-0016/0017.
`video_vce_dot` passes 11 groups:
- `div` (MAN H6-3);
- `midframe` `cr_change` (div 4 then 3, width 256 then 320, x 24, write-margin 250 clocks);
- `widths` `min_distinct=5` (the record width is not fixed);
- `geom`/`geom2` per divider.

`vid_active_window` checks clipping and the region beyond the line. `vid_frame_lines` checks 263 lines.

**Detail 5.** Hash rule: every literal scene prints `video_sha256 ... E0 repeatability (a change detector, never a verdict, ER-11)` beside its group verdicts. `video_hash_not_verdict` passes (37 assertions). An F5-faulted vce_pal stream passes its own golden, fails the unfaulted golden, and fails the literal `div` group.
Renderer mutants, read from the toy evidence of this run:
- `vid-scroll-latch` (vdc.c) turns `byr_next` MAN, `byr_own` and `byr_rel` red;
- `vid-dot-div` (vce.c) turns `div` MAN, `geom` and `midframe` red;
- `vid-bit-order` (vid.c) turns `bitorder` red while `video_bg_basic_solid` stays pass;
- `vid-palette-mask` turns the GUEST border groups of three scenes red;
- `vid-emit-mutates` turns `video_vce_pal` red.

Fault sweeps: there are 10 `video_fault_sweep_*` cases (F0 to F9 record faults), and `video-check` requires one per literal scene. It also requires every scene to be toyed or listed with a reason in `tests/conformance/VIDEO_TOY_EXEMPT`. Selftests `mutation-video-hash-only`, `-group-vacuous`, `-rules` (14) and `-lex` (6) all PASS.

## Re-verification at HEAD 9a9ae0c (2026-12-01)

Method: the orchestrator ran the full `sh scripts/check` (CHECK RESULT PASS) and `sh scripts/check --selftest` (228 PASS) at HEAD; `build/gate/results.txt` holds 413 RESULT lines, all `pass`. I read that file for the Phase 4 cases and `build/gate/controls.txt` for the toys, ran `sh scripts/check --stage video-check` (PASS), and compared the covered files against `7b4a81f`. Tiers are unchanged: E0, E2, and E1 documentary for the six Phase 4 supported entries only. The sections below this one (gate run table, claims, CI status, supported-set count of 13) are the original 2026-11-12 record and are kept as history; this section supersedes them where they differ.

**Phase 4 cases at HEAD (all `pass`):** video_bg_basic_solid 11, video_bg_enab 12, video_bg_scroll 10, video_bg_scroll_asym 6, video_vce_dot 15, video_vce_pal 38, vid_active_window 8, vid_frame_lines 7, vdc_reg 37, vdc_dma 24, vdc_satb_data 768, vdc_stat 27, vdc_irq 16, vdc_irq_agree 12, vdc_irq_agree_263 12, vdc_irq_agree_hdw, vdc_irq_agree_lb, vdc_irq_ratio 2, vce_pal 32, video_hash_not_verdict 37, vdc_dma_lenr_live, vdc_snapshot_mid_dma, vdc_random_regs, vdc_regmask, vdc_vram_sweep, vdc_vblank_wrap, vdc_advance_pure, chunk_equiv_video_bg_scroll, snapshot_restore_video_bg, and 13 video_fault_sweep cases (10 original plus 3 sprite ones from 04.1). Toys `vid-bit-order`, `vid-dot-div`, `vid-emit-mutates`, `vid-palette-mask`, `vid-rcr-base` and `vid-scroll-latch` are RED_OK; the seventh, `vid-spr-limit`, belongs to 04.1.

**What later phases changed (honest account):**
- Assertion counts grew: vdc_stat 21 to 27 checks and video_vce_pal 32 to 38 assertions (04.1 rows added to shared cases). The original rows still pass. The REQUIRED set grew from 318 to 413 results with the Phase 04.1 and Phase 5 cases.
- The DSVR v1 header gained fields in bytes 32 to 35 (line_dirty, slots_used, covering, version) from 04.1. Every Phase 4 header field (origin, frame, line, frame_lines, line_mclk, div, vce_cr, active_x/w, border, latched registers) is still present and the Phase 4 literals still pass against it.
- **Invalidated statement:** the original VID-04 note "OR and CR are raised by no event until 4.1" is out of date. Phase 04.1 now raises OR and CR through the sprite model. README states those two flags are a labelled assumption outside the E1 statement of LED-VID-0008, so VID-04's page-stated scope (RR, VD, DV, DS) is still the only supported part.
- The ledger `supported` set is now 15, not 13: the six Phase 4 entries (LED-VID-0006/0008/0009/0014/0016/0017) are unchanged and still supported; LED-AUD-0005 and LED-AUD-0008 were added by Phase 5. LED-VID-0013 is still `assumed`. No sprite entry is supported.
- The sprite scope listed under `deferred` in the frontmatter was delivered by Phase 04.1 (README: complete locally, E0 only); this phase's claims do not depend on it.
- REQUIREMENTS.md now ticks VID-01 to VID-06 and maps VID-02 and VID-06 to Phase 4.1. That agrees with the tree, and I did not edit the file. Warning 1 below (unticked boxes) is resolved.
- Warnings 2 to 9 and the residuals table are carried unchanged. None was weakened and none became a gap. Warning 3 (four scenes with no renderer mutant) is unchanged.

**Requirement ID cross-reference:** plan frontmatter IDs are VID-01, VID-02 (04-01, ledger only), VID-03, VID-04, VID-05, VID-06. All appear in REQUIREMENTS.md and none is orphaned. Phase 4 owns VID-01, VID-03, VID-04, VID-05 and the non-sprite share of VID-06; VID-02 is owned by 04.1.

**Not re-run by me:** the full gate and selftest (I relied on the orchestrator's green run), rights-check and audit-history. The known full-history `audit-history .` exit 1 (3 home-path-mac hits in Phase 6 docs) is an owner-review item, not a Phase 4 gap. CI has still not run on this work; push and the first CI run are owner hand-offs.

**Status after re-verification:** passed, 5/5, behavior_unverified 0, no gaps, no human verification items.

## Requirements Coverage

Every ID below appears in the `requirements:` frontmatter of at least one Phase 4 plan. REQUIREMENTS.md maps no other ID to Phase 4. VID-02 and VID-06 are mapped to Phase 4.1.

| Requirement | Plans | Evidence | Status | REQUIREMENTS.md box |
|-------------|-------|----------|--------|---------------------|
| VID-01 | 04-01, 04-11, 04-12, 04-13 | bg_basic/bg_enab/bg_scroll scenes, sweeps, toys vid-bit-order and vid-scroll-latch, chunk and restore cases | SATISFIED | `[ ]` (tick at close-out) |
| VID-03 | 04-01, 04-06, 04-10, 04-13 | vdc_reg, vdc_vram*, vdc_regmask, vdc_dma*, vdc_satb*, vdc_random_regs; VL0/VL1 tags; LED-VID-0015 deferred | SATISFIED | `[ ]` (tick at close-out) |
| VID-04 | 04-01, 04-08, 04-10, 04-17, 04-13 | vdc_stat, vdc_irq(_263), vdc_irq_agree x4, vdc_irq_ratio, vdc_vblank_wrap, toys vid-rcr-base and status-read-keeps-flags | SATISFIED (RR, VD, DV, DS; OR and CR are raised by no event until 4.1) | `[ ]` (tick at close-out) |
| VID-05 | 04-01, 04-03, 04-04, 04-09, 04-19, 04-13 | vce_pal 512-entry round trip, vce_dot, video_vce_dot, vid_active_window, toy vid-dot-div | SATISFIED | `[ ]` (tick at close-out) |
| VID-06 | all W1 to W6 plans | DSVR v1 records before colour conversion, mid-frame change represented, video_hash_not_verdict, observer, chunk and noninterference cases | PARTIAL by design: the sprite rows are Phase 04.1 | `[ ]` (stays open) |
| VID-02 | 04-01 (ledger only) | LED-VID-0011/0012 assumed; no sprite code claimed | DEFERRED to Phase 04.1 | `[ ]` |

## Claims against evidence

- **Supported set:** `grep status = "supported"` over `ledger/entries` gives 13 ids: CPU-0001/0002/0005/0014/0016, IRQ-0002/0004, VID-0006/0008/0009/0014/0016/0017. They are the same 13 ids listed in README lines 22 to 24. LED-VID-0013 was demoted to `assumed` at `7b4a81f`, and README no longer lists it or its scope sentence.
- **Withheld words:** none of the D-181 video words or the Phase 3 words appears in README.md or docs/*.md outside the two policy lines. The `docs-claims` stage and its negatives pass.
- **README status sentence:** it says Phase 4 "is complete locally for its background, interrupt, DMA, palette and dot-clock scope", "Sprites ... are Phase 4.1, which has not run", and "No sprite behaviour is claimed". This report supports that wording. See warning 2 for the unsigned validation file.
- **Rights:** `git ls-files` shows no `.pce/.bin/.rom/.hes/.sgx/.iso/.cue/.pdf/.zip/.7z/.gz/.bz2/.img/.sav` file. `rights-check` and `audit-history` are clean. The manual page images exist only in an uncommitted scratch directory.
- **No push:** no Phase 4 commit is an ancestor of any `refs/remotes/*` ref (checked with `git merge-base --is-ancestor`).

## Gate run (this verification)

| Command | Result | Time |
|---------|--------|------|
| `sh scripts/check --timing` | CHECK RESULT PASS, exit 0, 57 stages; 318/318 REQUIRED results `pass`; 25/25 toys RED_OK | 334 s wall, 276 s user CPU, 49 s sys (load 8 at start) |
| `sh scripts/check --selftest` | SELFTEST RESULT PASS, 160 PASS, 0 FAIL | 83 s wall, 38 s user |
| `sh scripts/rights-check` | exit 0, RECORDS 1910 | 2 s |
| `sh scripts/audit-history --range 925662a..HEAD` | clean: 71 commits, 758 blobs, 2417 blob-path pairs | 72 s |
| `verify.artifacts` over the 16 plans | every declared artifact present (16/16 plans all passed) | - |

The slowest stages were `sanitizers` 128 s, `determinism` 74 s and `conformance` 62 s. Everything else took 7 s or less.
**The warm gate misses the 120 s target (D-132) by wall time and by user CPU (276 s; the D-180 cut trigger is 150 s user CPU).** This is a recorded finding and never a failure. `docs/ci-timings.md` checkpoint A has the earlier 262 to 374 s figures.

**Run incident, recorded honestly.** My first `sh scripts/check` ran at the same time as a `sh scripts/check` from another session in this checkout, and both used `build/gate`. It failed with harness errors only (built images missing in `conformance`, `sanitizers`, `record-lint`) and is not evidence either way. I re-ran the gate alone after the other run had
finished, and that run is the PASS above. The other session's run also printed CHECK RESULT PASS in its own log.
An untracked `04-SECURITY.md` appeared in the phase directory during this verification. Another session created it; it is not covered here and was not touched. Dash, the second awk and the six Linux container parts were not re-run by me. 04-13 and 04-REVIEW-FIX record them as one-off local runs, not CI; the last C-touching commit `f870401` had gate-gcc,
gate-clang and core-boundary-gcc PASS. The HEAD commit `7b4a81f` changes only docs, README and one ledger entry.

## CI status, stated plainly

- **CI has never run for Phase 4.** No Phase 4 commit has been pushed (D-64). The Phase 3 branch on the remote is at `6627e50`; this work sits on the local branch `gsd/phase-1-owner-decisions-claim-ledger-and-toolchain-spike` at `7b4a81f`. `docs/ci-timings.md` says "CI for Phase 4: unverified" in both Phase 4 sections. No CI claim is made here.
- The CI job-time cut trigger (over 600 s) is unmeasured, and the D-176 levers (2) to (4) wait for the first CI run.

## Anti-Patterns Found

| Scan | Result |
|------|--------|
| `TBD`, `FIXME`, `XXX` in the 340 files changed in 925662a..HEAD outside `.planning` | none |
| `TODO`, `HACK`, `PLACEHOLDER`, "not yet implemented" in changed src, fixtures, scripts, test kinds | none |
| Tracked ROM-like or PDF files | none |
| Stubs | none found; `vce_pal_nopal` is a declared control image (palette block left out on purpose), not a stub |

## Residuals carried from 04-REVIEW-FIX.md (read in the tree; none blocks a criterion)

| Item | State |
|------|-------|
| core L-01 | `dec_beam` refuses the four unreachable beam states. Residual: line offsets are not recomputed from HSR/HDR/divider, and `vd_off` is not forced to none |
| core H-01 | the `dma_done` re-base is fixed and `vdc_dma_lenr_live` passes. The 2^32-word wrap is shown structurally, not by a run |
| core I-01, I-02, I-03 | documented, no change: unreachable zero-divider branches, `line_sample_offset_mclk` shifting EV_LINE only (latent at 0), narrow counters |
| gate H-01 residual | `vdc_irq_agree*` still stop at the failed guest under `vid-rcr-base`. Their direct kill is the guest case `vdc_irq` in the same EXPECT |
| gate M-06 | the flag groups of `video_unmodelled_mode` and `video_bg_enab` declare only F0 (comparison live, no more). This is listed in VIDEO_TOY_EXEMPT |
| gate L-03 | README says "complete locally" while 04-VALIDATION.md is `draft`, `nyquist_compliant: false` (warning 2) |
| gate L-06 | the record-lint mini-roots are still at format 1 / epoch 1; they check key presence only |
| gate I-03 | the own-line latch rows (`bxr1+0`, `bxr2+0`, `byr1+0`) cannot fail under R1; only record faults turn them red |

## Warnings (non-blocking)

1. **Requirement boxes.** VID-01, VID-03, VID-04 and VID-05 are satisfied, but REQUIREMENTS.md still shows them unchecked and "Pending" (by design, A9: 04-13 ticks none). The orchestrator should run the mark-complete for those four at close-out. VID-06 stays open for the sprite rows. I did not edit REQUIREMENTS.md.
2. **Validation sign-off.** `04-VALIDATION.md` is `status: draft`, `nyquist_compliant: false`, "Approval: pending". The close-out step (orchestrator, per 04-13) flips it. Until then the README "complete locally" sentence is one step ahead of that file.
3. **Criterion 5, recorded limit.** Four literal scenes have no renderer mutant, only fault-sweep record faults and the VIDEO_TOY_EXEMPT reasons: `video_bg_enab`, `video_bg_scroll_asym`, `video_unmodelled_mode` and `vid_frame_lines`. The BXR latch rows have no renderer mutant either (A4; toy cap of D-173). The hash-is-not-a-verdict mechanism is shown by
   `video_hash_not_verdict`. Six renderer toys turn literal groups red on the palette, divider, bit-order, BYR-latch and emit paths. If the owner reads "the renderer is deliberately broken" as one code mutant per scene, they may want one more toy (04-13 recorded the same point). That is an owner preference, not a missing criterion.
4. **LED-VID-0013 text.** Its first comment line still reads "Supported (E1, documentary) by plan 04-13". The demotion line follows it, and its `evidence` keeps an `E1|` item while `status = "assumed"`. This is conservative, not an over-claim, but the wording should be cleaned when 4.1 revisits the entry.
5. **Level tags (D-135).** LED-VID-0001, -0002 and -0003 were seeded in Phase 1 and amended in 04-01. Their statements do not begin with a VL or R tag, and the README Phase 4 sentences carry none. The criterion-2 entries (VRAM, DMA, status) all carry their tag.
6. **RCR origin reading.** H7-7 says the counter "is set to '64' at the previous scanning line of start timing of display period". My reading leans toward the `line_before` alternative. The default is `first_active`, and LED-IRQ-0010 records the two readings as a disagreement and stays `assumed`. Both model rows have passing agree cases, so criterion 3 holds
   as worded. Settling C3 still needs the owner's capture decision.
7. **Plan `key_links` are descriptive.** `verify.key-links` reports 0 verified on every plan because the `from` and `to` fields are prose, as in Phase 3. I checked the wiring through the gate (renderer to judge to toys) instead.
8. **MVP-mode guard.** The ROADMAP marks the phase `mode: mvp`, but the goal is not a user story (`user-story.validate` gives `false`), as in Phases 1 to 3. This report follows the Phase 3 house format and verifies against the ROADMAP criteria, with no User Flow Coverage table.
9. **D-180 and VID-04.** D-180 places the OR and CR rows of VID-04 in Phase 4.1 (plan 04.1-02), but the Phase 04.1 requirement list names only VID-02 and VID-06. VID-04 as worded (raster-compare and VBlank) is met here. The orchestrator may want 04.1 to name VID-04 for the OR and CR rows.

## Recorded hand-offs (owner authority, not verification gaps)

Push and pull-request authorisation and the first Phase 4 CI run (D-64). ADR 0008 is still `proposed-default` (the evidence-tier policy under which the six Phase 4 entries were promoted). Three remote settings: Actions default permissions read-only, Actions not allowed to approve pull requests, and a `main` ruleset requiring `gate`. Optional hardware
captures that would settle C3 or the geometry (decision 10; none needed for any current claim).

## Human Verification Required

None. Every criterion was verified by automated evidence in this run. The items above are owner authority gates or recorded limits, not human test steps.

## Gaps Summary

No gaps. For the background, interrupt, DMA, palette and dot-clock scope, the goal is met at the stated tiers. Authored fixtures produce per-scanline raw video records and record interrupt timing in guest RAM. Every literal is classed MAN, GUEST or ASSUMED and comes from the fixture's own data or a cited page. Fault sweeps, mutation sweeps and renderer toys
show that each literal group can fail, and a hash is never a verdict. The sprite share (the goal's "sprite" word, the sprite halves of criteria 2 and 5, VID-02 and the sprite rows of VID-06) is deferred to Phase 04.1.

---

_Verified: 2026-12-01 (re-verification)_
_Verifier: Claude (gsd-verifier)_
