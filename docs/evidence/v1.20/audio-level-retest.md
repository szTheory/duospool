<!-- SPDX-License-Identifier: Apache-2.0 -->
<!-- SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors -->
# Audio level retest after DC removal (E0)

This note records a post-DC-removal level and headroom retest on the headless runner. It follows the
Deck report of a quiet title and the deferred matched-scene todo. It is E0 repeatability evidence for
one build on one machine: it makes no accuracy, compatibility or loudness-correctness claim, and it
does not authorise a core gain change. The reported title is not named here; the owner-local run and
its content stay out of this repository.

## Build and method

| Item | Value |
|------|-------|
| Runner | `duospool-run`, in-tree, ABI 3 |
| Runner build | 2026-12-18 14:45; last core-source change `74c1af16`; measurement tree `ca89ac0e` (shell-only additions since the build) |
| Profile | `pce-hucard-2btn:1` |
| Bindings | `io_1000_d6_value` as stated per run, `io_1000_d7_value=1`, `lines_per_frame=263`, `psg_tick_divisor=6`, `powerup_policy=zero`, `content_byte_order=pce`, `content_copier_header=refuse` |
| Mapper / order / header | `plain` / `pce` / `none` |
| PCM | canonical `pcm.dspa`, 8 bytes per frame (L/R s16), 111,861 frames per second |
| Metric | peak, RMS after removing the window mean ("DC-removed"), raw DC mean, clipped-sample count |

The authored tone is the project-owned `psg_tone` image, assembled at gate time, at its tracer scene:
channel control `$1F` (channel on, attenuation level 31, which the fixture records as attenuation sum
0) with full left and right balance. That scene is maximum volume by design.

## Authored tone (5 s, 559,304 frames)

| Metric | Value |
|--------|-------|
| Peak | 0.00 dBFS (±32768) |
| RMS, DC-removed | −18.57 dBFS |
| Clipped samples | 9,189 (0.8%, at square-wave edges) |
| DC mean, whole run | −264 counts |
| RMS, first 0.5 s | −8.76 dBFS (filter settling included) |

At maximum PSG volume the core output reaches full scale. The DC-removal filter's edge response
clips a small fraction of samples at square-wave transitions.

## Reported title (60 s, scripted Start and fire, `io_1000_d6_value=0`)

| Window | Peak | RMS, DC-removed | DC mean | Clipped |
|--------|------|-----------------|---------|---------|
| 0–5 s boot | 0.00 dBFS | −9.89 dBFS | +527 | 0 |
| 5–15 s early | 0.00 dBFS | −9.09 dBFS | +449 | 3 |
| 15–30 s | −1.57 dBFS | −27.36 dBFS | −42 | 0 |
| 30–45 s | 0.00 dBFS | −9.32 dBFS | +473 | 5 |
| 45–60 s | −1.57 dBFS | −30.49 dBFS | −50 | 0 |

The level is strongly scene-dependent. Loud sections reach 0 dBFS and clip a few samples; quiet
sections sit at −27 to −30 dBFS. The same title at `io_1000_d6_value=1` produced a completely silent
PCM stream for both the no-input 60 s run and a pressed 20 s run, so the console value must be stated
in any comparison.

## Frontend separation

The `+3 dB` Deck override is a RetroArch (frontend) setting. It raises the frontend output by 3 dB and
does not change the core PCM, the digests or this baseline. The core PCM above is therefore the
evidence, and the override is reversible without re-recording anything.

The frontend half of the comparison was not measured here: this machine has no `retroarch` binary and
no `mednafen_pce_fast` core binary (only the RetroArch `.info` files), so neither RetroArch's resampled
output nor the Beetle reference could be captured. That half needs the pinned container or the Deck.

## Finding and limits

- The post-DC-removal core is not globally quiet: at maximum PSG volume, and in loud title sections,
  it reaches 0 dBFS. A core gain increase would clip those sections further, so a core gain change is
  ruled out by this headroom measurement unless a matched reference scene shows the quiet windows
  specifically low while the loud ones stay below full scale.
- The Deck's HDMI sink was at 53% (−16.55 dB). That sink setting is the dominant cause of a quiet
  listening impression at the same core level.
- The previously reported −35 dBFS does not reproduce in the boot and early windows on this build
  (−9 to −10 dBFS RMS). It is plausible only for the quiet windows, which sit at −27 to −30 dBFS.
- One build, one machine, one title, one authored tone. No reference core was run, so the level
  comparison against Beetle PCE Fast remains open.

Method: headless `duospool-run` runs to a temporary directory; PCM decoded from `pcm.dspa`; no
listening, no frontend capture, no commercial content copied into this repository.
