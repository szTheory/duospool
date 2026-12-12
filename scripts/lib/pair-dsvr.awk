# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# pair-dsvr.awk - the DSVR v1 reader of scripts/diagnose-black (plan 22-03; TRACE-01, T-22-02).
# in : `od -An -v -tu1 DIR/video.dsvr` on stdin (the 19-byte file header then variable-length records),
#      with -v chunk_mclk=N (the manifest progress_grid_mclk; 1048576 when absent).
# out: stdout, one record per line, TAB separated:
#        INDEX<TAB>offset<TAB>rec_bytes<TAB>frame<TAB>line<TAB>active_x<TAB>active_w<TAB>active_k<TAB>hsr<TAB>hdr<TAB>origin<TAB>colour
#                                      one DSVR v1 record; colour is the first dot's palette entry at 64 + 2*active_w (0 when active_w is 0)
#        FRAME<TAB>frame<TAB>offset<TAB>len       a contiguous run of records with the same frame
#        VCHUNK<TAB>chunk<TAB>offset<TAB>len      a contiguous run of records with the same int(origin / chunk_mclk)
#        BAD<TAB>walk_end                         a refusal: the file header, a rec_bytes bound, the width arithmetic or the exact EOF end failed; the driver prints PAIR_REFUSED and exits 2
#        END<TAB>n                                the closing sentinel, n the number of INDEX rows: a dead or emptied stage prints none
# The record layout is the DSVR v1 header of src/core/vid.c: rec_bytes at +16, active_x at +22, active_w at +24, active_k at +28, hsr at +42, hdr at +44.
# The walk accumulates record bytes and targets the absolute rec_bytes; it never resets the counter when the 64-byte header completes (the RESEARCH example stalls there).
# Decimal constants only: BWK awk parses a hex constant as 0. POSIX/BWK awk only: no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  n = 0
  phase = 0
  base = 0
  nrec = 0
  have_hdr = 0
  bad = 0
  curframe = -1
  frame_off = 0
  frame_len = 0
  curchunk = -2
  chunk_off = 0
  chunk_len = 0
  if (chunk_mclk == "" || chunk_mclk + 0 <= 0) chunk_mclk = 1048576
}
{
  for (i = 1; i <= NF; i++) {
    buf[n] = $i + 0
    n++
    if (phase == 0 && n == 19) {
      hdr = ""
      for (j = 0; j < 14; j++) hdr = hdr sprintf("%c", buf[j])
      if (hdr != "duospool-video" || buf[14] != 0 || (buf[15] + 256 * buf[16] + 65536 * buf[17] + 16777216 * buf[18]) != 1) {
        printf "BAD\twalk_end\n"  # rule-dsvr-header
        bad = 1
        exit 2
      }
      have_hdr = 1
      phase = 1
      n = 0
      base = 19
    } else if (phase == 1 && n == 64) {
      rb = buf[16] + 256 * buf[17]
      aw = buf[24] + 256 * buf[25]
      if (rb < 64 || rb > 2792 || aw > 682 || rb != 64 + ((4 * aw + 7) - ((4 * aw + 7) % 8))) {
        printf "BAD\twalk_end\n"  # rule-dsvr-record
        bad = 1
        exit 2
      }
      if (n == rb) {
        emit()
        phase = 1
        n = 0
      } else {
        phase = 2
      }
    } else if (phase == 2 && n == rb) {
      emit()
      phase = 1
      n = 0
    }
  }
}
END {
  if (bad) exit 2
  # a valid end is between records with the counter at 0 (phase 1, n 0); a partial header or a partial record is not
  if (!have_hdr || n != 0) {
    printf "BAD\twalk_end\n"  # rule-dsvr-walk-end
    exit 2
  }
  flush_frame()
  flush_chunk()
  printf "END\t%d\n", nrec
}
# le16(o): the little-endian u16 at byte offset o of the current record buffer
function le16(o) {
  return buf[o] + 256 * buf[o + 1]
}
# le32(o): the little-endian u32 at byte offset o of the current record buffer
function le32(o) {
  return buf[o] + 256 * buf[o + 1] + 65536 * buf[o + 2] + 16777216 * buf[o + 3]
}
# le64(o): the little-endian u64 at byte offset o of the current record buffer, exact below 2^53 (machine time stays a string)
function le64(o) {
  return buf[o] + 256 * buf[o + 1] + 65536 * buf[o + 2] + 16777216 * buf[o + 3] + 4294967296 * buf[o + 4] + 1099511627776 * buf[o + 5] + 281474976710656 * buf[o + 6] + 72057594037927936 * buf[o + 7]
}
# flush_frame: close the open FRAME run, if any, with its first byte offset and its byte count
function flush_frame() {
  if (curframe != -1) {
    printf "FRAME\t%.0f\t%d\t%d\n", curframe, frame_off, frame_len
  }
}
# flush_chunk: close the open VCHUNK run, if any, with its first byte offset and its byte count
function flush_chunk() {
  if (curchunk != -2) {
    printf "VCHUNK\t%.0f\t%d\t%d\n", curchunk, chunk_off, chunk_len
  }
}
# emit: print one INDEX row for the completed record, then fold it into its FRAME and VCHUNK runs
function emit(   aw, colour, frame, chunk) {
  aw = buf[24] + 256 * buf[25]
  colour = (aw > 0) ? (buf[64 + 2 * aw] + 256 * buf[64 + 2 * aw + 1]) : 0
  frame = le32(8)
  chunk = int(le64(0) / chunk_mclk)
  printf "INDEX\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.0f\t%d\n", base, rb, frame, le16(12), le16(22), aw, le16(28), le16(42), le16(44), le64(0), colour
  if (frame != curframe) {
    flush_frame()
    curframe = frame
    frame_off = base
    frame_len = 0
  }
  frame_len += rb
  if (chunk != curchunk) {
    flush_chunk()
    curchunk = chunk
    chunk_off = base
    chunk_len = 0
  }
  chunk_len += rb
  nrec++
  base += rb
}
