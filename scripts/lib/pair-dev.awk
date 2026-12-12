# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pair-dev.awk - the trace.dev reader of scripts/diagnose-black (plan 22-01; D-14, TRACE-01, T-22-01).
# in : `od -An -v -tu1 DIR/trace.dev` on stdin (the raw concatenated 24-byte dev records, no file header),
#      with -v chunk_mclk=N (the manifest progress_grid_mclk; 1048576 when absent).
# out: stdout, one record per line, TAB separated:
#        LEDGER<TAB>seq<TAB>reg<TAB>value<TAB>kind<TAB>time<TAB>sel   a VDC/VCE write or ST record (kind 1 or 3) in the $1FE000-$1FE7FF window,
#                                                                     normalized; sel is the selected VDC register name or - (printed, never compared)
#        CHUNK<TAB>chunk<TAB>offset<TAB>len                           a contiguous run of ALL dev records with the same int(stamp / chunk_mclk):
#                                                                     offset the first record's byte offset, len the run's byte count
#        BAD<TAB>reason<TAB>detail                                    a refusal: a trailing partial record; the driver prints PAIR_REFUSED and exits 2
#        END<TAB>n                                                    the closing sentinel, n the number of LEDGER rows
# The window is the two hardware windows exactly: 2088960 ($1FE000) to 2091007 ($1FE7FF); the VDC/VCE split is 2089984 ($1FE400).
# Decimal constants only: BWK awk parses a hex constant as 0. The comparison key is (reg, value, seq): the machine-time stamp and the sel
# column are printed but never compared (D-14). POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  n = 0
  idx = 0
  seq = 0
  nledger = 0
  ar = -1
  curchunk = -2
  run_off = 0
  run_len = 0
  if (chunk_mclk == "" || chunk_mclk + 0 <= 0) chunk_mclk = 1048576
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
    printf "BAD\ttruncated\t%d trailing bytes\n", n  # rule-dev-truncated
    exit 2
  }
  flush_chunk()
  printf "END\t%d\n", nledger
}
# flush_chunk: close the open CHUNK run, if any, with its first byte offset and its byte count
function flush_chunk() {
  if (curchunk != -2) {
    printf "CHUNK\t%.0f\t%d\t%d\n", curchunk, run_off, run_len
  }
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
# emit_record: decode one 24-byte little-endian dev record, emit its CHUNK contribution, then its LEDGER row when it is a VDC/VCE write or ST
function emit_record(   stamp, phys, value, kind, off, chunk, r, nm, reg, sel) {
  stamp = b[0] + 256 * b[1] + 65536 * b[2] + 16777216 * b[3] + 4294967296 * b[4] + 1099511627776 * b[5] + 281474976710656 * b[6] + 72057594037927936 * b[7]
  phys = b[8] + 256 * b[9] + 65536 * b[10] + 16777216 * b[11]
  value = b[12]
  kind = b[13]
  off = idx * 24
  idx++
  chunk = int(stamp / chunk_mclk)
  if (chunk != curchunk) {
    flush_chunk()
    curchunk = chunk
    run_off = off
    run_len = 0
  }
  run_len += 24
  if (phys < 2088960 || phys > 2091007) return
  if (kind != 1 && kind != 3) return
  if (phys < 2089984) {
    r = (phys - 2088960) % 4
    if (r == 0) {
      ar = value
      reg = "VDC:AR"
      sel = vdcname(value)
    } else if (r == 1) {
      reg = "VDC:R1"
      sel = "-"
    } else if (r == 2) {
      nm = (ar >= 0) ? vdcname(ar) : "R?"
      reg = "VDC:" nm ":LO"
      sel = (ar >= 0) ? nm : "-"
    } else {
      nm = (ar >= 0) ? vdcname(ar) : "R?"
      reg = "VDC:" nm ":HI"
      sel = (ar >= 0) ? nm : "-"
    }
  } else {
    r = (phys - 2089984) % 8
    if (r == 0) reg = "VCE:CR"
    else if (r == 2) reg = "VCE:CTA_LO"
    else if (r == 3) reg = "VCE:CTA_HI"
    else if (r == 4) reg = "VCE:CTW_LO"
    else if (r == 5) reg = "VCE:CTW_HI"
    else reg = "VCE:UNUSED"
    sel = "-"
  }
  printf "LEDGER\t%d\t%s\t%02X\t%d\t%.0f\t%s\n", seq, reg, value, kind, stamp, sel
  seq++
  nledger++
}
