# Phase 7 PSG source review

**Reviewer** Codex (`gsd-executor`), 2026-12-03

Scope is `pce-hucard-2btn@r1`. Both scans came from the MiSTer mirror at
`827d45f45799b8ab3a536510847f2108a92e81bd` and matched the lengths and SHA-256
digests in [the manual records](../../../fixtures/lib/TOOLS.md#manuals-cited-never-committed)
before page rendering. Publisher, edition, scan origin, and redistribution
rights are unknown for both copies.

| Manual | Verified bytes | Verified SHA-256 |
|---|---:|---|
| HuC6280 Hardware Manual | 1,196,754 | `40a32e5dec7fefd8ea1893be91a53e6f6d4eae5f9c86154019ae792b40374fcb` |
| HuC6280 CMOS Programmable Sound Generator Manual | 934,252 | `2f463fd388cd64bc1bef79d259cf456c2c6d4bd8aaba25918b71f2443af6c04b` |

## Reviewed pages

| Printed label and pinned PDF page | Citation record |
|---|---|
| [H8-23 / Hardware Manual PDF 26][hardware-26] | [H8-23](../../../fixtures/lib/cites.txt#L37), PSG input clock |
| [P8-9 / PSG Manual PDF 11][psg-11] | [P8-9](../../../fixtures/lib/cites.txt#L170), waveform, noise, and LFO rates |
| [P8-12 / PSG Manual PDF 14][psg-14] | [P8-12](../../../fixtures/lib/cites.txt#L172), scale table |

## Claim reconciliation

| Ledger claim | Review disposition | Status and remaining limits |
|---|---|---|
| [LED-AUD-0001](../../../ledger/entries/LED-AUD-0001.toml) | [H8-23][hardware-26] gives the PSG input `CLKP = OSC1/3`. [P8-9][psg-11] uses that PSG driving clock as `fmaster` with `fOUT = fmaster/(2 × 32 × F)`. For positive `F` this yields `6F` OSC1 ticks per word and `192F` per 32-word cycle, matching the model with `d = 6`. With identical positive inputs and applicable playback conditions, `d = 3` halves divisor-dependent model periods. [P8-12][psg-14] cross-checks the ordinary waveform equation at `7160000/(64 × F)`. At `F = 254` it gives 440.45276 Hz for A4 and at `F = 3421` it gives 32.70243 Hz for C1. Both round to the printed PSG outputs, 440.45 Hz and 32.70 Hz. | **Assumed.** The table checks arithmetic at the stated input. The [r1 profile divisor](../../../profiles/pce-hucard-2btn/r1.toml#L72) stays open. Physical clock, pitch, and timing accuracy remain unverified. |
| [LED-AUD-0006](../../../ledger/entries/LED-AUD-0006.toml) | **Waveform.** Inverting the [P8-9][psg-11] rate gives `64F` PSG input clocks per 32-word cycle. [H8-23][hardware-26] converts this to `192F` OSC1 ticks per cycle and `6F` per word for 12-bit `F = 1–4095`. P8-9 forbids `F = 0`. [P8-12][psg-14] cross-checks this ordinary waveform equation only.<br>**Noise.** P8-9 gives `fNCL = fmaster/(2 × 32 × 2 × NF)`. Its `NF` is the complement of the five R7 frequency bits (`NFc = 31 − NOISE FRQ` in DuoSpool). The noise counter clock interval is `128NFc` PSG input clocks, or `384NFc` OSC1 ticks for `NFc = 1–31`. P8-9 leaves zero undefined and limits R7 to manual channels 5 and 6 (selects 4 and 5).<br>**LFO.** P8-9 gives `fLFO = fmaster/(2 × 32 × F2 × FLF)` for `LF CTL = 1–3` in the low two bits of R9. The footnote uses the rate symbol for the interval. Taking the reciprocal gives the whole 32-word cycle, `192 × F2 × FLF` OSC1 ticks. An advancing waveform steps every `6 × F2 × FLF` OSC1 ticks for positive `F2` (12-bit channel 2 frequency) and `FLF` (8-bit LFO frequency). Manual channel 2 is select 1, the modulation source for select 0 in the model. | **Assumed.** The formulas match the scoped periods with model divisor 6. The noise interval gives counter cadence only. The LFO step applies while the model's LFO is active and select 1 is advancing. DuoSpool holds select 1 with `TRG = 1`, a separate model condition ([LED-AUD-0011](../../../ledger/entries/LED-AUD-0011.toml)). The positive-input result gives no zero-input behavior or physical timing. |

[hardware-26]: https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%208-bit%20Microprocessor%20Hardware%20Manual.pdf#page=26
[psg-11]: https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%20Programmable%20Sound%20Generator%20Manual.pdf#page=11
[psg-14]: https://github.com/MiSTer-devel/TurboGrafx16_MiSTer/blob/827d45f45799b8ab3a536510847f2108a92e81bd/docs/HuC6280%20-%20CMOS%20Programmable%20Sound%20Generator%20Manual.pdf#page=14
