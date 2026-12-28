# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# baseline-dsvr.awk - the whole-stream per-frame DSVR v1 aggregator of scripts/baseline-observe (plan 56-03; BASE-02, PITFALLS P20, T-56-06).
# in : `od -An -v -tu1 DIR/video.dsvr` on stdin (the 19-byte file header then variable-length records).
# out: stdout, one record per line:
#        FRAME frame=<f> origin=<mclk> offset=<byte> len=<byte> evidence=none   a frame's first byte offset and byte length
#        BFRAME frame=<f> origin=<mclk> active_w_max=<n> nonblack=<n> colours=<n> evidence=none
#                                      one frame's aggregate: the widest display record, the count of colour entries != 0,
#                                      and the count of distinct non-zero colours over the whole frame
#        BAD reason=walk_end            a refusal: the file header, a rec_bytes bound, the width arithmetic or the exact EOF end
#                                      failed; the caller refuses and exits 2
#        END frames=<n> evidence=none   the closing sentinel, n the number of frames aggregated
# The record layout is the DSVR v1 header of src/core/vid.c: origin +00 u64, frame +08 u32, line +12 u16, active_w +24 u16,
# active_k +28 u16, and the payload at 64: u16 index[active_w] then u16 colour[active_w]. A non-display line is the
# header alone (active_w 0) and contributes nothing to the counts. The walk aggregates every frame of the whole stream,
# not the 120-frame --summary window (summary.c:35). Decimal constants only: BWK awk parses a hex constant as 0.
# POSIX/BWK awk only: no hex literals, no interval expressions, no printf %d on a 64-bit value.
BEGIN {
  n = 0
  phase = 0
  base = 0
  have_hdr = 0
  bad = 0
  curframe = -1
  frame_off = 0
  frame_len = 0
  frame_origin = 0
  aw_max = 0
  nonblack = 0
  ncol = 0
  nframes = 0
}
{
  for (i = 1; i <= NF; i++) {
    buf[n] = $i + 0
    n++
    if (phase == 0 && n == 19) {
      hdr = ""
      for (j = 0; j < 14; j++) hdr = hdr sprintf("%c", buf[j])
      if (hdr != "duospool-video" || buf[14] != 0 || (buf[15] + 256 * buf[16] + 65536 * buf[17] + 16777216 * buf[18]) != 1) {
        printf "BAD reason=walk_end\n"  # rule-baseline-dsvr-header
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
        printf "BAD reason=walk_end\n"  # rule-baseline-dsvr-record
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
    printf "BAD reason=walk_end\n"  # rule-baseline-dsvr-walk-end
    exit 2
  }
  flush_frame()
  printf "END frames=%d evidence=none\n", nframes
}
# le16(o): the little-endian u16 at byte offset o of the current record buffer
function le16(o) {
  return buf[o] + 256 * buf[o + 1]
}
# le32(o): the little-endian u32 at byte offset o of the current record buffer
function le32(o) {
  return buf[o] + 256 * buf[o + 1] + 65536 * buf[o + 2] + 16777216 * buf[o + 3]
}
# le64(o): the little-endian u64 at byte offset o, exact below 2^53 (machine time stays a string)
function le64(o) {
  return buf[o] + 256 * buf[o + 1] + 65536 * buf[o + 2] + 16777216 * buf[o + 3] + 4294967296 * buf[o + 4] + 1099511627776 * buf[o + 5] + 281474976710656 * buf[o + 6] + 72057594037927936 * buf[o + 7]
}
# flush_frame: close the open frame, if any, with its FRAME range and its BFRAME aggregate
function flush_frame() {
  if (curframe != -1) {
    printf "FRAME frame=%d origin=%.0f offset=%d len=%d evidence=none\n", curframe, frame_origin, frame_off, frame_len
    printf "BFRAME frame=%d origin=%.0f active_w_max=%d nonblack=%d colours=%d evidence=none\n", curframe, frame_origin, aw_max, nonblack, ncol
    nframes++
  }
}
# emit: fold one completed record into its frame, flushing the previous frame when the frame id changes
function emit(   aw, frame, origin, colour, j) {
  aw = le16(24)
  frame = le32(8)
  origin = le64(0)
  if (frame != curframe) {
    flush_frame()
    curframe = frame
    frame_off = base
    frame_len = 0
    frame_origin = origin
    aw_max = 0
    nonblack = 0
    ncol = 0
    split("", seen)
  }
  frame_len += rb
  if (aw > aw_max) aw_max = aw
  for (j = 0; j < aw; j++) {
    colour = le16(64 + 2 * aw + 2 * j)
    if (colour != 0) {
      nonblack++
      if (!(colour in seen)) {
        seen[colour] = 1
        ncol++
      }
    }
  }
  base += rb
}
