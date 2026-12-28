# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# baseline-psg.awk - the stamped DSPE v1 reader of scripts/baseline-observe (plan 56-03; BASE-02, T-56-07).
# in : `od -An -v -tu1 DIR/psg.dspe` on stdin (the 17-byte on-disk header then 24-byte records).
# out: stdout, one record per line:
#        PEVENT stamp=<mclk> reg=<n> value=<n> chan=<n> evidence=none   one PSG write record, stamp the machine time
#        BAD reason=dspe_header | BAD reason=dspe_framing               a refusal; the caller refuses and exits 2
#        END events=<n> evidence=none                                   the closing sentinel, n the number of records
# The on-disk header is "duospool-psg" (0-11), NUL (12), u32 version 1 (13). The record layout is the D-196 DSPE v1
# record as src/core/bus.c:172-196 writes it: stamp +0 u64, pc +8 u16, reg +10 u8, value +11 u8, sel +12 u8, chan +13 u8.
# scripts/lib/pcm-dspe.awk drops the stamp; this reader keeps it so a caller can cut a prefix comparison at press_mclk.
# The walk is exact: a trailing partial record is a framing refusal. Decimal constants only: BWK awk parses a hex
# constant as 0. POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  n = 0
  phase = 0
  rec = 0
  bad = 0
}
{
  for (i = 1; i <= NF; i++) {
    b[n] = $i + 0
    n++
    if (phase == 0 && n == 17) {
      hdr = ""
      for (j = 0; j < 12; j++) hdr = hdr sprintf("%c", b[j])
      if (hdr != "duospool-psg" || b[12] != 0 || le32(13) != 1) {
        printf "BAD reason=dspe_header\n"  # rule-baseline-psg-header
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
    printf "BAD reason=dspe_header\n"  # rule-baseline-psg-header-short
    exit 2
  }
  if (n != 0) {
    printf "BAD reason=dspe_framing\n"  # rule-baseline-psg-framing
    exit 2
  }
  printf "END events=%d evidence=none\n", rec
}
# le32(o): the little-endian u32 at byte offset o of the current buffer
function le32(o) {
  return b[o] + 256 * b[o + 1] + 65536 * b[o + 2] + 16777216 * b[o + 3]
}
# emit_record: decode one 24-byte record and print its stamped fields; rec is the 0-based record index
function emit_record(   stamp) {
  stamp = b[0] + 256 * b[1] + 65536 * b[2] + 16777216 * b[3] + 4294967296 * b[4] + 1099511627776 * b[5] + 281474976710656 * b[6] + 72057594037927936 * b[7]
  printf "PEVENT stamp=%.0f reg=%d value=%d chan=%d evidence=none\n", stamp, b[10], b[11], b[13]
  rec++
}
