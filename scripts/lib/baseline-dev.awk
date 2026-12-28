# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# baseline-dev.awk - the widened trace.dev reader of scripts/baseline-observe (plan 56-03; BASE-02, T-56-05).
# in : `od -An -v -tu1 DIR/trace.dev` on stdin (the raw concatenated 24-byte dev records, no file header).
# out: stdout, one record per line:
#        VDCW name=<name> value=<n> stamp=<mclk> evidence=none   a completed VDC data write (AR latch, then LO, then HI)
#        VCEW reg=<n> value=<n> stamp=<mclk> evidence=none       a VCE write, reg the offset in the VCE window modulo 8
#        PSGW reg=<n> value=<n> chan=<n> stamp=<mclk> evidence=none  a PSG write, reg = (phys - 2088960) % 16, chan the selected channel; an R2-R7 write at select 6 or 7 is dropped by the core and emits no row
#        BAD reason=truncated                                    a trailing partial record; the caller refuses and exits 2
#        END n=<count> evidence=none                             the closing sentinel, n the number of rows emitted
# The window is widened past scripts/lib/pair-dev.awk's $1FE000-$1FE7FF: VDC 2088960..2089983 ($1FE000-$1FE3FF),
# VCE 2089984..2091007 ($1FE400-$1FE7FF), PSG 2091008..2092031 ($1FE800-$1FEBFF). Only kinds 1 and 3 (a write through
# the mapping registers and the physical ST write) are decoded; every other kind and window is ignored.
# The PSG register is the project's offset & $0F mapping (src/core/bus.c:230, fixtures/lib/psg.inc:6): BWK awk has no
# bitwise operator, so reg = (phys - 2088960) % 16 decodes it arithmetically ($0800 is a multiple of 16). The selected
# channel is register 0's value modulo 8 (PSG_R0 bits 2-0). Decimal constants only: BWK awk parses a hex constant as 0.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  n = 0
  idx = 0
  nrow = 0
  ar = -1
  lo = 0
  chan = 0
}
{
  for (i = 1; i <= NF; i++) {
    b[n] = $i + 0
    n++
    if (n == 24) {
      emit_record()
      n = 0
    }
  }
}
END {
  if (n != 0) {
    printf "BAD reason=truncated\n"  # rule-baseline-dev-truncated
    exit 2
  }
  printf "END n=%d evidence=none\n", nrow
}
# vdcname(a): the VDC register a low-five-bit address selects (src/core/vdc.c); R03/R04 and the DMA registers keep their number
function vdcname(a) {
  a = (a + 0) % 32
  if (a == 0) return "MAWR"
  if (a == 1) return "MARR"
  if (a == 2) return "VWR"
  if (a == 5) return "CR"
  if (a == 6) return "RCR"
  if (a == 7) return "BXR"
  if (a == 8) return "BYR"
  if (a == 9) return "MWR"
  if (a == 10) return "HSR"
  if (a == 11) return "HDR"
  if (a == 12) return "VPR"
  if (a == 13) return "VDW"
  if (a == 14) return "VCR"
  if (a == 15) return "DCR"
  if (a == 16) return "SOUR"
  if (a == 17) return "DESR"
  if (a == 18) return "LENR"
  if (a == 19) return "DVSSR"
  return "R" a
}
# emit_record: decode one 24-byte little-endian dev record and print its window row when it is a VDC, VCE or PSG write
function emit_record(   stamp, phys, value, kind, reg) {
  stamp = b[0] + 256 * b[1] + 65536 * b[2] + 16777216 * b[3] + 4294967296 * b[4] + 1099511627776 * b[5] + 281474976710656 * b[6] + 72057594037927936 * b[7]
  phys = b[8] + 256 * b[9] + 65536 * b[10] + 16777216 * b[11]
  value = b[12]
  kind = b[13]
  idx++
  if (kind != 1 && kind != 3) return
  if (phys < 2088960 || phys > 2092031) return
  if (phys < 2089984) {
    reg = (phys - 2088960) % 4
    if (reg == 0) {
      ar = value
    } else if (reg == 2) {
      lo = value
    } else if (reg == 3) {
      printf "VDCW name=%s value=%d stamp=%.0f evidence=none\n", (ar >= 0 ? vdcname(ar) : "R?"), lo + 256 * value, stamp
      nrow++
    }
  } else if (phys < 2091008) {
    printf "VCEW reg=%d value=%d stamp=%.0f evidence=none\n", (phys - 2089984) % 8, value, stamp
    nrow++
  } else {
    reg = (phys - 2088960) % 16
    if (reg == 0) chan = value % 8
    # the core drops every R2-R7 write while channel 6 or 7 is selected (psg_select_67_drop): no row, so the audio
    # replay cannot enable a channel the core never ran. R1 is one global register and is never dropped.
    if (reg >= 2 && reg <= 7 && chan > 5) return
    printf "PSGW reg=%d value=%d chan=%d stamp=%.0f evidence=none\n", reg, value, chan, stamp
    nrow++
  }
}
