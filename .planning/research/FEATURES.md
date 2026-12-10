# Feature Landscape: v1.1 Base HuCard Profile Evidence

**Domain:** Evidence and qualification for the existing `pce-hucard-2btn@r1` emulator profile
**Researched:** 2026-12-03
**Overall confidence:** MEDIUM. The manufacturer manuals are primary documents, but the available scans are community-hosted. Project records identify page-image reviews and fixture links; no physical hardware was measured for this research.

## Scope and evidence footing

**[OWNER]** The owner selected a base HuCard profile with one HuC6280, one VDC, no VPC or expansion unit, and a two-button pad. The selection does not identify a retail console revision or region. The profile intentionally leaves seven fields open: `$1000` bits 6 and 7, frame line count, PSG tick divisor, content byte order, copier-header handling, and power-up policy. Three additional unresolved behaviors are named in the profile: VBlank/IRQ position and two VCE/VDC behaviors. Keep these open unless new evidence and an explicit owner choice support a new profile revision. See [r1.toml](../../profiles/pce-hucard-2btn/r1.toml) and [decision 0002](../../docs/decisions/0002-first-profile.md).

**[CODE OBSERVATION]** The ledger currently has 15 `supported` entries, all at E1 documentary evidence. Existing fixtures already exercise CPU instructions, timer/interrupt registers, VDC registers/status/scroll/DMA, VCE palette access, PSG DDA/attenuation, input scans, and loader refusals. Every verdict remains bounded by its cited claim. The v1 audit describes the overall suite as repeatability plus those narrow documentary claims, not broad accuracy or compatibility.

**[OWNER] Evidence tiers** are settled by [decision 0008](../../docs/decisions/0008-evidence-tier-policy.md) (owner-recorded 2026-12-01): E0 is repeatability only; E1 is a literal, cited manual behavior; E2 is an authored diagnostic with an independent verdict; E3 is a physical hardware measurement with a recorded setup and uncertainty, requiring an owner gate; E4 is emulator differential for triage only. A matching hash does not upgrade E0, and an emulator match does not count as correctness evidence.

**[CODE OBSERVATION] Fixture path:** authored fixtures are already built from project-owned sources and checked-in manifests. For example, [psg_tone.toml](../../fixtures/manifest/psg_tone.toml) records a 0BSD source, generated-only binary, recipe, expected meaning, and verdict source. [TOOLS.md](../../fixtures/lib/TOOLS.md) records cc65 V2.19 (Zlib), says no HuC/PCEAS library or startup code is copied, and records the manuals' source URLs, page-label rules, hashes, and image-review dates. These project records are useful provenance; a fixture's hash is repeatability evidence, not its verdict.

## Table Stakes

These are the smallest useful v1.1 outcomes. They make the existing support claim legible without widening the machine profile.

| Feature | Why expected | Complexity | Notes |
|---|---|---:|---|
| Supported / assumed / open inventory for `pce-hucard-2btn@r1` | The milestone goal is to make the current support boundary clear. | Low | Include each claim ID, bounded wording, tier, exact source page or reason unresolved, and fixture/check reference. Keep E0/E4-only entries out of `supported`. Do not call E1 a hardware measurement. |
| Page-to-claim reconciliation for a small high-impact subset | A well-formed ledger entry can still be wrong; direct page context matters. | Medium | Reconcile exact manual wording to the claim. Good existing candidates are HuC6280 ST0/ST1/ST2 bus writes (`LED-CPU-0016`), VDC register interface (`LED-VID-0006`), background scroll latch (`LED-VID-0009`), VCE color-table access (`LED-VID-0016`), and PSG DDA/attenuation (`LED-AUD-0005`, `LED-AUD-0008`). Existing fixtures are already linked. |
| One diagnostic verdict that is demonstrably independent of core output | This is the only path in scope that can add E2 evidence without a physical console. | Medium | Choose a behavior with a separate expected result. Compare observations to manual-derived literals or an independent reference calculation. Never derive expected values from a run, output hash, core header, or another emulator. Retain a negative control. |
| Rights and source provenance on any fixture used | Test ROMs and manual scans cross rights boundaries. | Low | Keep generated binaries out of the repository unless their source and redistribution terms are explicitly recorded. Do not copy commercial content, firmware, manual scans, or uncleared toolchain code into fixtures. |

### Differentiator candidate: documented PSG period checked against raw PCM

