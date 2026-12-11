---
status: complete
phase: 20-host-integration-documentation-and-preview-release
source: [20-VERIFICATION.md]
started: 2026-12-11T09:20:00Z
updated: 2026-12-11T10:00:00Z
---

## Current Test

number: 1
name: Deck smoke test of the new size classes
expected: |
  After v1.6-preview.1 ships, load Dead Moon (512 KiB), Blodia (128 KiB) and
  Boxyboy (128 KiB) on the Steam Deck; each loads and runs, and any diagnostic
  lines are reported.
awaiting: none

## Tests

### 1. Deck smoke test of the new size classes
expected: After v1.6-preview.1 ships, load Dead Moon (512 KiB), Blodia (128 KiB) and Boxyboy (128 KiB) on the Steam Deck; each loads and runs, and any diagnostic lines are reported.
result: passed — 128K/512K admission and real gameplay confirmed (Detana!! TwinBee, Final Soldier, Blodia, Valkyrie no Densetsu, Bomberman '94). Dead Moon and Boxyboy load but remain black; that is a separate core video defect, not a size-class failure.

## Summary

total: 1
passed: 1
issues: 0
pending: 0
skipped: 0
blocked: 0

## Gaps

## Notes

The v1.6 size-class outcome is met. Black screens and weak/garbled SFX are a separate core issue for the next milestone. Black screens with admission OK: Boxyboy (128K); Dragon's Curse, Fantasy Zone, Tricky Kick (256K); Bonk's Adventure, Devil's Crush, Blazing Lazers, Veigues (384K); Dead Moon, Bloody Wolf, Air Zonk, Aero Blasters (512K). Ten probe-reproduced titles shared `duospool: first display record frame=1 line=2 active_w=8 active_k=0 record_bytes=96`; TwinBee and Blodia had a 256-wide initial record and produced nonblack output. Next: pair-trace Dead Moon vs TwinBee and Boxyboy vs Blodia; matched audio capture for Final Soldier/Valkyrie; bounded sweep; one short Deck retest after a fix.
