# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pcm-dspe.awk - the DSPE v1 reader of scripts/pcm-diff (plan 26-01, grown by 26-02; AUD-01, AUD-02, T-26-01).
# in : `od -An -v -tu1 DIR/psg.dspe` on stdin (the 17-byte on-disk header then 24-byte records), plus -v side=a|b so each EFFECTS row
#      carries the side of the file the driver decoded (plan 26-02).
# out: stdout, one record per line:
#        EVENT i=<n> reg=<n> value=<n> chan=<n> effect=<n> widx=<n> post=<n>   one normalized write record (stamp, pc and sel decoded, not printed)
#        EFFECTS side=<a|b> dda=<n> wave_store=<n> idx_reset=<n> lfo_reset=<n> no_target=<n> unmodelled=<n>   the per-side effect counts (plan 26-02)
#        EVENTS n=<n>                                                          the closing sentinel: a dead or emptied stage prints none
#        BAD dspe_header | BAD dspe_framing                                    a refusal; the driver prints PCM_REFUSED and exits 2
# The on-disk header is "duospool-psg" (0-11), NUL (12), u32 version 1 (13). The record layout is the D-196 DSPE v1 record as tests/conformance/audiokinds.c
# reads it: stamp +0 u64, pc +8 u16, reg +10 u8, value +11 u8, sel +12 u8, chan +13 u8, effect +14 u8, wave_idx +15 u8, post +16 u16, version +18 u8.
# The walk is exact: a trailing partial record is a framing refusal. POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  n = 0
  phase = 0
  rec = 0
  bad = 0
  if (side == "") side = "a"
  # the effect bits of src/core/psg_effects.def, counted by decimal position: WAVE_STORE=1, DDA_LOAD=2, WAVE_HELD=4,
  # IDX_RESET=8, LFO_RESET=16, NO_TARGET=32, UNMODELLED=64. POSIX/BWK awk has no bitwise operators, so each bit is read as
  # int(effect / bit) % 2; WAVE_HELD is counted but not printed (the normalized EVENT stream already carries the whole effect byte).
  e_dda = 0
  e_wave_store = 0
  e_wave_held = 0
  e_idx_reset = 0
  e_lfo_reset = 0
  e_no_target = 0
  e_unmodelled = 0
}
{
  for (i = 1; i <= NF; i++) {
    b[n] = $i + 0
    n++
    if (phase == 0 && n == 17) {
      hdr = ""
      for (j = 0; j < 12; j++) hdr = hdr sprintf("%c", b[j])
      if (hdr != "duospool-psg" || b[12] != 0 || le32(13) != 1) {
        printf "BAD dspe_header\n"  # rule-dspe-header
        bad = 1
        exit 2
      }
      phase = 1
      n = 0
    } else if (phase == 1 && n == 24) {
      emit_record()
      n = 0
    }
  }
}
END {
  if (bad) exit 2
  if (phase == 0) {
    printf "BAD dspe_header\n"  # rule-dspe-header-short
    exit 2
  }
  if (n != 0) {
    printf "BAD dspe_framing\n"  # rule-dspe-framing
    exit 2
  }
  printf "EFFECTS side=%s dda=%.0f wave_store=%.0f idx_reset=%.0f lfo_reset=%.0f no_target=%.0f unmodelled=%.0f\n", side, e_dda, e_wave_store, e_idx_reset, e_lfo_reset, e_no_target, e_unmodelled
  printf "EVENTS n=%.0f\n", rec
}
# le16(o): the little-endian u16 at byte offset o of the current buffer
function le16(o) {
  return b[o] + 256 * b[o + 1]
}
# le32(o): the little-endian u32 at byte offset o of the current buffer
function le32(o) {
  return b[o] + 256 * b[o + 1] + 65536 * b[o + 2] + 16777216 * b[o + 3]
}
# emit_record: decode one 24-byte record and print its normalized fields; rec is the 0-based record index
function emit_record(   reg, value, sel, chan, effect, widx, post, ver) {
  reg = b[10]
  value = b[11]
  sel = b[12]
  chan = b[13]
  effect = b[14]
  widx = b[15]
  post = le16(16)
  ver = b[18]
  if (int(effect / 1) % 2 == 1) e_wave_store++
  if (int(effect / 2) % 2 == 1) e_dda++
  if (int(effect / 4) % 2 == 1) e_wave_held++
  if (int(effect / 8) % 2 == 1) e_idx_reset++
  if (int(effect / 16) % 2 == 1) e_lfo_reset++
  if (int(effect / 32) % 2 == 1) e_no_target++
  if (int(effect / 64) % 2 == 1) e_unmodelled++
  printf "EVENT i=%.0f reg=%.0f value=%.0f chan=%.0f effect=%.0f widx=%.0f post=%.0f\n", rec, reg, value, chan, effect, widx, post
  rec++
}