**[PROPOSAL]** Use one narrowly bounded PSG output-period claim as the E2 candidate. The HuC6280 PSG manual gives `fout = fmaster / (2 * 32 * F)` and its scale table; the HuC6280 hardware manual says `CLKP = OSC1/3` (P8-9, P8-12, H8-23). The manual describes a 32-word waveform cycle (P8-11). Under the project's assumed OSC1 master-clock timebase ([`LED-CPU-0003`](../../ledger/entries/LED-CPU-0003.toml)) and project-defined raw-audio cadence of one sample per 192 master clocks ([`LED-AUD-0014`](../../ledger/entries/LED-AUD-0014.toml)), the documented relation predicts one fundamental output period of F raw samples. At F=256, that is 256 samples per period; four periods span 1,024 samples.

The existing [psg_tone fixture](../../fixtures/manifest/psg_tone.toml) and [audio_tone_sel0 case](../../tests/conformance/cases/audio_tone_sel0.toml) already exercise this scene. The fixture's hand-derived `period_L/R` rows state the 1,024-sample distance. The wrong-divisor case expects the alternative divisor 3 to produce 512 samples across four cycles and fail those period rows. This is a strong reuse candidate, but current records explicitly classify its period checks as E0/self-consistency and say they make no pitch claim. Do not silently relabel them E2: GSD requirements should first require a separate checker whose expected period comes from the manual formula, not from the core or its trace. If accepted, this can support a narrow model-period claim; it does not qualify analog output, a retail console, or the open `psg_tick_divisor` field. Leave r1 unchanged absent an explicit owner choice.

### Secondary, low-cost evidence bundle

**[PROPOSAL]** Publish a compact CPU-to-video path using the already-supported `st_bypass` and `vdc_reg` cases: the HuC6280 manual's H8-8/H8-9 and software pages S8-80–S8-82 describe ST0/ST1/ST2 bus selection and the VDC address window; HuC6270 pages H7-3/H7-5/H7-7/H7-25 describe register selection, read/write triggers, and scroll timing. Pair this with the existing VCE palette and scroll diagnostics. It makes the profile's useful guest-visible path easy to review, but it is an E1 documentation bundle, not a new hardware qualification result or a reason to add more fixture code.

## Deferred

| Candidate | Reason to defer |
|---|---|
| Resolve `$1000` bit 6 as a country/region bit, or claim bit 7's CD meaning | `LED-IO-0001` currently rests on community reports and emulator code with conflicting interpretations. The HuC6280 manual's port description does not itself settle the disputed semantics. Do not choose a value or infer a region from the current two-button fixture. |
| Set 262/263 lines, exact VBlank/IRQ position, or undocumented VCE dot-clock encodings | The available HuC6260 manual scan stops at H6-5; its contents list a sync-generator H6-6 that is absent. The project ledger also records conflicting emulator reports and incomplete timing claims. A deterministic test only repeats the selected model. |
| Resolve the sprite overflow threshold | The HuC6270 scan contradicts itself: H7-4 says overflow for more than 17 sprites; H7-19 says 17 or more. Preserve the assumption/open distinction until a better source or E3 measurement resolves the text. |
| Claim analog PSG accuracy or HuC6280A/revision behavior | The PSG manual provides digital register/frequency rules, not a capture of a physical console's analog output or a revision comparison. E3 requires an explicit owner gate. |
| Per-run evidence API/report, frontend, API/ABI freeze, SuperGrafx, CD-ROM², Arcade Card, multitap, or extra media formats | No new user outcome is selected for this milestone. A static claim inventory is enough; defer the richer report and hardware/profile expansion to their own scope and evidence decisions. |

## Anti-Features

| Anti-feature | Why avoid it | Use instead |
|---|---|---|
| Accuracy or compatibility claims from boot, title screen, screenshots, or a game list | These do not test the broad hardware/game behavior implied by the claim. | Name the profile and claim, then state exactly what E1/E2 evidence covers. |
| Treating hashes or emulator agreement as an oracle | Hashes show repeatability; E4 only locates disagreements. | Use source literals or a separate authored diagnostic verdict. |
| Closing an open r1 field from an emulator consensus, an assumption, or a run-request binding | It would turn a model choice into a profile decision without source or owner authorization. | Keep the field open; propose a new profile revision only after evidence and explicit owner choice. |
| Bundling manual scans, commercial ROMs, firmware/system cards, saves, or third-party diagnostic binaries with unclear terms | A public mirror or a hash is not redistribution permission. | Use project-authored fixtures with recorded terms; keep manual scans external and cite exact pages. |
| E3 wording without a hardware setup, uncertainty, and owner gate | No physical capture was made or authorized by this research scope. | Keep E3 and hardware-qualification claims out of v1.1 acceptance wording. |

