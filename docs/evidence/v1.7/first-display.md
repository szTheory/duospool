# v1.7 first-display record: a power-on default, not a diagnosis

**Reviewed:** 2026-12-11 by `gsd-executor` (plan 21-06)
**Scope:** `pce-hucard-2btn@r1`, the frame-1 line-2 first-display record at `lines_per_frame=263`, over the authored 0BSD black and work twins.

## Why the 8-wide record is a default, not a diagnosis

The v1.6 signature `frame=1 line=2 active_w=8` is DuoSpool's zeroed power-on VDC default, not a diagnosis. At power-on the VDC registers are zero: HSR and HDR are zero, so the active window begins at `(HDS+1)*8 = 8` dots and is `active_w = (0+1)*8 = 8` dots wide, and the record is `rec_bytes = 64 + ((4*8+7)&~7) = 96` bytes. With BB and SB at zero the frame is a burst frame (D-157), so every active dot is the blank index 256 carrying the colour of palette entry 256 — black only because entry 256 is left at zero, not because the guest asked for a black frame.

The record therefore states what DuoSpool does before any guest programs the VDC. It does not name a defect in the guest and it does not name a difference from hardware. Reading it as a diagnosis would misclassify the shared starting point: the milestone exists to find the real first divergence, and this 8-wide record is the default both a working and a failing title pass through on their first display line.

## Frame 0 versus frame 1

The host skips DSVR frame 0 (the boot frame), so the host's first display record is frame 1 line 2. The headless stream's own first display record is frame 0 line 2, because the runner starts at machine time 0 and the display line repeats every frame. The `first_display` STRUCT check selects frame 1 line 2 on purpose, so it asserts the same record the host reports; the summary reader reports the headless stream's own first display record at frame 0 line 2. Both are the same power-on default.

## Source facts and scope

- [ledger/entries/LED-VID-0019.toml](../../../ledger/entries/LED-VID-0019.toml) records this reading as an assumed E0 entry, pinned to `TEST:video_black_twin` and revisited in phase 23.
- The literals live in [fixtures/src/black_twin.vexp](../../../fixtures/src/black_twin.vexp) and [fixtures/src/work_twin.vexp](../../../fixtures/src/work_twin.vexp).
- The cases [tests/conformance/cases/video_black_twin.toml](../../../tests/conformance/cases/video_black_twin.toml) and [tests/conformance/cases/video_work_twin.toml](../../../tests/conformance/cases/video_work_twin.toml) judge the two records; the black case names `LED-VID-0019` in its pins.
- [tests/controls/vid-active-width/RULE](../../../tests/controls/vid-active-width/RULE) proves the check is live: widening `(hdw + 1u) * 8u` to `(hdw + 2u) * 8u` turns both twin cases red.
- The window origin and width formula are the modelling assumption `LED-VID-0005`; the burst blank index is `LED-VID-0010`. The section structure follows the [v1.1 eligibility note](../v1.1/08-ELIGIBILITY.md).
- The evidence is E0 structural: it describes DuoSpool's own record format and power-on default, not hardware behaviour. There is no hardware oracle here and no title is named.

## Fresh observations

The observation commands for this phase are `sh scripts/check --stage triage-summary` (the summary reader lane, which prints the headless first display, the first wider-than-default record and the non-black counts) and `sh scripts/check --stage conformance` (the `first_display` STRUCT cases and their fault sweeps). Both are E0 structural observations of DuoSpool's own output; neither is a physical hardware measurement, a hardware oracle, or a support claim. No path, timestamp or verdict word is copied here.

The black twin's frame-1 line-2 record is 8 dots wide from dot 8, 96 bytes, index 256, colour 0. The work twin's is 256 dots wide from dot 24, 1088 bytes, index 256, colour 511. Both carry `active_k = 0` and `frame_lines = 263`. That is the default geometry this note explains; the difference between the twins is the guest's VDC and palette writes, not the power-on record.
