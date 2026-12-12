# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pair-insn.awk - the trace.insn window decoder of scripts/diagnose-black (plan 22-03; TRACE-01, T-22-05).
# in : `od -An -v -tu1` of a bounded byte range of trace.insn on stdin (a whole number of 24-byte records, no file header).
# out: stdout, one record per line, TAB separated:
#        INSN<TAB>t<TAB>pc<TAB>op<TAB>a<TAB>x<TAB>y<TAB>s<TAB>p<TAB>speed   one 24-byte instruction record (t the start stamp as a string, pc and op in hex)
#        BAD<TAB>truncated<TAB>detail                                     a refusal: a trailing partial record; the driver prints HARNESS_ERROR and exits 2
#        END<TAB>n                                                        the closing sentinel, n the number of INSN rows: a dead or emptied stage prints none
# The record layout is src/core/ds_obs.h: +00 u64 start stamp, +08 u16 pc, +10 u8 opcode, +11 A, +12 X, +13 Y, +14 S, +15 P, +16 speed.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value; stamps stay strings.
BEGIN {
  n = 0
  nin = 0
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
    printf "BAD\ttruncated\t%d trailing bytes\n", n  # rule-insn-truncated
    exit 2
  }
  printf "END\t%d\n", nin
}
# emit_record: decode one 24-byte little-endian instruction record and print it; the stamp stays a string
function emit_record(   t, pc, op) {
  t = b[0] + 256 * b[1] + 65536 * b[2] + 16777216 * b[3] + 4294967296 * b[4] + 1099511627776 * b[5] + 281474976710656 * b[6] + 72057594037927936 * b[7]
  pc = b[8] + 256 * b[9]
  op = b[10]
  printf "INSN\t%.0f\t%04X\t%02X\t%d\t%d\t%d\t%d\t%d\t%d\n", t, pc, op, b[11], b[12], b[13], b[14], b[15], b[16]
  nin++
}