## Feature Dependencies

```
primary page + exact claim boundary
              ↓
rights-cleared authored diagnostic
              ↓
independent expected result and negative control
              ↓
E1/E2 ledger entry → supported/assumed/open inventory

E3 physical capture → explicit owner gate → separately qualified hardware claim
```

E4 comparison may help locate a disagreement at any step, but cannot move an entry to `supported`. A profile field change requires an explicit owner decision and a new profile revision under decision 0002.

## MVP Recommendation

Prioritize:

1. Publish the full r1 supported/assumed/open inventory with exact claim IDs, source pages, and fixture links.
2. Reconcile a small documentary bundle around CPU-to-VDC writes, VDC register/scroll behavior, VCE palette access, and PSG DDA/attenuation. The current 15 supported entries are already E1; preserve their narrow wording.
3. Decide in GSD requirement refinement whether the existing PSG period scene can become a true E2 check under a separate manual-derived oracle. If it cannot, keep it E0/E1 and stop rather than relabeling it.
4. Leave all open r1 fields unchanged in this milestone unless the owner explicitly selects a value and the evidence warrants a new revision.

Defer the richer per-run evidence report, other open-field research that needs missing pages or hardware, and all profile or platform expansion.

## Sources and provenance

- [HuC6280 Hardware Manual scan, community mirror](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf): H8-8 (PDF p.11), H8-9 (p.12), H8-23 (p.26), H8-24 (p.27). Project image-review record dates: 2026-11-11 and 2026-11-13.
- [HuC6280 Software Manual scan, community mirror](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Software%20Manual.pdf): S8-80–S8-82. Project image-review record: 2026-11-11.
- [HuC6270 VDC Manual scan, community mirror](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6270%20-%20CMOS%20Video%20Display%20Controller%20Manual.pdf): H7-3/H7-4/H7-5/H7-7/H7-12/H7-19/H7-25. Project image-review record: 2026-11-11.
- [HuC6260 VCE Manual scan, community mirror](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6260%20-%20CMOS%20Video%20Color%20Encoder%20Manual.pdf): H6-2–H6-5; the recorded scan lacks H6-6. Project image-review record: 2026-11-11.
- [HuC6280 PSG Manual scan, community mirror](https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/master/docs/HuC6280%20-%20CMOS%20Programmable%20Sound%20Generator%20Manual.pdf): P8-4/P8-5/P8-9/P8-11/P8-12. Project image-review record: 2026-11-13.
- [Project manual page registry and hashes](../../fixtures/lib/TOOLS.md) and [cited-page registry](../../fixtures/lib/cites.txt), which preserve the downloaded PDF hashes, page-label rules, image-review dates, and the missing VCE page.
- [Project fixture manifest](../../fixtures/manifest/psg_tone.toml), [audio case](../../tests/conformance/cases/audio_tone_sel0.toml), [wrong-divisor control](../../tests/conformance/cases/audio_tone_sel0_d3.toml), [ledger schema](../../ledger/SCHEMA.md), [decision 0008](../../docs/decisions/0008-evidence-tier-policy.md), and [decision 0002](../../docs/decisions/0002-first-profile.md).
- The [pce-dev-kit archive](https://github.com/langel/pce-dev-kit) is another community collection that labels its manual folder `official`; that label does not make the host the manufacturer. The local source registry uses the MiSTer scans. Neither mirror establishes rights to redistribute the manuals or their page images.
- [Official cc65 repository](https://github.com/cc65/cc65) and [project toolchain record](../../fixtures/lib/TOOLS.md): cc65 is Zlib-licensed; project-owned fixture code is separately identified as 0BSD. No third-party HuC/PCEAS startup code is used in these fixture sources.

**Source confidence:** MEDIUM for the cited manual literals and PSG period recommendation: primary manufacturer documents were cross-checked against project page-image records, but the copies are community-hosted and no hardware measurement was made. HIGH for current profile fields and fixture provenance as repository observations. Rights to redistribute the manual scans remain unknown.
